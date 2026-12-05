// Public tests of SCREAM's command layer (task A3a): the RPC batch dispatcher with its persistent return buffer, and the handlers of the
// commands of the observed traffic, on hand-made payloads and synthetic banks. No game data. The comparison against the real driver on recorded
// streams is replay.cpp (needs the private oracle files).
//
//   ninja ga2d_snd_command_tests && ga2d_snd_command_tests
#include "bank_builder.h"
#include "sd_fixture.h"

#include "ga2/snd/scream_driver.h"

#include <cstdio>
#include <initializer_list>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::scream;
using namespace sdfixture;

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

    struct Cmd
    {
        int id;
        std::vector<uint32_t> words;
        int sizeOverride = -1;   // declared size in bytes (default: 4 * words)
    };

    void put16(std::vector<uint8_t> &b, uint16_t v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }
    void put32(std::vector<uint8_t> &b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); }

    // a batch payload: {n, n x {id, size, args padded to 4}}
    std::vector<uint8_t> batch(std::initializer_list<Cmd> cmds)
    {
        std::vector<uint8_t> b;
        put32(b, uint32_t(cmds.size()));
        for (const Cmd &c : cmds)
        {
            const int size = c.sizeOverride >= 0 ? c.sizeOverride : int(4 * c.words.size());
            put16(b, uint16_t(c.id));
            put16(b, uint16_t(size));
            std::vector<uint8_t> args;
            for (uint32_t w : c.words) put32(args, w);
            while (int(args.size()) < ((size + 3) & ~3)) args.push_back(0);
            b.insert(b.end(), args.begin(), args.end());
        }
        return b;
    }
    std::vector<uint8_t> words(std::initializer_list<uint32_t> w)
    {
        std::vector<uint8_t> b;
        for (uint32_t x : w) put32(b, x);
        return b;
    }

    struct World
    {
        IopArena arena;
        FakeEe ee;
        SdWorld sd;
        Driver driver;
        static Driver::Options seamOptions() { Driver::Options o; o.hostEngine = false; return o; }   // the A3a tests stand in for the engine with seams
        World() : driver(arena, ee, sd.api, seamOptions()) {}

        // the reply the EE reads: n * 4 + 8 bytes of the return buffer after a batch of n commands
        std::vector<int32_t> call(uint32_t fno, const std::vector<uint8_t> &data, size_t replyWords)
        {
            const int32_t *r = driver.commandMessage(fno, data.data(), uint32_t(data.size()));
            return std::vector<int32_t>(r, r + replyWords);
        }
        std::vector<int32_t> batchCall(std::initializer_list<Cmd> cmds)
        {
            return call(50, batch(cmds), cmds.size() + 2);
        }
        void init(uint32_t flags = 0) { call(0, words({0x00801800, flags}), 3); }
    };

    constexpr uint32_t kGroup = 3;

    // ---- the dispatcher -----------------------------------------------------------------------------------------------------
    void testDispatcher()
    {
        World w;
        // nothing sent yet: word 0 is the mark the module sets when it registers the server, the rest of the buffer is empty
        CHECK(w.driver.returnBuffer().size() == 264 && w.driver.returnBuffer()[0] == -1 && w.driver.returnBuffer()[1] == 0);
        // a direct call: {-1, reply, -1}
        w.init();
        CHECK(w.driver.returnBuffer()[0] == -1 && w.driver.returnBuffer()[1] == 0 && w.driver.returnBuffer()[2] == -1);
        const auto r = w.call(45, words({0x5010, 0x20180}), 3);
        CHECK(r == (std::vector<int32_t>{-1, 0x5010, -1}));
        // a batch of n = 0: {-1, -1}
        const auto r0 = w.call(50, batch({}), 2);
        CHECK(r0 == (std::vector<int32_t>{-1, -1}));
        // a batch of three: replies and a command without a result between them
        const auto r3 = w.batchCall({{45, {0x1c0000, 0x40000}}, {6, {2, 500}}, {45, {0x1c0000, 0x40000}}});
        // slot 1: the mark's location; slot 2: SETMASTERVOL returns nothing, so the slot keeps what an earlier call left there (the direct call's
        // terminator, -1); slot 3: the second mark fails (the range is taken): 0; then the terminator
        CHECK(r3 == (std::vector<int32_t>{-1, 0x1c0000, -1, 0, -1}));
        // a command without a result leaves the slot of the call before
        const auto a = w.batchCall({{45, {0x100000, 0x1000}}});
        CHECK(a[1] == 0x100000);
        const auto b = w.batchCall({{8, {1}}});
        CHECK(b[0] == -1 && b[1] == 0x100000 && b[2] == -1);   // SETPLAYBACKMODE returns nothing: slot 1 still holds the mark's reply
        CHECK(w.driver.playbackMode() == 1);
        // sizes that are not a multiple of 4 are rounded up for the step to the next entry (the argument bytes are the same)
        const auto s = w.batchCall({{55, {1}, 6}, {6, {4, 700}}});
        CHECK(s.size() == 4 && s[0] == -1 && s[3] == -1);
        CHECK(w.driver.panTableId() == 2 && w.driver.masterVolume(4) == 700);
        // more than the original's 262 reply slots: the host grows the buffer (DV-105)
        std::vector<uint8_t> big;
        put32(big, 300);
        for (int i = 0; i < 300; ++i) { put16(big, 8); put16(big, 4); put32(big, uint32_t(i & 1)); }
        const int32_t *rb = w.driver.commandMessage(50, big.data(), uint32_t(big.size()));
        CHECK(rb[0] == -1 && rb[301] == -1 && w.driver.returnBuffer().size() >= 302);
        CHECK(w.driver.playbackMode() == 1);   // the last of the 300 sets 299 & 1 = 1
        // a fresh driver's buffer is not touched by a batch of commands that return nothing, beyond the terminator
        World w2;
        const auto q = w2.batchCall({{8, {2}}});
        CHECK(q[0] == -1 && q[1] == 0 && q[2] == -1);
    }

    void testProtocolErrors()
    {
        World w;
        w.init();
        // a command that is not translated, with a name; an id outside the table; an argument block that is too short; a batch that runs past its data
        CHECK(throws<Unsupported>([&] { w.call(1, words({}), 3); }));           // SL_CLOSE
        CHECK(throws<Unsupported>([&] { w.batchCall({{44, {64}}}); }));         // SL_SRAMMALLOC
        CHECK(throws<ProtocolError>([&] { w.call(71, words({}), 3); }));
        CHECK(throws<ProtocolError>([&] { w.batchCall({{-1, {}}}); }));
        CHECK(throws<ProtocolError>([&] { w.call(45, words({0x5010}), 3); }));   // SRAMMARKUSED wants two words
        {
            std::vector<uint8_t> b = batch({{6, {1, 2}}, {6, {1, 2}}});
            b.resize(b.size() - 6);
            CHECK(throws<ProtocolError>([&] { w.call(50, b, 4); }));
        }
        CHECK(std::string(Driver::commandName(13)) == "PLAYSOUND" && std::string(Driver::commandName(70)) == "HARDLOCKVOICES" && std::string(Driver::commandName(71)).empty());
        CHECK(Driver::commandTranslated(13) && Driver::commandTranslated(50) && !Driver::commandTranslated(1) && !Driver::commandTranslated(44));
        // the commands of the observed traffic are all translated
        for (int id : {0, 4, 5, 6, 8, 13, 15, 16, 17, 20, 21, 22, 29, 39, 45, 55, 66, 70}) CHECK(Driver::commandTranslated(id));
    }

    // ---- INIT --------------------------------------------------------------------------------------------------------------
    void testInit()
    {
        World w;
        CHECK(!w.driver.tickInstalled() && w.driver.playbackMode() == 2);
        // before INIT the module's data: every master volume 1024, every duck multiplier 0x10000, pan table 1
        for (uint32_t g = 0; g < 32; ++g) CHECK(w.driver.masterVolume(g) == 1024 && w.driver.groupDuckMultiplier(g) == 0x10000);
        w.init();
        CHECK(w.driver.eeStatusAddress() == 0x00801800 && w.driver.tickInstalled());
        // the libsd calls of snd_StartSoundSystemEx and of SetMasterVolume(16): Init, ten SetParam, three SetCoreAttr, two SetParam
        const auto &log = w.sd.log;
        CHECK(log.size() == 16);
        if (log.size() == 16)
        {
            CHECK(log[0].kind == 'I' && log[0].mode == 0);
            const uint32_t entries[10] = {0x800, 0x801, 0x980, 0xa80, 0xb80, 0xc80, 0xb81, 0xc81, 0xd81, 0xe81};
            const uint32_t values[10] = {0xf00, 0xf0c, 0x3fff, 0x3fff, 0, 0, 0, 0, 0x7fff, 0x7fff};
            for (int i = 0; i < 10; ++i) CHECK(log[size_t(1 + i)].kind == 'P' && log[size_t(1 + i)].spuAddress == entries[i] && log[size_t(1 + i)].size == values[i]);
            CHECK(log[11].kind == 'C' && log[11].spuAddress == 10 && log[11].size == 0x80);
            CHECK(log[12].kind == 'C' && log[12].spuAddress == 2 && log[12].size == 0);
            CHECK(log[13].kind == 'C' && log[13].spuAddress == 3 && log[13].size == 0);
            CHECK(log[14].kind == 'P' && log[14].spuAddress == 0x981 && log[14].size == 0x3fff);
            CHECK(log[15].kind == 'P' && log[15].spuAddress == 0xa81 && log[15].size == 0x3fff);
        }
        // handlers: OwnerID = generation 1, slot, type 5; voices free
        for (uint32_t s = 0; s < 64; ++s) CHECK(w.arena.load<GenericSoundHandler>(w.driver.handlerAddress(s)).OwnerID == (1u | s << 16 | 5u << 24));
        for (uint32_t v = 0; v < 48; ++v) CHECK(w.driver.voiceStatus(v) == 0 && w.arena.load<VoiceAttributes>(w.driver.voiceAddress(v)).voice == int32_t(v));
        CHECK(w.driver.playbackMode() == 2);
        // a second INIT does nothing (the system is running)
        w.sd.log.clear();
        w.init();
        CHECK(w.sd.log.empty());
        // flags: bit 2 skips libsd, bits 3 and 4 set the core attribute
        {
            World a;
            a.init(0x4);
            CHECK(a.sd.log.size() == 2 && a.sd.log[0].spuAddress == 0x981);   // only SetMasterVolume(16)
        }
        {
            World a;
            a.init(0x8 | 0x10);
            CHECK(a.sd.log.size() == 16 && a.sd.log[11].kind == 'C' && a.sd.log[11].size == 0x800);
        }
        {
            World a;
            a.init(0x8);
            CHECK(a.sd.log[11].size == (0x800u | 0x80u));
        }
        // an installer that fails: the system is not started
        {
            World a;
            a.driver.engine.installSoundTick = [] { return 7; };
            a.batchCall({{8, {1}}});
            a.init();
            CHECK(!a.driver.tickInstalled() && a.driver.playbackMode() == 1);   // snd_SetPlaybackMode(2) of the start-up was not reached
        }
    }

    // ---- volumes, modes, locks ----------------------------------------------------------------------------------------------
    void testMasterVolume()
    {
        World w;
        w.init();
        w.sd.log.clear();
        w.batchCall({{6, {2, 2000}}});      // clamped to 1024
        CHECK(w.driver.masterVolume(2) == 1024);
        w.batchCall({{6, {2, uint32_t(-5)}}});
        CHECK(w.driver.masterVolume(2) == 0);
        w.batchCall({{6, {15, 100}}});      // group 15 is refused (cause 83)
        CHECK(w.driver.masterVolume(15) == 1024 && w.driver.lastError() == 83);
        CHECK(throws<ProtocolError>([&] { w.batchCall({{6, {32, 5}}}); }));
        CHECK(throws<ProtocolError>([&] { w.batchCall({{6, {uint32_t(-1), 5}}}); }));
        CHECK(w.sd.log.empty());            // no voices playing: nothing written
        // group 16 is the main volume: two SPU registers, (v * 16383) >> 10
        w.batchCall({{6, {16, 512}}});
        CHECK(w.sd.log.size() == 2 && w.sd.log[0].spuAddress == 0x981 && w.sd.log[0].size == 8191 && w.sd.log[1].spuAddress == 0xa81 && w.sd.log[1].size == 8191);
        CHECK(w.driver.masterVolume(16) == 512);
        w.sd.log.clear();
        w.batchCall({{6, {16, 0}}});
        CHECK(w.sd.log.size() == 2 && w.sd.log[0].size == 0);
        w.sd.log.clear();
        w.batchCall({{6, {20, 300}}});      // a group above 15 that is not 16: stored, nothing to adjust
        CHECK(w.driver.masterVolume(20) == 300 && w.sd.log.empty());
    }

    // a voice of `group` in `status`, owned by handler `handler` (with the handler's flags)
    void playVoice(World &w, uint32_t voice, uint32_t handler, uint32_t status, int group, int16_t left, int16_t right, uint8_t handlerFlags = 0)
    {
        VoiceAttributes v = w.arena.load<VoiceAttributes>(w.driver.voiceAddress(voice));
        v.Status = status;
        v.Owner = {w.driver.handlerAddress(handler)};
        v.VolGroup = char(group);
        v.Volume = {left, right};
        w.arena.store(w.driver.voiceAddress(voice), v);
        GenericSoundHandler h = w.arena.load<GenericSoundHandler>(w.driver.handlerAddress(handler));
        h.flags = handlerFlags;
        w.arena.store(w.driver.handlerAddress(handler), h);
    }

    void testVoiceVolumes()
    {
        World w;
        w.init();
        // voices 6 (core 0), 30 (core 1, voice 6 of it), status 1 and 4 play in group 3; voice 7 is paused; voice 8 plays in group 4; voice 9 is hard-locked
        playVoice(w, 6, 0, 1, 3, 20000, 10000);
        playVoice(w, 30, 1, 4, 3, 32766, 1);
        playVoice(w, 7, 2, 1, 3, 20000, 10000, 2);
        playVoice(w, 8, 0, 1, 4, 20000, 10000);
        playVoice(w, 9, 3, 3, 3, 20000, 10000);
        // the squaring curve, checked against its definition over the whole range of a voice volume and a few master volumes
        for (const int32_t master : {1024, 793, 512, 100, 1, 0})
        {
            for (int32_t vol = 0; vol <= 32766; vol += (vol < 64 || vol > 32700) ? 1 : 97)
            {
                playVoice(w, 6, 0, 1, 3, int16_t(vol), int16_t(32766 - vol));
                w.sd.log.clear();
                w.batchCall({{6, {kGroup, uint32_t(master)}}});
                // voices 6 and 30 in group 3, in voice order, left then right
                CHECK(w.sd.log.size() == 4);
                if (w.sd.log.size() != 4) return;
                const auto expect = [&](int32_t v)
                {
                    int32_t scale = (master * 0x10000) >> 16;
                    int32_t u = (v * scale) >> 10;
                    return int32_t((int64_t(u) * u) / 32766);
                };
                CHECK(w.sd.log[0].spuAddress == (6u << 1) && w.sd.log[0].size == uint32_t(uint16_t(expect(vol)) >> 1));
                CHECK(w.sd.log[1].spuAddress == ((6u << 1) | 0x100u) && w.sd.log[1].size == uint32_t(uint16_t(expect(32766 - vol)) >> 1));
                CHECK(w.sd.log[2].spuAddress == (6u << 1 | 1u) && w.sd.log[2].size == uint32_t(uint16_t(expect(32766)) >> 1));
                CHECK(w.sd.log[3].spuAddress == ((6u << 1 | 1u) | 0x100u) && w.sd.log[3].size == uint32_t(uint16_t(expect(1)) >> 1));
            }
        }
        // the duck multiplier scales it too: a quarter of 1024 (as 0x4000) with master 1024 is a volume of 256
        w.driver.setGroupDuckMultiplier(kGroup, 0x4000);
        playVoice(w, 6, 0, 1, 3, 20000, 10000);
        w.sd.log.clear();
        w.batchCall({{6, {kGroup, 1024}}});
        {
            const int32_t u = (20000 * ((1024 * 0x4000) >> 16)) >> 10;
            CHECK(w.sd.log.size() == 4 && w.sd.log[0].size == uint32_t(uint16_t((int64_t(u) * u) / 32766) >> 1));
        }
        // a negative voice volume keeps its sign through the curve
        playVoice(w, 6, 0, 1, 3, -20000, 10000);
        w.sd.log.clear();
        w.batchCall({{6, {kGroup, 1024}}});
        CHECK(w.sd.log.size() == 4 && int16_t(w.sd.log[0].size << 1) < 0);
        // group 14 is the last adjusted group: a voice of group 14 is
        playVoice(w, 6, 0, 1, 14, 1000, 1000);
        w.sd.log.clear();
        w.batchCall({{6, {14, 1024}}});
        CHECK(w.sd.log.size() == 2);   // voice 6 only: voice 30 is in group 3
    }

    void testVoiceLocks()
    {
        World w;
        w.init();
        // nothing allocated: both cores 0
        CHECK(w.batchCall({{39, {0}}})[1] == 0 && w.batchCall({{39, {1}}})[1] == 0);
        w.batchCall({{70, {0x3f, 0}}});
        CHECK(w.driver.noTouchVoices(0) == 0x3f && w.driver.noTouchVoices(1) == 0);
        for (uint32_t v = 0; v < 6; ++v) CHECK(w.driver.voiceStatus(v) == 3);
        CHECK(w.driver.voiceStatus(6) == 0);
        CHECK(w.batchCall({{39, {0}}})[1] == 0x3f && w.batchCall({{39, {1}}})[1] == 0);
        // a second call replaces the masks but does not release the earlier locks (nothing in the original does)
        w.batchCall({{70, {0x80, 0x100001}}});
        CHECK(w.driver.noTouchVoices(0) == 0x80 && w.driver.noTouchVoices(1) == 0x100001);
        CHECK(w.batchCall({{39, {0}}})[1] == 0xbf);
        CHECK(w.batchCall({{39, {1}}})[1] == 0x100001);
        // any non-zero status counts (a playing voice)
        w.arena.store(w.driver.voiceAddress(30), [&] { auto v = w.arena.load<VoiceAttributes>(w.driver.voiceAddress(30)); v.Status = 1; return v; }());
        CHECK(w.batchCall({{39, {1}}})[1] == 0x100041);
        CHECK(throws<ProtocolError>([&] { w.batchCall({{39, {2}}}); }));
        // before INIT the table is the module's .bss: free
        World cold;
        CHECK(cold.batchCall({{39, {0}}})[1] == 0);
    }

    void testModes()
    {
        World w;
        w.init();
        CHECK(w.driver.panTableId() == 1);
        w.batchCall({{55, {1}}});
        CHECK(w.driver.panTableId() == 2);
        w.batchCall({{55, {0}}});
        CHECK(w.driver.panTableId() == 1);
        w.batchCall({{55, {1}}});
        w.batchCall({{55, {9}}});   // an unknown mode falls back to the first table
        CHECK(w.driver.panTableId() == 1);
        w.batchCall({{8, {0}}});
        CHECK(w.driver.playbackMode() == 0);
        w.batchCall({{8, {0x12345}}});
        CHECK(w.driver.playbackMode() == 0x2345);   // the halfword the original stores
    }

    // ---- banks ---------------------------------------------------------------------------------------------------------------
    uint32_t loadBank(World &w, const bankbuilder::Bank &bank, uint32_t eeAddress)
    {
        w.ee.put(eeAddress, bank.file);
        const auto data = words({eeAddress});
        return w.driver.loaderMessage(59, data.data(), 4);
    }

    void testBankCommands()
    {
        World w;
        w.init();
        w.batchCall({{45, {0x5010, 0x20180}}});
        const auto bank = bankbuilder::build({.sounds = 4, .sampleBlocks = 100, .seed = 11});
        const uint32_t b1 = loadBank(w, bank, 0x1000000);
        CHECK(b1 != 0);
        // ISSOUNDALOOPER: bit 0 of the sound's flags (the builder's odd sounds loop)
        for (uint32_t s = 0; s < 4; ++s) CHECK(w.batchCall({{22, {b1, s}}})[1] == int32_t(s & 1));
        // RESOLVEBANKS sets flag bit 1 and returns nothing (the slot keeps the reply before it)
        const auto r = w.batchCall({{22, {b1, 1}}, {5, {}}});
        CHECK(r[1] == 1 && r[2] == -1);   // slot 2 is the stale terminator of the call before
        CHECK((w.arena.load<SFXBlock>(b1).Flags & 2) != 0);
        // UNLOADBANK replies 0, also for a pointer that is not a loaded bank (error 22)
        const uint32_t errors = uint32_t(w.driver.errors().size());
        CHECK(w.batchCall({{4, {0x1fff00}}})[1] == 0 && w.driver.errors().size() == errors + 1 && w.driver.lastError() == 22);
        CHECK(w.batchCall({{4, {b1}}})[1] == 0 && w.driver.blockListHead().addr == 0);
        // the sound-RAM mark of an overlapping range fails with 0 (cause 35)
        CHECK(w.batchCall({{45, {0x5010, 0x100}}})[1] == 0);
    }

    // ---- PLAYSOUND and the handle commands --------------------------------------------------------------------------------------------
    void testPlaySound()
    {
        World w;
        w.init();
        const auto bank = bankbuilder::build({.sounds = 4, .sampleBlocks = 100, .seed = 12});
        const uint32_t b1 = loadBank(w, bank, 0x1000000);
        const uint32_t sfxTable = w.arena.load<SFXBlock>(b1).FirstSound.addr;
        const auto flagsOf = [&](uint32_t s) { return w.arena.load<SFX>(sfxTable + s * 12).Flags; };
        // the loader cleared the played flag of every sound
        for (uint32_t s = 0; s < 4; ++s) CHECK((flagsOf(s) & 0x4000) == 0);
        // bank 0: nothing plays; no engine needed
        CHECK(w.batchCall({{13, {0, 0, 1024, 0, 0, 0}}})[1] == 0);
        CHECK((flagsOf(0) & 0x4000) == 0);
        // a sound index outside the bank: 0, and no flag
        CHECK(w.batchCall({{13, {b1, 4, 1024, 0, 0, 0}}})[1] == 0);
        CHECK(w.batchCall({{13, {b1, uint32_t(-1), 1024, 0, 0, 0}}})[1] == 0);
        for (uint32_t s = 0; s < 4; ++s) CHECK((flagsOf(s) & 0x4000) == 0);
        // a real sound without an engine: the flag is set (the original sets it first), then the seam refuses
        CHECK(throws<Unsupported>([&] { w.batchCall({{13, {b1, 2, 1024, 0, 0, 0}}}); }));
        CHECK((flagsOf(2) & 0x4000) != 0 && (flagsOf(1) & 0x4000) == 0);
        // with an engine: the request it gets
        std::vector<Driver::BlockSoundRequest> seen;
        w.driver.engine.startBlockSound = [&](const Driver::BlockSoundRequest &r) { seen.push_back(r); return 0x85000009u; };
        CHECK(w.batchCall({{13, {b1, 1, 512, 20, 0x10005, 0xfffe}}})[1] == int32_t(0x85000009));
        CHECK(seen.size() == 1);
        if (!seen.empty())
        {
            const auto &r = seen[0];
            CHECK(r.bank.addr == b1 && r.sound == 1 && r.sfx.addr == sfxTable + 12);
            CHECK(r.origVol == 100 && r.origPan == 0 && r.volScale == 512 && r.scaledVol == 50 && r.pan == 20);   // the sound's own volume 100, scaled by 512/1024
            CHECK(r.pitchMod == 5 && r.pitchBend == -2 && r.mask == 0x3c);
        }
        // bank -1 is the most recently loaded; a pan of -1 or -2 means "the sound's own"; a volume of 0x7fffffff is unity; the scaled volume stops at 127
        const auto second = bankbuilder::build({.sounds = 2, .sampleBlocks = 30, .seed = 13});
        const uint32_t b2 = loadBank(w, second, 0x1100000);
        w.batchCall({{13, {uint32_t(-1), 0, 0x7fffffff, uint32_t(-2), 0, 0}}});
        w.batchCall({{13, {uint32_t(-1), 0, 4096, uint32_t(-1), 0, 0}}});
        CHECK(seen.size() == 3);
        if (seen.size() == 3)
        {
            CHECK(seen[1].bank.addr == w.driver.blockListHead().addr && seen[1].volScale == 1024 && seen[1].scaledVol == 100 && seen[1].pan == 0);
            CHECK(seen[2].volScale == 4096 && seen[2].scaledVol == 127);
        }
        (void)b2;
        // the reply is the engine's handle, also when it is 0
        w.driver.engine.startBlockSound = [&](const Driver::BlockSoundRequest &) { return 0u; };
        CHECK(w.batchCall({{13, {b1, 0, 1024, 0, 0, 0}}})[1] == 0);
    }

    void testHandleCommands()
    {
        World w;
        w.init();
        const auto setOwner = [&](uint32_t slot, uint32_t id) { auto h = w.arena.load<GenericSoundHandler>(w.driver.handlerAddress(slot)); h.OwnerID = id; w.arena.store(w.driver.handlerAddress(slot), h); };
        setOwner(3, 0x85030007);
        // SOUNDISSTILLPLAYING: the handle when it is the handler's current one
        CHECK(w.batchCall({{21, {0x85030007}}})[1] == int32_t(0x85030007));
        CHECK(w.batchCall({{21, {0x85030006}}})[1] == 0);       // an earlier generation
        CHECK(w.batchCall({{21, {0x05030007}}})[1] == 0);       // not activated (bit 31 clear)
        CHECK(w.batchCall({{21, {0}}})[1] == 0);
        CHECK(w.batchCall({{21, {0xffffffff}}})[1] == -1);
        CHECK(w.driver.errors().empty());
        CHECK(w.batchCall({{21, {0x85ff0001}}})[1] == 0);       // slot 255: out of the table (cause 101)
        CHECK(w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 101 && w.driver.errors()[0].a1 == 0x85ff0001);
        // the handle of a slot is that slot's, whatever the other bits
        setOwner(63, 0x853f0002);
        CHECK(w.batchCall({{21, {0x853f0002}}})[1] == int32_t(0x853f0002));
        // SETSOUNDPARAMS: nothing for a handle that is not playing, otherwise the engine and the handle as reply
        std::vector<std::vector<int64_t>> params;
        w.driver.engine.setSoundParams = [&](IopPtr<GenericSoundHandler> h, uint32_t mask, int32_t vol, int32_t pan, int16_t pm, int16_t pb)
        { params.push_back({int64_t(h.addr), mask, vol, pan, pm, pb}); };
        CHECK(w.batchCall({{29, {0x85030006, 7, 1, 2, 3, 4}}})[1] == 0 && params.empty());
        CHECK(w.batchCall({{29, {0x85030007, 0x1f, 100, uint32_t(-20), 0x1ffff, 0x8000}}})[1] == int32_t(0x85030007));
        CHECK(params.size() == 1 && params[0][0] == w.driver.handlerAddress(3) && params[0][1] == 0x1f && params[0][2] == 100 && params[0][3] == -20 && params[0][4] == -1 && params[0][5] == -32768);
        w.driver.engine.setSoundParams = nullptr;
        CHECK(throws<Unsupported>([&] { w.batchCall({{29, {0x85030007, 1, 1, 1, 1, 1}}}); }));
        // STOPSOUND / PAUSESOUND / CONTINUESOUND: the engine is reached only for a playing handle, with the module's arguments; the tick lock is released
        std::vector<std::string> calls;
        w.driver.engine.stopHandlerPtr = [&](IopPtr<GenericSoundHandler> h, int32_t a, int32_t b) { calls.push_back("stop " + std::to_string(h.addr) + " " + std::to_string(a) + " " + std::to_string(b)); };
        w.driver.engine.pauseHandlerPtr = [&](IopPtr<GenericSoundHandler>, int32_t a) { calls.push_back("pause " + std::to_string(a)); };
        w.driver.engine.continueHandlerPtr = [&](IopPtr<GenericSoundHandler>, int32_t a) { calls.push_back("continue " + std::to_string(a)); };
        w.batchCall({{17, {0x85030006}}, {15, {0}}, {16, {0x05030007}}});
        CHECK(calls.empty());
        w.batchCall({{17, {0x85030007}}, {15, {0x85030007}}, {16, {0x85030007}}});
        CHECK(calls.size() == 3 && calls[0] == "stop " + std::to_string(w.driver.handlerAddress(3)) + " 1 0" && calls[1] == "pause 1" && calls[2] == "continue 1");
        w.driver.engine.stopHandlerPtr = nullptr;
        CHECK(throws<Unsupported>([&] { w.batchCall({{17, {0x85030007}}}); }));
        // the tick lock the failed stop took is released
        CHECK(w.driver.masterTickLockCount() == 0);
        // STOPALLSOUNDS and STOPALLSOUNDSINGROUP are the engine's entirely
        CHECK(throws<Unsupported>([&] { w.batchCall({{20, {}}}); }));
        CHECK(throws<Unsupported>([&] { w.batchCall({{66, {5}}}); }));
        uint32_t groups = 0;
        w.driver.engine.stopAllSoundsInGroup = [&](uint32_t g) { groups = g; };
        w.driver.engine.stopAllSounds = [&] { groups = 0xffff; };
        w.batchCall({{66, {0x24}}});
        CHECK(groups == 0x24);
        w.batchCall({{20, {}}});
        CHECK(groups == 0xffff);
    }

    void testHandleCodec()
    {
        // generation 1 at start, so the first handle of a slot has generation 2 (seen in every recorded run)
        CHECK(makeSoundHandle(2, 0) == 0x85000002u && makeSoundHandle(8, 1) == 0x85010008u && makeSoundHandle(0x10003, 63) == 0x853f0003u);
        CHECK(kSoundHandleActive == 0x80000000u);
    }
}

int main()
{
    testDispatcher();
    testProtocolErrors();
    testInit();
    testMasterVolume();
    testVoiceVolumes();
    testVoiceLocks();
    testModes();
    testBankCommands();
    testPlaySound();
    testHandleCommands();
    testHandleCodec();
    if (g_failures == 0) std::printf("command_tests: ok\n");
    return g_failures == 0 ? 0 : 1;
}
