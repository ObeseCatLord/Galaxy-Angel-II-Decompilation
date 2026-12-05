// Tests of the host sound system (task A6): SndSystem (runtime tree) driving ga2::snd::HostSound over the real software SPU2, with synthetic banks (no game data).
//   ga2d_snd_host_tests
// What is checked: the RPC path writes the reply marks and the loader's bank pointer; the timeline fires ticks on the 240 Hz grid and steps the Device (PCM appears
// after a PLAYSOUND, silence before); the whole scenario is a function of the clock (two runs, identical PCM hash); snd_StopAllSounds with a live sound returns
// (its wait is virtual time on the timeline, DV-119) and leaves nothing playing; a command the host does not translate fails loudly and the driver stays usable;
// the IOP reset gives a fresh Device and timeline; GA2_SND mode parsing refuses an unknown value.
#include "ga2/snd/snd_host.h"

#include "bank_builder.h"
#include "play_host.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace ps2x::iop;

namespace
{
    int g_failures = 0;
#define CHECK(cond)                                                                                  \
    do {                                                                                             \
        if (!(cond)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++g_failures; } \
    } while (0)

    void put32(std::vector<uint8_t> &b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); }
    void put16(std::vector<uint8_t> &b, uint16_t v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }

    constexpr uint32_t kSend = 0x00800000, kRecv = 0x00801000, kBankAt = 0x01000000;

    struct World
    {
        playhost::PlayHost host;
        SndSystem &sys = SndSystem::instance();
        SndHostDriver *driver = nullptr;
        ga2::snd::HostSound *hs = nullptr;
        explicit World()
        {
            ga2::snd::registerHostSound();
            sys.resetForTesting(SndMode::Host);
            sys.setQueueEnabled(false);
            sys.startHostDriver(host);
            driver = sys.hostDriver();
            hs = dynamic_cast<ga2::snd::HostSound *>(driver);
        }
        ~World()
        {
            sys.resetForTesting(SndMode::Emu);   // (drops the driver and with it the Device)
        }
        void setTime(uint64_t iopCycles) { if (iopCycles > sys.iopNow()) sys.addEeCycles((iopCycles - sys.iopNow()) * 8u); }
        void advanceBy(uint64_t iopCycles) { sys.addEeCycles(iopCycles * 8u); sys.advance(); }
        RpcResult call(uint32_t sid, uint32_t fno, const std::vector<uint8_t> &send, uint32_t recvSize, std::vector<uint8_t> *reply = nullptr)
        {
            host.writeGuest(kSend, send.data(), send.size());
            host.zeroGuest(kRecv, recvSize);
            RpcRequest r{};
            r.sid = sid; r.function = fno; r.mode = 1;
            r.send = {kSend, uint32_t(send.size())};
            r.receive = {kRecv, recvSize};
            RpcResult result;
            {
                std::lock_guard lock(sys.lock());
                sys.advance();
                result = driver->handleRpc(r);
            }
            if (reply) { reply->resize(recvSize); host.readGuest(kRecv, reply->data(), recvSize); }
            return result;
        }
        std::vector<int32_t> batch(std::initializer_list<std::pair<int, std::vector<uint32_t>>> cmds, RpcResult *out = nullptr)
        {
            std::vector<uint8_t> b;
            put32(b, uint32_t(cmds.size()));
            for (const auto &c : cmds) { put16(b, uint16_t(c.first)); put16(b, uint16_t(4 * c.second.size())); for (uint32_t w : c.second) put32(b, w); }
            std::vector<uint8_t> reply;
            const uint32_t recv = uint32_t(cmds.size() * 4 + 8);
            const RpcResult r = call(0x123456, 50, b, recv, &reply);
            if (out) *out = r;
            std::vector<int32_t> words(recv / 4);
            std::memcpy(words.data(), reply.data(), reply.size());
            return words;
        }
        uint32_t loadBank(const bankbuilder::Bank &bank)
        {
            host.writeGuest(kBankAt, bank.file.data(), bank.file.size());
            std::vector<uint8_t> send, reply;
            put32(send, kBankAt);
            const RpcResult r = call(0x123457, 59, send, 4, &reply);
            CHECK(r.handled && r.failureResult == 0);
            uint32_t p;
            std::memcpy(&p, reply.data(), 4);
            return p;
        }
        // INIT, the stream's start-up marks, one bank, RESOLVEBANKS
        uint32_t boot(const bankbuilder::Bank &bank)
        {
            std::vector<uint8_t> init;
            put32(init, 0x82fa00); put32(init, 0);
            std::vector<uint8_t> reply;
            RpcResult r = call(0x123456, 0, init, 12, &reply);
            CHECK(r.handled && r.failureResult == 0);
            int32_t marks[3];
            std::memcpy(marks, reply.data(), 12);
            CHECK(marks[0] == -1 && marks[2] == -1);   // the EE polls for both marks
            (void)batch({{70, {0x3f, 0}}});
            (void)batch({{45, {0x5010, 0x20180}}});
            advanceBy(100000);
            const uint32_t p = loadBank(bank);
            CHECK(p != 0);
            std::vector<uint8_t> none;
            (void)call(0x123456, 5, none, 12);
            return p;
        }
        const SndStats &stats() const { return sys.stats(); }
    };

    bankbuilder::Bank makeBank(uint32_t blocks)
    {
        bankbuilder::Spec spec;
        spec.sounds = 1;
        spec.sampleBlocks = blocks;
        spec.seed = 7;
        return bankbuilder::build(spec);
    }

    struct Outcome
    {
        uint64_t hash = 0, nonzero = 0, frames = 0;
        uint32_t tickAfter = 0;
        uint32_t handle = 0;
    };

    // The scenario: boot, play the sound, run one second of game time.
    Outcome scenario()
    {
        World w;
        const auto bank = makeBank(400);
        const uint32_t p = w.boot(bank);
        w.advanceBy(36864000 / 100);
        const uint64_t nzBefore = w.stats().nonzeroFrames;
        CHECK(nzBefore == 0);   // nothing plays before the PLAYSOUND
        RpcResult r;
        const auto reply = w.batch({{13, {p, 0, 1024, 0xffffffffu, 0, 0}}}, &r);
        CHECK(r.handled && r.failureResult == 0 && reply[0] == -1 && reply[2] == -1);
        const uint32_t handle = uint32_t(reply[1]);
        CHECK((handle >> 24) == 0x85);
        w.advanceBy(36864000 / 4);
        CHECK(w.stats().nonzeroFrames > 1000);   // the sound is audible within a quarter of a second
        Outcome o;
        o.handle = handle;
        w.advanceBy(36864000);
        o.hash = w.stats().hash;
        o.nonzero = w.stats().nonzeroFrames;
        o.frames = w.stats().frames;
        o.tickAfter = w.hs->driver()->tick();
        return o;
    }

    void testScenarioIsAFunctionOfTheClock()
    {
        const Outcome a = scenario();
        const Outcome b = scenario();
        CHECK(a.hash == b.hash && a.nonzero == b.nonzero && a.frames == b.frames && a.handle == b.handle && a.tickAfter == b.tickAfter);
        CHECK(a.nonzero > 0);
        // 1.35 s after the first RPC (+ the boot's 100,000 cycles): the tick counter follows the 240 Hz grid from the INIT call
        CHECK(a.tickAfter >= 300 && a.tickAfter <= 340);
        std::printf("frames %llu tick %u\n", (unsigned long long)a.frames, a.tickAfter); CHECK(a.frames >= 48000 * 12 / 10 && a.frames <= 48000 * 13 / 10);
    }

    void testStopAllSoundsWithALiveSound()
    {
        World w;
        const auto bank = makeBank(30000);   // a long sound: seconds of samples
        const uint32_t p = w.boot(bank);
        RpcResult r;
        const auto reply = w.batch({{13, {p, 0, 1024, 0xffffffffu, 0, 0}}}, &r);
        const uint32_t handle = uint32_t(reply[1]);
        CHECK(handle != 0);
        w.advanceBy(36864000 / 10);
        const auto still = w.batch({{21, {handle}}});
        CHECK(uint32_t(still[1]) == handle);
        const uint64_t before = w.sys.iopNow();
        const auto stopped = w.batch({{20, {}}}, &r);   // snd_StopAllSounds waits for the tick to take the handler off the list
        CHECK(r.handled && r.failureResult == 0 && stopped[0] == -1);
        CHECK(w.hs->failures().empty());
        CHECK(w.hs->driver()->activeSoundListHead().addr == 0);
        CHECK(w.sys.iopNow() >= before);
        const auto after = w.batch({{21, {handle}}});
        CHECK(after[1] == 0);   // no longer playing
        // the wait itself (no recorded or synthetic sound outlives the silencing, so drive the seam directly): 33 ms of virtual time per call,
        // the tick counter follows, and the cap turns a wait that never ends into an error
        const uint64_t t0 = w.sys.iopNow();
        const uint32_t k0 = w.hs->driver()->tick();
        w.hs->driver()->engine.delayThread();
        CHECK(w.sys.iopNow() - t0 == 36864000ull * 33 / 1000);
        CHECK(w.hs->driver()->tick() - k0 >= 7 && w.hs->driver()->tick() - k0 <= 9);   // 33 ms = 7.9 ticks
        bool capped = false;
        try { for (int i = 0; i < 1300; ++i) w.hs->driver()->engine.delayThread(); } catch (const std::runtime_error &) { capped = true; }
        CHECK(capped);
        // the virtual time the wait took is on the clock (at least one 33 ms sleep, if the sound outlived the silencing)
        std::printf("stop-all-sounds: sound clock moved %llu cycles during the call\n", (unsigned long long)(w.sys.iopNow() - before));
    }

    void testUnsupportedFailsLoudly()
    {
        World w;
        const auto bank = makeBank(40);
        (void)w.boot(bank);
        RpcResult r;
        (void)w.batch({{9, {0, 0}}}, &r);   // SETREVERBTYPE: not translated (the game never sends it)
        CHECK(r.handled && r.failureResult != 0);
        CHECK(!w.hs->failures().empty());
        // the driver still answers
        RpcResult ok;
        const auto reply = w.batch({{39, {0}}}, &ok);   // GETVOICEALLOC core 0
        CHECK(ok.failureResult == 0 && reply[0] == -1);
    }

    void testResetGivesAFreshTimeline()
    {
        World w;
        const auto bank = makeBank(40);
        (void)w.boot(bank);
        const uint64_t framesBefore = w.stats().frames;
        CHECK(framesBefore > 0);
        w.sys.onIopReset();   // what IopSubsystem::tryReset does in host mode
        CHECK(w.sys.device() != nullptr);
        CHECK(w.hs->driver()->tick() == 0);
        const uint32_t p = w.boot(bank);   // a new Device, a new driver: the same boot works again
        CHECK(p != 0);
    }

    void testModeParsing()
    {
        // A8: the default is the host driver when the build has one
        const SndMode def = SndSystem::hasHostDriverFactory() ? SndMode::Host : SndMode::Emu;
        CHECK(SndSystem::parseMode(nullptr) == def);
        CHECK(SndSystem::parseMode("") == def);
        CHECK(SndSystem::parseMode("emu") == SndMode::Emu);
        CHECK(SndSystem::parseMode("host") == SndMode::Host);
        bool threw = false;
        try { (void)SndSystem::parseMode("both"); } catch (const std::runtime_error &) { threw = true; }
        CHECK(threw);   // an unknown value is a start-up error, never a silent fallback
    }
}

int main()
{
    testScenarioIsAFunctionOfTheClock();
    testStopAllSoundsWithALiveSound();
    testUnsupportedFailsLoudly();
    testResetGivesAFreshTimeline();
    testModeParsing();
    if (g_failures) { std::fprintf(stderr, "%d check(s) failed\n", g_failures); return 1; }
    std::printf("ga2d_snd_host_tests: all passed\n");
    return 0;
}
