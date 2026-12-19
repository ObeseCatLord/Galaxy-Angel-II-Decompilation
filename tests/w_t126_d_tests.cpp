// t126: art-free test of C05699 (Libc___sfvwrite_C05699, src/lib/w_t126_sfvwrite.cpp). Each scenario builds a stream (write cursor, bytes
// left, flags, buffer base and size, the write function = the stub at stubAddress(1) with a scripted list of results), a uio with iovecs
// over a patterned source block, and runs the native (as a guest entry and as a C++ call). A reference model written from the
// documented behaviour of newlib's __sfvwrite as the listing realises it (three modes, flush by Libc_fflush's rules) runs first on
// the same starting memory with its own write log; the result, the write calls (cookie, address, length), the whole stream / buffer
// memory and the uio must match.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kF = 0x00900000u, kU = 0x00910000u, kIov = 0x00920000u, kSrc = 0x00930000u, kBuf = 0x00940000u, kReent = 0x00950000u;
        constexpr uint32_t kCookie = 0x00c00c1eu;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        struct Iov
        {
            uint32_t offset, length; // into the source block
        };
        struct Scenario
        {
            const char *name;
            uint16_t flags;
            uint32_t p, w, base, size; // offsets into the buffer for p / base (0 = none)
            std::vector<Iov> iovs;
            std::vector<int64_t> script; // results of the write function, in order (the model and the native consume the same list)
            int newlineAt;               // source offset of a '\n' (-1: none)
        };

        void build(const Scenario &s)
        {
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kF + o, 0u);
            for (uint32_t i = 0; i < 0x400u; ++i)
            {
                mem(kSrc)[i] = static_cast<uint8_t>(0x41u + (i * 7u) % 0x30u); // never a newline (0x0a)
                mem(kBuf)[i] = static_cast<uint8_t>(0xe0u + (i % 0x10u));
            }
            if (s.newlineAt >= 0)
                mem(kSrc)[s.newlineAt] = '\n';
            put32(kF, s.p ? kBuf + s.p : kBuf);
            put32(kF + 8u, s.w);
            put16(kF + 0xcu, s.flags);
            put32(kF + 0x10u, s.base ? kBuf + s.base : kBuf);
            put32(kF + 0x14u, s.size);
            put32(kF + 0x1cu, kCookie);
            put32(kF + 0x24u, stubAddress(1));
            put32(kF + 0x54u, kReent);
            put32(kReent + 0x38u, 1u);
            uint32_t total = 0;
            for (size_t i = 0; i < s.iovs.size(); ++i)
            {
                put32(kIov + 8u * i, kSrc + s.iovs[i].offset);
                put32(kIov + 8u * i + 4u, s.iovs[i].length);
                total += s.iovs[i].length;
            }
            put32(kU, kIov);
            put32(kU + 8u, total);
            stubs().results[1].clear();
            for (int64_t r : s.script)
                stubs().results[1].push_back(static_cast<uint64_t>(r));
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kF), mem(kF) + 0x100u);
            for (uint32_t base : {kU, kIov, kBuf})
                all.insert(all.end(), mem(base), mem(base) + 0x400u);
            return all;
        }

        // ---- the reference model, on guest memory
        struct Call
        {
            uint64_t cookie, address, length;
            bool operator==(const Call &o) const { return cookie == o.cookie && address == o.address && length == o.length; }
        };
        struct Model
        {
            std::vector<int64_t> script;
            size_t next = 0;
            std::vector<Call> calls;
            int64_t write(uint32_t address, uint32_t length)
            {
                calls.push_back({kCookie, address, length});
                return next < script.size() ? script[next++] : 0;
            }
            uint32_t rd(uint32_t a) { return get32(a); }
            uint16_t flags() { return get16(kF + 0xcu); }
            // Libc_fflush on the stream (fp != 0), its documented rules: 0, or -1 after a failed write
            int64_t flush()
            {
                const int32_t fl = static_cast<int16_t>(flags());
                if ((fl & 8) == 0)
                    return 0;
                const uint32_t base = rd(kF + 0x10u);
                if (base == 0u)
                    return 8;
                const uint32_t cursor = rd(kF);
                put32(kF, base);
                int32_t pending = static_cast<int32_t>(cursor - base);
                put32(kF + 8u, (fl & 3) == 0 ? rd(kF + 0x14u) : 0u);
                if (pending <= 0)
                    return 0;
                uint32_t at = base;
                for (;;)
                {
                    const int64_t n = write(at, static_cast<uint32_t>(pending));
                    pending = static_cast<int32_t>(static_cast<uint32_t>(pending) - static_cast<uint32_t>(n));
                    if (n <= 0)
                    {
                        put16(kF + 0xcu, static_cast<uint16_t>(flags() | 0x40u));
                        return -1;
                    }
                    at += static_cast<uint32_t>(n);
                    if (pending <= 0)
                        return 0;
                }
            }
            void copy(uint32_t dst, uint32_t src, uint32_t n) { std::memmove(mem(dst), mem(src), n); }
            int32_t fail()
            {
                put16(kF + 0xcu, static_cast<uint16_t>(flags() | 0x40u));
                return -1;
            }
            int32_t run()
            {
                uint32_t left = rd(kU + 8u);
                if (left == 0u)
                    return 0;
                // (the stream is writable and has a buffer in every scenario that gets here)
                uint32_t iov = rd(kU), cursor = 0u, len = 0u;
                const auto nextIov = [&] {
                    do
                    {
                        len = rd(iov + 4u);
                        cursor = rd(iov);
                        iov += 8u;
                    } while (len == 0u);
                };
                const auto take = [&](uint32_t n) {
                    cursor += n;
                    len -= n;
                    left -= n;
                    put32(kU + 8u, left);
                };
                const uint16_t fl = flags();
                if (fl & 2u)
                {
                    while (left != 0u)
                    {
                        if (len == 0u)
                            nextIov();
                        const int64_t n = write(cursor, len < 0x401u ? len : 0x400u);
                        if (n <= 0)
                            return fail();
                        take(static_cast<uint32_t>(n));
                    }
                    return 0;
                }
                if (fl & 1u)
                {
                    bool known = false;
                    uint32_t line = 0u;
                    while (left != 0u)
                    {
                        if (len == 0u)
                        {
                            known = false;
                            nextIov();
                        }
                        if (!known)
                        {
                            uint32_t k = 0;
                            while (k < len && mem(cursor)[k] != '\n')
                                ++k;
                            line = k < len ? k + 1u : len + 1u;
                            known = true;
                        }
                        const uint32_t piece = len < line ? len : line; // the part up to the end of the line
                        const uint32_t p = rd(kF), base = rd(kF + 0x10u), w = rd(kF + 8u), size = rd(kF + 0x14u);
                        uint32_t n;
                        if (base < p && static_cast<int32_t>(w + size) < static_cast<int32_t>(piece))
                        {
                            n = w + size;
                            copy(p, cursor, n);
                            put32(kF, p + n);
                            const int64_t f = flush();
                            line -= n;
                            if (f != 0)
                                return fail();
                        }
                        else if (static_cast<int32_t>(piece) < static_cast<int32_t>(size))
                        {
                            n = piece;
                            copy(p, cursor, n);
                            put32(kF + 8u, rd(kF + 8u) - n);
                            put32(kF, rd(kF) + n);
                            line -= n;
                        }
                        else
                        {
                            const int64_t r = write(cursor, size);
                            n = static_cast<uint32_t>(r);
                            line -= n;
                            if (r <= 0)
                                return fail();
                        }
                        if (line == 0u)
                        {
                            if (flush() != 0)
                                return fail();
                            known = false;
                        }
                        take(n);
                    }
                    return 0;
                }
                while (left != 0u)
                {
                    if (len == 0u)
                        nextIov();
                    const uint32_t w = rd(kF + 8u), p = rd(kF), base = rd(kF + 0x10u), size = rd(kF + 0x14u);
                    uint32_t n;
                    if (fl & 0x200u)
                    {
                        const uint32_t m = len < w ? len : w;
                        copy(p, cursor, m);
                        put32(kF + 8u, w - m);
                        put32(kF, p + m);
                        n = len;
                    }
                    else if (base < p && w < len)
                    {
                        copy(p, cursor, w);
                        put32(kF, p + w);
                        if (flush() != 0)
                            return fail();
                        n = w;
                    }
                    else if (len < size)
                    {
                        copy(p, cursor, len);
                        put32(kF + 8u, rd(kF + 8u) - len);
                        put32(kF, rd(kF) + len);
                        n = len;
                    }
                    else
                    {
                        const int64_t r = write(cursor, size);
                        if (r <= 0)
                            return fail();
                        n = static_cast<uint32_t>(r);
                    }
                    take(n);
                }
                return 0;
            }
        };
    }

    int runW126Sfvwrite()
    {
        const int before = counters().failures;
        const std::vector<Scenario> scenarios = {
            {"nothing to write", 0x0au, 0, 0x40u, 0, 0x40u, {}, {}, -1},
            {"setup fails", 0x00u, 0, 0, 0, 0, {{0, 4}}, {}, -1},
            {"unbuffered, 0x500 bytes", 0x0au, 0, 0, 0, 0, {{0, 0x500}}, {0x400, 0x100}, -1},
            {"unbuffered, empty iovecs and short writes", 0x0au, 0, 0, 0, 0, {{0, 0}, {0x10, 0x20}, {0x40, 0}, {0x50, 0x430}}, {0x10, 0x10, 0x200, 0x230, 0x200}, -1},
            {"unbuffered, write result zero", 0x0au, 0, 0, 0, 0, {{0, 0x30}}, {0x10, 0}, -1},
            {"unbuffered, write result negative", 0x0au, 0, 0, 0, 0, {{0, 0x30}}, {-5}, -1},
            {"string stream fits", 0x208u, 8, 0x40u, 8, 0x40u, {{0, 4}}, {}, -1},
            {"string stream longer than the room", 0x208u, 8, 6u, 8, 0x40u, {{0, 20}, {0x20, 3}}, {}, -1},
            {"buffered, empty buffer, fill", 0x08u, 0, 0x40u, 0, 0x40u, {{0, 0x10}}, {}, -1},
            {"buffered, direct write then fill", 0x08u, 0, 0x40u, 0, 0x40u, {{0, 0x50}}, {0x40}, -1},
            {"buffered, direct writes only", 0x08u, 0, 0x40u, 0, 0x40u, {{0, 0x80}, {0x100, 0x40}}, {0x40, 0x40, 0x30, 0x10}, -1},
            {"buffered, flush a full buffer", 0x08u, 0x30u, 0x10u, 0, 0x40u, {{0, 0x20}}, {0x40}, -1},
            {"buffered, flush fails", 0x08u, 0x30u, 0x10u, 0, 0x40u, {{0, 0x20}}, {0}, -1},
            {"buffered, flush with short writes", 0x08u, 0x30u, 0x10u, 0, 0x40u, {{0, 0x20}}, {0x30, 0x10}, -1},
            {"buffered, direct write fails", 0x08u, 0, 0x40u, 0, 0x40u, {{0, 0x60}}, {-1}, -1},
            {"buffered, data in the buffer, piece fits", 0x08u, 0x10u, 0x30u, 0, 0x40u, {{0, 0x20}}, {}, -1},
            {"line buffered, newline inside", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 5}}, {3}, 2},
            {"line buffered, no newline", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 5}}, {}, -1},
            {"line buffered, piece larger than the buffer room", 0x09u, 0x30u, 0x10u, 0, 0x40u, {{0, 0x60}}, {0x80}, -1},
            {"line buffered, long piece, direct write", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 0x70}}, {0x40, 0x31}, 0x6f},
            {"line buffered, two iovecs", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 4}, {0x10, 6}}, {4, 6}, 3},
            {"line buffered, write fails", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 0x70}}, {0}, 0x6f},
            {"line buffered, flush fails", 0x09u, 0, 0x40u, 0, 0x40u, {{0, 5}}, {0}, 2},
        };
        for (bool guest : {true, false})
            for (const Scenario &s : scenarios)
            {
                std::vector<uint8_t> expectedImage;
                std::vector<Call> expectedCalls;
                int32_t expectedResult = 0;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    build(s);
                    if (pass == 0)
                    {
                        Model model;
                        model.script = s.script;
                        // a stream that is not writable (flags without bit 3) is set up by the C library: the model stops there
                        if ((s.flags & 8u) == 0u)
                            expectedResult = -1;
                        else
                            expectedResult = model.run();
                        expectedImage = image();
                        expectedCalls = model.calls;
                    }
                    else
                    {
                        const uint64_t got = invoke<&Libc___sfvwrite_C05699>(env, guest, kAddr_Libc___sfvwrite_C05699, static_cast<uint64_t>(kF),
                                                                              gptr<void>(kU));
                        std::vector<Call> calls;
                        for (const auto &seen : stubs().seen)
                            calls.push_back({seen.a0, seen.a1, seen.a2});
                        const bool same = got == sx(static_cast<uint32_t>(expectedResult)) && calls == expectedCalls && image() == expectedImage;
                        if (!same)
                            std::printf("t126 C05699 scenario '%s': result %llx expected %x, calls %zu expected %zu, memory %s\n", s.name,
                                        static_cast<unsigned long long>(got), static_cast<uint32_t>(expectedResult), calls.size(), expectedCalls.size(),
                                        image() == expectedImage ? "same" : "differs");
                        GA2T_CHECK(got == sx(static_cast<uint32_t>(expectedResult)));
                        GA2T_CHECK(calls == expectedCalls);
                        GA2T_CHECK(image() == expectedImage);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        for (unsigned n = 0; n < 8u; ++n)
                            GA2T_CHECK(get64(kStack - 0x50u + 8u * n) == pattern(16u + n));
                        GA2T_CHECK(get64(kStack - 0x50u + 0x40u) == kReturn);
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126Sfvwrite);
}
GA2_END_DISC_NS
