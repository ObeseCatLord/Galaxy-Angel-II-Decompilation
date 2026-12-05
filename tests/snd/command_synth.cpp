// Writes SCREAM RPC streams (docs/snd/EVENTLOG.md section 1) of synthetic commands and banks (no game data) for the cases the recorded game streams never
// reach: the batch dispatcher with n = 0, n > 1, a command without a result between two with results and an entry size that is not a multiple of 4; the handle
// commands with nothing playing; the state commands at their edges (SETMASTERVOL 15, 16 and 20, a second HARDLOCKVOICES, SETPANMODE 9, SETPLAYBACKMODE 0x12345,
// a second INIT); STOPALLSOUNDS and STOPALLSOUNDSINGROUP when idle; the front of PLAYSOUND on a synthetic bank (bank 0, an index outside the bank, then one sound that
// really plays, its handle, SOUNDISSTILLPLAYING, SETSOUNDPARAMS, STOPSOUND); and one stream per INIT flag value (there is one INIT per module load).
//
//   ga2d_snd_command_synth <out dir>      writes commands.sndrpc and init-<flags>.sndrpc
//
// Feed each to the reference harness (tools/snd/replay_check.sh): the oracle is the real SCREAM.IRX in the IOP emulator, so this checks the translated
// dispatcher and handlers against the module itself where no recording does. Every batch has at most 14 commands (the harness's R lines carry 16 words).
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

    struct Cmd
    {
        int id;
        std::vector<uint32_t> words;
        int size = -1;   // declared size in bytes (default 4 * words)
    };

    struct Stream
    {
        std::vector<Call> calls;
        uint64_t t = 0;
        void add(uint32_t sid, uint32_t fno, std::vector<uint8_t> send, uint32_t recvSize, std::vector<uint8_t> reply = {}, std::vector<Read> reads = {}, uint64_t gap = 3000000)
        {
            calls.push_back(Call{t, t + 1000, t / 614400, sid, fno, 1, 0x00800000, 0x00801000, recvSize, std::move(send), std::move(reply), std::move(reads)});
            t += gap;
        }
        void direct(uint32_t fno, std::initializer_list<uint32_t> w)
        {
            std::vector<uint8_t> a;
            for (uint32_t x : w) put32(a, x);
            add(0x123456, fno, a, 12);
        }
        void batch(std::initializer_list<Cmd> cmds, std::vector<uint8_t> reply = {}, uint64_t gap = 3000000)
        {
            std::vector<uint8_t> b;
            put32(b, uint32_t(cmds.size()));
            for (const Cmd &c : cmds)
            {
                const int size = c.size >= 0 ? c.size : int(4 * c.words.size());
                put16(b, uint16_t(c.id));
                put16(b, uint16_t(size));
                std::vector<uint8_t> args;
                for (uint32_t w : c.words) put32(args, w);
                while (int(args.size()) < ((size + 3) & ~3)) args.push_back(0);
                b.insert(b.end(), args.begin(), args.end());
            }
            add(0x123456, 50, b, uint32_t(cmds.size()) * 4 + 8, std::move(reply), {}, gap);
        }
        uint32_t nextPointer = 0x1e0000;
        uint32_t load(uint32_t eeAddress, const std::vector<uint8_t> &image)
        {
            std::vector<uint8_t> send, reply;
            put32(send, eeAddress);
            const uint32_t pointer = nextPointer;
            nextPointer += 0x1000;
            put32(reply, pointer);
            add(0x123457, 59, send, 4, reply, {{eeAddress, image}});
            return pointer;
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

    std::vector<uint8_t> handleReply(uint32_t handle)
    {
        std::vector<uint8_t> r;
        put32(r, 0xffffffffu);
        put32(r, handle);
        put32(r, 0xffffffffu);
        return r;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: ga2d_snd_command_synth <out dir>\n"); return 2; }
    const std::string dir = argv[1];
    using namespace bankbuilder;

    // ---- one INIT per flag value, then a volume command ----
    for (const uint32_t flags : {0x4u, 0x8u, 0x10u, 0x18u, 0x1fu})
    {
        Stream s;
        s.direct(0, {0x00801800, flags});
        s.batch({{6, {2, 700}}});
        s.batch({{6, {16, 256}}});
        char name[64];
        std::snprintf(name, sizeof name, "/init-%02x.sndrpc", flags);
        if (!write(dir + name, s)) return 2;
    }

    // ---- the commands ----
    Stream s;
    s.direct(0, {0x00801800, 0});
    s.batch({{70, {0x3f, 0}}});
    s.direct(45, {0x5010, 0x20180});
    s.direct(45, {0x1c0000, 0x40000});

    // the dispatcher
    s.batch({});                                                                    // n = 0: {-1, -1}
    s.batch({{45, {0x100000, 0x1000}}, {8, {1}}, {45, {0x100000, 0x1000}}});        // a reply, no reply, a failing reply
    s.batch({{55, {1}, 6}, {6, {4, 700}}});                                         // an entry of 6 bytes
    s.batch({{6, {3, 793}}, {39, {0}}, {39, {1}}});                                 // no reply first
    s.batch({{39, {0}}, {6, {5, 100}}, {39, {1}}, {8, {2}}, {45, {0x110000, 0x400}}, {45, {0x110000, 0x400}}, {39, {0}}});   // a longer one
    s.direct(39, {1});                                                              // a direct call of a batchable command
    s.direct(6, {7, 500});                                                          // a direct call that returns nothing: the slot of the call before

    // handles with nothing playing
    s.batch({{21, {0xffffffffu}}, {21, {0x85ff0001}}, {21, {0}}, {21, {0x85030007}}});
    s.batch({{29, {0x85030006, 7, 1, 2, 3, 4}}, {17, {0x85030007}}, {15, {0x85030007}}, {16, {0x85030007}}});
    s.batch({{17, {0}}, {15, {0xffffffffu}}, {16, {0x85ff0001}}});
    s.batch({{20, {}}});                                                            // STOPALLSOUNDS, idle
    s.batch({{66, {5}}});                                                           // STOPALLSOUNDSINGROUP, idle
    s.batch({{20, {}}, {66, {0xffff}}, {39, {0}}});

    // state commands at their edges
    s.batch({{6, {15, 100}}});                                                      // refused (cause 83)
    s.batch({{6, {16, 512}}});                                                      // the main volume: two SPU registers
    s.batch({{6, {20, 300}}});                                                      // above 15: stored only
    s.batch({{6, {2, 5000}}, {6, {2, 0xffffffffu}}, {6, {3, 1024}}});               // clamps
    s.batch({{70, {0x80, 0x100001}}});
    s.batch({{39, {0}}, {39, {1}}});
    s.batch({{55, {9}}});
    s.batch({{55, {0}}, {8, {0x12345}}});
    s.direct(0, {0x00801800, 0});                                                   // a second INIT

    // banks and PLAYSOUND
    const auto bank = build({.sounds = 4, .sampleBlocks = 200, .userData = true, .seed = 21});
    const uint32_t b1 = s.load(0x1000000, bank.file);
    s.direct(5, {});
    s.batch({{22, {b1, 0}}, {22, {b1, 1}}, {22, {b1, 2}}, {22, {b1, 3}}});
    s.batch({{13, {0, 0, 1024, 0, 0, 0}}});                                         // bank 0
    s.batch({{13, {b1, 4, 1024, 0, 0, 0}}, {13, {b1, 0xffffffffu, 1024, 0, 0, 0}}});   // outside the bank
    s.batch({{13, {0xffffffffu, 9, 1024, 0, 0, 0}}});                               // the latest bank, outside it
    s.direct(5, {});
    s.batch({{39, {0}}});
    // one sound that plays: the sound with index 0 (its tone, then stop); the reply is the handle the module hands out (generation 2 of slot 0)
    s.batch({{13, {b1, 0, 1024, 0, 0, 0}}}, handleReply(0x85000002), 600000);
    s.batch({{39, {0}}}, {}, 600000);
    s.batch({{21, {0x85000002}}}, {}, 600000);
    s.batch({{29, {0x85000002, 3, 500, 20, 0, 0}}}, {}, 600000);
    s.batch({{15, {0x85000002}}}, {}, 600000);
    s.batch({{39, {0}}}, {}, 600000);
    s.batch({{16, {0x85000002}}}, {}, 600000);
    s.batch({{17, {0x85000002}}}, {}, 600000);
    s.batch({{21, {0x85000002}}, {39, {0}}});
    for (int i = 0; i < 20; ++i) s.batch({{39, {0}}});                              // let the voice run down
    s.direct(5, {});                                                                // a bank event: the sound's flag word is compared
    // a sound that loops: the tone key-on and the stop, with a second sound in the same bank
    s.batch({{13, {b1, 1, 800, 0xfffffffeu, 3, 0}}}, handleReply(0x85000003), 600000);
    s.batch({{39, {0}}, {21, {0x85000003}}});
    s.batch({{17, {0x85000003}}}, {}, 600000);
    s.batch({{39, {0}}});
    s.direct(5, {});
    s.batch({{4, {b1}}});
    s.direct(5, {});
    return write(dir + "/commands.sndrpc", s) ? 0 : 2;
}
