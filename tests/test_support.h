#pragma once
// Support for the art-free tests: a guest arena of our own, a tiny check macro, and a small LZSS encoder that writes the
// ARZ block format (written for the test; it is not the game's encoder and shares no code with the decoder).
#include "ga2/guest.h"

#include <cstdint>
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <cstddef>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace ga2test
{
    struct Counters
    {
        int checks = 0;
        int failures = 0;
    };
    inline Counters &counters()
    {
        static Counters c;
        return c;
    }
    inline void check(bool ok, const char *what, const char *disc, int line)
    {
        ++counters().checks;
        if (!ok)
        {
            ++counters().failures;
            std::fprintf(stderr, "FAIL [%s] line %d: %s\n", disc, line, what);
        }
    }
#define GA2T_CHECK(cond) ::ga2test::check((cond), #cond, GA2_DISC_NAME, __LINE__)

    // Self-registering test functions (wave tests, tests/w_*.cpp): a file defines `int runSomething()` inside its disc
    // namespace and adds `GA2T_REGISTER(runSomething)` after it; main.cpp runs every registered function after the
    // hand-listed ones. No shared file needs editing to add a test file.
    using TestFn = int (*)();
    struct Registered
    {
        const char *disc;
        const char *name;
        TestFn fn;
    };
    inline std::vector<Registered> &registered()
    {
        static std::vector<Registered> r;
        return r;
    }
    struct Registrar
    {
        Registrar(const char *disc, const char *name, TestFn fn) { registered().push_back({disc, name, fn}); }
    };
#define GA2T_REGISTER(fn) static ::ga2test::Registrar ga2t_registrar_##fn(GA2_DISC_NAME, #fn, &fn)

    // The arena the natives read and write: the whole 32 MB, zero filled.
    constexpr std::size_t kArenaBytes = 0x2000000;
    inline uint8_t *arenaStorage()
    {
#if defined(__linux__)
        static uint8_t *const arena = [] {
            void *p = ::mmap(nullptr, kArenaBytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (p == MAP_FAILED)
                std::abort();
            ::madvise(p, kArenaBytes, MADV_NOHUGEPAGE);
            return static_cast<uint8_t *>(p);
        }();
#else
        static uint8_t *const arena = static_cast<uint8_t *>(std::calloc(kArenaBytes, 1));
#endif
        return arena;
    }

    // All 32 MB back to zero. On Linux the used pages are dropped and read as zero again (MADV_DONTNEED on a private
    // anonymous mapping), so a test pays for the pages it touches; clearing 32 MB per case made five parallel discs
    // slower than the last-level cache allows.
    inline void clearArena()
    {
#if defined(__linux__)
        if (::madvise(arenaStorage(), kArenaBytes, MADV_DONTNEED) == 0)
            return;
#endif
        std::memset(arenaStorage(), 0, kArenaBytes);
    }

    inline void installArena()
    {
        ::ga2::g_arena = arenaStorage();
        clearArena();
    }
    inline uint8_t *mem(uint32_t addr) { return ::ga2::g_arena + (addr & 0x1ffffff); }

    // A machine context for natives that use COP0 or VU0 macro state (ga2/ee.h, ga2/vu0.h): a fresh R5900Context as the
    // runtime's main thread has it (vf0 = (0,0,0,1), Q = 1, Status = EIE|IE), installed as the call being served. No
    // runtime: such tests must keep to RAM (no scratchpad or hardware address).
    inline R5900Context &installContext()
    {
        static R5900Context ctx;
        ctx = R5900Context{};
        ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        ctx.vu0_q = 1.0f;
        ::ga2::g_env.ctx = &ctx;
        ::ga2::g_env.rdram = ::ga2::g_arena;
        return ctx;
    }

    // Deterministic pseudo-random numbers.
    struct Rng
    {
        uint64_t s;
        explicit Rng(uint64_t seed) : s(seed * 0x9e3779b97f4a7c15ull + 1) {}
        uint32_t next()
        {
            s ^= s << 13;
            s ^= s >> 7;
            s ^= s << 17;
            return static_cast<uint32_t>(s >> 11);
        }
        uint32_t below(uint32_t n) { return next() % n; }
    };

    // ARZ block: tag, method digit, u32 LE decoded size, payload XOR 0x72. method 0 = stored, 1 = LZSS (greedy, longest
    // match over the 4096 byte ring that the decoder keeps: zero filled, write position 0xfee, matches may overlap the
    // write position). tag: "ARZ" or " 3;".
    inline std::vector<uint8_t> encodeLzss(const std::vector<uint8_t> &data)
    {
        std::vector<uint8_t> ring(4096, 0);
        uint32_t w = 0xfee;
        std::vector<uint8_t> out;
        size_t i = 0;
        size_t flagAt = 0;
        int bit = 8;
        auto putFlag = [&](bool literal) {
            if (bit == 8)
            {
                flagAt = out.size();
                out.push_back(0);
                bit = 0;
            }
            if (literal)
                out[flagAt] |= static_cast<uint8_t>(1u << bit);
            ++bit;
        };
        while (i < data.size())
        {
            size_t bestLen = 0;
            uint32_t bestPos = 0;
            const size_t maxLen = std::min<size_t>(18, data.size() - i);
            for (uint32_t pos = 0; pos < 4096; ++pos)
            {
                size_t len = 0;
                // the decoder's copy reads cells it has written itself when the match runs into the write position
                while (len < maxLen)
                {
                    const uint32_t idx = (pos + static_cast<uint32_t>(len)) & 0xfff;
                    const uint32_t d = (idx - w) & 0xfff;
                    const uint8_t c = d < len ? data[i + d] : ring[idx];
                    if (c != data[i + len])
                        break;
                    ++len;
                }
                if (len > bestLen)
                {
                    bestLen = len;
                    bestPos = pos;
                }
            }
            if (bestLen >= 3)
            {
                putFlag(false);
                out.push_back(static_cast<uint8_t>(bestPos & 0xff));
                out.push_back(static_cast<uint8_t>(((bestPos >> 4) & 0xf0) | (bestLen - 3)));
                for (size_t k = 0; k < bestLen; ++k)
                {
                    ring[w] = data[i + k];
                    w = (w + 1) & 0xfff;
                }
                i += bestLen;
            }
            else
            {
                putFlag(true);
                out.push_back(data[i]);
                ring[w] = data[i];
                w = (w + 1) & 0xfff;
                ++i;
            }
        }
        return out;
    }

    inline std::vector<uint8_t> arzBlock(const std::vector<uint8_t> &data, int method, bool spaced, int headerSize = -1)
    {
        std::vector<uint8_t> payload = method == 1 ? encodeLzss(data) : data;
        std::vector<uint8_t> out;
        if (spaced)
        {
            out = {' ', '3', ';'};
        }
        else
        {
            out = {'A', 'R', 'Z'};
        }
        out.push_back(static_cast<uint8_t>(method < 10 ? '0' + method : 'a' + method - 10));
        const uint32_t n = headerSize < 0 ? static_cast<uint32_t>(data.size()) : static_cast<uint32_t>(headerSize);
        for (int k = 0; k < 4; ++k)
            out.push_back(static_cast<uint8_t>(n >> (8 * k)));
        for (uint8_t b : payload)
            out.push_back(b ^ 0x72);
        return out;
    }
}
