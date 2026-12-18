// t111 art-free tests, group c (compiled once per disc): C01531 (end of a Cg slot change with a completion callback), C01667
// (nested on/off switch of six objects). The
// real Cg_TestVisible / Cg_Start / flag-bit callees run on the same memory; the callback is a stub of w_t111_stub.h. Each
// case runs as a guest entry through the call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        // the per-disc offsets of each listing: s1 = self + base, index word, slot offset, flag word, callback, argument
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBase = 4u, kIndex = 0x1F0u, kSlotOff = 0x120u, kFlagWord = 0x1E8u, kCallback = 0x1FCu, kArgument = 0x200u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBase = 8u, kIndex = 0x254u, kSlotOff = 0x150u, kFlagWord = 0x24Cu, kCallback = 0x260u, kArgument = 0x264u;
#else
        constexpr uint32_t kBase = 8u, kIndex = 0x1F4u, kSlotOff = 0x120u, kFlagWord = 0x1ECu, kCallback = 0x200u, kArgument = 0x204u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kManager = 0x00910000u, kObjectA = 0x00a40000u, kObjectB = 0x00a41000u;
    }

    int runW111EndCgSlotChange()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            // scenario: 0 bit 0 clear; 1 visible object; 2 invisible object; 3 visible, no callback; 4 no object in the slot
            for (unsigned scenario = 0; scenario < 5u; ++scenario)
            {
                for (const uint32_t flagWord : {0xffffffffu, 0x00000001u, 0x12345679u})
                {
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    constexpr uint32_t kIndexValue = 2u;
                    put32(kSelf + 0x48u, kManager);
                    put32(kSelf + kIndex, kIndexValue);
                    // slot 2 holds object A, slot 1 (a decoy) object B; the object is kind 0, the flags are word +0x10
                    put32(kSelf + kBase + 4u * kIndexValue + kSlotOff, scenario == 4u ? 0u : kObjectA);
                    put32(kSelf + kBase + 4u * 1u + kSlotOff, kObjectB);
                    put32(kObjectA + 0x10u, scenario == 2u ? 0x00000005u : 0x20000005u);
                    put32(kObjectA + 0x38u, 0x00123456u);
                    put32(kObjectB + 0x10u, 0x20000000u);
                    put32(kSelf + kFlagWord, scenario == 0u ? (flagWord & ~1u) : flagWord);
                    put32(kSelf + kCallback, scenario == 3u ? 0u : kStubAddr[1]);
                    put32(kSelf + kArgument, 0xfffffff0u);
                    if (guest)
                    {
                        set(ctx, 4u, kSelf);
                        ctx.pc = kAddr_Game_EndCgSlotChange_C01531;
                        ::ga2::abi::callin<&Game_EndCgSlotChange_C01531, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == kReturn);
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        Game_EndCgSlotChange_C01531(gptr<void>(kSelf));
                    }
                    GA2T_CHECK(callerState(ctx, kStack57));
                    const auto &r = recs();
                    GA2T_CHECK(get32(kObjectB + 0x10u) == 0x20000000u);
                    if (scenario == 0u)
                    {
                        // the flag test fails: nothing else happens
                        GA2T_CHECK(r.empty() && get32(kSelf + kFlagWord) == (flagWord & ~1u));
                        GA2T_CHECK(get32(kObjectA + 0x10u) == 0x20000005u && get32(kObjectA + 0x38u) == 0x00123456u);
                        continue;
                    }
                    // bit 0 of the flag word is cleared, the others stay
                    GA2T_CHECK(get32(kSelf + kFlagWord) == (flagWord & 0xfffffffeu));
                    if (scenario == 1u || scenario == 3u)
                    {
                        // Cg_Start mode 2 on a visible kind 0 object: flags (f & ~5) | 2, +0x38 high byte 0xff, +0x70 = 0, +0x74 = 0.0f
                        GA2T_CHECK(get32(kObjectA + 0x10u) == 0x20000002u);
                        GA2T_CHECK(get32(kObjectA + 0x38u) == 0xff123456u);
                        GA2T_CHECK(get32(kObjectA + 0x70u) == 0u);
                        GA2T_CHECK(get32(kObjectA + 0x74u) == 0u);
                    }
                    else if (scenario == 2u)
                    {
                        GA2T_CHECK(get32(kObjectA + 0x10u) == 0x00000005u && get32(kObjectA + 0x38u) == 0x00123456u);
                        GA2T_CHECK(get32(kObjectA + 0x70u) == 0u && get32(kObjectA + 0x74u) == 0u);
                    }
                    if (scenario == 3u)
                    {
                        GA2T_CHECK(r.empty());
                        continue;
                    }
                    // the callback: this = self, a1 = 4, a2 = the argument word sign-extended, below the 0x20-byte frame
                    GA2T_CHECK(r.size() == 1u && r[0].id == 1u);
                    if (r.size() == 1u)
                    {
                        GA2T_CHECK(r[0].a0 == kSelf && r[0].a1 == 4u && r[0].a2 == sx(0xfffffff0u));
                        GA2T_CHECK(r[0].sp < kStack57 - 0x20u);
                    }
                    GA2T_CHECK(get64(kStack57 - 0x20u) == kJunk + 16u && get64(kStack57 - 0x18u) == kJunk + 17u &&
                               get64(kStack57 - 0x10u) == kReturn);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111EndCgSlotChange);

    // ------------------------------------------------------------------------------------------------ C01667
    namespace
    {
        // the per-disc offsets of each listing: counter, flag word, object array, object 1, object 2, saved word; the flag word
        // of object 2 (the callees C01499 / C01498 work on it) and the global pointer word
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCounter = 0x70Cu, kFlag = 0x60Cu, kObjects = 0x514u, kObject1 = 0x52Cu, kObject2 = 0x530u, kSaved = 0x534u;
        constexpr uint32_t kBitWord = 0xA8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCounter = 0xD9Cu, kFlag = 0xBA8u, kObjects = 0x5C4u, kObject1 = 0x5DCu, kObject2 = 0x5E0u, kSaved = 0x5E4u;
        constexpr uint32_t kBitWord = 0x198u;
#else
        constexpr uint32_t kCounter = 0xBB0u, kFlag = 0xA9Cu, kObjects = 0x524u, kObject1 = 0x53Cu, kObject2 = 0x540u, kSaved = 0x544u;
        constexpr uint32_t kBitWord = 0x198u;
#endif
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGlobal = 0x2B0000u + 0x6640u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kGlobal = 0x2D0000u + 0x2B40u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGlobal = 0x2C0000u - 0x7EC0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGlobal = 0x2E0000u + 0x0BC0u;
#else
        constexpr uint32_t kGlobal = 0x2D0000u + 0x3BC0u;
#endif
        constexpr uint32_t kOwner = 0x00c00000u, kInner = 0x00c01000u, kTarget = 0x00c02000u, kObj1 = 0x00d00000u, kObj2 = 0x00d01000u;
        int16_t adjustFor(unsigned i) { return i % 2u == 0u ? static_cast<int16_t>(0x40 + 8 * i) : static_cast<int16_t>(-0x10 - 8 * static_cast<int>(i)); }
    }

    int runW111ApplyNestedState()
    {
        const int before = counters().failures;
        Env57 env;
        GA2T_CHECK(kData_Ptr_C01667Owner_t111 == kGlobal);
        const uint64_t ons[] = {1ull, 0ull, 0x100000000ull, 0xffffffffffffffffull, 0x80000000ull};
        const uint32_t counters0[] = {0u, 1u, 2u, 0xffffffffu};
        const uint32_t bitWords[] = {0u, 2u, 0xfffffffdu, 0xffffffffu, 0x80000002u};
        for (const bool guest : {true, false})
        {
            for (const uint64_t on : ons)
            {
                for (const uint32_t counter : counters0)
                {
                    for (const uint32_t bitWord : bitWords)
                    {
                        env.reseed();
                        auto &ctx = env.ctx;
                        StubScope stubs(env.scope.runtime);
                        junkRegisters(ctx, kStack57);
                        put32(kGlobal, kOwner);
                        put32(kOwner + 0xcu, kInner);
                        put32(kInner, kTarget);
                        put32(kTarget + 0x174u, 0x5a5a5a5au);
                        put32(kSelf + kCounter, counter);
                        put32(kSelf + kFlag, 0x77777777u);
                        for (unsigned i = 0; i < 6u; ++i)
                        {
                            if (i == 1u || i == 4u)
                                continue; // empty entries are skipped
                            const uint32_t object = 0x00a40000u + 0x100u * i, vtable = 0x00b00000u + 0x100u * i;
                            put32(kSelf + kObjects + 4u * i, object);
                            put32(object, vtable);
                            put16(vtable + 0x30u, static_cast<uint16_t>(adjustFor(i)));
                            put32(vtable + 0x34u, kStubAddr[0]);
                            put16(vtable + 0x38u, static_cast<uint16_t>(adjustFor(i)));
                            put32(vtable + 0x3cu, kStubAddr[1]);
                        }
                        put32(kSelf + kObject1, kObj1);
                        put32(kObj1 + 0x3cu, 0xa5a5a5a4u);
                        put32(kSelf + kObject2, kObj2);
                        put32(kObj2 + kBitWord, bitWord);
                        put32(kSelf + kSaved, 0x80000000u);
                        if (guest)
                        {
                            set(ctx, 4u, kSelf);
                            set(ctx, 5u, on);
                            ctx.pc = kAddr_Game_ApplyNestedState_C01667;
                            ::ga2::abi::callin<&Game_ApplyNestedState_C01667, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                            GA2T_CHECK(ctx.pc == kReturn);
                        }
                        else
                        {
                            ctx.pc = 0x00400100u;
                            Game_ApplyNestedState_C01667(gptr<void>(kSelf), on);
                        }
                        GA2T_CHECK(callerState(ctx, kStack57));
                        // the counter: decremented for on == 0, the body runs when it is zero (for on: before it is incremented)
                        uint32_t expectCounter = counter;
                        if (on == 0u)
                            --expectCounter;
                        const bool body = expectCounter == 0u;
                        if (on != 0u)
                            ++expectCounter;
                        GA2T_CHECK(get32(kSelf + kCounter) == expectCounter);
                        const auto &r = recs();
                        if (!body)
                        {
                            GA2T_CHECK(r.empty() && get32(kSelf + kFlag) == 0x77777777u && get32(kTarget + 0x174u) == 0x5a5a5a5au);
                            GA2T_CHECK(get32(kObj1 + 0x3cu) == 0xa5a5a5a4u && get32(kObj2 + kBitWord) == bitWord && get32(kSelf + kSaved) == 0x80000000u);
                            continue;
                        }
                        GA2T_CHECK(get32(kSelf + kFlag) == (on == 0u ? 1u : 0u));
                        GA2T_CHECK(get32(kTarget + 0x174u) == (on != 0u ? 1u : 0u));
                        // four calls (entries 0, 2, 3, 5) in ascending order: slot +0x30 (stub 0) for on, +0x38 (stub 1) for off
                        const unsigned order[4] = {0u, 2u, 3u, 5u};
                        GA2T_CHECK(r.size() == 4u);
                        for (unsigned k = 0; k < r.size() && k < 4u; ++k)
                        {
                            const uint32_t object = 0x00a40000u + 0x100u * order[k];
                            GA2T_CHECK(r[k].id == (on != 0u ? 0u : 1u));
                            GA2T_CHECK(r[k].a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(adjustFor(order[k])))));
                            GA2T_CHECK(r[k].sp < kStack57 - 0x30u);
                        }
                        GA2T_CHECK(get64(kStack57 - 0x30u) == kJunk + 16u && get64(kStack57 - 0x28u) == kJunk + 17u &&
                                   get64(kStack57 - 0x20u) == kJunk + 18u && get64(kStack57 - 0x18u) == kJunk + 19u &&
                                   get64(kStack57 - 0x10u) == kReturn);
                        if (on != 0u)
                        {
                            GA2T_CHECK(get32(kObj1 + 0x3cu) == 0xa5a5a5a5u);
                            GA2T_CHECK(get32(kSelf + kSaved) == ((bitWord >> 1) & 1u)); // Game_GetBit1OfWordA8
                            GA2T_CHECK(get32(kObj2 + kBitWord) == (bitWord & 0xfffffffdu)); // bit 1 cleared
                        }
                        else
                        {
                            GA2T_CHECK(get32(kObj1 + 0x3cu) == 0xa5a5a5a4u);
                            GA2T_CHECK(get32(kSelf + kSaved) == 0x80000000u);
                            GA2T_CHECK(get32(kObj2 + kBitWord) == (bitWord | 2u)); // the saved word is nonzero: bit 1 set
                        }
                    }
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111ApplyNestedState);
}
GA2_END_DISC_NS
