// t116: art-free tests of C05649 (Libc_qsort). The comparison function is a handler in the test function table that compares the
// 32-bit keys at the start of the two elements and logs the element indices of every call. The reference is newlib's qsort.c
// written for a host byte array (swap type from the address and the element size, med3, the partition scan with swap_cnt,
// vecswap, recursion on the left part and iteration on the right one): the final array, the key sequence of every compare call
// and the registers afterwards must be equal for several element sizes, base alignments, counts and key patterns.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kArray = 0x00900000u;
        std::vector<std::pair<int64_t, int64_t>> g_log; // the byte offsets of the two compared elements, relative to the base
        uint32_t g_base = 0;
        uint8_t *g_hostBase = nullptr; // the host reference works on a copy at the same numeric addresses

        void cmpHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t x = static_cast<uint32_t>(get(*ctx, 4u)), y = static_cast<uint32_t>(get(*ctx, 5u));
            g_log.emplace_back(static_cast<int64_t>(x) - g_base, static_cast<int64_t>(y) - g_base);
            const int64_t kx = static_cast<int32_t>(get32(x)), ky = static_cast<int32_t>(get32(y));
            set(*ctx, 2u, static_cast<uint64_t>(kx - ky)); // the whole difference: only its sign counts
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // ---- the host reference (newlib qsort.c), on a byte vector whose element 0 has the numeric address `addr0`
        struct Ref
        {
            std::vector<uint8_t> &mem_;
            uint32_t addr0;
            std::vector<std::pair<int64_t, int64_t>> log;
            uint32_t es;
            int swaptype;
            uint8_t *p(int64_t off) { return mem_.data() + off; }
            int cmp(int64_t x, int64_t y)
            {
                log.emplace_back(x, y);
                int32_t kx, ky;
                std::memcpy(&kx, p(x), 4);
                std::memcpy(&ky, p(y), 4);
                const int64_t d = static_cast<int64_t>(kx) - ky;
                return d < 0 ? -1 : d > 0 ? 1 : 0;
            }
            void swapfunc(int64_t x, int64_t y, int64_t n, int type)
            {
                if (type <= 1)
                {
                    int64_t i = n / 8;
                    uint8_t *pi = p(x), *pj = p(y);
                    do
                    {
                        uint8_t t[8];
                        std::memcpy(t, pi, 8);
                        std::memcpy(pi, pj, 8);
                        std::memcpy(pj, t, 8);
                        pi += 8;
                        pj += 8;
                    } while (--i > 0);
                }
                else
                {
                    int64_t i = n;
                    uint8_t *pi = p(x), *pj = p(y);
                    do
                    {
                        const uint8_t t = *pi;
                        *pi++ = *pj;
                        *pj++ = t;
                    } while (--i > 0);
                }
            }
            void swap(int64_t x, int64_t y)
            {
                if (swaptype == 0)
                {
                    uint8_t t[8];
                    std::memcpy(t, p(x), 8);
                    std::memcpy(p(x), p(y), 8);
                    std::memcpy(p(y), t, 8);
                }
                else
                    swapfunc(x, y, es, swaptype);
            }
            void vecswap(int64_t x, int64_t y, int64_t n)
            {
                if (n > 0)
                    swapfunc(x, y, n, swaptype);
            }
            int64_t med3(int64_t a, int64_t b, int64_t c)
            {
                return cmp(a, b) < 0 ? (cmp(b, c) < 0 ? b : (cmp(a, c) < 0 ? c : a)) : (cmp(b, c) > 0 ? b : (cmp(a, c) < 0 ? a : c));
            }
            void sort(int64_t a, int64_t n, int64_t esz)
            {
                int64_t pa, pb, pc, pd, pl, pm, pn, d, r;
                int swap_cnt;
                es = static_cast<uint32_t>(esz);
            loop:
                swaptype = ((addr0 + a) % 8 != 0 || es % 8 != 0) ? 2 : (es == 8 ? 0 : 1);
                swap_cnt = 0;
                if (n < 7)
                {
                    for (pm = a + es; pm < a + n * es; pm += es)
                        for (pl = pm; pl > a && cmp(pl - es, pl) > 0; pl -= es)
                            swap(pl, pl - es);
                    return;
                }
                pm = a + (n / 2) * es;
                if (n > 7)
                {
                    pl = a;
                    pn = a + (n - 1) * es;
                    if (n > 40)
                    {
                        d = (n / 8) * es;
                        pl = med3(pl, pl + d, pl + 2 * d);
                        pm = med3(pm - d, pm, pm + d);
                        pn = med3(pn - 2 * d, pn - d, pn);
                    }
                    pm = med3(pl, pm, pn);
                }
                swap(a, pm);
                pa = pb = a + es;
                pc = pd = a + (n - 1) * es;
                for (;;)
                {
                    int rr;
                    while (pb <= pc && (rr = cmp(pb, a)) <= 0)
                    {
                        if (rr == 0)
                        {
                            swap_cnt = 1;
                            swap(pa, pb);
                            pa += es;
                        }
                        pb += es;
                    }
                    while (pb <= pc && (rr = cmp(pc, a)) >= 0)
                    {
                        if (rr == 0)
                        {
                            swap_cnt = 1;
                            swap(pc, pd);
                            pd -= es;
                        }
                        pc -= es;
                    }
                    if (pb > pc)
                        break;
                    swap(pb, pc);
                    swap_cnt = 1;
                    pb += es;
                    pc -= es;
                }
                if (swap_cnt == 0)
                {
                    for (pm = a + es; pm < a + n * es; pm += es)
                        for (pl = pm; pl > a && cmp(pl - es, pl) > 0; pl -= es)
                            swap(pl, pl - es);
                    return;
                }
                pn = a + n * es;
                r = std::min(pa - a, pb - pa);
                vecswap(a, pb - r, r);
                r = std::min(pd - pc, pn - pd - static_cast<int64_t>(es));
                vecswap(pb, pn - r, r);
                if ((r = pb - pa) > static_cast<int64_t>(es))
                {
                    const int savedType = swaptype;
                    sort(a, r / es, es);
                    swaptype = savedType;
                    es = static_cast<uint32_t>(esz);
                }
                if ((r = pd - pc) > static_cast<int64_t>(es))
                {
                    a = pn - r;
                    n = r / es;
                    goto loop;
                }
            }
        };
    }

    int runW116Qsort()
    {
        const int before = counters().failures;
        const uint32_t sizes[] = {8, 16, 4, 12, 24, 1};
        const uint32_t offsets[] = {0, 4, 1};
        const int counts[] = {0, 1, 2, 3, 6, 7, 8, 9, 10, 17, 40, 41, 57, 100};
        for (bool guest : {true, false})
            for (uint32_t es : sizes)
                for (uint32_t off : offsets)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    auto &runtime = env.scope.runtime;
                    const auto old = runtime.hasFunction(stubAddress(0)) ? runtime.lookupFunction(stubAddress(0)) : PS2Runtime::RecompiledFunction{};
                    GA2T_CHECK(runtime.registerFunction(stubAddress(0), &cmpHandler));
                    for (int n : counts)
                        for (int pattern_ = 0; pattern_ < 6; ++pattern_)
                        {
                            const uint32_t base = kArray + off;
                            const uint32_t bytes = static_cast<uint32_t>(n) * es;
                            std::vector<uint8_t> host(0x1000u, 0u), guestImage;
                            // the keys: the key lives in the first four bytes (or the only byte for size 1)
                            uint32_t seed = 12345u + static_cast<uint32_t>(n) * 977u + static_cast<uint32_t>(pattern_) * 31u + es;
                            for (int i = 0; i < n; ++i)
                            {
                                seed = seed * 1664525u + 1013904223u;
                                int32_t key;
                                switch (pattern_)
                                {
                                case 0: key = static_cast<int32_t>(seed >> 8) % 1000 - 500; break;
                                case 1: key = i; break;
                                case 2: key = n - i; break;
                                case 3: key = 7; break;
                                case 4: key = static_cast<int32_t>((seed >> 12) % 3); break;
                                default: key = std::min(i, n - 1 - i); break;
                                }
                                uint8_t *e = host.data() + static_cast<uint32_t>(i) * es;
                                for (uint32_t b = 0; b < es; ++b)
                                    e[b] = static_cast<uint8_t>(seed >> (8u * (b % 4u))) ^ static_cast<uint8_t>(b * 17u + static_cast<uint32_t>(i));
                                if (es >= 4)
                                    std::memcpy(e, &key, 4);
                            }
                            if (es < 4)
                                continue; // the comparison reads four bytes: sizes below 4 are not used with this handler
                            env.prepare();
                            std::memcpy(mem(base), host.data(), bytes);
                            g_log.clear();
                            g_base = base;
                            Ref ref{host, base, {}, es, 0};
                            ref.sort(0, n, es);
                            (void)invoke<&Libc_qsort>(env, guest, kAddr_Libc_qsort, static_cast<uint64_t>(base), static_cast<uint32_t>(n),
                                                      static_cast<uint64_t>(es), static_cast<uint64_t>(stubAddress(0)));
                            GA2T_CHECK(std::memcmp(mem(base), host.data(), bytes) == 0);
                            GA2T_CHECK(g_log == ref.log);
                            if (g_log != ref.log || std::memcmp(mem(base), host.data(), bytes) != 0)
                            {
                                std::fprintf(stderr, "[t116] qsort mismatch: es %u off %u n %d pattern %d (calls %zu vs %zu)\n", es, off, n, pattern_,
                                             g_log.size(), ref.log.size());
                                return counters().failures - before;
                            }
                            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
                            for (unsigned r = 0; r < 8u; ++r)
                                GA2T_CHECK(get64(kStack - 0xc0u + 0x70u + 8u * r) == pattern(16u + r));
                            GA2T_CHECK(get64(kStack - 0xc0u + 0xb0u) == pattern(30) && get64(kStack - 0xc0u + 0xb8u) == kReturn);
                        }
                    runtime.registerFunction(stubAddress(0), old);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116Qsort);
}
GA2_END_DISC_NS
