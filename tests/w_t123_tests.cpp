// t123: art-free tests of C01710 / C01714 (one-flag wrappers of C01665) and C01940 (object reset then C02217 through a vtable
// stub). Each case is compared with the effect of calling the callees directly, in the order of the listing, on an identical
// machine state; frames, results and preserved registers come from the listings.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u;
        constexpr uint32_t kSub = 0x684u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u;
        constexpr uint32_t kSub = 0x764u;
#else
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
        constexpr uint32_t kSub = 0x624u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kSubObject = 0x00901000u, kTable = 0x00902000u, kTarget = 0x00903000u;
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x4000u);
            all.insert(all.end(), mem(0u), mem(0u) + 0x1000u);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        void setupWrapper(uint32_t guard, uint32_t current)
        {
            put32(kSelf + kGuard, guard);
            put32(kSelf + kCurrent, current);
        }
    }

    // C01710 (flag 8) and C01714 (flag 2): the result and memory are those of C01665(self, flag).
    int runW123FlagWrappers()
    {
        const int before = counters().failures;
        for (const bool second : {false, true})
            for (const bool guest : {true, false})
                for (int variant = 0; variant < 3; ++variant)
                {
                    const uint32_t flag = second ? 2u : 8u;
                    // 0: both words allow the clear; 1: guard word lacks the flag; 2: current word lacks it
                    const uint32_t guard = variant == 1 ? 0x10000u : (flag | 0x10000u);
                    const uint32_t current = variant == 2 ? 0x40000u : (flag | 0x40000u);
                    std::vector<uint8_t> viaFunction, viaReference, start;
                    uint64_t got = 0, expect = 0;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        setupWrapper(guard, current);
                        start = image();
                        if (second)
                            got = invoke<&Game_ClearFlag2AndRunHandlers_C01714>(env, guest, kAddr_Game_ClearFlag2AndRunHandlers_C01714,
                                                                                 gptr<void>(kSelf));
                        else
                            got = invoke<&Game_ClearFlag8AndRunHandlers_C01710>(env, guest, kAddr_Game_ClearFlag8AndRunHandlers_C01710,
                                                                                 gptr<void>(kSelf));
                        viaFunction = image();
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    }
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        setupWrapper(guard, current);
                        expect = Game_ClearFlagAndRunHandlers_C01665(gptr<void>(kSelf), flag);
                        viaReference = image();
                    }
                    GA2T_CHECK(expect == (variant == 0 ? 1u : 0u));
                    GA2T_CHECK(got == expect);
                    GA2T_CHECK(viaFunction == viaReference);
                    GA2T_CHECK((variant == 0) == (viaFunction != start));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123FlagWrappers);

    // C01940: the disc's two resets, then the word the sub-object's slot 0x60 hands out is cleared.
    int runW123ResetObject()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const uint64_t returned : {static_cast<uint64_t>(kTarget), static_cast<uint64_t>(0x1234567800000000ull | kTarget)})
            {
                std::vector<uint8_t> viaFunction, viaReference, start;
                size_t calls = 0;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kSelf + kSub, kSubObject);
                    vtableSlot(kSubObject, kTable, 0x60u, 0x20, stubAddress(0));
                    stubs().results[0] = {returned};
                    put32(kTarget, 0xdeadbeefu);
                    start = image();
                    (void)invoke<&Game_ResetObjectThenClearSubObjectWord_C01940>(env, guest,
                                                                                  kAddr_Game_ResetObjectThenClearSubObjectWord_C01940,
                                                                                  gptr<void>(kSelf));
                    viaFunction = image();
                    calls = stubs().seen.size();
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(calls == 1u);
                    if (calls == 1u)
                        GA2T_CHECK(stubs().seen[0].a0 == kSubObject + 0x20u);
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kSelf + kSub, kSubObject);
                    vtableSlot(kSubObject, kTable, 0x60u, 0x20, stubAddress(0));
                    stubs().results[0] = {returned};
                    put32(kTarget, 0xdeadbeefu);
                    const gptr<void> self(kSelf);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    Game_InitSlotState_C06898(self);
                    Game_HideTenCgLists_C06910(self);
#else
                    (void)Game_ResetSceneObject_C02167(self);
                    Game_HideCgListsOfObject_C02200(self);
#endif
                    Game_ClearSubObjectWord_C02217(self);
                    viaReference = image();
                }
                GA2T_CHECK(viaFunction == viaReference);
                GA2T_CHECK(viaFunction != start);
                GA2T_CHECK(get32(kTarget) == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123ResetObject);
}
GA2_END_DISC_NS
