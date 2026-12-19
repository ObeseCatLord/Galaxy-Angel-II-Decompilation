// t118 part B: the keyed list walk C00861.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kTab = 0x00950000u;   // the 512 entry table (0x1000 bytes are enough)
        constexpr uint32_t kHead = 0x00952000u;  // list head object P
        constexpr uint32_t kObjs[3] = {0x00953000u, 0x00954000u, 0x00955000u};
        constexpr uint32_t kVt = 0x00956000u;
        uint32_t g_clobber = 0; // stub 0 rewrites the link word of object 0 to this when nonzero
        void clobberLink(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_clobber != 0u)
                put32(kObjs[0] + 4u, g_clobber);
        }
    }

    int runW118KeyedList()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t key;
            uint32_t keyWord;   // the table's key word at the slot
            uint32_t head;      // the list head pointer stored at the slot (0: none)
            unsigned objects;   // how many objects the list holds (0..3)
            uint64_t r[3];
            uint32_t expect;
            unsigned calls;
            bool clobber;
        };
        constexpr uint64_t kBig = 0x100000000ull;
        const Case cases[] = {
            {0x1234, 0x1234, kHead, 3, {0, 0, 0}, 0u, 3u, false},
            {0x1234, 0x1234, kHead, 3, {0, 1, 0}, 0xb0b0b0b1u, 2u, false},   // second object hits: its +0xc word
            {0x1234, 0x1234, kHead, 3, {kBig, 1, 1}, 0xa0a0a0a1u, 1u, false}, // whole v0 tested; first hit stops
            {0x1234, 0x1234, kHead, 3, {0, 0, 0x8000000000000000ull}, 0xc0c0c0c1u, 3u, false},
            {0x1234, 0x1234, kHead, 0, {0, 0, 0}, 0u, 0u, false},             // empty list: the first link is the end
            {0x1234, 0x1234, 0, 3, {1, 1, 1}, 0u, 0u, false},                  // no head pointer at the slot
            {0x1234, 0x1235, kHead, 3, {1, 1, 1}, 0u, 0u, false},             // key word differs
            {kBig | 0x1234, 0x1234, kHead, 3, {1, 1, 1}, 0u, 0u, false},      // whole register compared
            {0xfffffffffffffe00ull, 0xfffffe00u, kHead, 3, {0, 0, 1}, 0xc0c0c0c1u, 3u, false}, // sign-extended key word, slot 0
            {0x00000000fffffe00ull, 0xfffffe00u, kHead, 3, {1, 1, 1}, 0u, 0u, false},
            {0x1ff, 0x1ff, kHead, 3, {1, 0, 0}, 0xa0a0a0a1u, 1u, false},      // last slot
            {0x1234, 0x1234, kHead, 3, {0, 0, 0}, 0u, 3u, true},               // the next link is read before the call (clobbering it does not cut the walk)
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t index = static_cast<uint32_t>(c.key) & 0x1ffu;
                put32(kData_Ptr_Table_2badf0, kTab);
                const uint32_t end = kTab + 0x20u;
                put32(kTab + 0x82cu + 4u * index, c.keyWord);
                put32(kTab + 0x2cu + 4u * index, c.head);
                // the list: links at object + 4, first link at head + 4, last next = end
                put32(kHead + 4u, c.objects ? kObjs[0] + 4u : end);
                for (unsigned i = 0; i < 3u; ++i)
                {
                    put32(kObjs[i] + 4u, i + 1u < c.objects ? kObjs[i + 1] + 4u : end);
                    put32(kObjs[i] + 0xcu, 0xa0a0a0a1u + 0x10101010u * i);
                    put32(kObjs[i] + 0u, kVt + 0x100u * i);
                    put16(kVt + 0x100u * i + 0x30u, static_cast<uint16_t>(i == 1u ? -0x20 : 0x8 * i));
                    put32(kVt + 0x100u * i + 0x34u, stubAddress(i));
                    // a decoy in the neighbouring slots
                    put32(kVt + 0x100u * i + 0x2cu, 0xdeadbeefu);
                    put32(kVt + 0x100u * i + 0x38u, 0xdeadbeefu);
                }
                // object words at +0xc: 0xa0a0a0a1, 0xb0b0b0b1, 0xc0c0c0c1
                stubs().results[0] = {c.r[0]};
                stubs().results[1] = {c.r[1]};
                stubs().results[2] = {c.r[2]};
                g_clobber = c.clobber ? end : 0u;
                stubs().effect = &clobberLink;
                const uint64_t got = invoke<&Common_FindKeyedObject_C00861>(env, guest, kAddr_Common_FindKeyedObject_C00861, uint64_t{0x7777777700000000ull},
                                                                          c.key);
                GA2T_CHECK(got == sx(c.expect));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == c.calls);
                for (std::size_t n = 0; n < seen.size() && n < 3u; ++n)
                {
                    const Seen &s = seen[n];
                    GA2T_CHECK(s.stub == n);
                    const int32_t adjust = n == 1u ? -0x20 : 0x8 * static_cast<int32_t>(n);
                    GA2T_CHECK(s.a0 == sx(kObjs[n] + static_cast<uint32_t>(adjust)));
                    GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                    GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == pattern(18u) && s.frame[3] == kReturn);
                }
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
                g_clobber = 0u;
                stubs().effect = nullptr;
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118KeyedList);

    namespace
    {
        constexpr uint32_t kArr = 0x00960000u, kArr2 = 0x00961000u, kSelfC = 0x00962000u;
        constexpr uint32_t kPanels[2] = {0x00963000u, 0x00964000u}, kPanelTable = 0x00965000u, kPanel2 = 0x00966000u;
        uint32_t g_f13[2];
        unsigned g_n = 0;
        bool g_swap = false;
        void recordF13(unsigned stub, R5900Context *ctx)
        {
            g_f13[stub & 1u] = floatBitsOf(ctx->f[13]);
            ++g_n;
            if (stub == 0u && g_swap)
                put32(kData_Ptr_Array_2bceac, kArr2); // the table pointer is read again for the second panel
        }
    }

    // C01096: panels i = 0, 1 of the table at +8 / +0xc.
    int runW118PairSlot()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t scroll, f12a, f12b;
        };
        const Case cases[] = {{0x0, 0x0, 0x44200000}, {0x3fc00000, 0xbfc00000, 0x441fa000}, {0xc0500000, 0x40500000, 0x4420d000},
                              {0x44200000, 0xc4200000, 0x0}, {0x4e6e6b28, 0xce6e6b28, 0xce6e6b1e}, {0x3dcccccd, 0xbdcccccd, 0x441ff99a},
                              {0x80000000, 0x0, 0x44200000}, {0x4b800000, 0xcb800000, 0xcb7ffd80}, {0x0da24260, 0x8da24260, 0x44200000}};
        for (bool guest : {true, false})
            for (int mask = 0; mask < 4; ++mask)
                for (int swap = 0; swap < 2; ++swap)
                    for (const Case &c : cases)
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        put32(kData_Ptr_Array_2bceac, kArr);
                        put32(kArr + 8u, (mask & 1) ? kPanels[0] : 0u);
                        put32(kArr + 12u, (mask & 2) ? kPanels[1] : 0u);
                        put32(kArr2 + 8u, 0u);
                        put32(kArr2 + 12u, (mask & 2) ? kPanel2 : 0u);
                        put32(kSelfC + 0x18u, c.scroll);
                        for (unsigned i = 0; i < 2u; ++i)
                        {
                            put32(kPanels[i] + 0x18u, kPanelTable + 0x100u * i);
                            put16(kPanelTable + 0x100u * i + 0x30u, static_cast<uint16_t>(i ? -0x10 : 0x18));
                            put32(kPanelTable + 0x100u * i + 0x34u, stubAddress(i));
                            put32(kPanelTable + 0x100u * i + 0x38u, 0xdeadbeefu);
                        }
                        put32(kPanel2 + 0x18u, kPanelTable + 0x200u);
                        put16(kPanelTable + 0x230u, 0x4u);
                        put32(kPanelTable + 0x234u, stubAddress(1));
                        g_n = 0;
                        g_swap = swap != 0;
                        g_f13[0] = g_f13[1] = 0xffffffffu;
                        stubs().effect = &recordF13;
                        (void)invoke<&Game_CallPairSlot30_C01096>(env, guest, kAddr_Game_CallPairSlot30_C01096, gptr<void>(kSelfC));
                        const auto &seen = stubs().seen;
                        const bool second = (mask & 2) != 0;
                        // with the swap, the second panel comes from the second table (kPanel2, its own vtable and stub 1)
                        std::size_t want = ((mask & 1) ? 1u : 0u) + (second ? 1u : 0u);
                        GA2T_CHECK(seen.size() == want);
                        std::size_t n = 0;
                        if (seen.size() == want)
                        {
                            if (mask & 1)
                            {
                                const Seen &s = seen[n++];
                                GA2T_CHECK(s.stub == 0u && s.a0 == sx(kPanels[0] + 0x18u));
                                GA2T_CHECK(s.f12 == c.f12a && g_f13[0] == 0u && s.f20 == 0x44200000u);
                                GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                                GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == pattern(18u) &&
                                           s.frame[3] == kReturn && static_cast<uint32_t>(s.frame[4]) == 0x3f000000u + 20u);
                            }
                            if (second)
                            {
                                const Seen &s = seen[n++];
                                const uint32_t panel = (swap && (mask & 1)) ? kPanel2 : kPanels[1];
                                const int32_t adjust = (swap && (mask & 1)) ? 4 : -0x10;
                                GA2T_CHECK(s.stub == 1u && s.a0 == sx(panel + static_cast<uint32_t>(adjust)));
                                GA2T_CHECK(s.f12 == c.f12b && g_f13[1] == 0u && s.f20 == 0x44200000u);
                            }
                        }
                        GA2T_CHECK(env.preserved());
                        if (guest)
                            GA2T_CHECK(env.ctx.pc == kReturn);
                        g_swap = false;
                        stubs().effect = nullptr;
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118PairSlot);
}
GA2_END_DISC_NS
