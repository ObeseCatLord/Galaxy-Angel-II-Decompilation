// t132: art-free tests of C06289 (delegate trampoline), C00056 (CSceneControl::vfn_10), C05683 (__sprint) and C04528 (ring node
// with a list head). Each case runs as a guest entry (call-in thunk) and as a C++ call; indirect calls go to the stubs of
// tests/w_t115_support.h. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t132.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t104_env.h"
#include "w_t115_support.h"

#include <cmath>
#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        bool entered132(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        std::vector<uint8_t> bytes132(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        constexpr uint64_t kResult = 0x8877665544332211ull;
        constexpr uint32_t kArgsT0 = 0x00819000u;
    }

    // ---------------------------------------------------------------------------------------------------- C06289
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kVt = 0x00920000u;

        struct DelegateCase
        {
            int16_t adjust;
            uint16_t index;     // +0x4e
            uint16_t word50lo;  // +0x50 halfword (vtable offset) when index >= 0
            uint32_t entryLow;  // low word of the vtable entry (halfword adjustment in its low 16 bits)
            uint32_t object;
        };

        uint32_t expectedA0(const DelegateCase &c)
        {
            if (static_cast<int16_t>(c.index) < 0)
                return c.object + static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
            return c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.entryLow & 0xffffu))) +
                   static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
        }
    }

    int runW132Delegate()
    {
        const int before = counters().failures;
        const DelegateCase cases[] = {
            {-0x20, 0xffffu, 0u, 0u, 0x00910000u},
            {0x24, 0x8000u, 0u, 0u, 0x80910000u},
            {0x24, 2u, 0x10u, 0x1234fff0u, 0x00910000u},
            {-4, 1u, 0x10u, 0xabcd0020u, 0x00910000u},
            {0, 3u, 0xfff0u, 0x00007ff0u, 0x00910100u},
            {0x7fff, 4u, 0x10u, 0x00008000u, 0x00910000u},
        };
        for (const bool guest : {true, false})
            for (const DelegateCase &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const bool direct = static_cast<int16_t>(c.index) < 0;
                put32(kSelf + 0x48u, c.object);
                put16(kSelf + 0x4cu, static_cast<uint16_t>(c.adjust));
                put16(kSelf + 0x4eu, c.index);
                if (direct)
                    put32(kSelf + 0x50u, stubAddress(2u));
                else
                {
                    put32(kSelf + 0x50u, 0x7777u << 16 | c.word50lo);
                    const uint32_t vtableWord = c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.word50lo)));
                    put32(vtableWord, kVt);
                    put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                }
                stubs().results[2] = {kResult};
                const uint64_t got = invoke<&Game_CallMemberDelegate_C06289>(env, guest, kAddr_Game_CallMemberDelegate_C06289, gptr<void>(kSelf));
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (stubs().seen.size() == 1u)
                {
                    const Seen &s = stubs().seen[0];
                    GA2T_CHECK(s.stub == 2u);
                    GA2T_CHECK(s.a0 == sx(expectedA0(c)));
                    GA2T_CHECK(s.sp == kStack - 0x10u - kCalloutGap);
                    GA2T_CHECK(s.frame[0] == kReturn);
                }
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132Delegate);

    // ---------------------------------------------------------------------------------------------------- C00056
    int runW132SceneControl()
    {
        const int before = counters().failures;
        constexpr uint32_t kThis = 0x00880000u, kRecs = 0x00890000u, kObjA = 0x008a0000u, kObjB = 0x008a1000u;
        constexpr uint32_t kVtA = 0x008b0000u, kVtB = 0x008b1000u;
        for (const bool guest : {true, false})
        {
            // two non-null records and one null record: both objects are called in order; a0 = object + the entry's halfword, a1 = object
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kRecs + 0u, kObjA);
                put32(kRecs + 8u, 0u);
                put32(kRecs + 16u, kObjB);
                put32(kThis + 0x18u, kRecs);
                put32(kThis + 0x1cu, kRecs + 24u);
                put32(kObjA + 4u, kVtA);
                put16(kVtA + 0x18u, 0xfff0u);
                put32(kVtA + 0x1cu, stubAddress(1u));
                put32(kObjB + 4u, kVtB);
                put16(kVtB + 0x18u, 0x0024u);
                put32(kVtB + 0x1cu, stubAddress(1u));
                invoke<&CSceneControl_vfn_10>(env, guest, kAddr_CSceneControl_vfn_10, gptr<void>(kThis));
                GA2T_CHECK(stubs().seen.size() == 2u);
                if (stubs().seen.size() == 2u)
                {
                    GA2T_CHECK(stubs().seen[0].a0 == sx(kObjA - 0x10u) && stubs().seen[0].a1 == kObjA);
                    GA2T_CHECK(stubs().seen[1].a0 == sx(kObjB + 0x24u) && stubs().seen[1].a1 == kObjB);
                    // C06080's frame (0x30) lies below ours (0x10); the stub sees it at its sp + kCalloutGap: value byte 0 at +0
                    GA2T_CHECK(stubs().seen[0].sp == kStack - 0x10u - 0x30u - kCalloutGap);
                    GA2T_CHECK((stubs().seen[0].frame[0] & 0xffu) == 0u);
                }
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
            // empty range: nothing is called
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kThis + 0x18u, kRecs);
                put32(kThis + 0x1cu, kRecs);
                invoke<&CSceneControl_vfn_10>(env, guest, kAddr_CSceneControl_vfn_10, gptr<void>(kThis));
                GA2T_CHECK(stubs().seen.empty());
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132SceneControl);

    // ---------------------------------------------------------------------------------------------------- C05683
    int runW132Sprint()
    {
        const int before = counters().failures;
        constexpr uint32_t kF = 0x00880000u, kU = 0x00890000u, kIov = 0x00891000u, kBuf = 0x00892000u, kData = 0x00893000u;
        struct Case
        {
            uint32_t count;      // uio +8
            int64_t writeResult; // what the write function returns
            int32_t expect;
            bool failFlag;
            bool called;
        };
        const Case cases[] = {
            {0u, 0, 0, false, false},       // nothing left: only +4 is cleared, no call
            {0x20u, 0x20, 0, false, true},  // the write takes everything
            {0x20u, -1, -1, true, true},    // the write fails: -1 and flag 0x40 in the stream
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                // an unbuffered, writable stream (flags 0x0a, buffer set) whose write function is stub 1
                put16(kF + 0xcu, 0x000au);
                put32(kF + 0x10u, kBuf);
                put32(kF + 0x1cu, 0x1234u);
                put32(kF + 0x24u, stubAddress(1u));
                put32(kU + 0u, kIov);
                put32(kU + 4u, 1u);
                put32(kU + 8u, c.count);
                put32(kIov + 0u, kData);
                put32(kIov + 4u, c.count);
                stubs().results[1] = {static_cast<uint64_t>(c.writeResult)};
                const uint64_t got = invoke<&Libc___sprint_C05683>(env, guest, kAddr_Libc___sprint_C05683, static_cast<uint64_t>(kF), gptr<void>(kU));
                GA2T_CHECK(got == sx(static_cast<uint32_t>(c.expect)));
                GA2T_CHECK(get32(kU + 4u) == 0u && get32(kU + 8u) == 0u);
                GA2T_CHECK(stubs().seen.size() == (c.called ? 1u : 0u));
                if (c.called && stubs().seen.size() == 1u)
                {
                    GA2T_CHECK(stubs().seen[0].a0 == 0x1234u && stubs().seen[0].a1 == kData && stubs().seen[0].a2 == c.count);
                }
                GA2T_CHECK(get16(kF + 0xcu) == (c.failFlag ? 0x004au : 0x000au));
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 0x10u + 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132Sprint);

    // ---------------------------------------------------------------------------------------------------- C04528
    int runW132ListedRingNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kRing = 0x00940000u, kList = 0x00950000u, kPrev = 0x00960000u, kBase = 0x00980000u;
        struct Case
        {
            uint32_t request;
            uint32_t kind;
            uint32_t guard;   // ring +0x24 before
            bool node;        // a node comes back (the ring is empty with room, buffer 0x1000)
        };
        const Case cases[] = {
            {0x24u, 0xabcd1234u, 0u, true},          // empty last-node word: it becomes the node
            {0x24u, 0x77u, kBase + 0x1f00u, true},   // last-node word set: kept
            {0x1000u, 0x5u, 0u, false},              // 0x1020 bytes do not fit the 0x1000 byte buffer: nothing
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kRing + o, 0u);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kList + o, 0u);
                put32(kRing + 0x20u, kList);
                put32(kRing + 0x24u, c.guard);
                put32(kRing + 0x28u, kBase);
                put32(kRing + 0x2cu, 0x1000u);
                put32(kRing + 0x30u, 0x1111u);
                put32(kRing + 0x34u, kBase + 0x800u);
                put32(kRing + 0x38u, 0u);
                put32(kList + 0x14u, kPrev);
                put32(kList + 0x18u, 5u);
                put32(kPrev, 0u);
                const std::vector<uint8_t> ringBefore = bytes132(kRing, 0x100u), listBefore = bytes132(kList, 0x40u);
                invoke<&Axl_AddListedRingNode_C04528>(env, guest, kAddr_Axl_AddListedRingNode_C04528, gptr<void>(kRing), c.kind, c.request);
                GA2T_CHECK(::t115test::get(env.ctx, 2u) == (c.node ? kBase : 0u));
                if (!c.node)
                {
                    GA2T_CHECK(bytes132(kRing, 0x100u) == ringBefore && bytes132(kList, 0x40u) == listBefore);
                }
                else
                {
                    const uint32_t node = kBase; // an empty ring allocates at the buffer start
                    // the ring node's own fields (C04524): chained into the old list
                    GA2T_CHECK(get32(node) == kList + 0x10u && get32(node + 4u) == kPrev);
                    GA2T_CHECK(get16(node + 0xau) == (c.kind & 0xffffu) && get32(node + 0xcu) == c.request + 0x20u);
                    GA2T_CHECK(get32(kPrev) == node && get32(kList + 0x14u) == node && get32(kList + 0x18u) == 6u);
                    // this function's part
                    GA2T_CHECK(get32(node + 0x10u) == node + 0x10u && get32(node + 0x14u) == node + 0x10u && get32(node + 0x18u) == 0u);
                    GA2T_CHECK(get32(node + 0x1cu) == kList && get32(kRing + 0x20u) == node);
                    GA2T_CHECK(get16(node + 8u) == 3u);
                    GA2T_CHECK(get32(kRing + 0x24u) == (c.guard == 0u ? node : c.guard));
                }
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 0x10u + 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132ListedRingNode);
    // ---------------------------------------------------------------------------------------------------- C06580, C06640, C06653
    namespace
    {
        constexpr uint32_t L132(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
        // the listings' lui / addiu pairs: the record and the function called for a negative index
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kRec80 = L132(0x2E, 0x5088), kRec40 = L132(0x2E, 0x6570), kRec53 = L132(0x2E, 0x6960);
        constexpr uint32_t kFb80 = 0x001dd5c8u, kFb40 = 0x00204288u, kFb53 = 0x00206cc8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kRec80 = L132(0x30, 0x2758), kRec40 = L132(0x30, 0x3D00), kRec53 = L132(0x30, 0x40F0);
        constexpr uint32_t kFb80 = 0x001f5c50u, kFb40 = 0x0021d9b8u, kFb53 = 0x00220470u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRec80 = L132(0x2E, 0x6D28), kRec40 = L132(0x2E, 0x8210), kRec53 = L132(0x2E, 0x8600);
        constexpr uint32_t kFb80 = 0x001df070u, kFb40 = 0x00205d30u, kFb53 = 0x00208778u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRec80 = L132(0x31, 0xED0), kRec40 = L132(0x31, 0x2560), kRec53 = L132(0x31, 0x2958);
        constexpr uint32_t kFb80 = 0x002000a0u, kFb40 = 0x0022a670u, kFb53 = 0x0022d150u;
#else
        constexpr uint32_t kRec80 = L132(0x30, 0x3B88), kRec40 = L132(0x30, 0x5190), kRec53 = L132(0x30, 0x5580);
        constexpr uint32_t kFb80 = 0x001f6830u, kFb40 = 0x0021ea28u, kFb53 = 0x002214e0u;
#endif
        static_assert(kData_Rec_2e5088_t132 == kRec80 && kData_Rec_2e6570_t132 == kRec40 && kData_Rec_2e6960_t132 == kRec53);

        struct FallbackStub
        {
            PS2Runtime &runtime;
            uint32_t address;
            PS2Runtime::RecompiledFunction old;
            FallbackStub(PS2Runtime &rt, uint32_t a) : runtime(rt), address(a)
            {
                old = runtime.hasFunction(a) ? runtime.lookupFunction(a) : PS2Runtime::RecompiledFunction{};
                GA2T_CHECK(runtime.registerFunction(a, &stubHandler<3>));
            }
            ~FallbackStub() { runtime.registerFunction(address, old); }
        };

        template <auto Fn>
        void staticDelegateCases(uint32_t entryAddress, uint32_t record, uint32_t fallback)
        {
            const DelegateCase cases[] = {
                {-0x20, 0xffffu, 0u, 0u, 0x00910000u},
                {0x24, 0x8000u, 0u, 0u, 0x80910000u},
                {0x24, 2u, 0x10u, 0x1234fff0u, 0x00910000u},
                {-4, 1u, 0x10u, 0xabcd0020u, 0x00910000u},
                {0, 3u, 0xfff0u, 0x00007ff0u, 0x00910100u},
                {0x7fff, 4u, 0x10u, 0x00008000u, 0x00910000u},
            };
            for (const bool guest : {true, false})
                for (const DelegateCase &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    FallbackStub fallbackStub(env.scope.runtime, fallback);
                    env.prepare();
                    const bool direct = static_cast<int16_t>(c.index) < 0;
                    put16(record + 0u, static_cast<uint16_t>(c.adjust));
                    put16(record + 2u, c.index);
                    put16(record + 4u, c.word50lo);
                    if (!direct)
                    {
                        const uint32_t vtableWord = c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.word50lo)));
                        put32(vtableWord, kVt);
                        put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                    }
                    stubs().results[2] = {kResult};
                    stubs().results[3] = {kResult};
                    // the object is the fifth integer argument (t0); a0-a3 are not used
                    const uint64_t got = invoke<Fn>(env, guest, entryAddress, 0x11u, 0x22u, 0x33u, 0x44u, gptr<void>(c.object));
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.stub == (direct ? 3u : 2u));
                        GA2T_CHECK(s.a0 == sx(expectedA0(c)));
                        GA2T_CHECK(s.sp == kStack - 0x10u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == kReturn);
                    }
                    GA2T_CHECK(got == kResult);
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered132(env, guest));
                }
        }
    }

    int runW132StaticDelegates()
    {
        const int before = counters().failures;
        staticDelegateCases<&Game_CallStaticDelegate_C06580>(kAddr_Game_CallStaticDelegate_C06580, kRec80, kFb80);
        staticDelegateCases<&Game_CallStaticDelegate_C06640>(kAddr_Game_CallStaticDelegate_C06640, kRec40, kFb40);
        staticDelegateCases<&Game_CallStaticDelegate_C06653>(kAddr_Game_CallStaticDelegate_C06653, kRec53, kFb53);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132StaticDelegates);

    // ---------------------------------------------------------------------------------------------------- C05632
    int runW132Fwrite()
    {
        const int before = counters().failures;
        constexpr uint32_t kF = 0x00880000u, kBuf = 0x00892000u, kData = 0x00893000u;
        struct Case
        {
            uint64_t size, count;
            std::vector<int64_t> writes; // results of the write function, in order
            uint64_t expect;
            bool failFlag;
            std::vector<std::pair<uint32_t, uint32_t>> calls; // expected (data offset, length) of each write
        };
        const Case cases[] = {
            {4u, 5u, {20}, 5u, false, {{0, 20}}},
            {4u, 0x10000000005ull, {20}, 0x10000000005ull, false, {{0, 20}}},
            {4u, 5u, {8, -1}, 2u, true, {{0, 20}, {8, 12}}},
            {0x100000004ull, 3u, {5, 0}, 1u, true, {{0, 12}, {5, 7}}},
            {7u, 0u, {}, 0u, false, {}},
            {0u, 9u, {}, 9u, false, {}},
            {0x100000000ull, 9u, {}, 9u, false, {}},   // low word 0: n = 0
            {0x1000u, 0x100001u, {0x400, 0x400, 0x400, 0x400}, 0x100001u, false, {{0, 0x400}, {0x400, 0x400}, {0x800, 0x400}, {0xc00, 0x400}}},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                // 0x1000 * 0x100001 mod 2^32 = 0x1000: n = 0x1000, four writes of 0x400
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put16(kF + 0xcu, 0x000au);
                put32(kF + 0x10u, kBuf);
                put32(kF + 0x1cu, 0x1234u);
                put32(kF + 0x24u, stubAddress(1u));
                for (uint32_t o = 0; o < 0x40u; o += 8u)
                    put64(kStack - 0x40u + o, 0u);
                std::vector<uint64_t> results;
                for (const int64_t w : c.writes)
                    results.push_back(static_cast<uint64_t>(w));
                stubs().results[1] = results;
                const uint64_t got = invoke<&Libc_fwrite_C05632>(env, guest, kAddr_Libc_fwrite_C05632, gptr<void>(kData), c.size, c.count, 0x7700000000000000ull + kF);
                const uint32_t n = static_cast<uint32_t>(c.count) * static_cast<uint32_t>(c.size);
                GA2T_CHECK(got == c.expect);
                GA2T_CHECK(stubs().seen.size() == c.calls.size());
                if (stubs().seen.size() == c.calls.size())
                    for (size_t i = 0; i < c.calls.size(); ++i)
                        GA2T_CHECK(stubs().seen[i].a0 == 0x1234u && stubs().seen[i].a1 == kData + c.calls[i].first && stubs().seen[i].a2 == c.calls[i].second);
                GA2T_CHECK(get16(kF + 0xcu) == (c.failFlag ? 0x004au : 0x000au));
                // the frame: uio {iovec pointer, 1, bytes left}, the iovec {buffer, n}, saved s0-s2 and ra
                const uint32_t sp = kStack - 0x40u;
                GA2T_CHECK(get32(sp + 0u) == sp + 0x10u && get32(sp + 4u) == 1u);
                GA2T_CHECK(get32(sp + 0x10u) == kData && get32(sp + 0x14u) == n);
                GA2T_CHECK(get64(sp + 0x20u) == pattern(16u) && get64(sp + 0x28u) == pattern(17u) && get64(sp + 0x30u) == pattern(18u));
                GA2T_CHECK(get64(sp + 0x38u) == kReturn);
                GA2T_CHECK(env.preserved() && entered132(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132Fwrite);
    // ---------------------------------------------------------------------------------------------------- C03792
    int runW132EventModeRekey()
    {
        using namespace t104env;
        const int before = counters().failures;
        constexpr uint32_t kE = 0x00818000u, kH = 0x00818100u, kN = 0x00818200u;
        struct Case
        {
            uint32_t keyWord, levelWord;
            int64_t key;   // the key the listing builds: masked to 16 bits when non-negative, else sign extended
        };
        const Case cases[] = {
            {0x12345678u, 3u, 0x5678},
            {0xffffff85u, 5u, -0x7b},
            {0x00007fffu, 0u, 0x7fff},
            {0x80000000u, 9u, static_cast<int64_t>(static_cast<int32_t>(0x80000000u))},
        };
        const uint64_t selectors[] = {2u, 0u, 1u, 3u, 0x100000002ull, 0xffffffffffffffffull};
        for (const Case &c : cases)
        {
            Env104 e;
            {
                e.reset();
                buildTable();
                presetHandleTable();
                presetEventMode();
                const uint32_t slot = 5u;
                w32(kEv + 0x18u, handleOf(slot));
                w32(kEv + 0x14u, handleOf((slot + 1u) % kSlotCount));
                // the object's first slot holds an entry (key at +8, list head at +4, list node at +0x18)
                w32(node(slot) + 0x50u, kE);
                w32(kE + 8u, static_cast<uint32_t>(c.key));
                w32(kE + 4u, kH);
                w32(kE + 0x18u, kN);
                w32(kH + 0u, kN);
                w32(kH + 4u, kN);
                w32(kN + 0u, kH);
                w32(kN + 4u, kH);
                w32(kN + 0xcu, 0x10u);
                w32(kArgsT0, c.keyWord);
                w32(kArgsT0 + 4u, c.levelWord);
                const auto start = image();
                for (const uint64_t selector : selectors)
                {
                    restore(start);
                    auto expected = start;
                    if (selector == 2u)
                    {
                        // the listing's sequence on the model side: the object of table word 1, its slot re-keyed
                        const uint32_t object = HandleTable_GetValue(gptr<void>(kHT), Game_GetTableWord14(gptr<void>(kEv), 1u));
                        GA2T_CHECK(object == node(slot));
                        (void)Game_RekeyCgSlotOfWord8ByLevel_C03466(gptr<void>(object), c.key, static_cast<int64_t>(static_cast<int32_t>(c.levelWord)), 2u);
                        expected = image();
                        restore(start);
                    }
                    const int32_t result = Game_EventModeRekeyCgSlot_C03792(1, 2, 3, selector, gptr<void>(kArgsT0));
                    GA2T_CHECK(result == (selector == 2u ? 0 : 4));
                    GA2T_CHECK(image() == expected);
                    if (selector == 2u)
                        GA2T_CHECK(get32(kN + 0xcu) == 0x4b0u + c.levelWord); // the level the slot was re-keyed with
                    else
                        GA2T_CHECK(image() == start);
                }
            }
        }
        // singletons created on first use (null handle table and mode): the listing's two constructions, then the lookups on null objects
        for (const uint64_t selector : {2ull, 5ull})
        {
            Env104 e;
            e.reset();
            w32(kArgsT0, 7u);
            w32(kArgsT0 + 4u, 4u);
            const auto start = image();
            auto expected = image();
            if (selector == 2u)
            {
                const uint32_t table = modelHandleTable();
                const uint32_t mode = modelEventMode();
                const uint32_t object = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(mode), 1u));
                (void)Game_RekeyCgSlotOfWord8ByLevel_C03466(gptr<void>(object), 7, 4, 2u);
                expected = image();
                restore(start);
            }
            const int32_t result = Game_EventModeRekeyCgSlot_C03792(0, 0, 0, selector, gptr<void>(kArgsT0));
            GA2T_CHECK(result == (selector == 2u ? 0 : 4));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132EventModeRekey);
    // ---------------------------------------------------------------------------------------------------- C02273
    namespace
    {
        constexpr uint32_t kProbeSelf = 0x00930000u, kProbeObj = 0x00931000u, kProbeScene = 0x00934000u, kProbeWorld = 0x00938000u,
                           kProbeTable = 0x00939000u, kProbePoint = 0x0093a000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kIdxOff = 0x448u, kPlaneOff = 0x460u, kMatOff = 0x4C0u, kPosOff = 0x7E0u, kFlagOff = 0x7E8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kIdxOff = 0x450u, kPlaneOff = 0x470u, kMatOff = 0x4D0u, kPosOff = 0xC98u, kFlagOff = 0xCA0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxOff = 0x4F0u, kPlaneOff = 0x510u, kMatOff = 0x570u, kPosOff = 0xE84u, kFlagOff = 0xE8Cu;
#else
        constexpr uint32_t kIdxOff = 0x450u, kPlaneOff = 0x470u, kMatOff = 0x4D0u, kPosOff = 0xC98u, kFlagOff = 0xCA0u;
#endif
        float fl(uint32_t a) { return floatOf(get32(a)); }
        void setfl(uint32_t a, float v) { put32(a, floatBitsOf(v)); }

        // The listing's behaviour computed straight on guest memory (the setters of the attached object are the stores they make).
        void probeModel(float dt, uint32_t self)
        {
            const uint32_t rec = self + 0x60u, obj = get32(self + 0x10u);
            const uint32_t entry = get32(get32(kProbeWorld + 0xCu) + (get32(kProbeScene + kIdxOff) << 2));
            const float x = fl(rec + 0xCu) + fl(entry), y = fl(rec + 0x10u) + fl(entry + 4u), z = fl(rec + 0x14u) + fl(entry + 8u);
            bool inside = true;
            for (unsigned plane = 0; plane < 6u; ++plane)
            {
                const uint32_t pa = kProbeScene + kPlaneOff + 16u * plane;
                float dot = x * fl(pa);
                dot = dot + y * fl(pa + 4u);
                dot = dot + z * fl(pa + 8u);
                dot = dot + 1.0f * fl(pa + 12u);
                if (1.0f < dot)
                    inside = false;
            }
            float f3, f5 = 0.0f, f4 = 0.0f, dist = 0.0f;
            if (!inside)
            {
                put32(rec + 0x18u, 0u);
                put32(rec + 0x28u, 0u);
                if (obj != 0u)
                {
                    const float cur = fl(obj + 0x68u);
                    if (0.0f < cur)
                    {
                        setfl(obj + 0x70u, 1.0f);
                        float v = fl(obj + 0x68u) - dt * 100.0f;
                        if (v < 0.0f)
                            v = 0.0f;
                        setfl(obj + 0x68u, v);
                        put32(obj + 0x7cu, 0x00ffffffu);
                    }
                    else
                    {
                        setfl(obj + 0x70u, 0.0f);
                        setfl(obj + 0x68u, 0.0f);
                    }
                }
                f3 = fl(rec + 0x24u);
            }
            else
            {
                const uint32_t m = kProbeScene + kMatOff;
                float res[4];
                const float v[4] = {x, y, z, 1.0f};
                for (unsigned lane = 0; lane < 4u; ++lane)
                {
                    float a = fl(m + 0u + 4u * lane) * v[0];
                    a = a + fl(m + 0x10u + 4u * lane) * v[1];
                    a = a + fl(m + 0x20u + 4u * lane) * v[2];
                    res[lane] = a + fl(m + 0x30u + 4u * lane) * v[3];
                }
                float sx = -1000.0f, sy = -1000.0f;
                if (res[3] != 0.0f)
                {
                    sx = ((res[0] / res[3] - 2048.0f) + 320.0f) - 320.0f;
                    sy = ((res[1] / res[3] - 2048.0f) + 240.0f) - 240.0f;
                    dist = sqrtf(fabsf(sx * sx + sy * sy));
                }
                f5 = fl(rec + 0x28u);
                if (obj != 0u && -1000.0f < sx && -1000.0f < sy)
                {
                    const float px = sx + 320.0f, py = sy + 240.0f;
                    const uint32_t flag = get32(kProbeScene + kFlagOff);
                    setfl(kProbeScene + kPosOff, px);
                    setfl(kProbeScene + kPosOff + 4u, py);
                    setfl(obj + 0x70u, 1.0f);
                    setfl(obj + 0x74u, px);
                    setfl(obj + 0x78u, py);
                    float v2;
                    if (flag == 0u)
                    {
                        v2 = fl(obj + 0x68u) + dt * 5.0f;
                        if (1.0f < v2)
                            v2 = 1.0f;
                    }
                    else
                    {
                        v2 = fl(obj + 0x68u) - dt;
                        if (v2 < 0.5f)
                            v2 = 0.5f;
                    }
                    setfl(obj + 0x68u, v2);
                    put32(obj + 0x7cu, 0u);
                    f5 = fl(rec + 0x28u);
                }
                f4 = fl(rec + 0x20u);
                const float pick = (0.29999998f <= f5) ? f4 : fl(rec + 0x1Cu);
                setfl(rec + 0x18u, (pick * (400.0f - dist)) / 400.0f);
                f3 = fl(rec + 0x24u);
                if (f4 < f3)
                    setfl(rec + 0x28u, f5 + dt);
            }
            setfl(rec + 0x24u, f3 * 0.79999995f + fl(rec + 0x18u) * 0.19999999f);
            const float limit = fl(rec + 0x30u);
            if (get32(rec + 0x38u) == 0u)
            {
                float t = fl(rec + 0x34u) - dt;
                if (t < 0.0f)
                    t = 0.0f;
                setfl(rec + 0x34u, t);
                setfl(rec + 0x2Cu, limit == 0.0f ? 0.0f : (t / limit) * 255.0f);
            }
            else
            {
                float t = fl(rec + 0x34u) + dt;
                if (limit < t)
                    t = limit;
                setfl(rec + 0x34u, t);
                setfl(rec + 0x2Cu, limit == 0.0f ? 255.0f : (t / limit) * 255.0f);
            }
        }

        std::vector<uint8_t> probeImage()
        {
            std::vector<uint8_t> all;
            for (const uint32_t base : {kProbeSelf, kProbeObj, kProbeScene, kProbeWorld, kProbeTable, kProbePoint})
                all.insert(all.end(), mem(base), mem(base) + 0x1000u);
            return all;
        }
    }

    int runW132ProbeRecord()
    {
        const int before = counters().failures;
        const float dts[] = {0.016f, 0.5f, 1.25f};
        const float cur68[] = {0.0f, 0.5f, 0.02f};
        const float xs[] = {2060.0f, 100.0f, 2060.0f};   // the point (on screen / off x / off y)
        const float ys[] = {2050.0f, 2050.0f, 100.0f};
        const float ws[] = {0.0f, 1.0f, 1.5f};
        unsigned total = 0;
        for (unsigned k = 0; k < 216u * 6u; ++k)
        {
            const bool inside = k % 2u != 0u;
            const bool hasObj = (k / 2u) % 2u != 0u;
            const float c68 = cur68[(k / 4u) % 3u];
            const uint32_t flag = (k / 12u) % 2u;
            const float w = ws[(k / 24u) % 3u];
            const unsigned posKind = (k / 72u) % 3u;
            const unsigned rest = k / 216u; // 0..5: the record's other fields
            const float f28 = (rest & 1u) ? 0.5f : 0.1f;
            const float f20 = (rest & 2u) ? 0.6f : 0.2f;
            const float f1c = 0.7f, f24 = 0.4f;
            const uint32_t timerUp = (rest / 2u) % 2u;
            const float limit = (rest % 3u == 2u) ? 0.0f : (rest % 3u == 1u ? 2.0f : 0.75f);
            const float timer = (rest % 2u) ? 1.9f : 0.3f;
            const float dt = dts[k % 3u];
            for (const bool guest : {true, false})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                for (const uint32_t base : {kProbeSelf, kProbeObj, kProbeScene, kProbeWorld, kProbeTable, kProbePoint})
                    for (uint32_t o = 0; o < 0x1000u; o += 4u)
                        put32(base + o, 0u);
                put32(kData_GamePtr_2cca6c, kProbeScene);
                put32(kData_Ptr_2b6640_t106, kProbeWorld);
                put32(kProbeWorld + 0xCu, kProbeTable);
                put32(kProbeTable + 4u * 3u, kProbePoint);
                put32(kProbeScene + kIdxOff, 3u);
                put32(kProbeSelf + 0x10u, hasObj ? kProbeObj : 0u);
                // the offset of the record is added to the table's point; the matrix scales and shifts it
                setfl(kProbePoint, xs[posKind]);
                setfl(kProbePoint + 4u, ys[posKind]);
                setfl(kProbePoint + 8u, 3.0f);
                setfl(kProbeSelf + 0x60u + 0xCu, 0.25f);
                setfl(kProbeSelf + 0x60u + 0x10u, 0.5f);
                setfl(kProbeSelf + 0x60u + 0x14u, -0.125f);
                if (!inside)
                    setfl(kProbeScene + kPlaneOff + 16u * (k % 6u) + 12u, 5.0f); // one plane has d = 5: the point is beyond it
                else
                    setfl(kProbeScene + kPlaneOff + 16u * (k % 6u) + 12u, 0.5f);
                // matrix: x' = x, y' = y, z' = 0, w' = w (the w of row 3)
                setfl(kProbeScene + kMatOff + 0x00u, 1.0f);
                setfl(kProbeScene + kMatOff + 0x14u, 1.0f);
                setfl(kProbeScene + kMatOff + 0x3Cu, w);
                setfl(kProbeScene + kMatOff + 0x2Cu, 0.0f);
                setfl(kProbeScene + kMatOff + 0x30u, 0.125f * static_cast<float>(k % 5u));
                put32(kProbeScene + kFlagOff, flag);
                setfl(kProbeObj + 0x68u, c68);
                setfl(kProbeSelf + 0x60u + 0x1Cu, f1c);
                setfl(kProbeSelf + 0x60u + 0x20u, f20);
                setfl(kProbeSelf + 0x60u + 0x24u, f24);
                setfl(kProbeSelf + 0x60u + 0x28u, f28);
                setfl(kProbeSelf + 0x60u + 0x30u, limit);
                setfl(kProbeSelf + 0x60u + 0x34u, timer);
                put32(kProbeSelf + 0x60u + 0x38u, timerUp);
                setfl(kProbeSelf + 0x60u + 0x18u, 0.9f);
                setfl(kProbeSelf + 0x60u + 0x2Cu, 0.33f);
                const std::vector<uint8_t> start = probeImage();
                probeModel(dt, kProbeSelf);
                const std::vector<uint8_t> expected = probeImage();
                size_t at = 0;
                for (const uint32_t base : {kProbeSelf, kProbeObj, kProbeScene, kProbeWorld, kProbeTable, kProbePoint})
                {
                    std::memcpy(mem(base), start.data() + at, 0x1000u);
                    at += 0x1000u;
                }
                for (unsigned i = 0; i < 6u; ++i)
                    put64(kStack - 0x70u + 8u * i, 0u);
                invoke<&Game_UpdateProbeRecord_C02273>(env, guest, kAddr_Game_UpdateProbeRecord_C02273, dt, gptr<void>(kProbeSelf));
                const std::vector<uint8_t> got = probeImage();
                if (got != expected)
                {
                    std::printf("t132 C02273 case %u (guest %d): memory differs\n", k, guest ? 1 : 0);
                    unsigned shown = 0;
                    for (size_t i = 0; i < got.size() && shown < 6u; ++i)
                        if (got[i] != expected[i])
                        {
                            std::printf("   region %zu offset %zx: got %02x expected %02x\n", i / 0x1000u, i % 0x1000u, got[i], expected[i]);
                            ++shown;
                        }
                }
                GA2T_CHECK(got == expected);
                // the frame the original builds: s0..s3, ra and f20..f24
                const uint32_t base = kStack - 0x70u;
                GA2T_CHECK(get64(base + 0x20u) == pattern(16u) && get64(base + 0x28u) == pattern(17u) && get64(base + 0x30u) == pattern(18u) &&
                           get64(base + 0x38u) == pattern(19u) && get64(base + 0x40u) == kReturn);
                for (unsigned f = 20u; f <= 24u; ++f)
                    GA2T_CHECK(get32(base + 0x48u + 8u * (f - 20u)) == 0x3f000000u + f);
                if (inside)
                {
                    // vf4 .. vf7 hold the matrix rows, vf8 the point (x, y, z, 1), vf9 the transform; ACC the last accumulation
                    const uint32_t m = kProbeScene + kMatOff;
                    for (unsigned r = 0; r < 4u; ++r)
                        for (unsigned lane = 0; lane < 4u; ++lane)
                            GA2T_CHECK(floatBitsOf(reinterpret_cast<const float *>(&env.ctx.vu0_vf[4 + r])[lane]) == get32(m + 16u * r + 4u * lane));
                }
                GA2T_CHECK(env.preserved() && entered132(env, guest));
                ++total;
            }
        }
        GA2T_CHECK(total != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW132ProbeRecord);
}
GA2_END_DISC_NS
