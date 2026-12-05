// Writes a SCREAM RPC stream (docs/snd/EVENTLOG.md section 1) of synthetic sounds (no game data) that drives the real driver's sound engine through the paths the
// recorded game streams never reach (task A3b): every grain type (with the error exits), the five LFO shapes on the four targets and on each other, instance
// limits, child sounds by index and by name, an on-stop marker, branches, noise voices, tones that take their volume and pan from registers or from the random
// number generator, the priority-scaling flags, more sounds than handlers, pause / continue / stop of single sounds, groups and everything, every bit of
// SETSOUNDPARAMS (also while paused), the effects (auto-pan in four modes, auto-volume fades and a fade to stop), the duckers, the volume groups, the three
// playback modes and both pan tables, and a bank unloaded while its sounds play.
//
//   ga2d_snd_engine_synth <out dir>      writes engine.sndrpc
//
// Feed it to the reference harness with tools/snd/a3b_check.sh: the oracle is the real SCREAM.IRX in the IOP emulator.
// (The stream writer below is voice_synth.cpp's, repeated: each tool is one file.)
#include "grain_bank.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    using namespace grainbank;

    struct Read { uint32_t address; std::vector<uint8_t> bytes; };
    struct Call
    {
        uint64_t begin, end, frame;
        uint32_t sid, fno, mode, sendAddr, recvAddr, recvSize;
        std::vector<uint8_t> send, reply;
        std::vector<Read> reads;
    };

    void put16(std::vector<uint8_t> &v, uint16_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
    void put32(std::vector<uint8_t> &v, uint32_t x) { v.insert(v.end(), reinterpret_cast<uint8_t *>(&x), reinterpret_cast<uint8_t *>(&x) + 4); }
    void put64(std::vector<uint8_t> &v, uint64_t x) { v.insert(v.end(), reinterpret_cast<uint8_t *>(&x), reinterpret_cast<uint8_t *>(&x) + 8); }

    std::vector<uint8_t> encode(const Call &c)
    {
        std::vector<uint8_t> body;
        put64(body, c.begin);
        put64(body, c.end);
        put64(body, c.frame);
        for (uint32_t w : {c.sid, c.fno, c.mode, c.sendAddr, c.recvAddr, uint32_t(c.send.size()), c.recvSize, uint32_t(c.reply.size()), uint32_t(c.reads.size()), 0u, 1u, 0u})
            put32(body, w);
        body.insert(body.end(), c.send.begin(), c.send.end());
        body.insert(body.end(), c.reply.begin(), c.reply.end());
        for (const Read &r : c.reads)
        {
            put32(body, r.address);
            put32(body, uint32_t(r.bytes.size()));
            body.insert(body.end(), r.bytes.begin(), r.bytes.end());
        }
        std::vector<uint8_t> out = {1, 0, 0, 0};
        put32(out, uint32_t(body.size()));
        out.insert(out.end(), body.begin(), body.end());
        return out;
    }

    struct Cmd { int id; std::vector<uint32_t> words; };

    constexpr uint64_t kTick = 153600;   // IOP cycles per sound tick

    struct Stream
    {
        std::vector<Call> calls;
        uint64_t t = 0;
        uint32_t nextPointer = 0x1e0000;
        uint32_t plays = 0;
        // a made-up distinct handle for the recorded reply of a PLAYSOUND (the harness maps it to the one the module returned)
        uint32_t nextHandle() { ++plays; return 0x85000000u | ((plays & 0xff) << 16) | 0x100u | (plays >> 8); }
        void add(uint32_t sid, uint32_t fno, std::vector<uint8_t> send, uint32_t recvSize, std::vector<uint8_t> reply, std::vector<Read> reads, uint64_t gap)
        {
            calls.push_back(Call{t, t + 1000, t / 614400, sid, fno, 1, 0x00800000, 0x00801000, recvSize, std::move(send), std::move(reply), std::move(reads)});
            t += gap;
        }
        void direct(uint32_t fno, std::initializer_list<uint32_t> w, uint64_t gap = 3000000)
        {
            std::vector<uint8_t> a;
            for (uint32_t x : w) put32(a, x);
            add(0x123456, fno, a, 12, {}, {}, gap);
        }
        void batch(const std::vector<Cmd> &cmds, uint64_t gap, std::vector<uint8_t> reply = {})
        {
            std::vector<uint8_t> b;
            put32(b, uint32_t(cmds.size()));
            for (const Cmd &c : cmds)
            {
                const int size = int(4 * c.words.size());
                put16(b, uint16_t(c.id));
                put16(b, uint16_t(size));
                for (uint32_t w : c.words) put32(b, w);
            }
            add(0x123456, 50, b, uint32_t(cmds.size()) * 4 + 8, std::move(reply), {}, gap);
        }
        // wait n ticks (and a bit): a poll of the voices
        void wait(uint32_t ticks, uint32_t extra = 0) { batch({{39, {0}}}, uint64_t(ticks) * kTick + extra); }
        uint32_t load(uint32_t eeAddress, const std::vector<uint8_t> &image)
        {
            std::vector<uint8_t> send, reply;
            put32(send, eeAddress);
            const uint32_t pointer = nextPointer;
            nextPointer += 0x1000;
            put32(reply, pointer);
            add(0x123457, 59, send, 4, reply, {{eeAddress, image}}, 3000000);
            return pointer;
        }
        // one PLAYSOUND (its own call, or in a batch with `more`); the recorded reply is a made-up distinct handle (the harness maps it to the one the module returned)
        uint32_t play(uint32_t bank, uint32_t sound, uint32_t volume = 1024, uint32_t pan = 0xffffffffu, uint32_t pm = 0, uint32_t pb = 0, uint64_t gap = 100000, std::vector<Cmd> more = {})
        {
            std::vector<Cmd> cmds = {{13, {bank, sound, volume, pan, pm, pb}}};
            for (const Cmd &c : more) cmds.push_back(c);
            std::vector<uint8_t> reply;
            put32(reply, 0xffffffffu);
            const uint32_t handle = nextHandle();
            put32(reply, handle);
            for (size_t i = 0; i < more.size(); ++i) put32(reply, 0);
            put32(reply, 0xffffffffu);
            batch(cmds, gap, std::move(reply));
            return handle;
        }
    };

    bool write(const std::string &path, const Stream &s)
    {
        std::FILE *f = std::fopen(path.c_str(), "wb");
        if (!f) return false;
        std::fwrite("GA2SRPC1", 1, 8, f);
        const uint32_t header[2] = {1, 0};
        std::fwrite(header, 4, 2, f);
        for (const Call &c : s.calls)
        {
            const auto bytes = encode(c);
            std::fwrite(bytes.data(), 1, bytes.size(), f);
        }
        std::fclose(f);
        std::printf("%s: %zu calls\n", path.c_str(), s.calls.size());
        return true;
    }

    // Sound numbers of the main bank (the stream refers to them).
    enum Sound : uint32_t
    {
        S_PLAIN = 0, S_NULLS, S_LFO_VOL, S_LFO_PAN, S_LFO_PM, S_LFO_PB, S_LFO_RAND, S_LFO_CHAIN, S_LFO_OFF, S_LFO_A, S_LFO_B, S_LFO_C, S_LOOP, S_REGS, S_TONE_REGS, S_RAND, S_CYCLE,
        S_KEYOFF, S_WAITV, S_ONSTOP, S_PARENT, S_CHILD, S_PARENT_NAME, S_CHILD_NAME, S_BRANCH, S_BRANCH_TARGET, S_BRANCH_NAME, S_NOISE, S_EFFECT_MIX, S_SCALED, S_COLLAPSE, S_LIMIT_LOW,
        S_LIMIT_OLD, S_LIMIT_REFUSE, S_STOP_OTHERS, S_ERR_LOOPEND, S_ERR_LOOPCONT, S_ERR_GOTO, S_ERR_RGOTO, S_ERR_CYCLE, S_ERR_RANDPLAY, S_ERR_UNKNOWN, S_MARKERS, S_LOOPCONT, S_HOLD, S_LONG,
        S_GROUP1, S_GROUP2, S_EMPTY, S_FIRST_DELAY, S_PLUGIN, S_CHILD_SHORT, S_PARENT_SHORT, S_PARENT_ENDS, S_PARENT_VOL, S_BRANCH_LIM, S_BRANCH_LIM_TARGET, S_BRANCH_MISSING,
        S_ONSTOP_NORMAL, S_LFO_ZERO, S_PB_SAT, S_CHILD_REGS, S_RAND_ERR2, S_COUNT
    };

    Bank makeMain()
    {
        Bank b;
        samples(b);
        const uint32_t A = b.looping, O = b.oneShot;
        const uint32_t tA = b.tone(40, 127, 60, 0, 0, 0, A), tB = b.tone(30, 100, 64, 10, 90, 0, O), tC = b.tone(20, 80, 55, -10, 270, 0, O);
        const uint32_t tNoise = b.tone(25, 90, 60, 0, 0, 8, A), tFx = b.tone(35, 110, 60, 0, 45, 1, A), tNoDirect = b.tone(35, 100, 62, 0, 180, 0x11, A);
        const uint32_t tScale1 = b.tone(100, 120, 60, 0, 0, 2, A), tScale2 = b.tone(100, 120, 67, 0, 0, 4, A), tScale3 = b.tone(100, 120, 72, 0, 0, 6, A);
        const uint32_t tRegVol = b.tone(40, -1, 60, 0, -2, 0, O), tRandVol = b.tone(40, -5, 60, 0, -5, 0, O), tGlobVol = b.tone(40, -6, 60, 0, -7, 0, O), tReg2 = b.tone(40, -2, 60, 0, -3, 0, O);
        const uint32_t tLong = b.tone(50, 127, 48, 0, 0, 0, A);
        b.sounds.resize(S_COUNT);
        auto &s = b.sounds;
        // helper: loop forever / until stopped
        s[S_PLAIN] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(STOP, 40)}};
        s[S_NULLS] = {90, 0, 0, 0, 0, {gd(TONE9, tB, 0), g0(NUL, 6), g0(XREF_ID, 6), g0(XREF_NUM, 6), g0(CONTROL_NULL, 6), gi(MARKER, 7, 0, 0, 6), gd(TONE, tB, 6), g0(STOP, 30)}};
        s[S_LFO_VOL] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 1, 0, 0x200, 0, 0, 0x400000), 0), gd(TONE, tA, 0), g0(STOP, 120)}};
        s[S_LFO_PAN] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(1, 2, 0, 2, 0x400, 0x300, 0, 0, 0x300000), 0), gd(TONE, tB, 0), g0(STOP, 110)}};
        s[S_LFO_PM] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(2, 3, 0, 3, 0, 0x400, 0, 0x100, 0x500000), 0), gd(TONE, tA, 0), g0(STOP, 100)}};
        s[S_LFO_PB] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(3, 4, 0, 4, 0, 0x200, 1, 0, 0x500000), 0), gd(TONE, tA, 0), g0(STOP, 100)}};
        s[S_LFO_RAND] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 5, 0, 0x300, 2, 0, 0x1000000), 0), gd(LFO, b.lfo(1, 2, 0, 5, 0, 0x300, 1, 0, 0x1000000), 0), gd(TONE, tA, 0), g0(STOP, 100)}};
        s[S_LFO_CHAIN] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 2, 0, 1, 0, 0x200, 0, 0, 0x300000), 0), gd(LFO, b.lfo(1, 5, 0, 1, 0, 0x400, 0, 0, 0x200000), 0),
                                              gd(LFO, b.lfo(2, 6, 0, 3, 0, 0x300, 0, 0, 0x180000), 0), gd(TONE, tB, 0), g0(STOP, 110)}};
        s[S_LFO_OFF] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 1, 0, 0x200, 0, 0, 0x400000), 0), gd(TONE, tA, 0), gd(LFO, b.lfo(0, 0, 0, 0, 0, 0, 0, 0, 0), 30), g0(STOP, 30)}};
        for (uint32_t k = 0; k < 3; ++k)   // twelve LFOs for ten places: the eleventh and twelfth are refused
            s[S_LFO_A + k] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 1, 0, 0x100, 0, 0, 0x400000), 0), gd(LFO, b.lfo(1, 2, 0, 1, 0, 0x100, 0, 0, 0x400000), 0), gd(LFO, b.lfo(2, 3, 0, 1, 0, 0x100, 0, 0, 0x400000), 0),
                                                gd(LFO, b.lfo(3, 4, 0, 1, 0, 0x100, 0, 0, 0x400000), 0), gd(TONE, tB, 0), g0(STOP, 50)}};
        s[S_LOOP] = {100, 0, 0, 0, F_LOOP, {gi(SET_REG, 0, 0, 0, 0), g0(LOOP_START, 0), gd(TONE, tB, 12), gi(INC_REG, 0, 0, 0, 0), gi(TEST_REG, 0, 0, 4, 0), g0(LOOP_END, 0), g0(STOP, 5)}};
        s[S_REGS] = {100, 0, 0, 0, 0, {gi(SET_REG, 1, 5, 0, 0), gi(ADD_REG, 3, 1, 0, 0), gi(DEC_REG, 1, 0, 0, 0), gi(COPY_REG, 1, 2, 0, 0), gi(SET_REG_RAND, 3, 2, 9, 0), gi(SET_REG, -1, 7, 0, 0),
                                       gi(INC_REG, -1, 0, 0, 0), gi(COPY_REG, -1, 0, 0, 0), gi(ADD_REG, 120, -2, 0, 0), gi(ADD_REG, -120, -2, 0, 0), gi(TEST_REG, 1, 1, 8, 0), gd(TONE, tRegVol, 6), gi(TEST_REG, 2, 2, 9, 0),
                                       gd(TONE, tReg2, 6), gi(TEST_REG, 0, 0, 1, 0), g0(NUL, 3), gi(SET_REG, 0, 127, 0, 0), gi(INC_REG, 0, 0, 0, 0), gi(SET_REG, 2, -128, 0, 0), gi(DEC_REG, 2, 0, 0, 0), g0(STOP, 20)}};
        s[S_TONE_REGS] = {100, 0, 0, 0, 0, {gi(SET_REG, 0, 90, 0, 0), gi(SET_REG, 1, 60, 0, 0), gi(SET_REG, -1, 70, 0, 0), gi(SET_REG, -2, 30, 0, 0), gd(TONE, tRegVol, 8), gd(TONE, tRandVol, 8),
                                            gd(TONE, tGlobVol, 8), gd(TONE, tReg2, 8), g0(STOP, 20)}};
        s[S_RAND] = {100, 0, 0, 0, 0, {gi(RAND_PLAY, 3, 1, 0, 0), gd(TONE, tA, 3), gd(TONE, tB, 3), gd(TONE, tC, 3), gi(RAND_DELAY, 0, 0, 0, 0), gi(RAND_PB, 20, 0, 0, 0), gi(PB, 30, 0, 0, 5), gi(PB, -30, 0, 0, 5),
                                       gi(ADD_PB, 20, 0, 0, 5), gi(ADD_PB, -20, 0, 0, 5), gi(RAND_PLAY, 2, 2, 0, 0), gd(TONE, tA, 2), gd(TONE, tB, 2), gd(TONE, tC, 2), gd(TONE, tB, 2), g0(STOP, 50)}};
        s[S_CYCLE] = {100, 0, 0, 0, F_LOOP, {g0(LOOP_START, 0), gi(PLAY_CYCLE, 3, 1, 0, 6), gd(TONE, tB, 10), gd(TONE, tC, 10), gd(TONE, tB, 10), g0(LOOP_END, 0)}};
        s[S_KEYOFF] = {100, 0, 0, 0, 0, {gd(TONE, tA, 20), g0(KEY_OFF, 30), gd(TONE, tB, 20), g0(KILL, 10), gd(TONE, tB, 5), g0(WAIT_VOICES, 0), g0(STOP, 3)}};
        s[S_WAITV] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), g0(WAIT_VOICES, 0), gd(TONE, tB, 4), g0(WAIT_VOICES, 0), g0(STOP, 2)}};
        s[S_ONSTOP] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(ON_STOP, 0), g0(KEY_OFF, 0), gd(TONE, tB, 8), g0(STOP, 3)}};   // (a WAIT_VOICES after the marker would never end: the stop runs the grains without the tick)
        s[S_PARENT] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), gd(STARTCHILD, b.child(100, 0, S_CHILD), 25), gd(STARTCHILD, b.child(-1, -2, S_HOLD), 20), gd(STOPCHILD, b.child(0, 0, S_CHILD), 40), g0(STOP, 40)}};
        s[S_CHILD] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_PARENT_NAME] = {100, 0, 0, 0, 0, {gd(STARTCHILD, b.child(90, 45, -1, "child_a"), 30), gd(STARTCHILD, b.child(-5, -5, -1, "child_b"), 20), gd(STOPCHILD, b.child(0, 0, -1, "child_a"), 40),
                                              gd(STARTCHILD, b.child(80, 0, -1, "missing"), 10), gd(STOPCHILD, b.child(0, 0, -1, "missing"), 10), g0(STOP, 40)}};
        s[S_CHILD_NAME] = {100, 0, 0, 0, 0, {gd(TONE, tC, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_BRANCH] = {100, 0, 0, 0, 0, {gd(TONE, tB, 10), gd(BRANCH, b.child(0, 0, S_BRANCH_TARGET), 5), gd(TONE, tC, 5), g0(STOP, 5)}};
        s[S_BRANCH_TARGET] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), g0(STOP, 30)}};
        s[S_BRANCH_NAME] = {100, 0, 0, 0, 0, {gd(TONE, tB, 10), gd(BRANCH, b.child(0, 0, -1, "child_b"), 5), gd(TONE, tC, 5), g0(STOP, 5)}};
        s[S_NOISE] = {100, 0, 0, 0, 0, {gd(TONE, tNoise, 10), gi(PB, 40, 0, 0, 10), gi(ADD_PB, 20, 0, 0, 10), gi(ADD_PB, -60, 0, 0, 10), g0(STOP, 30)}};
        s[S_EFFECT_MIX] = {100, 3, 0, 0, 0, {gd(TONE, tFx, 0), gd(TONE, tNoDirect, 5), g0(STOP, 40)}};
        s[S_SCALED] = {100, 0, 0, 0, 0, {gd(TONE, tScale1, 0), gd(TONE, tScale2, 0), gd(TONE, tScale3, 0), g0(STOP, 40)}};
        s[S_COLLAPSE] = {100, 0, 90, 0, F_COLLAPSE_PAN, {gd(TONE, tB, 0), gd(TONE, tC, 0), g0(STOP, 60)}};
        s[S_LIMIT_LOW] = {100, 0, 0, 2, F_LIMITED | F_LOWEST, {gd(TONE, tA, 0), g0(STOP, 80)}};
        s[S_LIMIT_OLD] = {100, 0, 0, 2, F_LIMITED | F_OLDEST, {gd(TONE, tA, 0), g0(STOP, 80)}};
        s[S_LIMIT_REFUSE] = {100, 0, 0, 1, F_LIMITED, {gd(TONE, tA, 0), g0(STOP, 80)}};
        s[S_STOP_OTHERS] = {100, 0, 0, 0, F_STOP_OTHERS, {gd(TONE, tA, 0), g0(STOP, 80)}};
        s[S_ERR_LOOPEND] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), g0(LOOP_END, 0), g0(STOP, 3)}};
        s[S_ERR_LOOPCONT] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), g0(LOOP_CONTINUE, 0), g0(STOP, 3)}};
        s[S_ERR_GOTO] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), gi(GOTO_MARKER, 9, 0, 0, 0), g0(STOP, 3)}};
        s[S_ERR_RGOTO] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), gi(GOTO_RANDOM_MARKER, 4, 6, 0, 0), g0(STOP, 3)}};
        s[S_ERR_CYCLE] = {100, 0, 0, 0, 0, {gi(PLAY_CYCLE, 2, 3, 0, 0), gi(PLAY_CYCLE, 2, 1, 0, 0), gd(TONE, tB, 3), gd(TONE, tB, 3), gd(TONE, tB, 3), g0(STOP, 3)}};
        s[S_ERR_RANDPLAY] = {100, 0, 0, 0, 0, {gi(RAND_PLAY, 2, 3, 0, 0), gi(RAND_PLAY, 2, 1, 0, 0), gd(TONE, tB, 3), gd(TONE, tB, 3), gd(TONE, tB, 3), g0(STOP, 3)}};
        s[S_ERR_UNKNOWN] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), g0(UNKNOWN, 0), g0(STOP, 3)}};
        s[S_MARKERS] = {100, 0, 0, 0, 0, {gi(SET_REG, 0, 0, 0, 0), gi(MARKER, 3, 0, 0, 0), gi(INC_REG, 0, 0, 0, 0), gd(TONE, tB, 8), gi(TEST_REG, 0, 0, 3, 0), gi(GOTO_MARKER, 3, 0, 0, 0),
                                         gi(SET_REG, 1, 0, 0, 0), gi(MARKER, 5, 0, 0, 0), gi(INC_REG, 1, 0, 0, 0), gi(TEST_REG, 1, 0, 2, 0), gi(GOTO_RANDOM_MARKER, 5, 5, 0, 0), g0(STOP, 3)}};
        s[S_LOOPCONT] = {100, 0, 0, 0, 0, {g0(LOOP_START, 0), gd(TONE, tB, 5), g0(LOOP_CONTINUE, 0), gd(TONE, tC, 5), gi(INC_REG, 3, 0, 0, 0), g0(LOOP_END, 0), g0(STOP, 3)}};
        s[S_HOLD] = {100, 0, 0, 0, 0, {g0(NUL, 400), g0(STOP, 0)}};   // a handler with no voice, for the 64-handler limit
        s[S_LONG] = {100, 0, 0, 0, F_LOOP, {gd(TONE, tLong, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_GROUP1] = {100, 1, 0, 0, 0, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_GROUP2] = {100, 2, 0, 0, 0, {gd(TONE, tB, 0), gd(TONE, tC, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_EMPTY] = {100, 0, 0, 0, 0, {}};
        s[S_FIRST_DELAY] = {100, 0, 0, 0, 0, {gd(TONE, tB, 12), g0(STOP, 10)}};
        s[S_PLUGIN] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), g0(STOP, 3)}};   // the PLUGIN_MESSAGE grain calls the extern registry: not translated, not used
        // sounds added for the paths the first set leaves: a child that ends by itself (the parent forgets it; a parent with nothing else ends with it), a parent
        // whose volume and pitch are changed while it has a child, a branch to a sound with an instance limit and to a name that is not there, an on-stop marker in
        // the normal flow, an LFO of shape 0, a saturated pitch bend, children whose volume and pan are global registers, a RAND_PLAY inside a skip
        s[S_CHILD_SHORT] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0)}};
        s[S_PARENT_SHORT] = {100, 0, 0, 0, 0, {gd(TONE, tA, 0), gd(STARTCHILD, b.child(100, 0, S_CHILD_SHORT), 5), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_PARENT_ENDS] = {100, 0, 0, 0, 0, {gd(STARTCHILD, b.child(100, 0, S_CHILD_SHORT), 0)}};
        s[S_PARENT_VOL] = {100, 0, 0, 0, F_LOOP, {gd(TONE, tA, 0), gd(STARTCHILD, b.child(100, 0, S_CHILD), 3), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        s[S_BRANCH_LIM] = {100, 0, 0, 0, 0, {gd(TONE, tB, 2), gd(BRANCH, b.child(0, 0, S_BRANCH_LIM_TARGET), 5), g0(STOP, 5)}};
        s[S_BRANCH_LIM_TARGET] = {100, 0, 0, 1, F_LIMITED | F_LOWEST, {gd(TONE, tA, 0), g0(STOP, 60)}};
        s[S_BRANCH_MISSING] = {100, 0, 0, 0, 0, {gd(TONE, tB, 2), gd(BRANCH, b.child(0, 0, -1, "nowhere"), 5), gd(TONE, tC, 5), g0(STOP, 5)}};
        s[S_ONSTOP_NORMAL] = {100, 0, 0, 0, 0, {gd(TONE, tB, 3), g0(ON_STOP, 3), gd(TONE, tC, 5), g0(STOP, 2)}};
        s[S_LFO_ZERO] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 1, 0, 0, 0, 0x200, 0, 0, 0x400000), 0), gd(TONE, tA, 0), g0(STOP, 40)}};
        s[S_PB_SAT] = {100, 0, 0, 0, 0, {gd(LFO, b.lfo(0, 4, 0, 1, 0, 0x400, 0, 0, 0x300000), 0), gd(TONE, tA, 0), g0(STOP, 100)}};
        s[S_CHILD_REGS] = {100, 0, 0, 0, 0, {gi(SET_REG, -1, 70, 0, 0), gi(SET_REG, -2, 40, 0, 0), gd(STARTCHILD, b.child(-6, -7, S_CHILD_SHORT), 3), gd(STARTCHILD, b.child(-1, -5, S_CHILD_SHORT), 3), g0(STOP, 20)}};
        s[S_RAND_ERR2] = {100, 0, 0, 0, 0, {gi(RAND_PLAY, 1, 3, 5, 0), gi(RAND_PLAY, 2, 1, 0, 0), g0(NUL, 0), g0(NUL, 0), g0(STOP, 3)}};
        b.names = {{"child_a", S_CHILD}, {"child_b", S_CHILD_NAME}, {"zz_first_in_bucket", S_LONG}, {"a_x", S_PLAIN}, {"bb", S_PLAIN}};
        return b;
    }

    // A second bank for the unload: three sounds that sound until stopped, a looping flag on one.
    Bank makeSecond()
    {
        Bank b;
        samples(b);
        const uint32_t tA = b.tone(40, 127, 60, 0, 0, 0, b.looping), tB = b.tone(30, 100, 64, 0, 90, 0, b.oneShot);
        b.sounds.resize(4);
        b.sounds[0] = {100, 0, 0, 0, F_LOOP, {gd(TONE, tA, 0), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        b.sounds[1] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), g0(NUL, 300), g0(STOP, 0)}};
        b.sounds[2] = {100, 1, 0, 0, 0, {gd(TONE, tA, 0), gd(TONE, tB, 10), g0(WAIT_VOICES, 0), g0(STOP, 0)}};
        b.sounds[3] = {100, 0, 0, 0, 0, {gd(TONE, tB, 0), g0(STOP, 20)}};
        return b;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: ga2d_snd_engine_synth <out dir>\n"); return 2; }
    const std::string dir = argv[1];
    Stream s;
    auto main = makeMain();
    auto second = makeSecond();
    const auto mainFile = buildFile(main, 0x1111);
    const auto secondFile = buildFile(second, 0x2222);

    s.direct(0, {0x00801800, 0});
    s.batch({{70, {0x3, 0}}}, 3000000);                        // two voices of the first core are hard-locked
    s.direct(45, {0x5010, 0x20180});
    s.direct(45, {0x1c0000, 0x40000});
    const uint32_t b1 = s.load(0x1000000, mainFile);
    s.direct(5, {});
    s.wait(8);

    // phase 1: the simple sounds one after the other, each polled while it runs (a SOUNDISSTILLPLAYING of the handle every few ticks)
    const auto poll = [&](uint32_t h, int n, uint32_t ticks) { for (int k = 0; k < n; ++k) { s.batch({{21, {h}}, {39, {0}}, {39, {1}}}, uint64_t(ticks) * kTick + 31000u * uint32_t(k % 3)); } };
    for (uint32_t snd : {uint32_t(S_PLAIN), uint32_t(S_NULLS), uint32_t(S_LFO_VOL), uint32_t(S_LFO_PAN), uint32_t(S_LFO_PM), uint32_t(S_LFO_PB), uint32_t(S_LFO_RAND), uint32_t(S_LFO_CHAIN),
                         uint32_t(S_LFO_OFF), uint32_t(S_LOOP), uint32_t(S_REGS), uint32_t(S_TONE_REGS), uint32_t(S_RAND), uint32_t(S_KEYOFF), uint32_t(S_WAITV), uint32_t(S_NOISE),
                         uint32_t(S_EFFECT_MIX), uint32_t(S_SCALED), uint32_t(S_COLLAPSE), uint32_t(S_MARKERS), uint32_t(S_LOOPCONT), uint32_t(S_BRANCH), uint32_t(S_BRANCH_NAME),
                         uint32_t(S_PARENT), uint32_t(S_PARENT_NAME), uint32_t(S_FIRST_DELAY)})
    {
        const uint32_t h = s.play(b1, snd, 1024, 0xffffffffu, 0, 0, 5 * kTick + 40000u);
        poll(h, 14, 12);
    }
    // the error exits: each sound ends with an error line
    for (uint32_t snd : {uint32_t(S_ERR_LOOPEND), uint32_t(S_ERR_LOOPCONT), uint32_t(S_ERR_GOTO), uint32_t(S_ERR_RGOTO), uint32_t(S_ERR_CYCLE), uint32_t(S_ERR_RANDPLAY), uint32_t(S_ERR_UNKNOWN), uint32_t(S_EMPTY)})
    {
        const uint32_t h = s.play(b1, snd, 1024, 0xffffffffu, 0, 0, 4 * kTick + 55000u);
        poll(h, 3, 10);
    }
    s.wait(30);

    // phase 2: the looping sounds, stopped by command (an on-stop marker, a looping cycle, a child that has to be stopped with its parent, the long sound)
    {
        const uint32_t h1 = s.play(b1, S_ONSTOP, 1024, 0xffffffffu, 0, 0, 20 * kTick);
        const uint32_t h2 = s.play(b1, S_CYCLE, 700, 90, 0, 0, 3 * kTick + 20000u);
        const uint32_t h3 = s.play(b1, S_LONG, 1024, 0xffffffffu, 0, 0, 3 * kTick + 70000u);
        const uint32_t h4 = s.play(b1, S_PARENT, 1024, 0xffffffffu, 0, 0, 5 * kTick);
        s.batch({{21, {h1}}, {21, {h2}}, {21, {h3}}, {21, {h4}}, {22, {b1, S_CYCLE}}, {22, {b1, S_PLAIN}}}, 40 * kTick);
        s.batch({{17, {h1}}, {39, {0}}}, 14 * kTick + 33000u);    // the on-stop grains run: key off, a release tone, wait for the voices
        s.batch({{17, {h4}}, {39, {0}}}, 6 * kTick + 13000u);     // the parent with children: they are stopped with it
        s.batch({{17, {h2}}, {17, {h3}}, {39, {0}}}, 20 * kTick);
        poll(h1, 2, 6);
    }

    // phase 3: instance limits: four plays of each limited sound at different volumes, the stop-others sound, refusal
    for (uint32_t snd : {uint32_t(S_LIMIT_LOW), uint32_t(S_LIMIT_OLD), uint32_t(S_LIMIT_REFUSE), uint32_t(S_STOP_OTHERS)})
    {
        for (uint32_t vol : {800u, 400u, 1000u, 200u}) s.play(b1, snd, vol, 0xffffffffu, 0, 0, 3 * kTick + 22000u);
        s.wait(10);
        s.batch({{20, {}}}, 8 * kTick);
        s.wait(6);
    }

    // phase 4: SETSOUNDPARAMS (every bit, alone and together, also while paused), the volume and pitch commands, the registers, the fades
    {
        const uint32_t h1 = s.play(b1, S_LONG, 1024, 0xffffffffu, 0, 0, 4 * kTick);
        const uint32_t h2 = s.play(b1, S_COLLAPSE, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        const uint32_t h3 = s.play(b1, S_SCALED, 900, 30, 0, 0, 3 * kTick);
        const uint32_t h4 = s.play(b1, S_LFO_VOL, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        for (uint32_t h : {h1, h2, h3, h4})
        {
            s.batch({{29, {h, 1, 512, 0, 0, 0}}, {39, {0}}}, 2 * kTick + 11000u);
            s.batch({{29, {h, 2, 0, 180, 0, 0}}, {39, {0}}}, 2 * kTick + 21000u);
            s.batch({{29, {h, 4, 0, 270, 0, 0}}, {39, {0}}}, 20 * kTick + 5000u);
            s.batch({{29, {h, 8, 0, 0, 0x300, 0}}, {39, {0}}}, 2 * kTick + 31000u);
            s.batch({{29, {h, 0x10, 0, 0, 0, 0xfa00}}, {39, {0}}}, 2 * kTick + 41000u);
            s.batch({{29, {h, 0x1f, 700, 90, uint32_t(-0x200) & 0xffffu, 0x2000}}, {39, {0}}}, 2 * kTick + 51000u);   // volume, pan and auto-pan together: auto-pan wins
            s.batch({{29, {h, 0x1b, 300, 45, 0x100, 0x100}}, {39, {0}}}, 2 * kTick + 61000u);
        }
        s.batch({{15, {h1}}, {15, {h2}}, {39, {0}}}, 2 * kTick + 3000u);                                   // pause two
        s.batch({{29, {h1, 0x1b, 200, 270, 0x80, 0x40}}, {29, {h2, 1, 100, 0, 0, 0}}, {39, {0}}}, 2 * kTick + 7000u);   // changes while paused
        s.batch({{16, {h1}}, {16, {h2}}, {39, {0}}}, 2 * kTick + 9000u);                                   // continue them
        s.batch({{23, {h1, 600, 100}}, {23, {h2, 0xfffffe00u, 0xfffffffeu}}, {27, {h3, 0x4000}}, {28, {h3, 0xfe00}}, {39, {0}}}, 2 * kTick + 11000u);
        s.batch({{63, {h1, 0, 17}}, {63, {h1, 3, 0xffffff9cu}}, {63, {h1, 9, 1}}, {62, {h1, 0}}, {62, {h1, 3}}, {62, {h1, 7}}, {39, {0}}}, 2 * kTick + 13000u);
        // fades: to a level in 60 ticks, re-aimed (mode 3), a fast one, to stop
        s.batch({{30, {h1, 300, 60, 0}}, {30, {h3, 0, 20, 0}}, {39, {0}}}, 5 * kTick + 3000u);
        s.batch({{30, {h1, 800, 40, 3}}, {30, {h3, 500, 3, 0}}, {39, {0}}}, 20 * kTick + 3000u);
        s.batch({{30, {h1, 0xfffcu, 30, 0}}, {30, {h3, 0xfffcu, 0, 0}}, {39, {0}}}, 10 * kTick);
        // auto-pan: whole circle, short way, long way, reaimed, with a time of 0
        s.batch({{31, {h2, 200, 0, 40, 0}}, {31, {h4, 300, 1, 30, 3}}, {39, {0}}}, 5 * kTick + 3000u);
        s.batch({{31, {h2, 100, 1, 40, 4}}, {31, {h4, 20, 0xffffffffu, 30, 0}}, {39, {0}}}, 8 * kTick + 3000u);
        s.batch({{31, {h4, 180, 0, 50, 3}}, {31, {h2, 100, 0, 0, 0}}, {39, {0}}}, 12 * kTick + 3000u);
        s.batch({{20, {}}, {39, {0}}}, 20 * kTick);
    }

    // phase 5: volume groups, ducking, playback modes and pan tables; pause / continue by group; stop by group
    {
        s.batch({{6, {1, 512}}, {6, {2, 300}}, {6, {0, 900}}}, 3 * kTick);
        s.batch({{65, {0, 1, 0x4, 0x4000, 0x6000, 0x3000, 0x10000}}, {65, {1, 0xffffffffu}}}, 3 * kTick);   // group 1 ducks group 2
        const uint32_t h1 = s.play(b1, S_GROUP2, 1024, 0xffffffffu, 0, 0, 20 * kTick);
        const uint32_t h2 = s.play(b1, S_GROUP1, 1024, 0xffffffffu, 0, 0, 40 * kTick);   // the ducker engages (the next fourth tick) and the group 2 volumes fall
        s.wait(30);
        s.batch({{17, {h2}}, {39, {0}}}, 60 * kTick);                                  // and releases
        for (uint32_t mode : {0u, 1u, 2u})
        {
            s.batch({{8, {mode}}}, 2 * kTick);
            for (uint32_t table : {0u, 1u})
            {
                s.batch({{55, {table}}}, kTick);
                s.play(b1, S_PLAIN, 1024, 20, 0, 0, 2 * kTick);
                s.play(b1, S_PLAIN, 1024, 140, 0, 0, 2 * kTick);
                s.play(b1, S_PLAIN, 1024, 200, 0, 0, 2 * kTick);
                s.play(b1, S_PLAIN, 1024, 300, 0, 0, 2 * kTick);
                s.play(b1, S_COLLAPSE, 400, 340, 0, 0, 2 * kTick);
                s.wait(50);
            }
        }
        s.batch({{8, {2}}, {55, {0}}}, kTick);
        s.batch({{18, {1u << 2}}, {39, {0}}}, 10 * kTick);
        s.batch({{19, {1u << 2}}, {39, {0}}}, 10 * kTick);
        s.batch({{66, {1u << 2}}, {39, {0}}}, 10 * kTick);
        s.batch({{17, {h1}}, {20, {}}, {65, {0, 0xffffffffu}}, {6, {1, 1024}}, {6, {2, 1024}}, {6, {0, 1024}}}, 20 * kTick);
        s.wait(40);
    }

    // phase 6: more sounds than handlers (64), then everything stopped; sounds on a second bank, unloaded while they play
    {
        std::vector<Cmd> burst;
        for (int k = 0; k < 14; ++k) burst.push_back({13, {b1, uint32_t(S_HOLD), 1024, 0xffffffffu, 0, 0}});
        for (int round = 0; round < 6; ++round)
        {
            std::vector<uint8_t> reply;
            put32(reply, 0xffffffffu);
            for (int k = 0; k < 14; ++k) put32(reply, s.nextHandle());
            put32(reply, 0xffffffffu);
            s.batch(burst, 20000, std::move(reply));
        }
        s.wait(10);
        s.batch({{20, {}}}, 3 * kTick);
        s.wait(20);
        const uint32_t b2 = s.load(0x1100000, secondFile);
        s.direct(5, {});
        const uint32_t h1 = s.play(b2, 0, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.play(b2, 1, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.play(b2, 2, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.play(b2, 3, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.batch({{21, {h1}}, {22, {b2, 0}}, {39, {0}}}, 10 * kTick);
        s.batch({{4, {b2}}, {39, {0}}, {39, {1}}}, 10 * kTick);                         // unload while the sounds play
        s.batch({{21, {h1}}, {39, {0}}, {39, {1}}}, 10 * kTick);
        s.play(b1, S_PLAIN, 1024, 0xffffffffu, 0, 0, 3 * kTick);                        // after the unload, on the first bank
        s.wait(60);
    }

    // phase 7: the paths of the second set of sounds; sign-keeping volumes in the surround mode; both effects on one sound; the volume of a parent with a child
    {
        s.batch({{8, {0}}, {55, {1}}}, 3 * kTick);
        for (uint32_t pan : {200u, 250u, 330u, 120u})
        {
            const uint32_t h = s.play(b1, S_LONG, 1024, pan, 0, 0, 3 * kTick);
            for (uint32_t k = 0; k < 4; ++k)
                s.batch({{29, {h, 3, 600u - 120u * k, (pan + 90u * k) % 360u, 0, 0}}, {23, {h, 300u + 100u * k, 0xffffffffu}}}, 2 * kTick + 5000u * k);
            s.batch({{17, {h}}}, 3 * kTick);
        }
        s.batch({{8, {2}}, {55, {0}}}, 3 * kTick);
        const uint32_t pv = s.play(b1, S_PARENT_VOL, 1024, 0xffffffffu, 0, 0, 6 * kTick);
        s.batch({{29, {pv, 1, 500, 0, 0, 0}}, {39, {0}}}, 2 * kTick);
        s.batch({{29, {pv, 8, 0, 0, 0x100, 0}}, {39, {0}}}, 2 * kTick);
        s.batch({{29, {pv, 0x10, 0, 0, 0, 0x7fff}}, {39, {0}}}, 2 * kTick);
        s.batch({{29, {pv, 0x10, 0, 0, 0, 0x8000}}, {39, {0}}}, 2 * kTick);
        s.batch({{17, {pv}}}, 4 * kTick);
        const uint32_t ps = s.play(b1, S_PARENT_SHORT, 1024, 0xffffffffu, 0, 0, 40 * kTick);
        s.play(b1, S_PARENT_ENDS, 1024, 0xffffffffu, 0, 0, 40 * kTick);
        s.batch({{17, {ps}}, {39, {0}}}, 10 * kTick);
        const uint32_t both = s.play(b1, S_LONG, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.batch({{30, {both, 100, 80, 0}}, {31, {both, 250, 0, 20, 0}}, {39, {0}}}, 10 * kTick);   // two effects on one handler: the shorter ends first (not the head of the chain)
        s.batch({{39, {0}}}, 30 * kTick);
        s.batch({{17, {both}}}, 3 * kTick);
        // a branch to a sound with an instance limit (the second branch stops the first), to a name that is not there, an on-stop marker in the normal flow, an LFO of
        // shape 0, a bend that saturates, children by global registers, a RAND_PLAY inside a skip; the sound that sits on an LFO while another LFO is removed
        for (uint32_t snd : {uint32_t(S_BRANCH_LIM), uint32_t(S_BRANCH_LIM), uint32_t(S_BRANCH_MISSING), uint32_t(S_ONSTOP_NORMAL), uint32_t(S_LFO_ZERO), uint32_t(S_CHILD_REGS), uint32_t(S_RAND_ERR2)})
            s.play(b1, snd, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.wait(80);
        const uint32_t sat = s.play(b1, S_PB_SAT, 1024, 0xffffffffu, 0, 0x7fff, 3 * kTick);
        const uint32_t lv = s.play(b1, S_LFO_VOL, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.play(b1, S_LFO_OFF, 1024, 0xffffffffu, 0, 0, 3 * kTick);
        s.batch({{29, {lv, 8, 0, 0, 0x100, 0}}, {39, {0}}}, 40 * kTick);
        s.batch({{17, {sat}}, {17, {lv}}}, 6 * kTick);
        s.wait(60);
    }

    // phase 8: slow fades (a distance smaller than the time: one unit every few ticks), a fade to where the sound is, to now, re-aimed (mode 3) and re-aimed to its own destination,
    // for the volume and the pan; then the 64 basic effects used up (an effect that is on a handler when the handler ends is never given back) and the effects that find none left
    {
        const uint32_t h = s.play(b1, S_LONG, 1024, 100, 0, 0, 3 * kTick);
        s.batch({{30, {h, 1000, 100, 0}}, {31, {h, 110, 0, 40, 0}}, {39, {0}}}, 60 * kTick);
        s.batch({{30, {h, 700, 200, 0}}, {31, {h, 250, 1, 60, 0}}, {39, {0}}}, 20 * kTick);
        s.batch({{30, {h, 400, 100, 3}}, {31, {h, 100, 1, 60, 3}}, {39, {0}}}, 10 * kTick);
        s.batch({{30, {h, 400, 100, 3}}, {31, {h, 100, 1, 60, 3}}, {39, {0}}}, 4 * kTick);   // the destinations the effects already have
        s.batch({{30, {h, 400, 100, 0}}, {31, {h, 100, 0, 60, 0}}, {39, {0}}}, 4 * kTick);
        s.batch({{30, {h, 500, 0, 0}}, {31, {h, 300, 0, 0, 0}}, {30, {h, 500, 30, 0}}, {31, {h, 300, 0, 30, 0}}, {39, {0}}}, 4 * kTick);
        s.batch({{30, {h, 0xfffcu, 0, 0}}, {39, {0}}}, 10 * kTick);                             // a fade to stop with no time: stops now
        for (uint32_t k = 0; k < 70; ++k)
        {
            const uint32_t x = s.play(b1, S_LONG, 1024, 100, 0, 0, 3 * kTick);
            s.batch({{30, {x, 500, 200 + k, 0}}, {31, {x, 300 + k, 0, 200, 0}}, {17, {x}}, {39, {0}}}, 8 * kTick);
        }
        s.wait(30);
    }
    s.direct(5, {});
    return write(dir + "/engine.sndrpc", s) ? 0 : 2;
}
