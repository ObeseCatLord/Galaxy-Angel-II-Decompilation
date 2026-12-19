// t133 (part 2): art-free tests of C03702, C00049 (src/game/w_t133_objects.cpp), C06240, C06286, C06287, C06297
// (src/game/w_t133_delegates.cpp) and C04992 (src/axl/w_t133_clump.cpp). Each case runs as a guest entry and as a C++ call; indirect
// callees are stubs in the test function table; native callees run for real on synthetic guest memory. g_env.ctx is restored on
// every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t126.h"
#include "ga2/data_addr_wave_t133.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t127_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint64_t kResult = 0x8877665544332211ull;
        uint64_t g_regs[2] = {0, 0};
        void captureRegs(unsigned, R5900Context *ctx)
        {
            g_regs[0] = get(*ctx, 8u); // t0
            g_regs[1] = get(*ctx, 9u); // t1
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    // ------------------------------------------------------------------------------------------------ C03702
    int runW133IntefaceMgrDtor()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CIntefaceMgr_t133 == 0x2d0000u + 0x6150u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CIntefaceMgr_t133 == 0x2f0000u + 0x2968u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CIntefaceMgr_t133 == 0x2d0000u + 0x7c98u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CIntefaceMgr_t133 == 0x300000u + 0xba8u);
#else
        GA2T_CHECK(kData_Vtbl_CIntefaceMgr_t133 == 0x2f0000u + 0x3a28u);
