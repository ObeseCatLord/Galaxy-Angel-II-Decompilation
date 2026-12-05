// Writes a SCREAM RPC stream (docs/snd/EVENTLOG.md section 1) made of synthetic banks (tests/snd/bank_builder.h, no game data) that
// exercises the bank-loading paths the recorded game streams never reach: name tables, user data, a bank without samples, a bank at a
// fixed sound-RAM place (taken twice), a three-chunk file, rejected banks (version 1, not a bank), a bank big enough for several
// transfer pieces, unloads in non-list order and reloads into the freed sound RAM.
//
//   ga2d_snd_bank_synth <out.sndrpc>
//
// Feed it to the reference harness with --bank-log and compare (tools/snd/replay_check.sh): the oracle is the real SCREAM.IRX running in
// the IOP emulator, so this verifies the translated paths that no recording covers against the module itself.
#include "bank_builder.h"

#include <cstdio>
#include <cstring>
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

    void put32(std::vector<uint8_t> &v, uint32_t x) { v.insert(v.end(), reinterpret_cast<uint8_t *>(&x), reinterpret_cast<uint8_t *>(&x) + 4); }
    void put64(std::vector<uint8_t> &v, uint64_t x) { v.insert(v.end(), reinterpret_cast<uint8_t *>(&x), reinterpret_cast<uint8_t *>(&x) + 8); }

    std::vector<uint8_t> encode(const Call &c)
    {
        std::vector<uint8_t> body;
        put64(body, c.begin);
        put64(body, c.end);
        put64(body, c.frame);
        for (uint32_t w : {c.sid, c.fno, c.mode, c.sendAddr, c.recvAddr, uint32_t(c.send.size()), c.recvSize, uint32_t(c.reply.size()),
                           uint32_t(c.reads.size()), 0u, 1u, 0u})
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

    struct Stream
    {
        std::vector<Call> calls;
        uint64_t t = 0;
        uint32_t nextPointer = 0x1e0000;
        void add(uint32_t sid, uint32_t fno, std::vector<uint8_t> send, uint32_t recvSize, std::vector<uint8_t> reply = {}, std::vector<Read> reads = {})
        {
            Call c{t, t + 1000, t / 614400, sid, fno, 1, 0x00800000, 0x00801000, recvSize, std::move(send), std::move(reply), std::move(reads)};
            calls.push_back(std::move(c));
            t += 3000000;
        }
        void command(uint32_t fno, std::vector<uint8_t> args) { add(0x123456, fno, std::move(args), 12); }
        void batch(uint16_t cmd, std::vector<uint8_t> args)
        {
            std::vector<uint8_t> send;
            put32(send, 1);
            send.push_back(uint8_t(cmd));
            send.push_back(uint8_t(cmd >> 8));
            send.push_back(uint8_t(args.size()));
            send.push_back(uint8_t(args.size() >> 8));
            send.insert(send.end(), args.begin(), args.end());
            add(0x123456, 50, std::move(send), 12);
        }
        // a bank load: the recorded reply is a distinct pointer (the harness maps it to the replayed one), 0 for a load that must fail
        uint32_t load(uint32_t eeAddress, const std::vector<uint8_t> &image, bool succeeds)
        {
            std::vector<uint8_t> send, reply;
            put32(send, eeAddress);
            const uint32_t pointer = succeeds ? nextPointer : 0;
            if (succeeds) nextPointer += 0x1000;
            put32(reply, pointer);
            add(0x123457, 59, send, 4, reply, {{eeAddress, image}});
            return pointer;
        }
        void unload(uint32_t pointer)
        {
            std::vector<uint8_t> a;
            put32(a, pointer);
            batch(4, a);
        }
        void resolve() { command(5, {}); }
    };
}

int main(int argc, char **argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: ga2d_snd_bank_synth <out.sndrpc>\n"); return 2; }
    Stream s;
    {   // INIT and the two marks the game makes
        std::vector<uint8_t> a;
        put32(a, 0x00801800);
        put32(a, 0);
        s.command(0, a);
        std::vector<uint8_t> m1, m2;
        put32(m1, 0x5010); put32(m1, 0x20180);
        put32(m2, 0x1c0000); put32(m2, 0x40000);
        s.command(45, m1);
        s.command(45, m2);
    }
    using namespace bankbuilder;
    const auto plain = build({.sounds = 4, .sampleBlocks = 200, .userData = true, .seed = 1});
    const auto named = build({.sounds = 3, .sampleBlocks = 150, .userData = true, .names = true, .seed = 2});
    const auto noSamples = build({.sounds = 2, .sampleBlocks = 0, .flags = 0x0, .seed = 3});
    const auto fixedPlace = build({.sounds = 2, .sampleBlocks = 96, .flags = 0x0, .fixedSramLoc = 0x1b0000, .seed = 4});
    const auto oldVersion = build({.sounds = 1, .sampleBlocks = 16, .version = 1, .seed = 5});
    const auto threeChunks = build({.sounds = 2, .sampleBlocks = 32, .numChunks = 3, .seed = 6});
    const auto big = build({.sounds = 8, .sampleBlocks = 90000, .seed = 7});   // 1.44 MB of samples: several pieces in the oracle
    const auto small = build({.sounds = 3, .sampleBlocks = 60, .seed = 8});
    std::vector<uint8_t> junk(512, 0x5a);

    const uint32_t p1 = s.load(0x1000000, plain.file, true);
    s.resolve();
    const uint32_t p5 = s.load(0x1700000, big.file, true);       // 1.44 MB: several transfer pieces in the oracle
    const uint32_t p2 = s.load(0x1100000, named.file, true);
    s.resolve();
    const uint32_t p3 = s.load(0x1200000, noSamples.file, true);
    const uint32_t p4 = s.load(0x1300000, fixedPlace.file, true);
    s.load(0x1400000, fixedPlace.file, false);     // the same fixed place again: refused
    s.load(0x1500000, oldVersion.file, false);     // rejected: SBlk version below 2
    s.load(0x1600000, junk, false);                // not a bank
    s.resolve();
    const uint32_t p6 = s.load(0x1900000, threeChunks.file, true);
    s.unload(p2);                                  // from the middle of the list
    s.resolve();
    const uint32_t p7 = s.load(0x1a00000, small.file, true);   // into the sound RAM p2 gave back
    s.unload(p1);                                  // the head
    s.unload(p4);                                  // the fixed place goes back
    s.resolve();
    const uint32_t p8 = s.load(0x1b00000, fixedPlace.file, true);   // and can be taken again
    s.unload(p3);                                  // no samples: nothing to free
    s.unload(p5);                                  // the big one
    s.unload(0x1fff00);                            // a pointer that was never returned: error 22
    s.unload(p7);
    s.unload(p8);
    s.resolve();
    (void)p6;

    std::FILE *f = std::fopen(argv[1], "wb");
    if (!f) { std::fprintf(stderr, "cannot write %s\n", argv[1]); return 2; }
    std::fwrite("GA2SRPC1", 1, 8, f);
    const uint32_t header[2] = {1, 0};
    std::fwrite(header, 4, 2, f);
    for (const Call &c : s.calls)
    {
        const auto bytes = encode(c);
        std::fwrite(bytes.data(), 1, bytes.size(), f);
    }
    std::fclose(f);
    std::printf("%zu calls\n", s.calls.size());
    return 0;
}
