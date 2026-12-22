// t205 tests: the crest and flyer constructors, the effect part update, the camera mode step and the scream bank command.
// Each native is compared with a model that calls the same callees and makes the listing's own stores.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace obj205
    {
        using namespace t185test;

        constexpr uint32_t kObj = 0x00600000u, kHolder = 0x00601000u, kOwner = 0x00602000u, kSentinel = 0x00603000u,
                           kTarget = 0x00604000u, kRecords = 0x00605000u, kModels = 0x00606000u, kInfo = 0x00607000u,
                           kTable = 0x00608000u, kBank = 0x00609000u, kImage = 0x01f00000u;

        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const auto words = [](uint32_t at, std::initializer_list<uint32_t> list) {
                for (const uint32_t w : list)
                {
                    put32(at, w);
                    at += 4u;
                }
            };
            words(kPool + 4u, {kSlots, kSlots + 0x10u});
            words(kPool + 0x14u, {kTags, kTags + 0x10u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Ptr_Holder_t205, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }

        void clean(Env &env)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ::ga2::g_env.ctx = &env.ctx;
        }

        template <class Seed, class Native, class Model>
        std::vector<uint8_t> same(Env &env, Seed seed, Native native, Model model, int line)
        {
            clean(env);
            seed();
            native();
            const std::vector<uint8_t> got(mem(0), mem(0) + kImage);
            clean(env);
            seed();
            model();
            size_t i = 0;
            while (i < kImage && got[i] == mem(0)[i])
                ++i;
            if (i != kImage)
                std::fprintf(stderr, "t205 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             mem(0)[i]);
            GA2T_CHECK(i == kImage);
            return got;
        }
        uint32_t wordOf(const std::vector<uint8_t> &image, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, image.data() + at, 4u);
            return v;
        }

        // ---------------------------------------------------------------- C02006, C02007
        void crestCases(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOffset = 0xb80u, kValue = 0x41u, kSize = 0xb9cu;
#else
            constexpr uint32_t kOffset = 0xa80u, kValue = 0x37u, kSize = 0xa9cu;
#endif
            const std::vector<uint8_t> built = same(
                env,
                [] {
                    seedScene();
                    std::memset(mem(kObj), 0xc3, kSize + 0x40u);
                    put32(kData_AxlBss + 0x1da0u, 4u);
                    put32(kData_AxlBss + 0x1da0u + 4u * 6u, 0x12345678u); // the random state the constructor draws from
                    put32(kData_Table_UnitWords_t195, 0x77770001u);
                    put32(kData_Table_UnitWords_t195 + 4u, 0x77770002u);
                },
                [] { CUnitOldCrest_CUnitOldCrest(gptr<void>(kObj)); },
                [] {
                    CUnitCrest_CUnitCrest(gptr<void>(kObj));
                    put32(kObj + 0x24u, kData_Vtbl_OldCrestB_t205);
                    put32(kObj + 8u, kData_Vtbl_OldCrest_t205);
                    put32(kObj + kOffset, kValue);
                    put32(kObj + 0x2cu, kData_Vtbl_OldCrestC_t205);
                },
                __LINE__);
            GA2T_CHECK(wordOf(built, kObj + kOffset) == kValue);
#endif
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBlock0 = 0xb24u, kBytes = 0xc00u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kBlock0 = 0xa1cu, kBytes = 0xb00u;
#else
            constexpr uint32_t kBlock0 = 0x938u, kBytes = 0xb00u;
#endif
            for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu})
            {
                uint32_t self = 0u;
                const auto seed = [&] {
                    seedScene();
                    self = t181test::heapTake(kBytes);
                    std::memset(mem(self), 0, kBytes);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                    put32(self + kBlock0, t181test::heapTake(0x400u));
                    put32(self + kBlock0 + 4u, t181test::heapTake(0x400u));
                    env.prepare();
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                };
                uint32_t used[2]{};
                (void)same(
                    env, seed,
                    [&] {
                        CUnitOldCrest_vfn_1(gptr<void>(self), flags);
                        used[0] = t181test::heapUsed();
                    },
                    [&] {
                        put32(self + 8u, kData_Vtbl_OldCrest_t205);
                        put32(self + 0x24u, kData_Vtbl_OldCrestB_t205);
                        put32(self + 0x2cu, kData_Vtbl_OldCrestC_t205);
                        CUnitCrest_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                        used[1] = t181test::heapUsed();
                    },
                    __LINE__);
                GA2T_CHECK(used[0] == used[1]);
            }
        }

        // ---------------------------------------------------------------- C02013
        void flyerCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTableAt = 0x800u, kStride = 0x7cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTableAt = 0xea4u, kStride = 0x80u;
#else
            constexpr uint32_t kTableAt = 0xcb8u, kStride = 0x80u;
