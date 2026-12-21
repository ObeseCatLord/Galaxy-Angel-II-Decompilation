// t146: art-free tests of C05282 (sceMpegDemuxPssRing, src/sdk/w_t146_demux.cpp). Each case runs as a guest entry (call-in thunk, registers
// set) and as a C++ call on synthetic guest memory holding a small MPEG-2 program stream (pack headers, PES packets, the end code) in a ring
// buffer; the callees Mpeg_ReadPackHeader and _PES_packet run for real, the handlers are stubs in the test function table (stubs 0 .. 3).
// The expected effects are written two ways: by hand from the stream's layout (which handler sees which packet, in order, and the result
// word) and by a second, structured walk of the stream written from the listing's control flow on the same callees (every stub call with its
// registers, the argument block it was given, and the reader / result words of the frame). g_env.ctx is restored on every path.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t138.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;

    namespace
    {
        constexpr uint32_t kMpeg = 0x00e00000u, kDec = 0x00e01000u, kTabl = 0x00e02000u, kRing = 0x00e10000u, kRingSize = 0x100u;
        constexpr uint32_t kRecord = 0x20u;

        std::vector<uint8_t> pack()
        {
            return {0x00, 0x00, 0x01, 0xBA, 0x44, 0x00, 0x04, 0x00, 0x04, 0x01, 0x01, 0x89, 0xC3, 0xF8};
        }
        // a PES packet with the MPEG-2 header: optional PTS, `n` payload bytes
        std::vector<uint8_t> pes(uint8_t id, unsigned n, bool pts)
        {
            std::vector<uint8_t> b = {0x00, 0x00, 0x01, id, 0, 0, 0x80, static_cast<uint8_t>(pts ? 0x80 : 0x00), static_cast<uint8_t>(pts ? 5 : 0)};
            if (pts)
                for (uint8_t v : {0x21, 0x00, 0x01, 0x00, 0x01})
                    b.push_back(v);
            for (unsigned i = 0; i < n; ++i)
                b.push_back(static_cast<uint8_t>(0xA0 + i));
            const unsigned length = static_cast<unsigned>(b.size()) - 6u;
            b[4] = static_cast<uint8_t>(length >> 8);
            b[5] = static_cast<uint8_t>(length);
            return b;
        }
        std::vector<uint8_t> endCode() { return {0x00, 0x00, 0x01, 0xB9}; }
        void append(std::vector<uint8_t> &to, const std::vector<uint8_t> &part) { to.insert(to.end(), part.begin(), part.end()); }

        struct Rec
        {
            uint64_t tag, mask;
            uint32_t fn; // stub number + 1, 0: no function
            uint32_t arg, gp;
        };
        struct Case
        {
            const char *name;
            std::vector<uint8_t> stream;
            uint32_t startOffset;     // the stream's first byte inside the ring (wraps at kRingSize)
            int32_t bytes;            // the span the scan may cover
            std::vector<Rec> records; // the handler table; the count is its size unless countOverride is set
            int32_t countOverride;
            std::array<std::vector<uint64_t>, 4> results; // per stub: the v0 of its calls
            std::vector<unsigned> expectStubs;            // the stubs in the order they are called
            uint32_t expectResultBytes;                   // the result word: the byte count after the last accepted packet
            uint64_t mpegHigh;
        };

        std::vector<std::vector<uint8_t>> g_blocks; // the 0x20 byte argument block each stub call saw
        void captureBlock(unsigned, R5900Context *ctx)
        {
            std::vector<uint8_t> block(0x20u);
            const uint32_t at = static_cast<uint32_t>(get(*ctx, 5u));
            std::memcpy(block.data(), mem(at), block.size());
            g_blocks.push_back(block);
        }

        void seed(const Case &c)
        {
            for (uint32_t o = 0; o < kRingSize; ++o)
                *mem(kRing + o) = 0;
            for (size_t i = 0; i < c.stream.size(); ++i)
                *mem(kRing + ((c.startOffset + static_cast<uint32_t>(i)) % kRingSize)) = c.stream[i];
            put32(kMpeg + 0x40u, kDec);
            put32(kDec + 0x60u, kTabl);
            put32(kDec + 0x64u, c.countOverride != INT32_MIN ? static_cast<uint32_t>(c.countOverride) : static_cast<uint32_t>(c.records.size()));
            for (size_t i = 0; i < c.records.size(); ++i)
            {
                const uint32_t r = kTabl + kRecord * static_cast<uint32_t>(i);
                put64(r, c.records[i].tag);
                put64(r + 8u, c.records[i].mask);
                put32(r + 0x10u, c.records[i].fn ? stubAddress(c.records[i].fn - 1u) : 0u);
                put32(r + 0x14u, c.records[i].arg);
                put32(r + 0x18u, c.records[i].gp);
            }
            for (uint32_t i = 0; i < 16u; ++i)
                *mem(kData_Tab_2ee680_t138 + i) = 0;
            for (unsigned s = 0; s < 4u; ++s)
                stubs().results[s] = c.results[s];
            stubs().effect = &captureBlock;
        }

        struct Run
        {
            std::vector<Seen> seen;
            std::vector<std::vector<uint8_t>> blocks;
            std::vector<uint8_t> frame; // the first 0xb0 bytes of the 0x150 byte frame (reader, headers, argument block, words)
            int32_t result = 0;
        };

        // The second walk: written from the listing's control flow as nested loops (after the Ghidra output), on the same callees.
        int32_t reference(uint64_t mpeg, uint32_t data, int32_t bytes, uint32_t ring, int32_t ringBytes, uint32_t sp)
        {
            const int32_t limit = static_cast<int32_t>(static_cast<uint32_t>(bytes) << 3);
            const uint32_t decoder = get32(static_cast<uint32_t>(mpeg) + 0x40u), table = get32(decoder + 0x60u), reader = sp, header = sp + 0x30u;
            put32(sp + 0x24u, static_cast<uint32_t>(ringBytes));
            put32(sp + 0xA4u, table);
            put32(sp + 0x14u, data);
            put32(sp + 0x10u, data);
            put32(sp + 0xA0u, 0u);
            put64(sp + 8u, 0u);
            put32(sp + 0x1Cu, ring);
            put32(sp + 0xA8u, 0u);
            put32(sp + 0x20u, ring + static_cast<uint32_t>(ringBytes));
            put64(sp, 0u);
            put32(sp + 0xACu, 0u);
            put32(sp + 0x18u, 0u);
            for (int valid = 0; valid < 0x39; valid += 8) // fill the 64 bit buffer, byte by byte
            {
                const uint32_t p = get32(sp + 0x14u);
                put64(sp, get64(sp) | (static_cast<uint64_t>(*mem(p)) << (0x38 - valid)));
                put32(sp + 0x14u, p + 1u < get32(sp + 0x20u) ? p + 1u : get32(sp + 0x1Cu));
                put32(sp + 0x18u, static_cast<uint32_t>(valid + 8));
            }
            put64(sp + 8u, 0u);
            const int32_t count = static_cast<int32_t>(get32(decoder + 0x64u));
            uint32_t fallback = 0u;
            for (int32_t i = 0; i < count && fallback == 0u; ++i)
            {
                const uint32_t r = table + 0x20u * static_cast<uint32_t>(i);
                if (get64(r) == 0xBDFF000000ull)
                {
                    put32(sp + 0xACu, get32(r + 0x18u));
                    fallback = get32(r + 0x10u);
                    put32(sp + 0xA0u, get32(r + 0x14u));
                }
            }
            auto block = [&](uint32_t gp, uint32_t function, uint32_t arg) {
                put32(sp + 0x80u, 6u);
                auto ringAddress = [&](uint32_t bits) {
                    uint32_t a = get32(reader + 0x10u) + static_cast<uint32_t>(static_cast<int32_t>(bits) >> 3);
                    return a < get32(reader + 0x20u) ? a : a - get32(reader + 0x24u);
                };
                put32(sp + 0x84u, ringAddress(get32(header + 0x40u)));
                put32(sp + 0x88u, ringAddress(get32(header + 0x38u)));
                put64(sp + 0x90u, get64(header + 0x28u));
                put32(sp + 0x8Cu, get32(header + 0x3Cu));
                put64(sp + 0x98u, get64(header + 0x30u));
                ::ga2::GpScope scope(gp);
                return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, mpeg, sp + 0x80u,
                                                                           static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(arg))));
            };
            uint64_t accepted = 1u;
            while (true)
            {
                if ((static_cast<int64_t>(get64(reader)) >> 32) == 0x1BA)
                    (void)Mpeg_ReadPackHeader(gptr<void>(reader), gptr<void>(header));
                const uint64_t head = get64(reader);
                const bool packet = (head >> 40) == 1u && (static_cast<int64_t>(head) >> 32) != 0x1BA && (static_cast<int64_t>(head) >> 32) != 0x1B9;
                if (packet)
                {
                    while (true) // the packets of the run, one per turn
                    {
                        const int32_t position = static_cast<int32_t>(get32(reader + 8u));
                        if (!(position < limit) || accepted == 0u)
                            break;
                        (void)_PES_packet(decoder, reader, header + 0x18u);
                        if (limit < static_cast<int32_t>(get32(reader + 8u)))
                            break;
                        // handler selection
                        bool called = false;
                        const uint64_t word = get64(header + 0x18u);
                        for (int32_t i = 0; i < static_cast<int32_t>(get32(decoder + 0x64u)); ++i)
                        {
                            const uint32_t r = table + 0x20u * static_cast<uint32_t>(i);
                            if (get64(r) == (word & get64(r + 8u)))
                            {
                                accepted = block(get32(r + 0x18u), get32(r + 0x10u), get32(r + 0x14u));
                                called = true;
                                break;
                            }
                        }
                        if (!called && fallback != 0u && static_cast<int32_t>(get32(decoder + 0x64u)) >= 0)
                            accepted = block(get32(sp + 0xACu), fallback, get32(sp + 0xA0u));
                        if (accepted != 0u)
                            put32(sp + 0xA8u, static_cast<uint32_t>(static_cast<int64_t>(get64(reader + 8u) << 29) >> 32));
                        const uint64_t next = get64(reader);
                        if ((next >> 40) != 1u || (static_cast<int64_t>(next) >> 32) == 0x1BA || (static_cast<int64_t>(next) >> 32) == 0x1B9)
                            break;
                    }
                }
                const int32_t position = static_cast<int32_t>(get32(reader + 8u));
                if (limit < position)
                    break;
                if ((static_cast<int64_t>(get64(reader)) >> 32) != 0x1BA)
                    break;
            }
            return static_cast<int32_t>(get32(sp + 0xA8u));
        }

        void runCase(const Case &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            const uint32_t data = kRing + c.startOffset;
            const uint64_t mpeg = c.mpegHigh | kMpeg;
            seed(c);
            // the reference walk, in a frame like the original's
            env.prepare();
            stubs().seen.clear();
            stubs().served.fill(0u);
            g_blocks.clear();
            Run ref;
            for (uint32_t o = 0; o < 0x150u; o += 8u)
                put64(kStack - 0x150u + o, 0u);
            {
                ::ga2::GuestFrame frame(0x150u);
                ref.result = reference(mpeg, data, c.bytes, kRing, static_cast<int32_t>(kRingSize), frame.addr());
                ref.frame.assign(mem(frame.addr()), mem(frame.addr()) + 0xB0u);
            }
            ref.seen = stubs().seen;
            ref.blocks = g_blocks;
            // the native
            stubs().seen.clear();
            stubs().served.fill(0u);
            g_blocks.clear();
            for (uint32_t o = 0; o < 0x150u; o += 8u)
                put64(kStack - 0x150u + o, 0u);
            env.prepare();
            const uint64_t got = invoke<&sceMpegDemuxPssRing>(env, guest, kAddr_sceMpegDemuxPssRing, mpeg, gptr<void>(data), c.bytes,
                                                              gptr<void>(kRing), static_cast<int32_t>(kRingSize));
            const std::vector<uint8_t> frameNow(mem(kStack - 0x150u), mem(kStack - 0x150u) + 0xB0u);
            const bool sameFrame = frameNow == ref.frame;
            const bool sameCalls = stubs().seen.size() == ref.seen.size() && g_blocks == ref.blocks;
            if (!sameFrame || !sameCalls)
                std::printf("t146 C05282 case '%s' (%s): frame %s, calls %s (%zu vs %zu)\n", c.name, guest ? "guest" : "C++",
                            sameFrame ? "same" : "differs", sameCalls ? "same" : "differ", stubs().seen.size(), ref.seen.size());
            GA2T_CHECK(sameFrame);
            GA2T_CHECK(sameCalls);
            for (size_t i = 0; i < stubs().seen.size() && i < ref.seen.size(); ++i)
            {
                const Seen &a = stubs().seen[i], &b = ref.seen[i];
                GA2T_CHECK(a.stub == b.stub && a.a0 == b.a0 && a.a1 == b.a1 && a.a2 == b.a2 && a.gp == b.gp && a.sp == b.sp);
            }
            GA2T_CHECK(static_cast<int32_t>(got) == ref.result);
            // by hand from the stream: which stubs ran, in order, with which registers; the result word
            std::vector<unsigned> order;
            for (const Seen &s : stubs().seen)
                order.push_back(s.stub);
            if (order != c.expectStubs)
                std::printf("t146 C05282 case '%s' (%s): stub order differs from the expectation (%zu calls)\n", c.name, guest ? "guest" : "C++",
                            order.size());
            GA2T_CHECK(order == c.expectStubs);
            GA2T_CHECK(static_cast<int32_t>(got) == static_cast<int32_t>(c.expectResultBytes));
            for (const Seen &s : stubs().seen)
            {
                GA2T_CHECK(s.a0 == mpeg && s.a1 == kStack - 0x150u + 0x80u);
                // the record the stub belongs to supplies the argument and gp
                bool known = false;
                for (const Rec &r : c.records)
                    if (r.fn == s.stub + 1u && s.a2 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(r.arg))) && s.gp == r.gp)
                        known = true;
                GA2T_CHECK(known);
            }
            for (const std::vector<uint8_t> &b : g_blocks)
            {
                uint32_t kind;
                std::memcpy(&kind, b.data(), 4);
                GA2T_CHECK(kind == 6u);
            }
            // spills: s0 +0xb0, s1 +0xc0, s2 +0xd0, s3 +0xe0, s4 +0xf0, s5 +0x100, s6 +0x110, s7 +0x120, fp +0x130, ra +0x140
            const uint32_t base = kStack - 0x150u;
            GA2T_CHECK(get64(base + 0xB0u) == pattern(16) && get64(base + 0xC0u) == pattern(17) && get64(base + 0xD0u) == pattern(18) &&
                       get64(base + 0xE0u) == pattern(19) && get64(base + 0xF0u) == pattern(20) && get64(base + 0x100u) == pattern(21) &&
                       get64(base + 0x110u) == pattern(22) && get64(base + 0x120u) == pattern(23) && get64(base + 0x130u) == pattern(30) &&
                       get64(base + 0x140u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW146DemuxPssRing()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint64_t kVideo = 0xE000000000ull, kAudio = 0xC000000000ull, kMask = 0xFF00000000ull, kDefault = 0xBDFF000000ull;
        const Rec video{kVideo, kMask, 1u, 11u, 0x00001000u}, audio{kAudio, kMask, 2u, 22u, 0x00002000u},
            fallback{kDefault, 0u, 3u, 33u, 0x00003000u}, second{kDefault, 0u, 4u, 44u, 0x00004000u}, none{kDefault, 0u, 0u, 55u, 0x00005000u};
        std::vector<uint8_t> pk = pack(), v = pes(0xE0, 7, true), a = pes(0xC0, 5, false), other = pes(0xE1, 6, false), pad = pes(0xBE, 3, false),
                             end = endCode();
        std::vector<uint8_t> s1, s2, s3, s4;
        append(s1, pk), append(s1, v), append(s1, a), append(s1, end);
        append(s2, pk), append(s2, v), append(s2, pk), append(s2, a), append(s2, end);
        append(s3, pk), append(s3, other), append(s3, end);
        append(s4, pk), append(s4, pad), append(s4, v), append(s4, end);
        const uint32_t n1 = static_cast<uint32_t>(s1.size());
        const uint32_t afterV = static_cast<uint32_t>(pk.size() + v.size());
        const uint32_t afterAudio2 = static_cast<uint32_t>(s2.size() - end.size());
        const uint32_t afterOther = static_cast<uint32_t>(pk.size() + other.size());
        const uint32_t afterPad = static_cast<uint32_t>(pk.size() + pad.size());
        const uint32_t afterV4 = afterPad + static_cast<uint32_t>(v.size());
        std::array<std::vector<uint64_t>, 4> ok1 = {std::vector<uint64_t>{1u}, std::vector<uint64_t>{1u}, std::vector<uint64_t>{1u},
                                                     std::vector<uint64_t>{1u}};
        std::array<std::vector<uint64_t>, 4> stubTwoFails = {std::vector<uint64_t>{1u}, std::vector<uint64_t>{0u}, std::vector<uint64_t>{1u},
                                                               std::vector<uint64_t>{1u}};
        std::array<std::vector<uint64_t>, 4> wideResult = {std::vector<uint64_t>{0x1122334400000000ull}, std::vector<uint64_t>{1u},
                                                             std::vector<uint64_t>{1u}, std::vector<uint64_t>{1u}};
        const std::vector<Case> cases = {
            {"video then audio", s1, 0u, static_cast<int32_t>(n1), {video, audio, fallback}, INT32_MIN, ok1, {0u, 1u}, n1 - 4u, 0u},
            {"audio handler refuses: the walk ends", s1, 0u, static_cast<int32_t>(n1), {video, audio, fallback}, INT32_MIN, stubTwoFails,
             {0u, 1u}, afterV, 0u},
            {"pack header between the packets", s2, 0u, static_cast<int32_t>(s2.size()), {video, audio}, INT32_MIN, ok1, {0u, 1u}, afterAudio2, 0u},
            {"unmatched id: the default handler", s3, 0u, static_cast<int32_t>(s3.size()), {video, fallback}, INT32_MIN, ok1, {2u}, afterOther, 0u},
            {"unmatched id without a default record", s3, 0u, static_cast<int32_t>(s3.size()), {video, audio}, INT32_MIN, ok1, {}, afterOther, 0u},
            {"a default record without a function is skipped", s3, 0u, static_cast<int32_t>(s3.size()), {none, second, fallback}, INT32_MIN, ok1,
             {3u}, afterOther, 0u},
            {"padding stream then video", s4, 0u, static_cast<int32_t>(s4.size()), {video, fallback}, INT32_MIN, ok1, {2u, 0u}, afterV4, 0u},
            {"ring wrap", s1, 0xE8u, static_cast<int32_t>(n1), {video, audio, fallback}, INT32_MIN, ok1, {0u, 1u}, n1 - 4u, 0u},
            {"ring wrap in the middle of a packet", s2, 0xFAu, static_cast<int32_t>(s2.size()), {video, audio}, INT32_MIN, ok1, {0u, 1u},
             afterAudio2, 0u},
            {"span ends after the first packet", s1, 0u, static_cast<int32_t>(afterV), {video, audio, fallback}, INT32_MIN, ok1, {0u}, afterV, 0u},
            {"span ends inside the first packet", s1, 0u, static_cast<int32_t>(afterV - 1u), {video, audio, fallback}, INT32_MIN, ok1, {}, 0u, 0u},
            {"upper bits of the libmpeg pointer", s1, 0u, static_cast<int32_t>(n1), {video, audio}, INT32_MIN, ok1, {0u, 1u}, n1 - 4u,
             0x1234567800000000ull},
            {"handler result with only upper bits set", s1, 0u, static_cast<int32_t>(n1), {video, audio}, INT32_MIN, wideResult, {0u, 1u}, n1 - 4u, 0u},
            {"count zero: no record is searched", s3, 0u, static_cast<int32_t>(s3.size()), {fallback}, 0, ok1, {}, afterOther, 0u},
            {"negative count: no handler at all", s3, 0u, static_cast<int32_t>(s3.size()), {fallback}, -1, ok1, {}, afterOther, 0u},
            {"count one skips the second record", s1, 0u, static_cast<int32_t>(n1), {video, audio}, 1, ok1, {0u}, n1 - 4u, 0u},
            {"stream without a pack header", v, 0u, static_cast<int32_t>(v.size()), {video}, INT32_MIN, ok1, {0u}, static_cast<uint32_t>(v.size()), 0u},
            {"empty span", s1, 0u, 0, {video}, INT32_MIN, ok1, {}, 0u, 0u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
                runCase(c, guest);
        return t127test::report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW146DemuxPssRing);
}
GA2_END_DISC_NS
