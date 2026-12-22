// t164: art-free tests of the delegate trampolines C06252 / C06276 / C06611, the list count C06435, the bounded store C04511,
// the direction angles C00766 and the listed-object release C02289. Expected values come from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t164.h"
#include "w_t115_support.h"

#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kObj = 0x00910000u, kVt = 0x00920000u;
        uint64_t sx164(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct DelegateCase164
        {
            int16_t adjust;
            uint16_t index;
            uint16_t vtableOffset;
            uint32_t entryLow;
            uint32_t object;
            uint32_t a0; // by hand from the listing
        };

        template <auto Fn>
        void delegateCases(uint32_t entryAddress)
        {
            constexpr uint64_t kResult = 0x8877665544332211ull;
            const DelegateCase164 cases[] = {
                {-0x20, 0xffffu, 0u, 0u, kObj, kObj - 0x20u},
                {0x24, 0x8000u, 0u, 0u, 0x80910000u, 0x80910024u},
                {0x24, 0u, 0x10u, 0x1234fff0u, kObj, kObj + 0x14u}, // index 0 is not negative: the entry at vtable - 8
                {-4, 1u, 0x10u, 0xabcd0020u, kObj, kObj + 0x1cu},
                {0, 3u, 0xfff0u, 0x00007ff0u, kObj + 0x100u, kObj + 0x80f0u},
                {0x7fff, 4u, 0x10u, 0x00008000u, kObj, kObj - 1u},
            };
            for (const bool guest : {true, false})
                for (const DelegateCase164 &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    env.prepare();
                    const bool direct = static_cast<int16_t>(c.index) < 0;
                    put32(kSelf + 0x48u, c.object);
                    put16(kSelf + 0x4cu, static_cast<uint16_t>(c.adjust));
                    put16(kSelf + 0x4eu, c.index);
                    if (direct)
                        put32(kSelf + 0x50u, stubAddress(2u));
                    else
                    {
                        put32(kSelf + 0x50u, 0x77770000u | c.vtableOffset);
                        put32(c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.vtableOffset))), kVt);
                        put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                    }
                    stubs().results[2] = {kResult};
                    const uint64_t got = invoke<Fn>(env, guest, entryAddress, gptr<void>(kSelf));
                    GA2T_CHECK(got == kResult);
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.stub == 2u && s.a0 == sx164(c.a0));
                        GA2T_CHECK(s.sp == kStack - 0x10u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == kReturn);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // Swaps the context and arena back when a case is left.
        struct Guard164
        {
            std::remove_reference_t<decltype(::ga2::g_env)> env = ::ga2::g_env;
            ~Guard164() { ::ga2::g_env = env; }
        };
    }

    int runW164Delegates()
    {
        Guard164 guard;
        const int before = counters().failures;
        delegateCases<&Game_CallMemberDelegate_C06252>(kAddr_Game_CallMemberDelegate_C06252);
        delegateCases<&Game_CallMemberDelegate_C06276>(kAddr_Game_CallMemberDelegate_C06276);
        delegateCases<&Game_CallMemberDelegate_C06611>(kAddr_Game_CallMemberDelegate_C06611);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164Delegates);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW164CountMemberList()
    {
        Guard164 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kList = 0x998u;
#else
        constexpr uint32_t kList = 0x890u;
#endif
        for (const bool guest : {true, false})
            for (const int32_t count : {0, 5, -3})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                std::memset(mem(kSelf), 0, 0xa00u);
                put32(kSelf + kList + 4u, kObj);
                put32(kSelf + kList + 8u, kObj + static_cast<uint32_t>(count * 4));
                const uint64_t got = invoke<&Game_CountMemberList_C06435>(env, guest, kAddr_Game_CountMemberList_C06435,
                                                                          gptr<void>(kSelf));
                GA2T_CHECK(static_cast<int32_t>(got) == count);
                GA2T_CHECK(!guest || (got == sx164(static_cast<uint32_t>(count)) && env.preserved()));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164CountMemberList);