#endif
            for (const uint64_t reverse : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{0x100000000ull}})
            {
                const auto seed = [&] {
                    seedScene();
                    std::memset(mem(kObj), 0xc3, 0x120u);
                    std::memset(mem(kTarget), 0xc3, 0x100u);
                    put32(kData_Word_FlyerIndex_t205, 5u);
                    put32(kHolder + kTableAt, kRecords);
                };
                const std::vector<uint8_t> got = same(
                    env, seed,
                    [&] { COCTrickFlyer_COCTrickFlyer(gptr<void>(kObj), 0x11223344u, gptr<void>(kTarget), 0x55u, reverse); },
                    [&] {
                        (void)Common_ConstructTaskBase_C00086(gptr<void>(kObj), 0x81u, 0u);
                        put32(kObj + 0x60u, 0u);
                        put32(kObj + 0x4cu, 0x55u);
                        put32(kObj + 8u, kData_Vtbl_Flyer_t205);
                        put32(kTarget + 0xd0u, 0u);
                        put32(kObj + 0x24u, kData_Vtbl_FlyerB_t205);
                        put32(kObj + 0x2cu, kData_Vtbl_FlyerC_t205);
                        put32(kObj + 0x54u, 0x11223344u);
                        put32(kObj + 0x58u, kTarget);
                        put32(kObj + 0x5cu, 0u);
                        put32(kObj + 0x64u, 0u);
                        put32(kTarget + 0xdcu, 1u);
                        put32(kObj + 0xf4u, floatBitsOf(1.0f));
                        put32(kObj + 0x50u, reverse != 0u ? 1u : 0u);
                        put32(kObj + 0x60u, kRecords + 5u * kStride);
                        for (const uint32_t at : {0xfcu, 0xf8u, 0x100u, 0xf0u, 0x104u})
                            put32(kObj + at, 0u);
                        for (uint32_t i = 0; i < 16u; ++i)
                            put32(kObj + 0x70u + 4u * i, i % 5u == 0u ? floatBitsOf(1.0f) : 0u);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kObj + 0xd0u + 4u * i, i == 3u ? floatBitsOf(1.0f) : 0u);
                        put32(kObj + 0x48u, reverse != 0u ? 1u : 0u);
                    },
                    __LINE__);
                GA2T_CHECK(wordOf(got, kObj + 0x60u) == kRecords + 5u * kStride);
                GA2T_CHECK(wordOf(got, kObj + 0x48u) == (reverse != 0u ? 1u : 0u));
            }
        }

        // ---------------------------------------------------------------- C06993 / C02418
        void effectCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kWordAt = 0x448u;
            const auto update = [](float delta) { Game_UpdateEffectParts_C06993(gptr<void>(kObj), delta); };
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kWordAt = 0x4f0u;
            const auto update = [](float delta) { Game_UpdateEffectParts_C02418(gptr<void>(kObj), delta); };
#else
            constexpr uint32_t kWordAt = 0x450u;
            const auto update = [](float delta) { Game_UpdateEffectParts_C02418(gptr<void>(kObj), delta); };
