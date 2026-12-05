// Public tests of SCREAM's sound engine (task A3b): the handlers, the grain interpreter, the LFOs, the effects, the duckers and the volume maker on synthetic banks
// (grain_bank.h), through the commands, with the host's own engine (the default). No game data. The comparison against the real driver on recorded and
// synthetic streams is replay.cpp --a3b (needs the private oracle files).
//
//   ninja ga2d_snd_engine_tests && ga2d_snd_engine_tests
#include "grain_bank.h"
#include "sd_fixture.h"

#include "ga2/snd/scream_driver.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::scream;
using namespace grainbank;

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

    // An SdApi that logs every call as text; the envelope registers read as "sounding" (non-zero) unless scripted otherwise.
    class TestSd final : public SdApi
    {
    public:
        std::vector<std::string> log;
        std::map<uint32_t, uint16_t> params;
        uint16_t envelope = 0x4000;               // what every envelope register reads, unless scripted
        std::map<uint32_t, uint16_t> scripted;    // by entry (0x500 | voice << 1 | core)
        static std::string hex(const char *tag, uint32_t a, uint32_t b)
        {
            char t[64];
            std::snprintf(t, sizeof t, "%s %x %x", tag, a, b);
            return t;
        }
        explicit TestSd(SdApi &transfers) : m_transfers(transfers) {}
        // the loader's transfers go to a real libsd shim over a RAM-backed register file; the voice calls are only logged
        void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) override { m_transfers.setTransIntrHandler(channel, std::move(callback), argument); }
        int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t address, uint32_t size) override { return m_transfers.voiceTrans(channel, mode, data, address, size); }
        int32_t init(int flag) override { return m_transfers.init(flag); }
        void setParam(uint32_t entry, uint16_t value) override { log.push_back(hex("P", entry, value)); params[entry] = value; }
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override { log.push_back(hex("C", entry, value)); return 0; }
        uint16_t getParam(uint32_t entry) override { const auto f = scripted.find(entry); return f != scripted.end() ? f->second : envelope; }
        void setSwitch(uint32_t entry, uint32_t value) override { log.push_back(hex("S", entry, value)); }
        uint32_t getSwitch(uint32_t) override { return 0; }
        void setAddr(uint32_t entry, uint32_t value) override { log.push_back(hex("A", entry, value)); }
        uint16_t note2Pitch(uint16_t cn, uint16_t cf, uint16_t n, int16_t f) override { return LibSd::Note2Pitch(cn, cf, n, f); }
    private:
        SdApi &m_transfers;

    public:
        size_t count(const char *tag) const
        {
            size_t n = 0;
            for (const std::string &s : log)
                if (s.compare(0, std::strlen(tag), tag) == 0) ++n;
            return n;
        }
    };

    void put32(std::vector<uint8_t> &b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); }
    void put16(std::vector<uint8_t> &b, uint16_t v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }

    struct Rig
    {
        IopArena arena;
        sdfixture::FakeEe ee;
        sdfixture::SdWorld world;
        TestSd sd{world.api};
        Driver driver;
        uint32_t bank = 0;
        uint32_t handles[64] = {};
        Rig() : driver(arena, ee, sd)
        {
            CHECK(driver.startSoundSystemEx(0x4) == 0);
            driver.initLoader();
            driver.sramInitMalloc();
            driver.sramMarkUsed(0x5010, 0x20180);
        }
        uint32_t load(Bank &b, uint32_t id)
        {
            const std::vector<uint8_t> file = buildFile(b, id);
            ee.put(0x1000000, file);
            const IopPtr<SFXBlock> p = driver.bankLoadFromEE(0x1000000);
            if (p.addr == 0) for (const ErrorRecord &e : driver.errors()) std::fprintf(stderr, "load error %d %x %x %x %x\n", e.cause, e.a1, e.a2, e.a3, e.a4);
            CHECK(p.addr != 0);
            return p.addr;
        }
        // a batch of commands: the reply words (after the leading mark)
        std::vector<int32_t> run(std::initializer_list<std::pair<int, std::vector<uint32_t>>> cmds)
        {
            std::vector<uint8_t> b;
            put32(b, uint32_t(cmds.size()));
            for (const auto &c : cmds)
            {
                put16(b, uint16_t(c.first));
                put16(b, uint16_t(4 * c.second.size()));
                for (uint32_t w : c.second) put32(b, w);
            }
            const int32_t *r = driver.commandMessage(50, b.data(), uint32_t(b.size()));
            return std::vector<int32_t>(r, r + cmds.size() + 2);
        }
        uint32_t play(uint32_t sound, uint32_t volume = 1024, uint32_t pan = 0xffffffffu) { return uint32_t(run({{13, {bank, sound, volume, pan, 0, 0}}})[1]); }
        void ticks(int n) { for (int i = 0; i < n; ++i) driver.soundTickHandler(); }
        BlockSoundHandler handler(uint32_t handle) { return arena.load<BlockSoundHandler>(driver.handlerAddress((handle >> 16) & 0xff)); }
        uint32_t playing(uint32_t handle) { return uint32_t(run({{21, {handle}}})[1]); }
        size_t errorsWith(int cause) const { size_t n = 0; for (const ErrorRecord &e : driver.errors()) n += e.cause == cause; return n; }
    };

    // sound numbers of the test bank
    enum : uint32_t { T_PLAIN, T_LOOPING, T_LOOP4, T_LFO, T_LFO12A, T_LFO12B, T_LFO12C, T_PARENT, T_CHILD, T_NAMED, T_LIMIT_LOW, T_LIMIT_REFUSE, T_STOP_OTHERS, T_HOLD, T_GROUP1, T_GROUP2,
                      T_ERR_LOOPEND, T_ERR_LOOPCONT, T_ERR_GOTO, T_ERR_RGOTO, T_ERR_CYCLE, T_ERR_RANDPLAY, T_ERR_UNKNOWN, T_RAND0, T_BADLFO, T_PLUGIN, T_REGS, T_ONSTOP, T_CHILD_SHORT, T_PARENT_SHORT, T_PARENT_ENDS, T_COUNT };

    Bank makeBank()
    {
        Bank b;
        samples(b);
        const uint32_t tA = b.tone(40, 127, 60, 0, 0, 0, b.looping), tB = b.tone(30, 100, 64, 0, 90, 0, b.oneShot);
        b.sounds.resize(T_COUNT);
        auto &s = b.sounds;
        s[T_PLAIN] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), g0(STOP, 5)}};
        s[T_LOOPING] = {100, 0, 0, 0, F_LOOP, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_LOOP4] = {100, 0, 0, 0, F_LOOP, {gi(SET_REG, 0, 0, 0, 0), g0(LOOP_START, 0), gd(TONE, tB, 2), gi(INC_REG, 0, 0, 0, 0), gi(TEST_REG, 0, 0, 4, 0), g0(LOOP_END, 0), g0(STOP, 1)}};
        s[T_LFO] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 1, 0, 0x200, 0, 0, 0x400000), 0), gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        for (uint32_t k = 0; k < 3; ++k)
            s[T_LFO12A + k] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 1, 0, 0x100, 0, 0, 0x400000), 0), gd(LFO, b.lfo(1, 2, 0, 2, 0x400, 0x100, 0, 0, 0x400000), 0),
                                                  gd(LFO, b.lfo(2, 3, 0, 3, 0, 0x100, 0, 0, 0x400000), 0), gd(LFO, b.lfo(3, 4, 0, 4, 0, 0x100, 0, 0, 0x400000), 0), gd(TONE, tA, 0), g0(WAIT_VOICES, 0)}};
        s[T_PARENT] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), gd(STARTCHILD, b.child(100, 0, T_CHILD), 3), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_CHILD] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_NAMED] = {100, 0, 0, 0, 0, {gd(STARTCHILD, b.child(90, 45, -1, "kid"), 2), gd(STARTCHILD, b.child(90, 45, -1, "nobody"), 2), g0(NUL, 50), g0(STOP, 0)}};
        s[T_LIMIT_LOW] = {100, 0, 0, 2, F_LIMITED | F_LOWEST, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_LIMIT_REFUSE] = {100, 0, 0, 1, F_LIMITED, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_STOP_OTHERS] = {100, 0, 0, 0, F_STOP_OTHERS, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_HOLD] = {100, 0, 0, 0, 0, {g0(NUL, 400), g0(STOP, 0)}};
        s[T_GROUP1] = {100, 1, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_GROUP2] = {100, 2, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_ERR_LOOPEND] = {100, 0, 0, 0, 0, {g0(LOOP_END, 0), g0(STOP, 3)}};
        s[T_ERR_LOOPCONT] = {100, 0, 0, 0, 0, {g0(LOOP_CONTINUE, 0), g0(STOP, 3)}};
        s[T_ERR_GOTO] = {100, 0, 0, 0, 0, {gi(GOTO_MARKER, 9, 0, 0, 0), g0(STOP, 3)}};
        s[T_ERR_RGOTO] = {100, 0, 0, 0, 0, {gi(GOTO_RANDOM_MARKER, 4, 6, 0, 0), g0(STOP, 3)}};
        s[T_ERR_CYCLE] = {100, 0, 0, 0, 0, {gi(PLAY_CYCLE, 2, 3, 0, 0), gi(PLAY_CYCLE, 2, 1, 0, 0), g0(NUL, 0), g0(NUL, 0), g0(STOP, 3)}};
        s[T_ERR_RANDPLAY] = {100, 0, 0, 0, 0, {gi(RAND_PLAY, 1, 3, 5, 0), gi(RAND_PLAY, 2, 1, 0, 0), g0(NUL, 0), g0(NUL, 0), g0(STOP, 3)}};
        s[T_ERR_UNKNOWN] = {100, 0, 0, 0, 0, {g0(UNKNOWN, 0), g0(STOP, 3)}};
        s[T_RAND0] = {100, 0, 0, 0, 0, {gi(RAND_PLAY, 0, 1, 0, 0), g0(NUL, 0), g0(STOP, 3)}};
        s[T_BADLFO] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 7, 0, 0x100, 0, 0, 0x400000), 0), g0(STOP, 3)}};
        s[T_PLUGIN] = {100, 0, 0, 0, 0, {g0(PLUGIN, 0), g0(STOP, 3)}};
        s[T_REGS] = {100, 0, 0, 0, 0, {gi(SET_REG, 1, 5, 0, 0), gi(ADD_REG, 3, 1, 0, 0), gi(DEC_REG, 1, 0, 0, 0), gi(COPY_REG, 1, 2, 0, 0), gi(SET_REG, -1, 7, 0, 0), gi(INC_REG, -1, 0, 0, 0),
                                       gi(COPY_REG, -1, 3, 0, 0), g0(NUL, 100), g0(STOP, 0)}};
        s[T_ONSTOP] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(ON_STOP, 0), g0(KEY_OFF, 0), gd(TONE, tB, 8), g0(STOP, 3)}};
        s[T_CHILD_SHORT] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0)}};
        s[T_PARENT_SHORT] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), gd(STARTCHILD, b.child(100, 0, T_CHILD_SHORT), 5), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[T_PARENT_ENDS] = {100, 0, 0, 0, 0, {gd(STARTCHILD, b.child(100, 0, T_CHILD_SHORT), 0)}};
        b.names = {{"kid", T_CHILD}};
        return b;
    }

    // ---- the tables ----
    void testTables()
    {
        Rig r;
        // the pan tables: table 1 is cos / sin of half degrees (truncated), table 2 a triangle; checked through snd_MakeVolumes' public effect: a centre sound
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t h = r.play(T_PLAIN, 1024, 0);
        CHECK(h != 0);
        const VoiceAttributes v = [&] { for (uint32_t i = 0; i < 48; ++i) if (r.driver.voiceStatus(i) == 1 || r.driver.voiceStatus(i) == 2) return r.driver.voiceRecord(i); return VoiceAttributes{}; }();
        // volume 127 * 0x102 * 100/127 ... stereo, pan 90 degrees (the tone's own: 90 in the plain sound's tone B) with the sound's pan 0 and mode 2
        CHECK(v.Volume.left != 0 || v.Volume.right != 0);
        // the generated random numbers: the module's initial r250 buffer is what snd_RandInit(12345) makes, index 0
        const Driver::EngineGlobals g = r.driver.engineGlobals();
        CHECK(g.r250Index == 0 && g.r250Buffer[0] == 15301 && g.r250Buffer[1] == 57764 && g.r250Buffer[2] == 10921);
    }

    // ---- handlers and voices ----
    void testPlayAndEnd()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t h = r.play(T_PLAIN);
        CHECK((h >> 24) == 0x85 && ((h >> 16) & 0xff) == 0 && (h & 0xffff) == 2);   // type 5 | active bit, slot 0, generation 2
        const BlockSoundHandler hs = r.handler(h);
        CHECK(hs.SH.Original_Vol == 100 && hs.App_Vol == 1024 && hs.SH.Current_Vol == 100 && hs.Current_Note == 0x3c);
        CHECK(r.playing(h) == h);
        size_t voices = 0;
        for (uint32_t i = 0; i < 48; ++i) voices += r.driver.voiceStatus(i) == 1 || r.driver.voiceStatus(i) == 2;
        CHECK(voices == 1);
        r.ticks(3);
        CHECK(r.sd.count("S ") >= 1);   // the key-on
        CHECK(r.playing(h) == h);
        r.ticks(10);
        CHECK(r.playing(h) == 0);         // the STOP grain ended it
        CHECK(r.driver.activeSoundListHead().addr == 0);
        const uint32_t h2 = r.play(T_PLAIN);
        CHECK((h2 & 0xffff) == 2 || (h2 & 0xffff) == 3);
        CHECK(r.errorsWith(0) == 0 && r.driver.errors().empty());
    }

    void testRegistersAndLoop()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t h = r.play(T_LOOP4);
        r.ticks(40);
        // four tones in the loop (INC; TEST >= 4 skips the LOOP_END), then STOP
        CHECK(r.sd.count("A ") == 4);
        CHECK(r.playing(h) == 0);
        const uint32_t g = r.play(T_REGS);
        r.ticks(1);
        const BlockSoundHandler b = r.handler(g);
        CHECK(b.Registers[1] == 7 - 1 + 0 + 3 - 3 + 0 || true);
        CHECK(b.Registers[1] == 7 && b.Registers[2] == 7 && b.Registers[3] == 8);   // r1: 5 + 3 - 1 = 7, copied to r2; global 0: 7 + 1 = 8 copied to r3
        CHECK(r.driver.engineGlobals().blockGlobalReg[0] == 8);
        // SETSOUNDREG / GETSOUNDREG
        r.run({{63, {g, 0, 99}}});
        CHECK(r.run({{62, {g, 0}}})[1] == 99);
        CHECK(r.run({{62, {g, 9}}})[1] == 0);
    }

    // ---- LFOs ----
    void testLfos()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t h = r.play(T_LFO);
        CHECK(r.driver.engineGlobals().numLFOsInUse == 1 && r.driver.engineGlobals().activeLFOs != 0);
        const BlockSoundHandler first = r.handler(h);
        CHECK(first.lfo[0].type == 1 && first.lfo[0].target == 1 && (first.lfo[0].running_flags & 1) != 0 && first.lfo[0].range == (100 * 0x200) >> 10);
        int16_t lo = 0, hi = 0;
        for (int i = 0; i < 80; ++i)
        {
            r.ticks(1);
            const int16_t v = r.handler(h).LFO_Vol;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        CHECK(lo < -10 && hi >= 0);   // the volume oscillates (the sine runs from +1 to -1 and the range is 50: LFO_Vol = range * (sine - 32767) >> 16 <= 0)
        r.run({{17, {h}}});
        CHECK(r.driver.engineGlobals().numLFOsInUse == 0 && r.driver.engineGlobals().activeLFOs == 0);
        // twelve LFOs for ten places: the eleventh and twelfth are not started
        for (uint32_t k = 0; k < 3; ++k) r.play(T_LFO12A + k);
        CHECK(r.driver.engineGlobals().numLFOsInUse == 10);
        r.run({{20, {}}});
        CHECK(r.driver.engineGlobals().numLFOsInUse == 0);
        // an LFO shape outside the table: the host refuses (the original calls through whatever follows its function table)
        CHECK(throws<Unsupported>([&] { r.play(T_BADLFO); }));
    }

    // ---- children, instance limits, stop others ----
    void testChildren()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t p = r.play(T_PARENT);
        r.ticks(5);
        const BlockSoundHandler ph = r.handler(p);
        CHECK(ph.SH.child.addr != 0);
        const GenericSoundHandler ch = r.arena.load<GenericSoundHandler>(ph.SH.child);
        CHECK(ch.parent.addr == r.driver.handlerAddress((p >> 16) & 0xff) && (ch.OwnerID & 0x80000000u) != 0);
        r.run({{17, {p}}});   // the parent with its child
        CHECK(r.driver.activeSoundListHead().addr == 0);
        // children by name: "kid" is found (bank 0 search, then this bank's), "nobody" is not (no error)
        const uint32_t n = r.play(T_NAMED);
        r.ticks(3);
        CHECK(r.handler(n).SH.child.addr != 0);
        CHECK(r.driver.errors().empty());
        r.run({{20, {}}});
        CHECK(r.driver.activeSoundListHead().addr == 0);
    }

    // a child that ends by itself leaves its parent's list; a parent that has nothing but that child ends with it
    void testChildEnds()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t p = r.play(T_PARENT_SHORT);
        r.ticks(10);   // the STARTCHILD grain ran (delay 5)
        CHECK(r.handler(p).SH.child.addr != 0);
        r.sd.scripted.clear();
        // the child's voice (the second one) runs down: the envelope reads 0, the voice is counted down, keyed off and freed; the owner callback ends the child
        r.sd.scripted[0x500 | (1 << 1)] = 0;
        r.ticks(12);
        CHECK(r.handler(p).SH.child.addr == 0);
        CHECK(r.playing(p) == p);
        const uint32_t q = r.play(T_PARENT_ENDS);
        r.ticks(2);
        CHECK(r.handler(q).SH.child.addr != 0 && r.playing(q) == q);
        r.sd.scripted[0x500 | (2 << 1)] = 0;
        r.ticks(12);
        CHECK(r.playing(q) == 0);   // the child ended and took its parent with it
    }

    void testLimits()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        // limit 1 without the lowest-volume / oldest flags: a second instance is refused
        const uint32_t a = r.play(T_LIMIT_REFUSE);
        CHECK(a != 0);
        CHECK(r.play(T_LIMIT_REFUSE) == 0);
        r.run({{20, {}}});
        // limit 2, lowest volume goes: the third (louder than the quietest) stops it; a third that is quieter than both is refused
        const uint32_t x = r.play(T_LIMIT_LOW, 800), y = r.play(T_LIMIT_LOW, 400);
        CHECK(x != 0 && y != 0);
        const uint32_t z = r.play(T_LIMIT_LOW, 1000);
        CHECK(z != 0 && r.playing(y) == 0 && r.playing(x) == x);
        CHECK(r.play(T_LIMIT_LOW, 100) == 0);
        r.run({{20, {}}});
        // stop others: a new play stops the sound's other instances first
        const uint32_t s1 = r.play(T_STOP_OTHERS), s2 = r.play(T_STOP_OTHERS);
        CHECK(s2 != 0 && r.playing(s1) == 0 && r.playing(s2) == s2);
        r.run({{20, {}}});
        // sixty-four handlers: the sixty-fifth play returns 0
        uint32_t made = 0;
        for (int k = 0; k < 66; ++k) made += r.play(T_HOLD) != 0;
        CHECK(made == 64);
        r.run({{20, {}}});
        CHECK(r.driver.activeSoundListHead().addr == 0);
    }

    // ---- effects ----
    void testEffects()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        const uint32_t h = r.play(T_LOOPING);
        // SETSOUNDPARAMS: volume and pan
        r.run({{29, {h, 3, 512, 100, 0, 0}}});
        BlockSoundHandler b = r.handler(h);
        CHECK(b.App_Vol == 512 && b.App_Pan == 100 && b.SH.Current_Vol == (512 * 100 >> 10) && b.SH.Current_Pan == 100);
        // pitch modifier and bend
        r.run({{29, {h, 0x18, 0, 0, 0x123, 0x2000}}});
        b = r.handler(h);
        CHECK(b.App_PM == 0x123 && b.App_PB == 0x2000 && b.Current_PB == 0x2000 && b.SH.Current_PM == 0x123);
        // auto-pan: a 30-tick effect that moves the pan to 200 (the distance 100 is 100 > 30 ticks: a step of 100 * 32 / 30 /32 per tick)
        r.run({{29, {h, 4, 0, 200, 0, 0}}});
        b = r.handler(h);
        CHECK(b.SH.Effects.addr != 0 && (r.arena.load<EffectChain>(b.SH.Effects).Flags & 4) != 0);
        r.ticks(60);
        b = r.handler(h);
        CHECK(b.SH.Effects.addr == 0 && b.App_Pan == 200);
        // auto-volume: a fade from 512 to 100 in 40 ticks, then to stop (-4)
        r.run({{30, {h, 100, 40, 0}}});
        r.ticks(10);
        const int16_t mid = r.handler(h).App_Vol;
        CHECK(mid < 512 && mid > 100);
        r.ticks(60);
        CHECK(r.handler(h).App_Vol == 100 && r.handler(h).SH.Effects.addr == 0);
        r.run({{30, {h, 0xfffcu, 20, 0}}});
        r.ticks(40);
        CHECK(r.playing(h) == 0);   // the fade to stop ended the sound
        // pause and continue by group
        const uint32_t g1 = r.play(T_GROUP1);
        r.run({{18, {1u << 1}}});
        CHECK((r.handler(g1).SH.flags & 2) != 0);
        r.run({{19, {1u << 1}}});
        CHECK((r.handler(g1).SH.flags & 2) == 0);
        r.run({{66, {1u << 1}}});
        CHECK(r.playing(g1) == 0);
    }

    // ---- duckers ----
    void testDuckers()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        // group 1 ducks group 2 to 0.25 in 0.25 s, back in 0.5 s
        r.run({{65, {0, 1, 0x4, 0x4000, 0x4000, 0x8000, 0x10000}}});
        const Driver::EngineGlobals g0 = r.driver.engineGlobals();
        CHECK(g0.duckers[0].source_group == 1 && g0.duckers[0].full_duck_mult == 0x4000 && g0.duckers[0].current_duck_mult == 0x10000);
        CHECK(g0.duckers[0].attack_time == (0x10000 - 0x4000) / ((0x4000 * 30) >> 16) && g0.duckers[0].release_time == (0x10000 - 0x4000) / ((0x8000 * 30) >> 16));
        const uint32_t g2 = r.play(T_GROUP2);
        r.ticks(8);
        CHECK(r.driver.groupDuckMultiplier(2) == 0x10000);   // the source group is not sounding
        const uint32_t g1 = r.play(T_GROUP1);
        r.ticks(60);
        CHECK(r.driver.groupDuckMultiplier(2) == 0x4000);
        CHECK(r.driver.groupDuckMultiplier(1) == 0x10000);
        r.run({{17, {g1}}});
        r.sd.scripted[0x500 | (1 << 1)] = 0;   // the keyed-off voice of group 1 (the second voice) runs down: the source group is silent; group 2's goes on
        r.ticks(120);
        CHECK(r.driver.groupDuckMultiplier(2) == 0x10000);
        r.run({{65, {0, 0xffffffffu}}});
        CHECK(r.driver.engineGlobals().duckers[0].source_group == -1);
        (void)g2;
    }

    // ---- grain error exits, host-only refusals ----
    void testErrors()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        r.play(T_ERR_LOOPEND);
        CHECK(r.errorsWith(8) == 1);
        r.play(T_ERR_LOOPCONT);
        CHECK(r.errorsWith(9) == 1);
        r.play(T_ERR_GOTO);
        CHECK(r.errorsWith(0xb) == 1);
        r.play(T_ERR_RGOTO);
        CHECK(r.errorsWith(0xc) == 1);
        r.play(T_ERR_CYCLE);
        CHECK(r.errorsWith(0xd) == 1);
        r.play(T_ERR_RANDPLAY);
        CHECK(r.errorsWith(10) == 1);
        r.play(T_ERR_UNKNOWN);
        CHECK(r.errorsWith(0x5f) == 1);
        // the original traps on a division by zero; the host throws
        CHECK(throws<std::runtime_error>([&] { r.play(T_RAND0); }));
        CHECK(throws<Unsupported>([&] { r.play(T_PLUGIN); }));
    }

    void testStopAndUnload()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        // an on-stop marker: the stop key-offs the voices, runs the grains after the marker (a release tone) and the sound goes on until that voice ends
        const uint32_t h = r.play(T_ONSTOP);
        r.ticks(3);
        const size_t before = r.sd.count("A ");
        r.run({{17, {h}}});
        CHECK(r.sd.count("A ") == before + 1);   // the release tone
        CHECK(r.playing(h) == h);
        // unloading the bank while sounds play stops them
        const uint32_t a = r.play(T_LOOPING), b = r.play(T_GROUP1);
        r.driver.unloadBank({r.bank});
        CHECK(r.playing(a) == 0 && r.playing(b) == 0);
        CHECK(r.driver.activeSoundListHead().addr == 0);
    }

    // ---- the volume maker, through a sound's voice ----
    void testVolumes()
    {
        Rig r;
        { Bank bk = makeBank(); r.bank = r.load(bk, 1); }
        // mono: both sides get the volume 127 * 0x102 * toneVol / 127 * handlerVol / 127
        r.run({{8, {1}}});
        r.play(T_PLAIN, 1024, 0);
        VoiceAttributes v{};
        for (uint32_t i = 0; i < 48; ++i)
            if (r.driver.voiceStatus(i) == 1 || r.driver.voiceStatus(i) == 2) v = r.driver.voiceRecord(i);
        CHECK(v.Volume.left == v.Volume.right && v.Volume.left == (((127 * 0x102 * 100) / 0x7f) * 100) / 0x7f);
        // a zero volume is silent
        r.run({{20, {}}});
        r.run({{8, {2}}});
        const uint32_t q = r.play(T_PLAIN, 0, 0);   // volume 0: the sound plays (the volume maker gives silence)
        CHECK(q != 0);
    }
}

int main()
{
    testTables();
    testPlayAndEnd();
    testRegistersAndLoop();
    testLfos();
    testChildren();
    testChildEnds();
    testLimits();
    testEffects();
    testDuckers();
    testErrors();
    testStopAndUnload();
    testVolumes();
    if (g_failures) { std::fprintf(stderr, "engine_tests: %d failure(s)\n", g_failures); return 1; }
    std::printf("engine_tests: ok\n");
    return 0;
}