#endif
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x10000u, kSentinel = 0x1234abcdu;
        const std::vector<Range> ranges = {{kData_Heap_Default - 0x100u, 0x300u}, {kBlock, 0x1800u}};
        const uint32_t flagSets[] = {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu, 0xabcd0000u, 0xabcd0001u};
        for (uint32_t flags : flagSets)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                seedHeap(kData_Heap_Default, kBlock, kBlockSize);
                put32(kData_Word_C03703_Cleared, kSentinel);
                const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x50u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                for (uint32_t i = 0; i < 17u; ++i)
                    put32(self + 4u + 4u * i, kSentinel);
                put32(self, 0xdeadbeefu);
                const auto start = grab(ranges);
                // the listing's order on the same image: vtable store, C03703(self), C00060(self) when bit 0 of flags is set
                put32(self, kData_Vtbl_CIntefaceMgr_t133);
                Game_ReleaseRaHandleWords_C03703(gptr<void>(self));
                const uint64_t expectedResult = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                const auto expected = grab(ranges);
                restore(ranges, start);
                const uint64_t got = invoke<&AdvMode_CIntefaceMgr_vfn_1>(env, guest, kAddr_AdvMode_CIntefaceMgr_vfn_1, gptr<void>(self), flags);
                GA2T_CHECK(grab(ranges) == expected);
                GA2T_CHECK(got == expectedResult);
                if ((flags & 1u) == 0u)
                {
                    GA2T_CHECK(get32(self) == kData_Vtbl_CIntefaceMgr_t133 && got == 0u);
                    // the frame: s0 +0, s1 +8, ra +0x10 (the heap release below may reuse the stack, so only without it)
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133IntefaceMgrDtor);

    // ------------------------------------------------------------------------------------------------ C00049
    int runW133SceneControlVfn12()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kSelf = 0x00900000u, kVec = 0x00910000u, kObjects = 0x00920000u, kVt = 0x00922000u;
        struct Case
        {
            uint32_t count;
            uint32_t nullMask; // bit k: record k holds no object
        };
        const Case cases[] = {{0u, 0u}, {1u, 0u}, {2u, 0u}, {3u, 0u}, {3u, 2u}, {4u, 5u}, {2u, 3u}};
        for (const Case &c : cases)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kSelf + 0x14u, 0x77777777u);
                put32(kSelf + 0x18u, kVec);
                put32(kSelf + 0x1cu, kVec + 8u * c.count);
                put16(kVt + 0x38u, 0x20u);
                put32(kVt + 0x3cu, stubAddress(0));
                for (uint32_t k = 0; k < c.count; ++k)
                {
                    const uint32_t object = kObjects + 0x100u * k;
                    put32(object + 4u, kVt);
                    put32(kVec + 8u * k, ((c.nullMask >> k) & 1u) != 0u ? 0u : object);
                    put32(kVec + 8u * k + 4u, 0x1badf00du + k);
                }
                stubs().results[0] = {7u};
                const uint64_t got = invoke<&CSceneControl_vfn_12>(env, guest, kAddr_CSceneControl_vfn_12, gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                // the records are released from the last to the first; every object gets (object + 0x20, 3, object)
                std::vector<uint32_t> order;
                for (uint32_t k = c.count; k-- > 0u;)
                    if (((c.nullMask >> k) & 1u) == 0u)
                        order.push_back(kObjects + 0x100u * k);
                GA2T_CHECK(seen.size() == order.size());
                for (size_t i = 0; i < order.size() && i < seen.size(); ++i)
                    GA2T_CHECK(seen[i].a0 == order[i] + 0x20u && seen[i].a1 == 3u && seen[i].a2 == order[i]);
                for (uint32_t k = 0; k < c.count; ++k)
                {
                    GA2T_CHECK(get32(kVec + 8u * k) == 0u);
                    GA2T_CHECK(get32(kVec + 8u * k + 4u) == 0x1badf00du + k);
                }
                GA2T_CHECK(get32(kSelf + 0x18u) == kVec && get32(kSelf + 0x1cu) == kVec && get32(kSelf + 0x14u) == 0x77777777u);
                GA2T_CHECK(got == sx(kVec));
                // frame 0x40: the end word copy was popped to the begin, the begin copy, the dead iterator word, s0 +0x30, ra +0x38
                GA2T_CHECK(get32(kStack - 0x40u) == kVec && get32(kStack - 0x30u) == kVec && get32(kStack - 0x20u) == kVec);
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133SceneControlVfn12);

    // ------------------------------------------------------------------------------------------------ the delegates
    namespace
    {
        struct DelegateCase
        {
            int16_t adjust, index, tableOffset, entryAdjust;
        };
        constexpr uint32_t kObject = 0x00930100u, kTable = 0x00940000u;

        template <auto Fn>
        void delegateCase(bool guest, uint32_t entry, uint32_t record, uint32_t fallback, bool shifted, const DelegateCase &c)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            Bind fixed(env.scope.runtime, fallback, &stubHandler<2>);
            GA2T_CHECK(fixed.registered);
            put16(record, static_cast<uint16_t>(c.adjust));
            put16(record + 2u, static_cast<uint16_t>(c.index));
            put16(record + 4u, static_cast<uint16_t>(c.tableOffset));
            // index >= 0: the table word at object + tableOffset, its entry index - 1 (function upper word, halfword adjustment low)
            put32(kObject + static_cast<uint32_t>(static_cast<int32_t>(c.tableOffset)), kTable);
            if (c.index >= 0)
            {
                const uint32_t e = kTable + 8u * static_cast<uint32_t>(c.index) - 8u;
                put16(e, static_cast<uint16_t>(c.entryAdjust));
                put32(e + 4u, stubAddress(0));
            }
            stubs().results[0] = {kResult};
            stubs().results[2] = {kResult ^ 0xffull};
            stubs().effect = &captureRegs;
            g_regs[0] = g_regs[1] = 0;
            const uint64_t a0 = 0x1111222233334444ull, a1 = 0x5555666677778888ull, a2 = 0x99990000aaaabbbbull, a3 = 0xccccddddeeeeffffull;
            const uint64_t got = invoke<Fn>(env, guest, entry, a0, a1, a2, a3, gptr<void>(kObject));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                const int32_t offset = c.index < 0 ? c.adjust : c.adjust + c.entryAdjust;
                GA2T_CHECK(seen[0].stub == (c.index < 0 ? 2u : 0u));
                GA2T_CHECK(seen[0].a0 == sx(kObject + static_cast<uint32_t>(offset)));
                if (shifted)
                    GA2T_CHECK(seen[0].a1 == a0 && seen[0].a2 == a1 && seen[0].a3 == a2 && g_regs[0] == a3);
                GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
            }
            GA2T_CHECK(got == (c.index < 0 ? kResult ^ 0xffull : kResult));
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        template <auto Fn>
        int delegateCases(const char *name, uint32_t entry, uint32_t record, uint32_t fallback, bool shifted)
        {
            const int before = counters().failures;
            const int checks0 = counters().checks;
            const DelegateCase cases[] = {{0x30, -1, 0x10, 0}, {-0x20, -1, -0x40, 0}, {0x20, 1, 0x10, 0x40}, {-0x10, 3, -0x40, -0x30},
                                          {0, 2, 0x10, 0}, {0x7ff0, 1, -0x40, -0x7000}};
            for (bool guest : {true, false})
                for (const DelegateCase &c : cases)
                    delegateCase<Fn>(guest, entry, record, fallback, shifted, c);
            return report(name, before, checks0);
        }
    }

    namespace
    {
        // (record address, fixed function address) per disc from the listings' lui / addiu pairs
        struct Addrs
        {
            uint32_t record, fallback;
        };
        constexpr Addrs pick(Addrs zettai, Addrs mugen1, Addrs mugen2, Addrs eigou1, Addrs eigou2)
        {
#if GA2_DISC_IS(ZETTAI)
            (void)mugen1; (void)mugen2; (void)eigou1; (void)eigou2;
            return zettai;
#elif GA2_DISC_IS(MUGEN_1)
            (void)zettai; (void)mugen2; (void)eigou1; (void)eigou2;
            return mugen1;
#elif GA2_DISC_IS(MUGEN_2)
            (void)zettai; (void)mugen1; (void)eigou1; (void)eigou2;
            return mugen2;
#elif GA2_DISC_IS(EIGOU_1)
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou2;
            return eigou1;
#else
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou1;
            return eigou2;
#endif
        }
    }

    int runW133DelegateC06240()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x2c20u, 0x140000u - 0x3a50u}, {0x300000u - 0x6378u, 0x140000u - 0x28f8u},
                                 {0x2e0000u - 0x1018u, 0x140000u - 0x2f08u}, {0x300000u + 0x7ef8u, 0x140000u - 0x2c78u},
                                 {0x300000u - 0x5048u, 0x140000u - 0x1b30u});
        GA2T_CHECK(kData_Rec_C06240_t133 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06240>(__func__, kAddr_Game_CallStaticDelegateShifted_C06240, a.record, a.fallback, true);
    }
    GA2T_REGISTER(runW133DelegateC06240);

    int runW133DelegateC06286()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x21d0u, 0x150000u - 0x41c8u}, {0x300000u - 0x56e0u, 0x14f370u}, {0x2e0000u - 0x620u, 0x150000u - 0x3960u},
                                 {0x308d28u, 0x150bf8u}, {0x2fbc30u, 0x14ff88u});
        GA2T_CHECK(kData_Rec_C06286_t133 == a.record);
        return delegateCases<&Game_CallStaticDelegate_C06286>(__func__, kAddr_Game_CallStaticDelegate_C06286, a.record, a.fallback, false);
    }
    GA2T_REGISTER(runW133DelegateC06286);

    int runW133DelegateC06287()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x21c8u, 0x150000u - 0x2770u}, {0x300000u - 0x56d8u, 0x150000u + 0xdb8u},
                                 {0x2e0000u - 0x618u, 0x150000u - 0x1f08u}, {0x308d30u, 0x152628u}, {0x300000u - 0x43c8u, 0x150000u + 0x19d0u});
        GA2T_CHECK(kData_Rec_C06287_t133 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06287>(__func__, kAddr_Game_CallStaticDelegateShifted_C06287, a.record, a.fallback, true);
    }
    GA2T_REGISTER(runW133DelegateC06287);

    int runW133DelegateC06297()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x17a8u, 0x150000u + 0x2b88u}, {0x300000u - 0x4c48u, 0x150000u + 0x6968u}, {0x2e0408u, 0x153470u},
                                 {0x3097a8u, 0x158950u}, {0x300000u - 0x3828u, 0x150000u + 0x7800u});
        GA2T_CHECK(kData_Rec_C06297_t133 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06297>(__func__, kAddr_Game_CallStaticDelegateShifted_C06297, a.record, a.fallback, true);
    }
    GA2T_REGISTER(runW133DelegateC06297);

    // ------------------------------------------------------------------------------------------------ C04992
    int runW133CopyClumpEntries()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kA0 = 0x00900000u, kA1 = 0x00910000u, kA2 = 0x00920000u, kOffset = 0x200u, kSrc = 0x00930000u, kBlock = 0x00940000u,
                           kKeys = 0x00950000u, kClump = 0x00960000u, kEntry = 0x90u;
        const uint32_t counts[] = {0u, 1u, 2u, 3u, 5u};
        for (uint32_t n : counts)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kData_Word_C04994_Offset_t133, kOffset);
                put32(kData_Word_C04992_ElemSize_t133, kEntry);
                put32(kA1 + kOffset, n == 0u ? 0u : kSrc);
                put32(kA1 + kOffset + 4u, n);
                put32(kA0 + kOffset, 0xddddddddu);
                put32(kA0 + kOffset + 4u, 0xeeeeeeeeu);
                // the clump of a0: two entries of 0xc0 bytes, keys 0x1001 and 0x1002
                put32(kA0 + 4u, kClump);
                put32(kA0 + 8u, 2u);
                put32(kClump, 0x1001u);
                put32(kClump + 0xc0u, 0x1002u);
                put32(kKeys, 0x1001u);
                put32(kKeys + 4u, 0x7777u);
                put32(kKeys + 8u, 0x1002u);
                // the source entries: marker word +0 (zero for entry 1), key pointer word +4, filler elsewhere
                const uint32_t keyPointer[5] = {kKeys, 0u, kKeys + 4u, kKeys + 8u, 0u};
                const uint32_t keyEntry[5] = {kClump, 0u, 0u, kClump + 0xc0u, 0u}; // what the search finds for them
                std::vector<uint8_t> expected(kEntry * (n == 0u ? 1u : n), 0xaau);
                for (uint32_t k = 0; k < n; ++k)
                    for (uint32_t j = 0; j < kEntry / 4u; ++j)
                    {
                        uint32_t word = 0xa0000000u + 0x100u * k + j;
                        if (j == 0u)
                            word = k == 1u ? 0u : 0x11110000u + k;
                        else if (j == 1u)
                            word = keyPointer[k];
                        put32(kSrc + kEntry * k + 4u * j, word);
                        if (j == 1u)
                            word = keyEntry[k];
                        else if (j == 2u)
                            word = 0; // set below
                        std::memcpy(expected.data() + kEntry * k + 4u * j, &word, 4);
                    }
                for (uint32_t k = 0; k < n; ++k)
                {
                    // word +8 links to the next entry when that one's first word is not zero; the last is 0
                    uint32_t link = 0u;
                    if (k + 1u < n)
                    {
                        const uint32_t nextMarker = k + 1u == 1u ? 0u : 0x11110000u + k + 1u;
                        link = nextMarker != 0u ? kBlock + kEntry * (k + 1u) : 0u;
                    }
                    std::memcpy(expected.data() + kEntry * k + 8u, &link, 4);
                }
                for (uint32_t i = 0; i < kEntry * 5u; i += 4u)
                    put32(kBlock + i, 0xaaaaaaaau);
                put32(kA2, 0x80001234u);
                put32(kA2 + 4u, stubAddress(0));
                stubs().results[0] = {0x5566778800000000ull | kBlock};
                stubs().effect = &captureRegs;
                g_regs[0] = g_regs[1] = 0;
                const uint64_t got = invoke<&Axl_CopyClumpEntries_C04992>(env, guest, kAddr_Axl_CopyClumpEntries_C04992, gptr<void>(kA0),
                                                                          gptr<void>(kA1), gptr<void>(kA2));
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == 1u);
                if (n == 0u)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(kA0 + kOffset) == 0u && get32(kA0 + kOffset + 4u) == 0u);
                }
                else
                {
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(0x80001234u) && seen[0].a1 == kEntry * n && seen[0].a2 == 0x10u);
                        GA2T_CHECK(seen[0].a3 == kData_Str_C04992_A_t133 && g_regs[0] == kData_Str_C04994_t133 && g_regs[1] == 0x126u);
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x30u - kCalloutGap);
                    }
                    GA2T_CHECK(get32(kA0 + kOffset) == kBlock && get32(kA0 + kOffset + 4u) == n);
                    GA2T_CHECK(std::memcmp(mem(kBlock), expected.data(), expected.size()) == 0);
                    // nothing behind the copied entries was touched
                    for (uint32_t i = kEntry * n; i < kEntry * 5u; i += 4u)
                        GA2T_CHECK(get32(kBlock + i) == 0xaaaaaaaau);
                    // frame 0x30: s0 .. s4 at +0 .. +0x20, ra +0x28
                    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                               get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == pattern(20) && get64(kStack - 8u) == kReturn);
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW133CopyClumpEntries);
}
GA2_END_DISC_NS