#endif
            struct Case
            {
                uint32_t word;  // holder's word
                uint32_t done;  // bit 0 of the first model's info word
                uint32_t mask;  // which of the three slots hold a model
            };
            const Case cases[] = {{0u, 1u, 7u}, {3u, 1u, 7u}, {0u, 1u, 5u}, {0u, 0u, 1u}, {1u, 1u, 6u}};
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    seedScene();
                    put32(kData_Word_C00090_HandleTable_t131, kTable);
                    std::memset(mem(kObj), 0, 0x80u);
                    put32(kObj + 0x30u, 0x77u);
                    put32(kObj + 0x70u, floatBitsOf(2000.0f));
                    put32(kObj + 0x74u, floatBitsOf(3.5f));
                    put32(kObj + 0x78u, floatBitsOf(-7000.0f));
                    put32(kHolder + kWordAt, k.word);
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t model = kModels + 0x100u * i, info = kInfo + 0x40u * i;
                        std::memset(mem(model), 0x5a, 0x60u);
                        put32(model + 4u, info);
                        put32(model + 8u, 0u);
                        put32(info, i == 0u ? (k.done != 0u ? 1u : 2u) : 2u);
                        if ((k.mask >> i & 1u) != 0u)
                            put32(kObj + 0x64u + 4u * i, model);
                    }
                };
                const std::vector<uint8_t> got = same(
                    env, seed, [&] { update(0.25f); },
                    [&] {
                        put32(kObj + 0x7cu, k.word);
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            const uint32_t model = get32(kObj + 0x64u + 4u * i);
                            if (model == 0u)
                                continue;
                            sceVu0UnitMatrix(gptr<float>(model + 0x10u));
                            if (k.word == 0u)
                            {
                                put32(model + 0x10u, 0x3a83126eu);
                                put32(model + 0x24u, 0x3a83126eu);
                                put32(model + 0x38u, 0x3a83126eu);
                                const float scale = floatOf(0x3a83126eu);
                                put32(model + 0x44u, 0u);
                                put32(model + 0x40u, floatBitsOf(2000.0f * scale));
                                put32(model + 0x48u, floatBitsOf(-7000.0f * scale));
                            }
                            else
                            {
                                put32(model + 0x40u, floatBitsOf(2000.0f));
                                put32(model + 0x44u, floatBitsOf(3.5f));
                                put32(model + 0x48u, floatBitsOf(-7000.0f));
                            }
                            EffectModelAnimUpdate(gptr<void>(model), 0.25f);
                            Common_UpdateObjectFrames(gptr<void>(model));
                        }
                        const uint32_t first = get32(kObj + 0x64u);
                        if (first != 0u && (get32(get32(first + 4u)) & 1u) == 0u)
                            Common_QueueTreeOfWord30_C00090(gptr<void>(kObj));
                    },
                    __LINE__);
                GA2T_CHECK(wordOf(got, kObj + 0x7cu) == k.word);
            }
        }

        // ---------------------------------------------------------------- C02721
        void cameraCases(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x4f0u;
#else
            constexpr uint32_t kState = 0x450u;
#endif
            struct Case
            {
                float timer, delta;
                int32_t mode;
                uint32_t held, state;
            };
            const Case cases[] = {
                {3.0f, 0.5f, 0, 0u, 0u},  {3.0f, 0.5f, 1, 0u, 0u}, {3.0f, 0.5f, 2, 0u, 0u}, {3.0f, 0.5f, 3, 0u, 0u},
                {3.0f, 0.5f, 4, 0u, 0u},  {3.0f, 0.5f, 5, 0u, 3u}, {3.0f, 9.0f, 1, 4u, 2u}, // held: the timer stays
                {0.25f, 0.5f, 2, 0u, 0u}, // runs out: a new mode is picked
                {3.0f, 0.5f, -1, 0u, 3u}, {0.5f, 0.5f, 3, 0u, 0u}, // zero is not below zero
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    seedScene();
                    std::memset(mem(kObj), 0, 0x400u);
                    put32(kObj + 0x190u, static_cast<uint32_t>(k.mode));
                    put32(kObj + 0x194u, floatBitsOf(k.timer));
                    put32(kHolder + 0x700u, k.held);
                    put32(kHolder + kState, k.state);
                    // state 3 applies the view: it calls the slot at +0x18 of the object's vtable at +0xc8
                    vtableSlot(kObj + 0xc8u, 0x0060a000u, 0x18u, 0x10, stubAddress(0));
                    env.ctx.f[12] = k.delta;
                };
                (void)same(
                    env, seed, [&] { Game_StepCameraMode_C02721(k.delta, gptr<void>(kObj)); },
                    [&] {
                        const float step = Game_TestWord700Bit2(gptr<void>(kHolder)) != 0u ? 0.0f : k.delta;
                        float timer = k.timer - step;
                        put32(kObj + 0x194u, floatBitsOf(timer));
                        if (timer < 0.0f || static_cast<int32_t>(get32(kObj + 0x190u)) < 0)
                        {
                            put32(kObj + 0x194u, floatBitsOf(4.0f));
                            Game_StepUntilStateAccepts_C02720(gptr<void>(kObj));
                        }
                        switch (get32(kObj + 0x190u))
                        {
                        case 0u: Game_UpdateOrbitPosition_C02723(step, gptr<void>(kObj)); break;
                        case 1u: Game_C02730(gptr<void>(kObj)); break;
                        case 2u: Game_FrameTwoUnits_C02725(gptr<void>(kObj)); break;
                        case 3u: Game_OrbitAroundTarget_C02727(gptr<void>(kObj), step); break;
                        case 4u: Game_BuildEntryVectors_C02728(gptr<void>(kObj)); break;
                        default: break;
                        }
                        if (get32(kHolder + kState) == 3u)
                            Common_ApplyViewObject_C00448(gptr<void>(kObj));
                    },
                    __LINE__);
                // the model ran last, from a clean stub state
                const bool applied = get32(kHolder + kState) == 3u;
                GA2T_CHECK(stubs().seen.size() == (applied ? 1u : 0u));
                if (applied && !stubs().seen.empty())
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kObj + 0x10u);
            }
#else
            (void)env;
#endif
        }

        // ---------------------------------------------------------------- C00793 (commands that do not start a load)
        void bankCommandCases(Env &env)
        {
            for (const int64_t command : {int64_t{1}, int64_t{2}, int64_t{3}, int64_t{-1}, int64_t{0x100000000ll},
                                          int64_t{0x100000002ll}})
                for (const uint32_t pointer : {0u, 1u})
                {
                    const auto seed = [&] {
                        seedScene();
                        put32(kBank, 0x1234u);
                        put32(kBank + 8u, pointer != 0u ? t181test::heapTake(0x40u) : 0u);
                        env.prepare();
                    };
                    const std::vector<uint8_t> got = same(
                        env, seed, [&] { Common_ScreamBankCommand_C00793(gptr<void>(kBank), command); },
                        [&] {
                            if (command == 2)
                            {
                                C00797(gptr<void>(kBank));
                                put32(kBank, 0u);
                            }
                        },
                        __LINE__);
                    GA2T_CHECK(wordOf(got, kBank) == (command == 2 ? 0u : 0x1234u));
                }
        }
    }

    int runW205Objects()
    {
        using namespace obj205;
        installArena();
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        if (!env.ok)
            return 1;
        crestCases(env);
        flyerCases(env);
        effectCases(env);
        cameraCases(env);
        bankCommandCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW205Objects);
}
GA2_END_DISC_NS
