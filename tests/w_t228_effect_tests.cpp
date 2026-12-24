// t228: the render parameter install (C04949) and AdvMode::CMatEffect's update (C03497). Expected values come from the
// listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t228.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228e
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------------------- C04949
        void installCases()
        {
            struct Case
            {
                uint32_t feature, flags, after;
                bool rows;
            };
            const Case cases[] = {{0x80u, 0u, 0x18u, true}, {0x80u, 8u, 0x18u, true},  {0x80u, 0x10u, 0x18u, false},
                                  {0u, 0u, 0x10u, true},    {0x7fu, 0x1u, 0x11u, true}, {0u, 0x18u, 0x18u, false}};
            for (const Case &k : cases)
            {
                t181test::Fixture fixture;
                GA2T_CHECK(fixture.env.ok);
                if (!fixture.env.ok)
                    return;
                seedDraw();
                stubs().effect = nullptr;
                const uint32_t state = kData_Obj_ParamState_t228, block = kData_Param_7fb910_t171 + 0x10u;
                std::memset(mem(state), 0, 0x300u);
                put32(state, k.flags);
                put32(kData_Word_ParamFeatures_t228, k.feature);
                // the rows' lengths are 8, 4 and 2: the inverses are exact
                put3(state + 0x10u, 0.0f, 8.0f, 0.0f);
                put3(state + 0x20u, 0.0f, 0.0f, 4.0f);
                put3(state + 0x30u, 2.0f, 0.0f, 0.0f);
                put3(state + 0x150u, 16.0f, 24.0f, 40.0f);
                put3(state + 0x160u, 4.0f, 12.0f, 20.0f);
                put3(state + 0x170u, 6.0f, 10.0f, 14.0f);
                std::memset(mem(block), 0xc3, 0x40u);
                fixture.env.prepare();
                fixture.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint64_t result = invoke<&Axl_InstallRenderParamsAndAxes_C04949>(
                    fixture.env, true, kAddr_Axl_InstallRenderParamsAndAxes_C04949);
                GA2T_CHECK(static_cast<uint32_t>(result) == 1u);
                GA2T_CHECK(fixture.env.preserved());
                GA2T_CHECK(get32(state) == k.after);
                if (k.rows)
                {
                    const float want[3][3] = {{2.0f, 3.0f, 5.0f}, {1.0f, 3.0f, 5.0f}, {3.0f, 5.0f, 7.0f}};
                    for (uint32_t i = 0; i < 3u; ++i)
                        for (uint32_t j = 0; j < 3u; ++j)
                            GA2T_CHECK(getF(block + 0x10u * i + 4u * j) == want[i][j]);
                }
                else
                    GA2T_CHECK(get32(block) == 0xc3c3c3c3u);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------- C03497
        constexpr uint32_t kEffect = kBase, kOwner = kBase + 0x100u, kManager = kBase + 0x200u, kAnim = kBase + 0x300u,
                           kNode = kBase + 0x500u, kDesc = kBase + 0x600u, kSource = kBase + 0x700u;

        struct EffectCase
        {
            uint32_t flags, count, loop;
            float time, dt;
            int32_t current, key; // key: the one the update settles on; -2: the effect ends
            float after;          // the stored time
            float start;          // the start time of that key
        };

        // `plain`: the node is a released CG node of type 3 (no extra release), for the cases that release it
        void seedEffect(const EffectCase &k, bool plain = false)
        {
            std::memset(mem(kBase), 0, kBaseSize);
            put32(kEffect, kOwner);
            put32(kOwner + 0x48u, kManager);
            putF(kEffect + 4u, k.time);
            put32(kEffect + 8u, 0xffffffffu);
            put32(kEffect + 0x1cu, kAnim);
            put32(kEffect + 0x20u, static_cast<uint32_t>(k.current));
            put32(kEffect + 0x24u, plain ? t181test::cgNode(0u) : kNode);
            put32(kNode + 8u, 4u);
            put32(kNode + 0x28u, kDesc);
            put16(kDesc + 0xeu, 6000u);
            put32(kAnim, k.flags);
            put32(kAnim + 8u, k.count);
            put32(kAnim + 0xcu, k.loop);
            putF(kAnim + 0x10u, 10.0f);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t key = kAnim + 0x14u + 12u * i;
                put32(key, kSource);                                       // source
                putF(key + 4u, 4.0f * static_cast<float>(i));              // start: 0, 4, 8
                putF(key + 8u, 4.0f * static_cast<float>(i) + 4.0f);       // end: 4, 8, 12
            }
            put32(kSource + 8u, 3u); // a source of no known type: no node is made
        }

        void effectCases()
        {
            const EffectCase cases[] = {
                // inside the animation, the key unchanged
                {0u, 3u, 0u, 1.0f, 0.5f, 0, 0, 1.5f, 0.0f},
                {0u, 3u, 0u, 3.0f, 1.0f, 1, 1, 4.0f, 4.0f},
                {0u, 3u, 0u, 8.0f, 1.5f, 2, 2, 9.5f, 8.0f},
                // the last key is held
                {1u, 3u, 0u, 9.0f, 5.0f, 2, 2, 10.0f, 8.0f},
                // loops back to key 1 (start 4): 9 + 2 is 1 past the end
                {2u, 3u, 1u, 9.0f, 2.0f, 1, 1, 5.0f, 4.0f},
                // two passes through the loop
                {2u, 3u, 1u, 9.0f, 9.0f, 1, 1, 6.0f, 4.0f},
                // no flags: over
                {0u, 3u, 0u, 9.0f, 1.0f, 2, -2, 0.0f, 0.0f},
            };
            for (const EffectCase &k : cases)
                same(
                    [&] { seedEffect(k, k.key == -2); },
                    [&](Env &env) {
                        const uint64_t result = invoke<&AdvMode_CMatEffect_vfn_4>(
                            env, true, kAddr_AdvMode_CMatEffect_vfn_4, gptr<void>(kEffect), k.dt);
                        GA2T_CHECK(static_cast<uint32_t>(result) == (k.key == -2 ? 0u : 1u));
                    },
                    [&] {
                        if (k.key == -2)
                        {
                            Common_ReleaseCgNode_C00549(gptr<void>(kManager), gptr<void>(t181test::cgNode(0u)));
                            put32(kEffect + 0x24u, 0u);
                            put32(kEffect + 0x1cu, 0u);
                            put32(kEffect + 0x20u, 0xffffffffu);
                            put32(kEffect + 4u, 0u);
                            return;
                        }
                        (void)Cg_SetTime(k.after - k.start, gptr<void>(kManager), gptr<void>(kNode));
                        putF(kEffect + 4u, k.after);
                        put32(kEffect + 0x20u, static_cast<uint32_t>(k.key));
                    });

            // the key changes: the old node is released and the new key's source makes none
            for (const int32_t current : {-1, 1})
            {
                const EffectCase k{0u, 3u, 0u, 1.0f, 0.5f, current, 0, 1.5f, 0.0f};
                same(
                    [&] { seedEffect(k, current >= 0); },
                    [](Env &env) {
                        GA2T_CHECK(invoke<&AdvMode_CMatEffect_vfn_4>(env, true, kAddr_AdvMode_CMatEffect_vfn_4,
                                                                     gptr<void>(kEffect), 0.5f) == 1u);
                        GA2T_CHECK(get32(kEffect + 0x24u) == 0u && get32(kEffect + 0x20u) == 0u);
                    },
                    [&] {
                        if (current >= 0)
                            Common_ReleaseCgNode_C00549(gptr<void>(kManager), gptr<void>(t181test::cgNode(0u)));
                        put32(kEffect + 0x24u,
                              Common_NewCgNode_C00585(gptr<void>(kManager), uint64_t{kSource}, 1u).addr);
                        (void)Unknown_C00595(uint64_t{kManager}, 0u);
                        (void)Common_ReinsertNodesShifted(gptr<void>(kManager), gptr<void>(0u), 0);
                        putF(kEffect + 4u, 1.5f);
                        put32(kEffect + 0x20u, 0u);
                    });
            }

            // no keys: no node, and the start time is read from the loop word
            {
                const EffectCase k{0u, 0u, 0u, 1.0f, 0.5f, -1, -1, 1.5f, 0.0f};
                same(
                    [&] {
                        seedEffect(k);
                        put32(kEffect + 0x24u, 0u);
                    },
                    [](Env &env) {
                        GA2T_CHECK(invoke<&AdvMode_CMatEffect_vfn_4>(env, true, kAddr_AdvMode_CMatEffect_vfn_4,
                                                                     gptr<void>(kEffect), 0.5f) == 1u);
                    },
                    [] {
                        putF(kEffect + 4u, 1.5f);
                        put32(kEffect + 0x20u, 0xffffffffu);
                    });
            }
            // no animation
            same([] { seedEffect({0u, 3u, 0u, 1.0f, 0.5f, 0, 0, 0.0f, 0.0f}); put32(kEffect + 0x1cu, 0u); },
                 [](Env &env) {
                     GA2T_CHECK(invoke<&AdvMode_CMatEffect_vfn_4>(env, true, kAddr_AdvMode_CMatEffect_vfn_4,
                                                                  gptr<void>(kEffect), 0.5f) == 0u);
                 },
                 [] {});
        }
    }

    int runW228Effect()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        w228e::installCases();
#endif
        w228e::effectCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Effect);
}
GA2_END_DISC_NS
