// Writes a SCREAM RPC stream (docs/snd/EVENTLOG.md section 1) of synthetic sounds (no game data) that drives the real driver's voice allocator and sound
// tick through the paths the recorded game streams never reach (task A4b): voice stealing by priority and age (more simultaneous sounds than free voices),
// a request that loses against all voices, noise voices, tones that go to the effect mix and tones that do not go to the dry mix, pause and continue of
// playing sounds, stopping one sound, all sounds and a group, sounds that run to their end, hard-locked voices on the second core, and a long run of
// plays at a cadence that is not a multiple of the tick period, so that some commands land on a tick.
//
//   ga2d_snd_voice_synth <out dir>      writes voices.sndrpc
//
// Feed it to the reference harness with --a4b-trace (tools/snd/a4b_check.sh): the oracle is the real SCREAM.IRX in the IOP emulator.
// (The stream writer below is command_synth.cpp's, repeated: both tools are one file each.)
#include "bank_builder.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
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

    struct Stream
    {
        std::vector<Call> calls;
        uint64_t t = 0;
        uint32_t nextPointer = 0x1e0000;
        uint32_t plays = 0;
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
        // PLAYSOUNDs of one call; the recorded replies are made up (one distinct handle each): the harness maps them to the handles the module returned
        std::vector<uint32_t> play(uint32_t bank, const std::vector<std::pair<uint32_t, uint32_t>> &soundAndVolume, uint64_t gap)
        {
            std::vector<Cmd> cmds;
            std::vector<uint8_t> reply;
            std::vector<uint32_t> handles;
            put32(reply, 0xffffffffu);
            for (const auto &[sound, volume] : soundAndVolume)
            {
                cmds.push_back({13, {bank, sound, volume, 0, 0, 0}});
                const uint32_t handle = 0x85000000u | ((++plays & 0xff) << 16) | 0x100u | (plays >> 8);
                put32(reply, handle);
                handles.push_back(handle);
            }
            put32(reply, 0xffffffffu);
            batch(cmds, gap, std::move(reply));
            return handles;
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

    // the bank: 48 sounds on long samples (they end by themselves late in the run), tones of four kinds by index mod 4:
    //   0: plain, low priority   1: effect mix (flag 1), medium   2: noise generator (flag 8)   3: effect mix and no direct mix (flags 0x11), high
    std::vector<uint8_t> makeBank()
    {
        auto bank = bankbuilder::build({.sounds = 48, .sampleBlocks = 24000, .seed = 33});
        std::vector<uint8_t> file = bank.file;
        const uint32_t base = bank.chunk0Offset;
        const uint8_t priority[4] = {10, 60, 100, 120};
        const uint16_t flags[4] = {0, 0x1, 0x8, 0x11};
        for (int i = 0; i < 48; ++i)
        {
            const int kind = i % 4;
            file[base + bank.toneOffsets[size_t(i)] + 0] = priority[kind];
            std::memcpy(&file[base + bank.toneOffsets[size_t(i)] + 0xe], &flags[kind], 2);
            file[base + bank.soundTableOffset + 12u * uint32_t(i) + 1] = uint8_t(kind == 3 ? 5 : (kind == 2 ? 2 : 0));   // SFX.VolGroup
        }
        return file;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: ga2d_snd_voice_synth <out dir>\n"); return 2; }
    const std::string dir = argv[1];
    Stream s;
    s.direct(0, {0x00801800, 0});
    s.batch({{70, {0x3f, 0}}}, 3000000);
    s.direct(45, {0x5010, 0x20180});
    s.direct(45, {0x1c0000, 0x40000});
    const uint32_t b1 = s.load(0x1000000, makeBank());
    s.direct(5, {});
    s.batch({{39, {0}}, {39, {1}}}, 400000);

    // phase 1: sixty sounds at once, volumes (and so priorities) up and down: the free voices run out and the lowest priority and the oldest are taken, a
    // request below every voice's priority loses
    std::vector<uint32_t> handles;
    for (int burst = 0; burst < 5; ++burst)
    {
        std::vector<std::pair<uint32_t, uint32_t>> plays;
        for (int k = 0; k < 14; ++k) plays.emplace_back(uint32_t((burst * 14 + k) % 48), 100u + 60u * uint32_t((burst * 14 + k) % 17));
        const auto h = s.play(b1, plays, 80000);
        handles.insert(handles.end(), h.begin(), h.end());
        s.batch({{39, {0}}, {39, {1}}}, 120000);
    }
    s.batch({{39, {0}}, {39, {1}}}, 400000);

    // phase 2: stop some sounds, pause and continue others, stop one group
    for (int k = 0; k < 12; ++k) s.batch({{17, {handles[size_t(4 + 3 * k)]}}, {39, {0}}}, 100000);
    s.batch({{15, {handles[60]}}, {15, {handles[61]}}, {39, {0}}}, 300000);
    s.batch({{39, {0}}, {39, {1}}}, 400000);
    s.batch({{16, {handles[60]}}, {16, {handles[61]}}, {39, {0}}}, 300000);
    s.batch({{66, {1u << 3}}, {39, {0}}}, 300000);   // the group of sound 3, which has not played yet: nothing
    s.batch({{39, {0}}, {39, {1}}}, 400000);

    // phase 3: stop everything, wait for the key-offs and the voices' end
    s.batch({{20, {}}, {39, {0}}}, 100000);
    for (int k = 0; k < 40; ++k) s.batch({{39, {0}}, {39, {1}}}, 160000);

    // phase 4: the other kinds of tone: effect mix, noise, effect mix without the direct mix, then a group stop, and one sound that is left to end by itself
    {
        std::vector<std::pair<uint32_t, uint32_t>> plays = {{1u, 1024u}, {2u, 1024u}, {3u, 1024u}, {2u, 700u}, {3u, 600u}, {1u, 900u}, {2u, 1024u}, {0u, 300u}};
        const auto h = s.play(b1, plays, 200000);
        s.batch({{39, {0}}, {39, {1}}}, 400000);
        s.batch({{15, {h[1]}}, {15, {h[2]}}, {39, {0}}}, 300000);
        s.batch({{39, {0}}}, 400000);
        s.batch({{16, {h[1]}}, {16, {h[2]}}, {17, {h[4]}}, {39, {0}}}, 300000);
        s.batch({{66, {1u << 5}}, {39, {0}}}, 300000);   // group 5: sound 3's sounds
        s.batch({{66, {1u << 2}}, {39, {0}}}, 300000);   // group 2: sound 2's sounds
    }
    for (int k = 0; k < 40; ++k) s.batch({{39, {0}}, {39, {1}}}, 160000);
    s.batch({{20, {}}}, 100000);
    for (int k = 0; k < 20; ++k) s.batch({{39, {0}}, {39, {1}}}, 160000);

    // phase 5: more hard-locked voices (the second core's first two), then a long run of single plays at a cadence of 151,000 IOP cycles (the tick period is
    // 153,600): the commands drift across the tick boundaries; every 40 plays the sounds are stopped
    s.batch({{70, {0x3f, 0x3}}}, 300000);
    for (int k = 0; k < 330; ++k)
    {
        s.play(b1, {{uint32_t(k % 4), 600u + 37u * uint32_t(k % 11)}}, 151000);
        if (k % 40 == 39) s.batch({{20, {}}}, 151000);
    }
    s.batch({{39, {0}}, {39, {1}}}, 400000);
    for (int k = 0; k < 30; ++k) s.batch({{39, {0}}, {39, {1}}}, 160000);
    s.direct(5, {});
    return write(dir + "/voices.sndrpc", s) ? 0 : 2;
}
