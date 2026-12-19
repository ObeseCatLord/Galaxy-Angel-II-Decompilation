// t128: art-free tests of the jalr natives of the slice: C00367 / C00368 (sixteen sub-objects, word broadcast), C00461 (six
// sub-objects, delete flag), C01648 / C06804 (two table objects released), C01222 (state flip of the selected objects). Indirect calls
// go to stubs registered in the test function table (tests/w_t115_support.h); every case runs as a guest entry through the call-in
// thunk and as a C++ call. Expected values are computed from the instruction listings (a1 / a0 of the callee, the frame the native
// builds, the words written), not from the sources.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900400u, kTab = 0x00901000u, kObj = 0x00910000u, kVt = 0x00920000u;
        constexpr uint32_t objAddr(unsigned i) { return kObj + 0x100u * i; }
        constexpr uint32_t vtAddr(unsigned i) { return kVt + 0x100u * i; }
        int16_t adjustOf(unsigned i) { return (i % 3u == 0u) ? int16_t(-0x20) : static_cast<int16_t>(i * 4u + 8u); }
        std::vector<uint8_t> bytes(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }

        uint32_t g_nullAt = 0; // the guest word an effect clears when the first stub call happens
        void clearAfterFirstCall(unsigned, R5900Context *)
        {
            if (stubs().seen.size() == 1u && g_nullAt != 0u)
                put32(g_nullAt, 0u);
        }

        // ---------------------------------------------------------------------------------------------- C00367 / C00368
        struct BroadcastCase
        {
            int32_t index;
            uint32_t word, flag, mode, nullMask;
            bool clearFifth; // an effect clears the pointer of object 5 after the first call (the array is read again each turn)
        };

        template <auto Fn>
        int broadcast(uint32_t entry, uint32_t slot)
        {
            const int before = counters().failures;
            const BroadcastCase cases[] = {
                {3, 0x12345678u, 0u, 1u, 0u, false},       {3, 0x12345678u, 0u, 0u, 0u, false},
                {2, 0xFFAB1234u, 0u, 0u, 0u, false},       {2, 0xFFAB1234u, 0u, 1u, 0u, false},
                {-2, 0x00AA0000u, 0u, 0u, 0u, false},      {0, 0u, 0u, 1u, 0u, false},
                {3, 0x12345678u, 1u, 1u, 0u, false},       {3, 0x12345678u, 0xFFFFFFFFu, 0u, 0u, false},
                {7, 0x80000001u, 0u, 5u, 0xA5A4u, false},  {7, 0x80000001u, 0u, 0u, 0xFFFFu, false},
                {1, 0x0000F0F0u, 0u, 0u, 0x0002u, true},
            };
            for (const bool guest : {true, false})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                for (const BroadcastCase &c : cases)
                {
                    env.prepare();
                    stubs().reset();
                    for (uint32_t o = 0; o < 0x200u; o += 4u)
                        put32(kTab + o, 0x11110000u + o);
                    put32(kSelf + 0x48u, kTab + 0x100u);
                    put32(kTab + 0x100u + static_cast<uint32_t>(c.index) * 4u, c.word);
                    put32(kSelf + 0x40u, c.flag);
                    put32(kSelf + 0x4Cu, c.mode);
                    for (unsigned i = 0; i < 16u; ++i)
                    {
                        const bool absent = ((c.nullMask >> i) & 1u) != 0u;
                        put32(kSelf + 4u * i, absent ? 0u : objAddr(i));
                        vtableSlot(objAddr(i), vtAddr(i), slot, adjustOf(i), stubAddress(0));
                    }
                    g_nullAt = c.clearFifth ? kSelf + 20u : 0u;
                    stubs().effect = c.clearFifth ? &clearAfterFirstCall : nullptr;
                    const uint64_t argument = sext32(c.mode == 0u ? (c.word & 0xFF00FFFFu) : c.word);
                    std::vector<unsigned> expected;
                    if (c.word != 0u && c.flag == 0u)
                        for (unsigned i = 0; i < 16u; ++i)
                            if (((c.nullMask >> i) & 1u) == 0u && !(c.clearFifth && i == 5u))
                                expected.push_back(i);
                    (void)invoke<Fn>(env, guest, entry, gptr<void>(kSelf), c.index);
                    GA2T_CHECK(stubs().seen.size() == expected.size());
                    for (size_t n = 0; n < expected.size() && n < stubs().seen.size(); ++n)
                    {
                        const Seen &s = stubs().seen[n];
                        const unsigned i = expected[n];
                        GA2T_CHECK(s.stub == 0u);
                        GA2T_CHECK(s.a0 == sext32(objAddr(i) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(i)))));
                        GA2T_CHECK(s.a1 == argument);
                        GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                        for (unsigned r = 0; r < 4u; ++r)
                            GA2T_CHECK(s.frame[r] == pattern(16u + r)); // s0 .. s3 at +0 .. +0x18
                        GA2T_CHECK(s.frame[4] == kReturn);             // ra at +0x20
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            }
            g_nullAt = 0u;
            return counters().failures - before;
        }
    }

    int runW128Broadcast()
    {
        EnvGuard guard;
        const int before = counters().failures;
        (void)broadcast<&Common_BroadcastTableWord_C00367>(kAddr_Common_BroadcastTableWord_C00367, 0x48u);
        (void)broadcast<&Common_BroadcastTableWord_C00368>(kAddr_Common_BroadcastTableWord_C00368, 0x50u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128Broadcast);

    namespace
    {
        // ---------------------------------------------------------------------------------------------- C00461
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        std::vector<uint8_t> heapImage()
        {
            std::vector<uint8_t> image = bytes(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytes(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        // the six sub-objects (null ones for the bits of nullMask) and the object itself from the heap; returns self
        uint32_t layoutSix(uint32_t nullMask)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x40u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(self + o, 0x2468ace0u + o);
            for (unsigned i = 0; i < 6u; ++i)
            {
                put32(self + 4u * i, ((nullMask >> i) & 1u) != 0u ? 0u : objAddr(i));
                put32(objAddr(i) + 0xC8u, vtAddr(i));
                put16(vtAddr(i) + 8u, static_cast<uint16_t>(adjustOf(i)));
                put32(vtAddr(i) + 12u, stubAddress(0));
            }
            return self;
        }
    }

    int runW128DeleteSubObjects()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const uint32_t masks[] = {0u, 0x2Au, 0x3Fu, 0x01u};
        const uint64_t flagValues[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFFFFFFFFFFull};
        for (const bool guest : {true, false})
            for (const uint32_t mask : masks)
                for (const uint64_t flags : flagValues)
                {
                    std::vector<uint8_t> nativeHeap, oracleHeap;
                    uint64_t result = 0, expected = 0;
                    uint32_t self = 0;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        self = layoutSix(mask);
                        const auto selfBefore = bytes(self, 0x40u);
                        result = invoke<&Common_DeleteSubObjectsAndMaybeFree_C00461>(env, guest, kAddr_Common_DeleteSubObjectsAndMaybeFree_C00461,
                                                                                     gptr<void>(self), flags);
                        nativeHeap = heapImage();
                        unsigned calls = 0;
                        for (unsigned i = 0; i < 6u; ++i)
                            if (((mask >> i) & 1u) == 0u)
                            {
                                GA2T_CHECK(calls < stubs().seen.size());
                                if (calls < stubs().seen.size())
                                {
                                    const Seen &s = stubs().seen[calls];
                                    GA2T_CHECK(s.a0 == sext32(objAddr(i) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(i)))) && s.a1 == 3u);
                                    GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                                    for (unsigned r = 0; r < 4u; ++r)
                                        GA2T_CHECK(s.frame[r] == pattern(16u + r));
                                    GA2T_CHECK(s.frame[4] == kReturn);
                                }
                                ++calls;
                            }
                        GA2T_CHECK(stubs().seen.size() == calls);
                        if ((flags & 1u) == 0u)
                            GA2T_CHECK(bytes(self, 0x40u) == selfBefore); // nothing is written
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                    }
                    {
                        // the same state, the listing's tail: bit 0 set -> C00060(self) and its result, else 0
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        (void)layoutSix(mask);
                        expected = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                        oracleHeap = heapImage();
                    }
                    GA2T_CHECK(result == expected);
                    GA2T_CHECK(nativeHeap == oracleHeap);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128DeleteSubObjects);

    namespace
    {
        // ---------------------------------------------------------------------------------------------- C01648 / C06804
        // A table object: the word +0x24 is its table, whose entry +8 is the halfword adjustment and the function.
        void tableObject(uint32_t object, uint32_t table, int16_t adjust, uint32_t stub)
        {
            put32(object + 0x24u, table);
            put16(table + 8u, static_cast<uint16_t>(adjust));
            put32(table + 12u, stub);
        }
        void replaceSecondSlot(unsigned, R5900Context *)
        {
            if (stubs().seen.size() == 1u && g_nullAt != 0u)
                put32(g_nullAt, kObj + 0x400u); // replaced by the object C: the second slot is read after the first call
        }

        template <auto Fn>
        int tablePair(uint32_t entry, uint32_t firstOffset, uint32_t secondOffset, bool lead4)
        {
            const int before = counters().failures;
            constexpr uint32_t kA = kObj, kB = kObj + 0x200u, kC = kObj + 0x400u, kVtA = kVt, kVtB = kVt + 0x100u, kVtC = kVt + 0x200u;
            struct Case
            {
                int32_t index;
                bool a, b, replaceB;
            };
            const Case cases[] = {{0, true, true, false}, {5, true, true, false}, {-1, true, true, false}, {2, true, false, false},
                                  {2, false, true, false}, {4, false, false, false}, {3, true, true, true}, {1, true, false, true}};
            for (const bool guest : {true, false})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                for (const Case &c : cases)
                {
                    env.prepare();
                    stubs().reset();
                    for (uint32_t o = 0; o < 0x800u; o += 4u)
                        put32(kSelf + o, 0x7e7e7e00u + (o >> 2));
                    const uint32_t slotA = kSelf + (lead4 ? 4u : 0u) + firstOffset + static_cast<uint32_t>(c.index) * 4u;
                    const uint32_t slotB = kSelf + (lead4 ? 4u : 0u) + secondOffset + static_cast<uint32_t>(c.index) * 4u;
                    put32(slotA, c.a ? kA : 0u);
                    put32(slotB, c.b ? kB : 0u);
                    tableObject(kA, kVtA, int16_t(-0x14), stubAddress(0));
                    tableObject(kB, kVtB, int16_t(0x30), stubAddress(1));
                    tableObject(kC, kVtC, int16_t(0x44), stubAddress(2));
                    g_nullAt = c.replaceB ? slotB : 0u;
                    stubs().effect = c.replaceB ? &replaceSecondSlot : nullptr;
                    auto expectedImage = bytes(kSelf, 0x800u);
                    const auto zero = [&](uint32_t slot) { std::memset(expectedImage.data() + (slot - kSelf), 0, 4); };
                    std::vector<std::pair<unsigned, uint32_t>> calls; // stub, a0
                    // the first slot is released first; the effect (after the first call) replaces the second slot by C, which is read afterwards
                    uint32_t secondObject = c.b ? kB : 0u;
                    if (c.a)
                    {
                        calls.push_back({0u, kA + 0x1Cu - 0x14u});
                        zero(slotA);
                        if (c.replaceB)
                            secondObject = kC;
                    }
                    if (secondObject == kB)
                    {
                        calls.push_back({1u, kB + 0x1Cu + 0x30u});
                        zero(slotB);
                    }
                    else if (secondObject == kC)
                    {
                        calls.push_back({2u, kC + 0x1Cu + 0x44u});
                        zero(slotB);
                    }
                    (void)invoke<Fn>(env, guest, entry, gptr<void>(kSelf), c.index);
                    GA2T_CHECK(stubs().seen.size() == calls.size());
                    for (size_t n = 0; n < calls.size() && n < stubs().seen.size(); ++n)
                    {
                        const Seen &s = stubs().seen[n];
                        GA2T_CHECK(s.stub == calls[n].first && s.a0 == sext32(calls[n].second) && s.a1 == 3u);
                        GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == pattern(18u) && s.frame[3] == kReturn);
                    }
                    GA2T_CHECK(bytes(kSelf, 0x800u) == expectedImage);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            }
            g_nullAt = 0u;
            return counters().failures - before;
        }
    }

    int runW128TableObjectPair()
    {
        EnvGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSecond = 0x30Cu;
#else
        constexpr uint32_t kSecond = 0x2BCu;
#endif
        (void)tablePair<&Game_ReleaseTableObjectPair_C01648>(kAddr_Game_ReleaseTableObjectPair_C01648, 0x178u, kSecond, false);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        (void)tablePair<&Game_ReleaseTableObjectPair_C06804>(kAddr_Game_ReleaseTableObjectPair_C06804, 0x170u, 0x2B0u, true);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128TableObjectPair);

    namespace
    {
        // ---------------------------------------------------------------------------------------------- C01222
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagOff = 0x18u, kSelOff = 0x14u, kArrayOff = 0x30u;
#else
        constexpr uint32_t kFlagOff = 0x14u, kSelOff = 0x10u, kArrayOff = 0x2Cu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
        constexpr bool kHasSecond = true;
        constexpr uint32_t kFrameSize = 0x20u;
#else
        constexpr bool kHasSecond = false;
        constexpr uint32_t kFrameSize = 0x10u;
#endif
        // the state object k: word +8 is the state, +0x10 its table, whose entry +0x30 is the adjustment and the stub
        void stateObject(unsigned k, uint32_t state, int16_t adjust, unsigned stub)
        {
            const uint32_t object = kObj + 0x200u * k, table = kVt + 0x100u * k;
            put32(object + 8u, state);
            put32(object + 0x10u, table);
            put16(table + 0x30u, static_cast<uint16_t>(adjust));
            put32(table + 0x34u, stubAddress(stub));
        }
        uint32_t stateAddr(unsigned k) { return kObj + 0x200u * k + 8u; }
        void redirectOther(unsigned, R5900Context *)
        {
            if (stubs().seen.size() == 1u && g_nullAt != 0u)
                put32(g_nullAt, kObj + 0x200u * 5u); // the word +0x38 now names object 5: it is read after the first call
        }
    }

    int runW128SyncStates()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const uint32_t flags[] = {0u, 5u, 0x80000000u};
        const uint32_t selectors[] = {0xFFFFFFFFu, 0u, 1u, 0x80000000u};
        const uint32_t states[] = {0u, 1u, 2u, 0xFFFFFFFFu};
        const int16_t adjusts[] = {-0x18, 0x24, 0x10, 0x8, -0x4, 0x60};
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            for (const uint32_t flag : flags)
                for (const uint32_t selector : selectors)
                    for (const uint32_t state : states)
                        for (const uint32_t otherState : states)
                            for (const bool redirect : {false, true})
                            {
                                if (redirect && !(kHasSecond && flag == 0u && selector == 0u && state != 1u))
                                    continue;
                                env.prepare();
                                stubs().reset();
                                for (uint32_t o = 0; o < 0x80u; o += 4u)
                                    put32(kSelf + o, 0x13570000u + o);
                                put32(kSelf + kFlagOff, flag);
                                put32(kSelf + kSelOff, selector);
                                put32(kSelf + 8u, 2u); // selector 0 -> index 2, selector 1 -> index 1
                                put32(kSelf + 0xCu, 1u);
                                for (unsigned i = 0; i < 3u; ++i)
                                    put32(kSelf + kArrayOff + 4u * i, kObj + 0x200u * i);
                                if (kHasSecond)
                                    put32(kSelf + 0x38u, kObj + 0x200u * 4u); // the object of the second step (zettai, mugen-1)
                                for (unsigned k = 0; k < 6u; ++k)
                                    stateObject(k, k == 4u || k == 5u ? otherState : state, adjusts[k], k >= 4u ? 1u : 0u);
                                g_nullAt = redirect ? kSelf + 0x38u : 0u;
                                stubs().effect = redirect ? &redirectOther : nullptr;
                                stubs().peekAddress = 0u;
                                const auto selfImage = bytes(kSelf, 0x80u);
                                const uint32_t want = flag == 0u ? 1u : 0u;
                                const int32_t sel = static_cast<int32_t>(selector);
                                unsigned selected = 99u;
                                if (sel == 0)
                                    selected = 2u;
                                else if (sel == 1)
                                    selected = 1u;
                                if (sel < 0)
                                    selected = 99u;
                                std::vector<std::array<uint32_t, 3>> calls; // stub, a0, object (a1)
                                if (selected != 99u && state != want)
                                    calls.push_back({0u, kObj + 0x200u * selected + static_cast<uint32_t>(static_cast<int32_t>(adjusts[selected])), kObj + 0x200u * selected});
                                const unsigned second = redirect ? 5u : 4u;
                                if (kHasSecond && otherState != (want == 0u ? 1u : 0u))
                                    calls.push_back({1u, kObj + 0x200u * second + static_cast<uint32_t>(static_cast<int32_t>(adjusts[second])), kObj + 0x200u * second});
                                (void)invoke<&Game_SyncSelectedObjectStates_C01222>(env, guest, kAddr_Game_SyncSelectedObjectStates_C01222, gptr<void>(kSelf));
                                GA2T_CHECK(stubs().seen.size() == calls.size());
                                for (size_t n = 0; n < calls.size() && n < stubs().seen.size(); ++n)
                                {
                                    const Seen &s = stubs().seen[n];
                                    GA2T_CHECK(s.stub == calls[n][0] && s.a0 == sext32(calls[n][1]) && s.a1 == sext32(calls[n][2]));
                                    GA2T_CHECK(s.sp == kStack - kFrameSize - kCalloutGap);
                                    if (kHasSecond)
                                        GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == kReturn);
                                    else
                                        GA2T_CHECK(s.frame[0] == kReturn);
                                }
                                // the state word of an object is set to the wanted value before its call; unchanged when it already had it
                                GA2T_CHECK(get32(stateAddr(2)) == ((selected == 2u && state != want) ? want : state));
                                GA2T_CHECK(get32(stateAddr(1)) == ((selected == 1u && state != want) ? want : state));
                                GA2T_CHECK(get32(stateAddr(0)) == state);
                                if (kHasSecond)
                                {
                                    const uint32_t opposite = want == 0u ? 1u : 0u;
                                    GA2T_CHECK(get32(stateAddr(second)) == opposite);
                                    GA2T_CHECK(get32(stateAddr(redirect ? 4u : 5u)) == otherState); // the object not named is untouched
                                }
                                else
                                    GA2T_CHECK(get32(stateAddr(4)) == otherState && get32(stateAddr(5)) == otherState);
                                if (!redirect)
                                    GA2T_CHECK(bytes(kSelf, 0x80u) == selfImage); // the routine writes nothing of self
                                GA2T_CHECK(env.preserved() && entered(env, guest));
                            }
        }
        g_nullAt = 0u;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128SyncStates);
}
GA2_END_DISC_NS