#endif

    int runW164VmWord()
    {
        Guard164 guard;
        const int before = counters().failures;
        struct Case
        {
            int32_t count;
            int64_t index;
            bool stored;
        };
        const Case cases[] = {{4, 0, true},          {4, 3, true},    {4, 4, false},
                              {4, -1, false},        {0, 0, false},   {-1, 0, false},
                              {4, int64_t{1} << 32, false}, {4, INT64_MIN, false}, {4, static_cast<int64_t>(0xffffffff00000001ull), false}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                std::memset(mem(kObj), 0x33, 0x40u);
                put32(kSelf + 0x6cu, static_cast<uint32_t>(c.count));
                put32(kSelf + 0x74u, kObj);
                const uint64_t got = invoke<&Asn_SetVmWord_C04511>(env, guest, kAddr_Asn_SetVmWord_C04511, gptr<void>(kSelf), c.index,
                                                                   0xdeadbeefu);
                GA2T_CHECK(got == (c.stored ? 1u : 0u));
                for (uint32_t i = 0; i < 0x10u; ++i)
                    GA2T_CHECK(get32(kObj + 4u * i) ==
                               (c.stored && i == static_cast<uint32_t>(c.index) ? 0xdeadbeefu : 0x33333333u));
                GA2T_CHECK(!guest || env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164VmWord);

    int runW164PitchYaw()
    {
        Guard164 guard;
        const int before = counters().failures;
        const float vectors[][3] = {{3.0f, 4.0f, 12.0f}, {-1.5f, -2.0f, 0.25f}, {0.0f, 1.0f, 0.0f},
                                    {1e-3f, 0.7f, -1000.3f}, {0.0f, -0.0f, -0.0f}, {123456.7f, 89.01f, 0.333f}};
        for (const bool guest : {true, false})
            for (const bool alias : {false, true})
                for (const auto &v : vectors)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    const uint32_t out = alias ? kObj : kSelf;
                    put32(kSelf + 0xcu, 0x11111111u);
                    put32(kObj + 0xcu, 0x22222222u);
                    for (uint32_t i = 0; i < 3u; ++i)
                        put32(kObj + 4u * i, floatBitsOf(v[i]));
                    (void)invoke<&Common_PitchYawOfDirection_C00766>(env, guest, kAddr_Common_PitchYawOfDirection_C00766,
                                                                     gptr<float>(out), gptr<float>(kObj));
                    // the listing: out[2] = 0 first (in place this clears z), out[1] = yaw (in place this replaces y)
                    const float x = v[0];
                    const float z = alias ? 0.0f : v[2];
                    const float yaw = Libc_Atan2fWrapper_C05484(x, z);
                    const float y = alias ? yaw : v[1];
                    const float squares = z * z + x * x;
                    const float pitch = -Libc_Atan2fWrapper_C05484(y, std::sqrt(squares));
                    GA2T_CHECK(get32(out) == floatBitsOf(pitch));
                    GA2T_CHECK(get32(out + 4u) == floatBitsOf(yaw));
                    GA2T_CHECK(get32(out + 8u) == 0u);
                    GA2T_CHECK(get32(out + 0xcu) == (alias ? 0x22222222u : 0x11111111u));
                    GA2T_CHECK(!guest || env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164PitchYaw);

    int runW164ReleaseListed()
    {
        Guard164 guard;
        const int before = counters().failures;
        constexpr uint32_t kHeapBlock = 0x00b00000u, kOwner = 0x00b22000u, kSentinel = 0x00b23000u, kHolder = 0x00b21000u,
                           kKeyObject = 0x00b24000u, kKeyVtable = 0x00b25000u, kEntries = 0x00c02000u, kPoolNode = 0x00c03000u;
        for (const bool guest : {true, false})
            for (unsigned mask = 0; mask < 4u; ++mask) // bit 0: the object word +0x60; bit 1: the node word +0x64
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                ::t36test::seedHeap(kData_Heap_Default, kHeapBlock, 0x400u);
                const uint32_t first = C00022(gptr<void>(kData_Heap_Default), 0x20u, 16u, gptr<const char>(0u),
                                              gptr<const char>(0u), 0u).addr;
                const uint32_t second = C00022(gptr<void>(kData_Heap_Default), 0x20u, 16u, gptr<const char>(0u),
                                               gptr<const char>(0u), 0u).addr;
                // node pool: a free list of entries 0x100 apart, an empty used list, count 1
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kEntries + 0x100u * i + 0x10u, i < 3u ? kEntries + 0x100u * (i + 1u) : 0u);
                const uint32_t pool = kData_Obj_NodePool_C00038;
                put32(pool + 8u, kEntries);
                put32(pool + 0xcu, 0x5555u);
                put32(pool + 0x10u, 1u);
                put32(pool + 0x14u, 1u);
                put32(kData_Ptr_C02289_Holder_t164, kHolder);
                put32(kHolder + 4u, kOwner);
                // the circular list at +0x28 of the owner: node `first` holds the object's address, `second` another value
                put32(kOwner + 0x2cu, kSentinel);
                put32(kSentinel, first);
                put32(kSentinel + 4u, second);
                put32(first, second);
                put32(first + 4u, kSentinel);
                put32(first + 8u, kKeyObject);
                put32(second, kSentinel);
                put32(second + 4u, first);
                put32(second + 8u, 0x1234u);
                put32(kKeyObject + 0x1cu, kKeyVtable);
                put16(kKeyVtable + 8u, static_cast<uint16_t>(-0x10));
                put32(kKeyVtable + 0xcu, stubAddress(0));
                put32(kSelf + 0x60u, (mask & 1u) != 0u ? kKeyObject : 0u);
                put32(kSelf + 0x64u, (mask & 2u) != 0u ? kPoolNode : 0u);

                (void)invoke<&Game_ReleaseListedObject_C02289>(env, guest, kAddr_Game_ReleaseListedObject_C02289,
                                                               gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == ((mask & 1u) != 0u ? 1u : 0u));
                if ((mask & 1u) != 0u && seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx164(kKeyObject - 0x10u) && seen[0].a1 == 3u);
                    GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == kReturn);
                }
                if ((mask & 1u) != 0u)
                    GA2T_CHECK(get32(kSentinel) == second && get32(second + 4u) == kSentinel);
                else
                    GA2T_CHECK(get32(kSentinel) == first && get32(second + 4u) == first);
                if ((mask & 2u) != 0u)
                    GA2T_CHECK(get32(pool + 8u) == kEntries + 0x100u && get32(pool + 0x10u) == 2u && get32(kEntries + 8u) == kPoolNode);
                else
                    GA2T_CHECK(get32(pool + 8u) == kEntries && get32(pool + 0x10u) == 1u);
                GA2T_CHECK(get32(kSelf + 0x60u) == ((mask & 1u) != 0u ? kKeyObject : 0u)); // the words are not cleared
                GA2T_CHECK(get32(kSelf + 0x64u) == ((mask & 2u) != 0u ? kPoolNode : 0u));
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW164ReleaseListed);
}
GA2_END_DISC_NS
