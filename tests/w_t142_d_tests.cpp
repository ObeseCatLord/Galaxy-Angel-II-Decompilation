// t142: art-free test of C00292 (src/common/w_t142_ring.cpp). The two callbacks are stubs (tests/w_t115_support.h); the per-item
// stub copies the NUL-terminated buffer it is given. Libc_memcpy is the real native.
#include "ga2gen.h"

#include "w_t128_support.h"

#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900000u, kRing = 0x00a00000u;
        std::vector<std::string> g_items;
        void captureItem(unsigned stub, R5900Context *ctx)
        {
            if (stub != 1u)
                return;
            std::string s;
            for (uint32_t a = static_cast<uint32_t>(get(*ctx, 6u)); ::ga2::load<uint8_t>(a) != 0u; ++a)
                s.push_back(static_cast<char>(::ga2::load<uint8_t>(a)));
            g_items.push_back(s);
        }

        struct Case
        {
            int32_t enable, ringPtr, size, count, start, fill, read, limit, step, base;
            bool first, each;
        };

        int runDrain()
        {
            EnvGuard guard;
            const int before = counters().failures;
            const std::vector<Case> cases = {
                {1, 1, 6, 4, 5, 7, 2, 3, 3, 100, true, true},   // n = 3 from index (5 + 2) % 4 = 3: items 3, 0, 1
                {1, 1, 6, 4, 0, 9, 0, 100, 1, -5, true, true},  // n = 9 > count: the index wraps, items 0 .. 3, 0 .. 3, 0
                {1, 1, 6, 4, 1, 2, 2, 5, 2, 7, false, true},    // nothing available: no items
                {1, 1, 6, 4, 1, 1, 2, 5, 2, 7, true, true},     // negative available: the first callback still runs, no items
                {1, 1, 6, 4, 2, 6, 1, 2, 4, 0, true, false},    // no per-item callback
                {1, 1, 6, 4, 2, 6, 1, 2, 4, 0, false, false},   // neither
                {0, 1, 6, 4, 2, 6, 1, 2, 4, 0, true, true},     // disabled
                {1, 0, 6, 4, 2, 6, 1, 2, 4, 0, true, true},     // no ring
            };
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    g_items.clear();
                    // four items "i0abc" style, 6 bytes each (5 characters and the byte the native overwrites with 0)
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const char text[7] = {static_cast<char>('A' + i), 'x', 'y', 'z', static_cast<char>('0' + i), '!', 0};
                        for (uint32_t k = 0; k < 6u; ++k)
                            ::ga2::store<uint8_t>(kRing + 6u * i + k, static_cast<uint8_t>(text[k]));
                    }
                    put32(kObj + 0x00u, static_cast<uint32_t>(c.enable));
                    put32(kObj + 0x04u, 0x11110000u);
                    put32(kObj + 0x08u, static_cast<uint32_t>(c.base));
                    put32(kObj + 0x0Cu, static_cast<uint32_t>(c.size));
                    put32(kObj + 0x10u, static_cast<uint32_t>(c.limit));
                    put32(kObj + 0x14u, c.ringPtr ? kRing : 0u);
                    put32(kObj + 0x1Cu, static_cast<uint32_t>(c.count));
                    put32(kObj + 0x20u, static_cast<uint32_t>(c.start));
                    put32(kObj + 0x24u, static_cast<uint32_t>(c.fill));
                    put32(kObj + 0x28u, static_cast<uint32_t>(c.read));
                    put32(kObj + 0x30u, c.each ? stubAddress(1) : 0u);
                    put32(kObj + 0x34u, c.first ? stubAddress(0) : 0u);
                    put32(kObj + 0x38u, 7u);
                    put32(kObj + 0x3Cu, static_cast<uint32_t>(c.step));
                    stubs().effect = &captureItem;
                    const uint64_t t0 = 0x0123456789abcdefull;
                    invoke<&Common_DrainRing_C00292>(env, guest, kAddr_Common_DrainRing_C00292, gptr<void>(kObj), t0);
                    int32_t n = c.fill - c.read;
                    if (c.limit < n)
                        n = c.limit;
                    const bool active = c.enable != 0 && c.ringPtr != 0;
                    std::vector<std::string> want;
                    unsigned calls = 0;
                    if (active)
                    {
                        if (c.first)
                        {
                            ++calls;
                            const Seen &s = stubs().seen[0];
                            GA2T_CHECK(s.stub == 0u);
                            GA2T_CHECK(s.a0 == sx(0x11110000u - 4u) && s.a1 == sx(static_cast<uint32_t>(c.base - 4)));
                            GA2T_CHECK(s.a2 == sx(static_cast<uint32_t>(c.size * 7 + 8)) && s.a3 == sx(static_cast<uint32_t>(n * c.step + 8)));
                        }
                        if (c.each && n > 0)
                        {
                            int32_t index = (c.start + c.read) % c.count;
                            for (int32_t i = 0; i < n; ++i)
                            {
                                want.push_back(std::string{static_cast<char>('A' + index), 'x', 'y', 'z', static_cast<char>('0' + index), '!'});
                                const Seen &s = stubs().seen[calls + static_cast<unsigned>(i)];
                                GA2T_CHECK(s.stub == 1u);
                                GA2T_CHECK(s.a0 == sx(0x11110000u) && s.a1 == sx(static_cast<uint32_t>(c.base + i * c.step)));
                                GA2T_CHECK(s.a2 == kStack - 0x440u && s.sp == kStack - 0x440u - kCalloutGap);
                                index = (index + 1) % c.count;
                            }
                            calls += static_cast<unsigned>(n);
                        }
                    }
                    GA2T_CHECK(stubs().seen.size() == calls);
                    GA2T_CHECK(g_items == want);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
    }

    int runW142DrainC00292() { return runDrain(); }
    GA2T_REGISTER(runW142DrainC00292);
}
GA2_END_DISC_NS
