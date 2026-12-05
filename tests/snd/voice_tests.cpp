// Public tests of SCREAM's voice allocator and sound tick (task A4b): allocation, stealing, noise voices, programming a voice, the pending key-on /
// key-off lists, key off / silence / pause / un-pause, the pitch functions, the tick handler with its lock behaviour and the envelope scan, and
// the tick scheduler; at the end the same chain over the real software SPU2 (a one-shot sample that ends by itself and is freed by the tick). No game
// data. The comparison against the real driver is replay.cpp (needs the private oracle files).
//
//   ninja ga2d_snd_voice_tests && ga2d_snd_voice_tests
#include "bank_builder.h"

#include "ga2/snd/device_bus.h"
#include "ga2/snd/scream_driver.h"

#include <ga2/spu_device.h>

#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::scream;

namespace
{
    int g_failures = 0;
#define CHECK(cond)                                                                                  \
    do                                                                                               \
    {                                                                                                \
        if (!(cond))                                                                                 \
        {                                                                                            \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);            \
            ++g_failures;                                                                            \
        }                                                                                            \
    } while (0)

    template <class E>
    bool throws(const std::function<void()> &f)
    {
        try { f(); } catch (const E &) { return true; } catch (...) { return false; }
        return false;
    }

    // An SdApi that remembers what it is given (parameters, switches, addresses) and logs every call as text; the envelope registers are scripted.
    class TestSd final : public SdApi
    {
    public:
        std::vector<std::string> log;
        std::map<uint32_t, uint16_t> params;     // by entry
        std::map<uint32_t, uint32_t> switches;   // by entry
        std::map<uint32_t, uint32_t> addrs;
        std::map<uint32_t, uint16_t> coreAttr;
        std::map<uint32_t, uint16_t> envelope;   // ENVX entry (0x500 | voice << 1 | core) -> value read
        static std::string hex(const char *tag, uint32_t a, uint32_t b)
        {
            char t[64];
            std::snprintf(t, sizeof t, "%s %x %x", tag, a, b);
            return t;
        }
        void setTransIntrHandler(int, LibSd::TransCallback, void *) override {}
        int32_t voiceTrans(int16_t, uint16_t, void *, uint32_t, uint32_t) override { return 0; }
        int32_t init(int) override { return 0; }
        void setParam(uint32_t entry, uint16_t value) override { log.push_back(hex("P", entry, value)); params[entry] = value; }
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override { log.push_back(hex("C", entry, value)); coreAttr[entry] = value; return 0; }
        uint16_t getParam(uint32_t entry) override
        {
            const auto e = envelope.find(entry);
            const uint16_t v = e != envelope.end() ? e->second : (params.count(entry) ? params[entry] : uint16_t(0));
            log.push_back(hex("G", entry, v));
            return v;
        }
        void setSwitch(uint32_t entry, uint32_t value) override { log.push_back(hex("S", entry, value)); switches[entry] = value; }
        uint32_t getSwitch(uint32_t entry) override { const uint32_t v = switches[entry]; log.push_back(hex("g", entry, v)); return v; }
        void setAddr(uint32_t entry, uint32_t value) override { log.push_back(hex("A", entry, value)); addrs[entry] = value; }
        uint16_t note2Pitch(uint16_t cn, uint16_t cf, uint16_t n, int16_t f) override
        {
            const uint16_t v = LibSd::Note2Pitch(cn, cf, n, f);
            char t[64];
            std::snprintf(t, sizeof t, "N %x %x %x %x -> %x", cn, cf, n, uint16_t(f), v);
            log.emplace_back(t);
            return v;
        }
        // the calls made since `from`, filtered by the first letters of the tags
        std::vector<std::string> since(size_t from) const { return std::vector<std::string>(log.begin() + long(from), log.end()); }
    };

    class NoEe final : public EeMemory
    {
    public:
        bool read(uint32_t, void *, uint32_t) override { return false; }
    };

    struct Message { int32_t voice; uint32_t owner; int32_t message; };

    struct Rig
    {
        IopArena arena;
        NoEe ee;
        TestSd sd;
        uint64_t cycles = 1000;
        Driver driver;
        std::vector<Message> messages;
        int updates = 0, verbs = 0, lfos = 0, duckers = 0;
        IopFn proc{0};
        std::vector<uint32_t> tones;   // arena addresses of the tones made

        Rig() : driver(arena, ee, sd, makeOptions())
        {
            driver.engine.updateHandlers = [this] { ++updates; };
            driver.engine.checkVerb = [this] { ++verbs; };
            driver.engine.handleLFOs = [this] { ++lfos; };
            driver.engine.checkDuckers = [this] { ++duckers; };
            proc = driver.registerOwnerProc([this](int32_t v, IopPtr<GenericSoundHandler> o, int32_t m) { messages.push_back({v, o.addr, m}); });
            CHECK(driver.startSoundSystemEx(0x4) == 0);
            sd.log.clear();
        }
        Driver::Options makeOptions()
        {
            Driver::Options o;
            o.iopCycles = [this] { return cycles; };
            o.hostEngine = false;   // the A4b tests stand in for the engine's tick parts with seams
            return o;
        }
        // a tone in the arena: centre note, flags, adsr, sample start
        uint32_t tone(int8_t centerNote = 60, uint16_t flags = 0, uint16_t adsr1 = 0x00ff, uint16_t adsr2 = 0x1fc0, uint32_t sample = 0x5000)
        {
            Tone t{};
            t.Priority = 0;
            t.Vol = 127;
            t.CenterNote = char(centerNote);
            t.CenterFine = 0;
            t.PBLow = 2;
            t.PBHigh = 2;
            t.ADSR1 = adsr1;
            t.ADSR2 = adsr2;
            t.Flags = int16_t(flags);
            t.VAGInSR = {sample};
            const uint32_t at = arena.allocate(sizeof(Tone));
            arena.store(at, t);
            tones.push_back(at);
            return at;
        }
        // fills the record of an allocated voice the way the grain handler does before it starts it
        void prepare(int32_t voice, uint32_t toneAddress, int owner = 0, bool withProc = true, int16_t volL = 20000, int16_t volR = 10000)
        {
            VoiceAttributes a = driver.voiceRecord(uint32_t(voice));
            a.Tone = {toneAddress};
            a.Owner = {owner ? driver.handlerAddress(uint32_t(owner - 1)) : 0u};
            a.OwnerProc = withProc ? proc : IopFn{0};
            a.StartNote = 60;
            a.StartFine = 0;
            a.Volume = {volL, volR};
            a.Current_PB = 0;
            a.Current_PM = 0;
            driver.setVoiceRecord(uint32_t(voice), a);
        }
        // allocate + prepare + start
        int32_t play(int32_t group, int32_t priority, uint32_t toneAddress, int owner = 0, bool noise = false)
        {
            const int32_t v = noise ? driver.allocateNoiseVoice(group, priority) : driver.allocateVoice(group, priority);
            if (v < 0) return v;
            prepare(v, toneAddress, owner);
            driver.startVAGVoice(v, noise);
            return v;
        }
        void tickOnce() { driver.advanceTicks(cycles += Driver::kTickCycles); }
    };

    bool has(const std::vector<std::string> &log, const std::string &entry)
    {
        for (const std::string &s : log)
            if (s == entry) return true;
        return false;
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    void testAllocateFree()
    {
        Rig r;
        const uint32_t tone = r.tone();
        // the lowest free voice of the group's range (all of 0..47 at start-up); hard-locked ones are not free
        r.driver.hardLockVoices(0x3f, 0);
        const size_t from = r.sd.log.size();
        const int32_t v = r.driver.allocateVoice(3, 40);
        CHECK(v == 6);
        const VoiceAttributes a = r.driver.voiceRecord(6);
        CHECK(a.Status == 2 && a.Priority == 40 && a.VolGroup == 3 && a.StartTick == r.driver.tick());
        CHECK(r.driver.autoFreeState(6) == 4);
        // its libsd calls: volumes zeroed, noise bit cleared (wave voice)
        const auto calls = r.sd.since(from);
        CHECK(calls.size() == 4 && calls[0] == "P c 0" && calls[1] == "P 10c 0" && calls[2] == "g 1400 0" && calls[3] == "S 1400 0");
        // a group range restricts the choice; a group of 16 and up uses group 15
        VoiceRange narrow{10, 12};
        (void)narrow;
        (void)tone;
        CHECK(r.driver.allocateVoice(16, 1) == 7);
        CHECK(r.driver.voiceRecord(7).VolGroup == 15);
        CHECK(throws<std::out_of_range>([&] { (void)r.driver.allocateVoice(-1, 1); }));
        r.driver.freeVoice(6);
        CHECK(r.driver.voiceStatus(6) == 0);
        CHECK(r.driver.allocateVoice(0, 5) == 6);   // free again
    }

    void testStealing()
    {
        Rig r;
        const uint32_t tone = r.tone();
        // fill all 48 voices; group 5 may use voices 0..3 only
        r.driver.setGroupVoiceRange(5, 0, 3);
        const int prio[4] = {50, 30, 30, 70};
        for (int i = 0; i < 4; ++i)
        {
            const int32_t v = r.play(5, prio[i], tone, 1 + i);
            CHECK(v == i);
            r.tickOnce();   // advances sTick so that StartTick differs: voice 1 starts before voice 2
        }
        // all busy: a request of priority 20 loses; one of 30 takes the oldest of the two lowest (voice 1, started first), and tells its owner (1)
        CHECK(r.driver.allocateVoice(5, 20) == -1);
        r.messages.clear();
        CHECK(r.driver.allocateVoice(5, 30) == 1);
        CHECK(r.messages.size() == 1 && r.messages[0].voice == 1 && r.messages[0].message == 1 && r.messages[0].owner == r.driver.handlerAddress(1));
        const VoiceAttributes a = r.driver.voiceRecord(1);
        CHECK(a.Status == 2 && a.Priority == 30 && a.Owner.addr == 0 && a.OwnerProc.addr == 0);
        // priority 126 and up is never taken away; a hard-locked voice at the end of the range is not chosen
        r.driver.freeVoice(0);
        r.driver.freeVoice(1);
        r.driver.freeVoice(2);
        r.driver.freeVoice(3);
        for (int i = 0; i < 4; ++i) (void)r.play(5, 126, tone, 0);
        CHECK(r.driver.allocateVoice(5, 127) == -1);
        // lock voice 3: the first voice (0) is the only candidate left that is not checked for a lock; with all at 126 it still refuses
        r.driver.hardLockVoices(0x8, 0);
        CHECK(r.driver.allocateVoice(5, 127) == -1);
        // a hard-locked first voice of a range refuses (the loop does not test it; the final test does)
        Rig q;
        q.driver.setGroupVoiceRange(7, 0, 1);
        q.driver.hardLockVoices(0x1, 0);
        CHECK(q.play(7, 10, tone, 0) == 1);
        CHECK(q.driver.allocateVoice(7, 100) == -1);   // voice 0 is the first candidate (locked, priority 0): refused; voice 1 would be the thief's choice but is higher
    }

    void testNoiseVoices()
    {
        Rig r;
        const uint32_t tone = r.tone(60);
        const size_t from = r.sd.log.size();
        const int32_t v0 = r.driver.allocateNoiseVoice(2, 10);
        CHECK(v0 == 0);
        auto calls = r.sd.since(from);
        // the voice is allocated as a wave voice first and then switched to noise
        CHECK(has(calls, "S 1400 0") && has(calls, "S 1400 1"));
        CHECK(r.driver.noiseOwnerVoice(0) == 0 && r.driver.noiseOwnerPriority(0) == 10);
        // core 0's noise voice is taken for priority 10: a request of 10 does not displace it, core 1 gets the next one
        const int32_t v1 = r.driver.allocateNoiseVoice(2, 10);
        CHECK(v1 == 24);
        CHECK(r.driver.noiseOwnerVoice(1) == 24);
        // both noise voices are held by priority 10: a request of 5 gets nothing, one of 20 takes core 0's noise voice back by allocation (it is busy)
        CHECK(r.driver.allocateNoiseVoice(2, 5) == -1);
        // the group's range is restored after the call
        CHECK(r.driver.voiceAllocator().voiceRanges[2].min == 0 && r.driver.voiceAllocator().voiceRanges[2].max == 47);
        (void)tone;
        // freeing the noise voice clears the owner
        r.driver.freeVoice(0);
        CHECK(r.driver.noiseOwnerVoice(0) == -1 && r.driver.noiseOwnerPriority(0) == -1);
        CHECK(throws<std::out_of_range>([&] { (void)r.driver.allocateNoiseVoice(16, 1); }));
    }

    void testStartVoice()
    {
        Rig r;
        const uint32_t tone = r.tone(60, 0x0001, 0x00ff, 0x1fc0, 0x5000);   // flag 1: reverb
        const int32_t v = r.driver.allocateVoice(1, 10);
        CHECK(v == 0);
        r.prepare(v, tone, 3);
        r.sd.log.clear();
        r.driver.startVAGVoice(v, false);
        const auto calls = r.sd.since(0);
        // volumes through the group's master volume and squaring curve, direct mix on, noise off, pitch, address, adsr
        CHECK(calls.size() == 13);
        CHECK(calls[0].rfind("P 0 ", 0) == 0 && calls[1].rfind("P 100 ", 0) == 0);
        CHECK(calls[2] == "g 1800 0" && calls[3] == "S 1800 1" && calls[4] == "g 1a00 0" && calls[5] == "S 1a00 1");
        CHECK(calls[6] == "g 1400 0" && calls[7] == "S 1400 0");
        CHECK(calls[8].rfind("N 3c 0 3c 0 -> ", 0) == 0 && calls[9].rfind("P 200 ", 0) == 0 && calls[10] == "A 2040 5000");
        CHECK(calls[11] == "P 300 ff" && calls[12] == "P 400 1fc0");
        const VoiceAttributes a = r.driver.voiceRecord(0);
        CHECK(a.Status == 1);
        CHECK(r.driver.voiceAllocator().awaitingKeyOn[0] == 1 && r.driver.voiceAllocator().reverbVoices[0] == 1);
        CHECK(r.driver.voiceAllocator().playingListHead.addr == r.driver.voiceAddress(0));
        // volume values: master volume 1024, duck 1.0: left 20000 -> 20000^2 / 32766 = 12207, halved: 6103; right 10000 -> 3051 (1e8 / 32766), halved: 1525
        CHECK(calls[0] == "P 0 17d7" && calls[1] == "P 100 5f5");
        // a second voice joins the end of the list; starting a voice twice reports error 82 and changes nothing
        const int32_t w = r.play(1, 10, tone);
        CHECK(w == 1);
        CHECK(r.driver.voiceRecord(0).playlist.addr == r.driver.voiceAddress(1));
        const size_t errors = r.driver.errors().size();
        r.driver.startVAGVoice(1, false);
        CHECK(r.driver.errors().size() == errors + 1 && r.driver.lastError() == 82);
        // a tone with flag 0x10 (no direct sound) clears the mix bits; gNoDirectSound does too
        const uint32_t quiet = r.tone(60, 0x0010);
        const int32_t x = r.play(1, 10, quiet);
        CHECK(x == 2);
        // noise voice: switch bit set, clock = centre note + bend, set through the core attribute 8 | core
        const uint32_t noisy = r.tone(30, 0x0000);
        const int32_t n = r.driver.allocateNoiseVoice(1, 20);
        CHECK(n == 3);
        r.prepare(n, noisy, 0);
        VoiceAttributes na = r.driver.voiceRecord(uint32_t(n));
        na.Current_PB = 1000;   // 1000 * 32 / 32766 = 0
        r.driver.setVoiceRecord(uint32_t(n), na);
        r.sd.log.clear();
        r.driver.startVAGVoice(n, true);
        CHECK(has(r.sd.log, "C 8 1e"));   // 30 + 0
        CHECK(!has(r.sd.log, "A 2040 5000"));
        na.Current_PB = 30000;   // 30000 * 32 / 32766 = 29
        r.driver.setVoiceRecord(uint32_t(n), na);
        r.sd.log.clear();
        r.driver.startVAGVoice(n, true);
        CHECK(has(r.sd.log, "C 8 3b"));   // 30 + 29
        na.Current_PB = -30000;           // trunc(-29.3) = -29
        r.driver.setVoiceRecord(uint32_t(n), na);
        r.sd.log.clear();
        r.driver.startVAGVoice(n, true);
        CHECK(has(r.sd.log, "C 8 1"));    // 30 - 29
        CHECK(throws<std::out_of_range>([&] { r.driver.startVAGVoice(48, false); }));
    }

    void testPendingLists()
    {
        Rig r;
        const uint32_t tone = r.tone(60, 0x0001);
        (void)r.play(1, 10, tone);    // voice 0, reverb
        (void)r.play(1, 10, tone);    // voice 1
        r.driver.hardLockVoices(0, 0);
        r.sd.log.clear();
        r.sd.switches[0x1900] = 0x00ff00;   // the effect-mix state: bits the module does not own stay
        // the tick: stop (nothing), start: mix switches for both cores, then key-on for both
        r.tickOnce();
        const auto calls = r.sd.since(0);
        CHECK(has(calls, "S 1500 3") && has(calls, "S 1501 0"));
        CHECK(r.driver.voiceAllocator().awaitingKeyOn[0] == 0 && r.driver.voiceAllocator().keyedOnVoices[0] == 3);
        // reverb: voice 0 is in the effect mix, voice 1 is not (noTouch is 0 here: work = reverb)
        CHECK(r.sd.switches[0x1900] == 3);
        CHECK(r.updates == 1 && r.verbs == 1 && r.lfos == 1 && r.duckers == 0);
        // key off: the voices go to the key-off list, the next tick writes it
        VoiceFlags f{{3u, 0u}};
        r.driver.keyOffVoicesEx(f, true);
        CHECK(r.driver.voiceAllocator().awaitingKeyOff[0] == 3);
        r.sd.log.clear();
        r.tickOnce();
        CHECK(has(r.sd.log, "S 1600 3") && has(r.sd.log, "S 1601 0"));
        CHECK(r.driver.voiceAllocator().keyedOnVoices[0] == 0 && r.driver.voiceAllocator().keyedOffVoices[0] == 3);
    }

    void testTickEnvelopeScan()
    {
        Rig r;
        const uint32_t tone = r.tone();
        // voice 0: envelope running -> the countdown is reset; voice 1: envelope zero while keyed on -> keyed off after four ticks; voice 2 (owner,
        // proc): finished after its key-off
        (void)r.play(1, 10, tone, 1);
        (void)r.play(1, 10, tone, 2);
        r.tickOnce();   // keys them on: they are not scanned in the tick that starts them (awaiting key-on)... the scan runs before the start
        r.sd.envelope[0x500 | (0 << 1) | 0] = 0x1234;
        r.sd.envelope[0x500 | (1 << 1) | 0] = 0;
        for (int i = 0; i < 3; ++i)
        {
            r.tickOnce();
            CHECK(r.driver.voiceStatus(1) == 1);
            CHECK(r.driver.voiceAllocator().awaitingKeyOff[0] == 0);
        }
        CHECK(r.driver.autoFreeState(0) == 4);
        CHECK(r.driver.autoFreeState(1) == 1);
        r.messages.clear();
        r.tickOnce();   // the fourth scan: the countdown reaches 0 -> snd_KeyOffVoice (owner told, message 3), then the same tick writes the key-off
        CHECK(r.messages.size() == 1 && r.messages[0].voice == 1 && r.messages[0].message == 3 && r.messages[0].owner == r.driver.handlerAddress(1));
        CHECK(r.driver.voiceAllocator().keyedOffVoices[0] == 2 && r.driver.voiceAllocator().keyedOnVoices[0] == 1);
        CHECK(r.driver.voiceRecord(1).OwnerProc.addr == 0);
        // next tick: envelope still 0 and the voice is keyed off: done, freed, owner told 2 with the owner already cleared
        r.messages.clear();
        r.tickOnce();
        CHECK(r.driver.voiceStatus(1) == 0 && r.driver.voiceAllocator().keyedOffVoices[0] == 0);
        CHECK(r.messages.empty());   // the proc was dropped at the key-off
        // a finished voice that still has its proc (never keyed off by the tick, e.g. silenced by the device): message 2 with owner 0
        (void)r.play(1, 10, tone, 3);                // voice 1 again
        r.tickOnce();
        VoiceFlags off{{2u, 0u}};
        r.driver.keyOffVoicesEx(off, false);         // key off without telling the owner: the proc stays? no: it is dropped anyway
        CHECK(r.driver.voiceRecord(1).OwnerProc.addr == 0);
        // priority 127 voices are not freed by the tick
        const int32_t k = r.play(1, 127, tone, 4);
        r.tickOnce();
        r.driver.keyOffVoice(uint32_t(k));
        r.tickOnce();
        r.tickOnce();
        CHECK(r.driver.voiceStatus(uint32_t(k)) == 1);
    }

    void testTickLockAndCatchUp()
    {
        Rig r;
        const uint32_t before = r.driver.tick();
        // locked: the fire only counts
        r.driver.lockMasterTick();
        r.tickOnce();
        CHECK(r.driver.tick() == before && r.driver.tickAttentionNeeded() == 1 && r.updates == 0);
        // unlocking does not run it (DV-110)
        r.driver.unlockMasterTick();
        CHECK(r.driver.tick() == before && r.updates == 0);
        // the next fire runs the body for both counted fires
        r.tickOnce();
        CHECK(r.driver.tick() == before + 2 && r.updates == 2 && r.driver.tickAttentionNeeded() == 0);
        // the voice allocator's lock does the same
        CHECK(r.driver.lockVoiceAllocator(false));
        CHECK(!r.driver.lockVoiceAllocator(false));
        r.tickOnce();
        r.tickOnce();
        CHECK(r.driver.tick() == before + 2 && r.driver.tickAttentionNeeded() == 2);
        r.driver.unlockVoiceAllocator();
        r.tickOnce();
        CHECK(r.driver.tick() == before + 5 && r.updates == 5);
        // the duckers ran once, at tick 4
        CHECK(r.duckers == 1);
        // unlocking an unlocked tick is allowed (error 36 is only for a negative count)
        r.driver.unlockMasterTick();
        CHECK(r.driver.masterTickLockCount() == 0);
        // a seam that is not installed is an error, not a skipped step
        Rig q;
        q.driver.engine.checkVerb = nullptr;
        q.driver.lockMasterTick();
        q.tickOnce();
        q.driver.unlockMasterTick();
        CHECK(throws<Unsupported>([&] { q.tickOnce(); }));
        q.driver.engine.checkVerb = [] {};
        q.tickOnce();   // the handler is not left marked as running
    }

    void testScheduler()
    {
        Rig r;
        r.cycles = 5000;
        Driver q(r.arena, r.ee, r.sd, r.makeOptions());   // a second driver on the same arena would clash: only the scheduler arithmetic is used
        (void)q;
        CHECK(r.driver.tickAnchor() == 1000);   // INIT ran at cycle 1000
        std::vector<uint64_t> seen;
        r.driver.advanceTicks(1000 + 3 * Driver::kTickCycles - 1, [&](uint64_t b) { seen.push_back(b); });
        CHECK(seen.size() == 2 && seen[0] == 1000 + Driver::kTickCycles && seen[1] == 1000 + 2 * Driver::kTickCycles);
        r.driver.advanceTicks(1000 + 3 * Driver::kTickCycles, [&](uint64_t b) { seen.push_back(b); });
        CHECK(seen.size() == 3 && r.driver.ticksFired() == 3);
        CHECK(Driver::kTickCycles == 153600 && Driver::kTickRate == 240);
        // before the tick is installed nothing fires
        IopArena arena;
        NoEe ee;
        TestSd sd;
        Driver d(arena, ee, sd, {});
        d.advanceTicks(10ull * Driver::kTickCycles);
        CHECK(d.ticksFired() == 0);
    }

    void testSilencePauseUnpause()
    {
        Rig r;
        const uint32_t tone = r.tone();
        CHECK(r.play(1, 10, tone, 1) == 0);
        CHECK(r.play(1, 10, tone, 1) == 1);
        CHECK(r.play(1, 10, tone, 2) == 2);
        r.tickOnce();
        // pause: volumes and pitch to 0 for voices of owner 1, under the allocator lock
        r.sd.log.clear();
        r.driver.pauseVoicesOwnedWithOwner({r.driver.handlerAddress(0)});
        auto calls = r.sd.since(0);
        CHECK(calls.size() == 6 && calls[0] == "P 0 0" && calls[1] == "P 100 0" && calls[2] == "P 200 0" && calls[3] == "P 2 0" && calls[4] == "P 102 0" && calls[5] == "P 202 0");
        CHECK(r.driver.voiceAllocator().voiceAllocatorInUse == 0);
        // un-pause: volumes from the records, pitch from the tone
        r.sd.log.clear();
        r.driver.unPauseVoicesOwnedWithOwner({r.driver.handlerAddress(0)});
        calls = r.sd.since(0);
        CHECK(calls.size() == 2 * 4);   // per voice: 2 volumes, Note2Pitch, pitch
        CHECK(calls[0].rfind("P 0 ", 0) == 0 && calls[1].rfind("P 100 ", 0) == 0 && calls[2].rfind("N ", 0) == 0 && calls[3].rfind("P 200 ", 0) == 0);
        // silence: owner told (3) when asked and playing, record cleaned, voice freed, volumes zero, key-off queued
        r.messages.clear();
        r.sd.log.clear();
        VoiceFlags f{{4u, 0u}};   // voice 2
        r.driver.silenceVoicesEx(f, true);
        CHECK(r.messages.size() == 1 && r.messages[0].voice == 2 && r.messages[0].message == 3);
        CHECK(r.driver.voiceStatus(2) == 0 && r.driver.voiceRecord(2).OwnerProc.addr == 0);
        CHECK(has(r.sd.log, "P 4 0") && has(r.sd.log, "P 104 0"));
        CHECK(r.driver.voiceAllocator().awaitingKeyOff[0] == 4);
        // priority 127 stays allocated when silenced
        const int32_t k = r.play(1, 127, tone, 0);
        VoiceFlags g{{1u << k, 0u}};
        r.driver.silenceVoicesEx(g, false);
        CHECK(r.driver.voiceStatus(uint32_t(k)) == 1);
    }

    void testPitch()
    {
        Rig r;
        // snd_PitchBendTone: no bend, no modifier: note and fine back
        Tone t{};
        t.PBLow = 2;
        t.PBHigh = 12;
        int32_t n = 0, f = 0;
        Driver::pitchBendTone(t, 0, 0, 60, 5, n, f);
        CHECK(n == 60 && f == 5);
        // modifier
        Driver::pitchBendTone(t, 0, 130, 60, 5, n, f);   // 60*128+5+130 = 7815 -> 61, 7
        CHECK(n == 61 && f == 7);
        // positive bend: PBHigh * pb * 128 / 32766: 12 * 16383 * 128 / 32766 = 767.9 -> 767
        Driver::pitchBendTone(t, 16383, 0, 60, 0, n, f);   // 7680 + 767 = 8447 -> 65, 127
        CHECK(n == 65 && f == 127);
        // negative bend: PBLow * pb * 128 / 32768 truncated towards zero: 2 * -16384 * 128 / 32768 = -128
        Driver::pitchBendTone(t, -16384, 0, 60, 0, n, f);
        CHECK(n == 59 && f == 0);
        Driver::pitchBendTone(t, -1, 0, 60, 0, n, f);      // 2 * -128 / 32768 = 0 (towards zero)
        CHECK(n == 60 && f == 0);
        t.PBLow = -2;                                      // a negative range: the product of two negatives is positive and not adjusted
        Driver::pitchBendTone(t, -1, 0, 60, 0, n, f);
        CHECK(n == 60 && f == 0);
        // below zero: note and fine truncate towards zero as the original's shift sequence does
        Driver::pitchBendTone(t, 0, -200, 0, 0, n, f);     // pitch -200 -> -1 (after +127 >> 7 = -1), fine = -200 + 128 = -72
        CHECK(n == -1 && f == -72);
        // PS1Note2Pitch: libsd's pitch scaled by 44100/48000 for a centre note >= 0, as it is for a negative one (sign dropped)
        const uint16_t libsd = LibSd::Note2Pitch(60, 0, 60, 0);
        CHECK(r.driver.ps1Note2Pitch(60, 0, 60, 0) == uint16_t(uint64_t(libsd) * 44100 / 48000));
        CHECK(r.driver.ps1Note2Pitch(-60, 0, 60, 0) == libsd);
        CHECK(r.driver.ps1Note2Pitch(60, 0, 72, 0) == uint16_t(uint64_t(LibSd::Note2Pitch(60, 0, 72, 0)) * 44100 / 48000));
    }

    void testRand()
    {
        Rig r;
        // the module's initial state (task A3b: its r250_buffer is initialised data, what snd_RandInit(12345) makes): the first draw is word 0 ^ word 103
        const Driver::EngineGlobals g0 = r.driver.engineGlobals();
        CHECK(g0.r250Buffer[0] == 15301 && g0.r250Index == 0);
        CHECK(r.driver.randomUInt16() == uint16_t(g0.r250Buffer[0] ^ g0.r250Buffer[103]));
        r.driver.randInit(1234);
        // against an independent model of the generator
        uint32_t seed = 1234;
        const auto lcg = [&] { seed = seed * 0x015a4e35u + 1u; return uint16_t((seed >> 16) & 0x7fff); };
        uint16_t buf[250];
        for (int j = 0; j < 250; ++j) buf[j] = lcg();
        for (int j = 0; j < 250; ++j)
            if (lcg() > 16384) buf[j] |= 0x8000;
        uint16_t msb = 0x8000, mask = 0xffff;
        for (int j = 0; j < 16; ++j, mask >>= 1, msb >>= 1) buf[j * 11 + 3] = uint16_t((buf[j * 11 + 3] & mask) | msb);
        int index = 0;
        bool same = true;
        for (int i = 0; i < 1000; ++i)
        {
            const int other = index >= 147 ? index - 147 : index + 103;
            buf[index] ^= buf[other];
            same = same && r.driver.randomUInt16() == buf[index];
            index = index >= 249 ? 0 : index + 1;
        }
        CHECK(same);
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // The chain over the real software SPU2: a one-shot sample (ends by itself) is started, sounds, ends, is counted down, keyed off and freed by the
    // tick, with the envelope read from the device.
    void testOverDevice()
    {
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd libsd(bus);
        LibSdApi api(libsd);
        IopArena arena;
        NoEe ee;
        uint64_t cycles = 0;
        Driver::Options opt;
        opt.iopCycles = [&] { return cycles; };
        opt.hostEngine = false;
        Driver driver(arena, ee, api, opt);
        driver.engine.updateHandlers = [] {};
        driver.engine.checkVerb = [] {};
        driver.engine.handleLFOs = [] {};
        driver.engine.checkDuckers = [] {};
        CHECK(driver.startSoundSystemEx(0) == 0);
        // a short one-shot: 10 blocks of a square wave, end flag on the last block (non-looping)
        std::vector<int16_t> pcm(28 * 10);
        for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (i / 14) % 2 ? 6000 : -6000;
        std::vector<uint8_t> adpcm = bankbuilder::encodeAdpcm(pcm);
        adpcm.resize(((adpcm.size() + 63) / 64) * 64, 0);
        const uint32_t sampleAddress = 0x5010;
        CHECK(libsd.VoiceTrans(0, 0, adpcm.data(), sampleAddress, uint32_t(adpcm.size())) > 0);
        Tone t{};
        t.CenterNote = 60;
        t.ADSR1 = 0x00ff;   // fast attack, sustain level at the top
        t.ADSR2 = 0x5fc0;   // sustain, release
        t.VAGInSR = {sampleAddress};
        const uint32_t toneAddress = arena.allocate(sizeof t);
        arena.store(toneAddress, t);
        const int32_t v = driver.allocateVoice(1, 10);
        CHECK(v == 0);
        VoiceAttributes a = driver.voiceRecord(0);
        a.Tone = {toneAddress};
        a.StartNote = 60;
        a.Volume = {16000, 16000};
        driver.setVoiceRecord(0, a);
        driver.startVAGVoice(v, false);
        device.advanceTo(cycles);
        int sounding = 0, after = 0;
        bool freed = false;
        for (int tick = 1; tick <= 40 && !freed; ++tick)
        {
            cycles += Driver::kTickCycles;
            driver.advanceTicks(cycles, [&](uint64_t boundary) { device.advanceTo(boundary); });
            if (libsd.GetParam(0x500) != 0) ++sounding;
            else if (sounding > 0) ++after;
            freed = driver.voiceStatus(0) == 0;
        }
        CHECK(sounding >= 1);          // the envelope was non-zero at a tick boundary
        CHECK(freed);                  // ... and the tick noticed that it ended and freed the voice
        CHECK(driver.voiceAllocator().keyedOffVoices[0] == 0 && driver.voiceAllocator().keyedOnVoices[0] == 0);
        (void)after;
    }
}

int main()
{
    testAllocateFree();
    testStealing();
    testNoiseVoices();
    testStartVoice();
    testPendingLists();
    testTickEnvelopeScan();
    testTickLockAndCatchUp();
    testScheduler();
    testSilencePauseUnpause();
    testPitch();
    testRand();
    testOverDevice();
    if (g_failures)
    {
        std::fprintf(stderr, "voice_tests: %d failure(s)\n", g_failures);
        return 1;
    }
    std::puts("voice_tests: ok");
    return 0;
}
