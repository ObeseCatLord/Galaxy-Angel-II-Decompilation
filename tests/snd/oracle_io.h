#pragma once
// Readers for the files of the reference side (ga2_snd_harness, docs/snd/EVENTLOG.md) and for a recorded RPC stream, shared by the comparison tool
// ga2d_snd_replay (tests/snd/replay.cpp). Private data flows through these files (streams hold bank images): nothing here embeds any of it.
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace oracle
{
    inline bool readAll(const char *path, std::vector<uint8_t> &out)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        out.assign(std::istreambuf_iterator<char>(f), {});
        return true;
    }

    inline uint64_t fnv1a(const void *data, size_t n, uint64_t h = 0xcbf29ce484222325ull)
    {
        const auto *p = static_cast<const uint8_t *>(data);
        for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
        return h;
    }

    // ---- the RPC stream (*.sndrpc, EVENTLOG.md section 1) ----------------------------------------------------------------------
    struct StreamRead
    {
        uint32_t address = 0;
        std::vector<uint8_t> bytes;
    };
    struct StreamCall
    {
        uint64_t begin = 0, end = 0, frame = 0;
        uint32_t sid = 0, fno = 0, mode = 0, sendAddr = 0, recvAddr = 0, recvSize = 0, failure = 0, handled = 0;
        std::vector<uint8_t> send, reply;
        std::vector<StreamRead> reads;
    };

    inline bool readStream(const char *path, std::vector<StreamCall> &calls, std::string &error)
    {
        std::vector<uint8_t> b;
        if (!readAll(path, b)) { error = std::string("cannot read ") + path; return false; }
        if (b.size() < 16 || std::memcmp(b.data(), "GA2SRPC1", 8) != 0) { error = "not a GA2SRPC1 stream"; return false; }
        size_t at = 16;
        const auto u32 = [&](size_t o) { uint32_t v; std::memcpy(&v, &b[o], 4); return v; };
        const auto u64 = [&](size_t o) { uint64_t v; std::memcpy(&v, &b[o], 8); return v; };
        while (at + 8 <= b.size())
        {
            const uint8_t kind = b[at];
            const uint32_t size = u32(at + 4);
            if (at + 8 + size > b.size()) break;   // a truncated last record is dropped (the run harness ends the game by killing it)
            if (kind == 1)
            {
                size_t p = at + 8;
                if (size < 24 + 48) { error = "short CALL record"; return false; }
                StreamCall c;
                c.begin = u64(p); c.end = u64(p + 8); c.frame = u64(p + 16);
                p += 24;
                const uint32_t f[12] = {u32(p), u32(p + 4), u32(p + 8), u32(p + 12), u32(p + 16), u32(p + 20), u32(p + 24), u32(p + 28), u32(p + 32),
                                        u32(p + 36), u32(p + 40), u32(p + 44)};
                p += 48;
                c.sid = f[0]; c.fno = f[1]; c.mode = f[2]; c.sendAddr = f[3]; c.recvAddr = f[4]; c.recvSize = f[6]; c.failure = f[9]; c.handled = f[10];
                const uint32_t sendSize = f[5], replySize = f[7], nReads = f[8];
                if (p + sendSize + replySize > at + 8 + size) { error = "CALL record payload overruns"; return false; }
                c.send.assign(b.begin() + long(p), b.begin() + long(p + sendSize));
                p += sendSize;
                c.reply.assign(b.begin() + long(p), b.begin() + long(p + replySize));
                p += replySize;
                for (uint32_t i = 0; i < nReads; ++i)
                {
                    if (p + 8 > at + 8 + size) { error = "CALL record read overruns"; return false; }
                    StreamRead r;
                    r.address = u32(p);
                    const uint32_t n = u32(p + 4);
                    p += 8;
                    if (p + n > at + 8 + size) { error = "CALL record read overruns"; return false; }
                    r.bytes.assign(b.begin() + long(p), b.begin() + long(p + n));
                    p += n;
                    c.reads.push_back(std::move(r));
                }
                calls.push_back(std::move(c));
            }
            at += 8 + size;
        }
        return true;
    }

    // ---- events.log -----------------------------------------------------------------------------------------------------------
    // R: one RPC call (the reply words as the real driver wrote them), L: a libsd call, D: a sound-RAM DMA block.
    struct RLine
    {
        uint64_t begin = 0, end = 0, frame = 0;
        uint32_t sid = 0, fno = 0, replyBytes = 0;
        uint64_t replyHash = 0;
        std::vector<uint32_t> words;   // the first 16 words of the reply
    };
    struct LLine
    {
        uint64_t cycle = 0;
        uint32_t ordinal = 0, a[5] = {0, 0, 0, 0, 0};
        uint64_t dataOffset = 0, dataLength = 0;
    };
    struct DLine
    {
        uint32_t core = 0, tsa = 0, words = 0;
        bool toSpu = false;
        uint64_t hash = 0;
    };
    // V: a voice key-on / key-off derived from the register writes (EVENTLOG.md section 3)
    struct VLine
    {
        uint64_t cycle = 0;
        uint32_t core = 0, voice = 0;
        bool on = false;
        uint32_t pitch = 0, voll = 0, volr = 0, adsr1 = 0, adsr2 = 0, ssa = 0, lsa = 0;
    };
    struct EventsLog
    {
        std::vector<RLine> r;
        std::vector<LLine> l;
        std::vector<DLine> d;
        std::vector<VLine> v;
    };

    inline bool readEvents(const char *path, EventsLog &out)
    {
        std::ifstream f(path);
        if (!f) return false;
        std::string line;
        const auto hex = [](const std::string &s) { return uint32_t(std::strtoull(s.c_str(), nullptr, 16)); };
        while (std::getline(f, line))
        {
            if (line.size() < 3 || line[1] != ' ') continue;
            std::istringstream is(line.substr(2));
            if (line[0] == 'R')
            {
                RLine r;
                uint64_t cycle;
                std::string sid, send, reply;
                unsigned fno;
                if (!(is >> cycle >> r.end >> r.frame >> sid >> fno >> send >> reply)) continue;
                r.begin = cycle;
                r.sid = hex(sid);
                r.fno = fno;
                // reply=<bytes>:<hash>
                const size_t colon = reply.find(':');
                r.replyBytes = uint32_t(std::strtoul(reply.c_str() + 6, nullptr, 10));
                if (colon != std::string::npos) r.replyHash = std::strtoull(reply.c_str() + colon + 1, nullptr, 16);
                std::string w;
                while (is >> w) r.words.push_back(hex(w));
                out.r.push_back(std::move(r));
            }
            else if (line[0] == 'L')
            {
                LLine l;
                std::string a0, a1, a2, a3, a4;
                if (!(is >> l.cycle >> l.ordinal >> a0 >> a1 >> a2 >> a3 >> a4)) continue;
                l.a[0] = hex(a0); l.a[1] = hex(a1); l.a[2] = hex(a2); l.a[3] = hex(a3); l.a[4] = hex(a4);
                const size_t d = line.find("data=");
                if (d != std::string::npos) std::sscanf(line.c_str() + d, "data=%" SCNu64 ":%" SCNu64, &l.dataOffset, &l.dataLength);
                out.l.push_back(l);
            }
            else if (line[0] == 'V')
            {
                VLine v;
                uint64_t sample;
                std::string kind;
                if (!(is >> v.cycle >> sample >> v.core >> v.voice >> kind)) continue;
                v.on = kind == "ON";
                if (v.on)
                {
                    unsigned p = 0, l = 0, r = 0, a1 = 0, a2 = 0, ssa = 0, lsa = 0;
                    const size_t at = line.find("pitch=");
                    if (at != std::string::npos &&
                        std::sscanf(line.c_str() + at, "pitch=%x voll=%x volr=%x adsr=%x/%x ssa=%x lsa=%x", &p, &l, &r, &a1, &a2, &ssa, &lsa) == 7)
                    { v.pitch = p; v.voll = l; v.volr = r; v.adsr1 = a1; v.adsr2 = a2; v.ssa = ssa; v.lsa = lsa; }
                }
                out.v.push_back(v);
            }
            else if (line[0] == 'D')
            {
                DLine d;
                uint64_t cycle;
                char dir;
                std::string tsa, words, iop, hash;
                if (!(is >> cycle >> d.core >> dir >> tsa >> words >> iop >> hash)) continue;
                const auto after = [](const std::string &s) { return s.substr(s.find('=') + 1); };
                d.tsa = uint32_t(std::strtoull(after(tsa).c_str(), nullptr, 16));
                d.words = uint32_t(std::strtoull(after(words).c_str(), nullptr, 10));
                d.toSpu = dir == 'W';
                d.hash = std::strtoull(after(hash).c_str(), nullptr, 16);
                out.d.push_back(d);
            }
        }
        return true;
    }

    // ---- banks.bin (EVENTLOG.md section 5) --------------------------------------------------------------------------------------
    struct OracleBlock
    {
        uint32_t pointer = 0, size = 0;
        std::vector<uint8_t> bytes;
        uint32_t spuAddress = 0, spuSize = 0;
        bool hasSpu = false;
        std::vector<uint8_t> spu;
    };
    struct BankEvent
    {
        uint32_t kind = 0, callIndex = 0, sid = 0, fno = 0, a0 = 0, a1 = 0, reply0 = 0;
        uint64_t cycle = 0;
        std::vector<uint8_t> image;
        std::vector<OracleBlock> blocks;
        struct Error { int32_t cause; uint32_t args[4]; };
        std::vector<Error> errors;
        uint32_t sramStorage = 0, sramHead = 0, sramInUse = 0;
        std::vector<uint8_t> sramNodes;   // 129 nodes of 24 bytes
    };

    inline bool parseBanks(const std::vector<uint8_t> &b, std::vector<BankEvent> &events, std::string &error)
    {
        if (b.size() < 16 || std::memcmp(b.data(), "GA2SNDBK", 8) != 0) { error = "not a GA2SNDBK file"; return false; }
        uint32_t version;
        std::memcpy(&version, &b[8], 4);
        if (version != 3) { error = "banks.bin version is not 3"; return false; }
        size_t at = 16;
        const auto need = [&](size_t n) { if (at + n > b.size()) { error = "truncated banks.bin"; return false; } return true; };
        const auto u32 = [&]() { uint32_t v; std::memcpy(&v, &b[at], 4); at += 4; return v; };
        while (at < b.size())
        {
            if (!need(40)) return false;
            BankEvent e;
            e.kind = u32();
            e.callIndex = u32();
            std::memcpy(&e.cycle, &b[at], 8);
            at += 8;
            e.sid = u32(); e.fno = u32(); e.a0 = u32(); e.a1 = u32(); e.reply0 = u32();
            const uint32_t imageSize = u32();
            if (!need(size_t(imageSize) + 4)) return false;
            e.image.assign(b.begin() + long(at), b.begin() + long(at + imageSize));
            at += imageSize;
            const uint32_t n = u32();
            for (uint32_t i = 0; i < n; ++i)
            {
                if (!need(8)) return false;
                OracleBlock o;
                o.pointer = u32();
                o.size = u32();
                if (!need(size_t(o.size) + 12)) return false;
                o.bytes.assign(b.begin() + long(at), b.begin() + long(at + o.size));
                at += o.size;
                o.spuAddress = u32();
                o.spuSize = u32();
                o.hasSpu = u32() != 0;
                if (o.hasSpu)
                {
                    if (!need(o.spuSize)) return false;
                    o.spu.assign(b.begin() + long(at), b.begin() + long(at + o.spuSize));
                    at += o.spuSize;
                }
                e.blocks.push_back(std::move(o));
            }
            if (!need(4)) return false;
            const uint32_t nErrors = u32();
            if (!need(size_t(nErrors) * 20 + 12 + 129 * 24)) return false;
            for (uint32_t k = 0; k < nErrors; ++k)
            {
                BankEvent::Error er;
                er.cause = int32_t(u32());
                for (uint32_t &v : er.args) v = u32();
                e.errors.push_back(er);
            }
            e.sramStorage = u32();
            e.sramHead = u32();
            e.sramInUse = u32();
            e.sramNodes.assign(b.begin() + long(at), b.begin() + long(at + 129 * 24));
            at += 129 * 24;
            events.push_back(std::move(e));
        }
        return true;
    }

    // ---- state.bin (EVENTLOG.md section 6) --------------------------------------------------------------------------------------
    // The real driver's command-layer state just before call `callIndex` (one record per change; the last record with an index <= i is the state call i saw;
    // the last record may carry the index "number of calls": the state after the last call).
    struct Snapshot
    {
        uint32_t masterVol[32] = {}, groupDuck[32] = {};
        uint32_t playbackMode = 0, panTable = 0, noTouch[2] = {0, 0};
        struct Voice { uint32_t status; int32_t ownerSlot; int16_t volLeft, volRight; int8_t volGroup; };
        struct Handler { uint32_t ownerId; uint8_t flags; int8_t volGroup; };
        Voice voice[48] = {};
        Handler handler[64] = {};
    };
    struct StateLog
    {
        std::vector<std::pair<uint32_t, Snapshot>> records;
        // the snapshot call i saw
        const Snapshot *before(uint32_t i) const
        {
            const Snapshot *s = nullptr;
            for (const auto &[index, snap] : records)
            {
                if (index > i) break;
                s = &snap;
            }
            return s;
        }
    };

    inline bool parseState(const std::vector<uint8_t> &b, StateLog &out, std::string &error)
    {
        if (b.size() < 16 || std::memcmp(b.data(), "GA2SNDST", 8) != 0) { error = "not a GA2SNDST file"; return false; }
        uint32_t version, bytes;
        std::memcpy(&version, &b[8], 4);
        std::memcpy(&bytes, &b[12], 4);
        if (version != 1 || bytes != 1552) { error = "state.bin: unknown version or snapshot size"; return false; }
        size_t at = 16;
        while (at + 4 + bytes <= b.size())
        {
            uint32_t index;
            std::memcpy(&index, &b[at], 4);
            const uint8_t *s = &b[at + 4];
            at += 4 + bytes;
            Snapshot snap;
            std::memcpy(snap.masterVol, s, 128);
            std::memcpy(snap.groupDuck, s + 128, 128);
            std::memcpy(&snap.playbackMode, s + 256, 4);
            std::memcpy(&snap.panTable, s + 260, 4);
            std::memcpy(snap.noTouch, s + 264, 8);
            for (int i = 0; i < 48; ++i)
            {
                const uint8_t *v = s + 272 + i * 16;
                Snapshot::Voice &o = snap.voice[i];
                std::memcpy(&o.status, v, 4);
                std::memcpy(&o.ownerSlot, v + 4, 4);
                std::memcpy(&o.volLeft, v + 8, 2);
                std::memcpy(&o.volRight, v + 10, 2);
                o.volGroup = int8_t(v[12]);
            }
            for (int i = 0; i < 64; ++i)
            {
                const uint8_t *h = s + 272 + 768 + i * 8;
                Snapshot::Handler &o = snap.handler[i];
                std::memcpy(&o.ownerId, h, 4);
                o.flags = h[4];
                o.volGroup = int8_t(h[5]);
            }
            out.records.emplace_back(index, snap);
        }
        return true;
    }
}
