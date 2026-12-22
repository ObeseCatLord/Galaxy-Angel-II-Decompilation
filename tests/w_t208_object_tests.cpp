// t208: the task constructors (C02480, C02503, C07179, C06950 / C02361, C06824, C02737) and the unit constructor (C01972).
// The real callees run on a seeded heap, handle tables, draw list and model pools; the expected words are written out
// here from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t181_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;

    namespace
    {
        constexpr uint32_t kGame = 0x00c00000u, kOwner = 0x00c02000u, kModels = 0x00c08000u, kDescs = 0x00c09000u,
                           kMotions = 0x00c0b000u, kClump = 0x00c0d000u, kFrames = 0x00c0d100u, kMaterials = 0x00c0d200u,
                           kAtomics = 0x00c0d300u, kState = 0x00c0d400u, kObjects = 0x00c10000u, kAtoms = 0x00c14000u,
                           kDrawOwnerAt = 0x00c18000u, kDrawOwner = 0x00c18100u, kSentinel = 0x00c18200u,
                           kSlots = 0x00c18400u, kShip = 0x00c19000u, kVtable = 0x00c19100u, kMatrix = 0x00c1a000u,
                           kSource = 0x00c1b000u, kValue = 0x00c1c000u, kSelf = 0x00c20000u;

        constexpr uint32_t pick208(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
        {
            const uint32_t values[5] = {z, m1, m2, e1, e2};
            return values[GA2_DISC];
        }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModelTable = 0x728u, kModelPools = 0x734u, kShipSlot = 0x764u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kModelTable = 0x664u, kModelPools = 0x670u, kShipSlot = 0x684u;
#else
        constexpr uint32_t kModelTable = 0x5b4u, kModelPools = 0x5c0u, kShipSlot = 0x624u;
#endif

        void putF208(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
        float getF208(uint32_t at) { return floatOf(get32(at)); }

        void seed208(Env &env)
        {
            clearArena();
            stubs().reset();
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.cop0_epc = 0u;
            seedNodePool();
            seedDefaultHeap();
            put32(kData_Ptr_HandleTables_t105, 0u);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_ObjCounter_t208, 5u);
            put32(kData_ListOwner_t208, kDrawOwnerAt);
            put32(kDrawOwnerAt + 4u, kDrawOwner);
            put32(kDrawOwnerAt + 0xcu, kSlots);
            put32(kDrawOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_GamePtr_t208, kGame);
        }

        void seedModels208()
        {
            put32(kGame + kModelTable, kModels);
            for (uint32_t k = 0; k < 0x40u; ++k)
            {
                const uint32_t desc = kDescs + 0x40u * k, motion = kMotions + 0x20u * k;
                put32(kModels + 4u * k, desc);
                put32(desc + 0xcu, kClump);
                put32(desc + 0x1cu, motion);
                put32(motion + 0x10u, 0x5f544d41u);
                put32(motion + 0x14u, 1u);
            }
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x20u, kState);
            put32(kFrames, 1u);
            AxlFixedMemPool_Init(gptr<void>(kGame + kModelPools), kObjects, 0x1000u, 0x400u);
            AxlFixedMemPool_Init(gptr<void>(kGame + kModelPools + 0x18u), kAtoms, 0x2000u, 0x800u);
        }
        // the clone at *slot: of the model at table offset `entry`, started, placed by the 16 words at `matrix`
        void model208(uint32_t slot, uint32_t entry, const std::vector<uint32_t> &matrix)
        {
            const uint32_t clone = get32(slot);
            GA2T_CHECK(clone >= kObjects && clone < kObjects + 0x1000u);
            if (clone < kObjects || clone >= kObjects + 0x1000u)
                return;
            const uint32_t anim = get32(clone + 4u);
            GA2T_CHECK(get32(anim + 0x1cu) == kMotions + 0x20u * (entry / 4u));
            GA2T_CHECK(get32(anim) == 1u && get32(anim + 4u) == 0u);
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(clone + 0x10u + 4u * i) == matrix[i]);
        }

        void object208(uint32_t object, uint32_t group, uint32_t handler, uint32_t destroy)
        {
            GA2T_CHECK(object > kHeapBlock && object < kHeapBlock + kHeapSize);
            GA2T_CHECK(get32(object + 8u) == kData_ObjVtbl8_t208);
            GA2T_CHECK(get32(object + 0x2cu) == kData_ObjVtbl2C_t208);
            GA2T_CHECK(get32(object + 0x24u) == kData_ObjVtbl24_t208);
            GA2T_CHECK(get32(object + 0x4cu) == handler && get32(object + 0x50u) == destroy);
            GA2T_CHECK(get32(object + 0x34u) == group);
            GA2T_CHECK(get32(kData_ObjCounter_t208) == 6u);
        }
        void record208(uint32_t object, uint32_t callback)
        {
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(record > kHeapBlock && record < kHeapBlock + kHeapSize);
            GA2T_CHECK(get32(record) == 3u && get32(record + 4u) == 0u && get32(record + 8u) == 0u && get32(record + 0xcu) == 0u);
            GA2T_CHECK(get32(record + 0x10u) == 1u && get32(record + 0x14u) == 0u && get32(record + 0x18u) == 1u);
            GA2T_CHECK(get32(record + 0x1cu) == kData_RecordVtbl_t208 && get32(record + 0x20u) == callback);
            GA2T_CHECK(get32(record + 0x24u) == object);
            GA2T_CHECK(get32(get32(kSentinel + 4u) + 8u) == record);
        }

        // ------------------------------------------------------------------------------------------ C02480, C02503
        void modelTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                std::vector<uint32_t> matrix;
                for (uint32_t i = 0; i < 16u; ++i)
                    matrix.push_back(0x40000000u + 0x1111u * i);
                const auto fill = [&] {
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kMatrix + 4u * i, matrix[i]);
                };
                seed208(env);
                seedModels208();
                fill();
                put32(kOwner + kShipSlot, kShip);
                put32(kShip, kVtable);
                put16(kVtable + 0x78u, static_cast<uint16_t>(-8));
                put32(kVtable + 0x7cu, stubAddress(0));
                stubs().results[0] = {kMatrix};
                put32(kGame + pick208(0x448u, 0x450u, 0x448u, 0x4f0u, 0x450u), 0x1357u);
                uint32_t object = static_cast<uint32_t>(invoke<&Game_CreateShipModelTask_C02480>(
                    env, guest, kAddr_Game_CreateShipModelTask_C02480, kOwner));
                GA2T_CHECK(!guest || env.preserved());
                object208(object, 0x82u, pick208(0x19c640u, 0x1aa408u, 0x19e0e0u, 0x1af9a8u, 0x1aaf90u),
                          pick208(0x19ca20u, 0x1aa7c8u, 0x19e4c0u, 0x1afd68u, 0x1ab350u));
                record208(object, pick208(0x19c7e0u, 0x1aa598u, 0x19e280u, 0x1afb38u, 0x1ab120u));
                GA2T_CHECK(get32(object + 0x68u) == kOwner && get32(object + 0x6cu) == 0x1357u);
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == kShip - 8u);
                model208(object + 0x64u, pick208(0xc8u, 0xb4u, 0xc8u, 0xb4u, 0xb4u), matrix);

                seed208(env);
                seedModels208();
                fill();
                object = static_cast<uint32_t>(invoke<&Game_CreatePlacedModelTask_C02503>(
                    env, guest, kAddr_Game_CreatePlacedModelTask_C02503, gptr<void>(kMatrix)));
                GA2T_CHECK(!guest || env.preserved());
                object208(object, 0x82u, pick208(0x19e1c0u, 0x1abf28u, 0x19fc60u, 0x1b14c8u, 0x1acab0u),
                          pick208(0x19df68u, 0x1abcd0u, 0x19fa08u, 0x1b1270u, 0x1ac858u));
                record208(object, pick208(0x19de68u, 0x1abbd0u, 0x19f908u, 0x1b1170u, 0x1ac758u));
                GA2T_CHECK(get32(object + 0x68u) == kMatrix);
                model208(object + 0x64u, pick208(0xe0u, 0xccu, 0xe0u, 0xccu, 0xccu), matrix);
            }
        }

        // ------------------------------------------------------------------------------------------ C06950 / C02361
        void effectTaskCases(Env &env)
        {
            const uint32_t count = pick208(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu);
            for (const bool guest : {false, true})
                for (const int32_t value : {1, 0, -1})
                {
                    seed208(env);
                    put32(kGame + count, static_cast<uint32_t>(value));
#if GA2_FAMILY_IS(A)
                    const uint64_t got = invoke<&Game_CreateEffectTaskA_C06950>(
                        env, guest, kAddr_Game_CreateEffectTaskA_C06950, uint32_t{0x111u}, uint32_t{0x222u}, 1.5f, -2.5f,
                        3.25f, -4.75f, 5.125f, -6.0625f);
#else
                    const uint64_t got = invoke<&Game_CreateEffectTaskB_C02361>(
                        env, guest, kAddr_Game_CreateEffectTaskB_C02361, uint32_t{0x111u}, uint32_t{0x222u}, 1.5f, -2.5f,
                        3.25f, -4.75f, 5.125f, -6.0625f);
#endif
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    GA2T_CHECK(!guest || env.preserved());
                    object208(object, 0x8eu, pick208(0x1907b0u, 0x19de90u, 0x192250u, 0x1a3330u, 0x19ea18u),
                              pick208(0x191138u, 0x19e978u, 0x192bd8u, 0x1a3e38u, 0x19f500u));
                    record208(object, pick208(0x1909b0u, 0x19e0a0u, 0x192450u, 0x1a3560u, 0x19ec28u));
                    GA2T_CHECK(get32(data + 4u) == 0x111u && get32(data + 0x30u) == 0x222u);
                    const float first[3] = {1.5f, -2.5f, 3.25f}, second[3] = {-4.75f, 5.125f, -6.0625f};
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        GA2T_CHECK(getF208(data + 8u + 4u * i) == first[i]);
                        GA2T_CHECK(getF208(data + 0x14u + 4u * i) == first[i]);
                        GA2T_CHECK(getF208(data + 0x20u + 4u * i) == second[i]);
                    }
                    GA2T_CHECK(get32(data + 0x2cu) == 0u);
                    GA2T_CHECK(get32(object + 0x3cu) == (value > 0 ? 1u : 0u));
                }
        }

        // ------------------------------------------------------------------------------------------ C02737
        void plainTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed208(env);
                const uint32_t object = static_cast<uint32_t>(
                    invoke<&Game_CreatePlainTask_C02737>(env, guest, kAddr_Game_CreatePlainTask_C02737));
                GA2T_CHECK(!guest || env.preserved());
                object208(object, 0x8cu, pick208(0x1abf70u, 0x1bb698u, 0x1ada10u, 0x1c1100u, 0x1bc230u),
                          pick208(0x1ac2b8u, 0x1bb9b0u, 0x1add58u, 0x1c1418u, 0x1bc548u));
                GA2T_CHECK(get32(object + 0x84u) == 0u);
                GA2T_CHECK(get32(kSentinel + 4u) == kSentinel); // no draw record
            }
        }

#if GA2_FAMILY_IS(A)
        // ------------------------------------------------------------------------------------------ C07179
        void partTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed208(env);
                put32(kData_CraftLight_t208, 0xfeedbeefu);
                // rows of the matrix: the third row is (2, -3, 0.5, 9), the fourth the translation (10, 20, 30, 1)
                const float rows[4][4] = {{1.0f, 2.0f, 3.0f, 4.0f},
                                          {5.0f, 6.0f, 7.0f, 8.0f},
                                          {2.0f, -3.0f, 0.5f, 9.0f},
                                          {10.0f, 20.0f, 30.0f, 1.0f}};
                for (uint32_t r = 0; r < 4u; ++r)
                    for (uint32_t c = 0; c < 4u; ++c)
                        putF208(kMatrix + 16u * r + 4u * c, rows[r][c]);
                putF208(kSource + 0xcu, 4.0f);
                putF208(kSource + 0x18u, 0.75f);
                put32(kSource + 0x1cu, 7u);
                put32(kValue + 0x1dcu, 3u);
                const uint32_t object = static_cast<uint32_t>(invoke<&Game_CreatePartTask_C07179>(
                    env, guest, kAddr_Game_CreatePartTask_C07179, gptr<void>(kSource), gptr<void>(kValue),
                    gptr<void>(kMatrix)));
                const uint32_t data = object + 0x60u;
                GA2T_CHECK(!guest || env.preserved());
                object208(object, 0x82u, pick208(0x1c8cd0u, 0u, 0x1ca770u, 0u, 0u), pick208(0x1ca108u, 0u, 0x1cbba8u, 0u, 0u));
                record208(object, pick208(0x1c8ef0u, 0u, 0x1ca990u, 0u, 0u));
                GA2T_CHECK(get32(data + 4u) == kSource && get32(data + 0x20u) == kValue && get32(data + 0x28u) == kMatrix);
                GA2T_CHECK(getF208(data + 8u) == 10.0f && getF208(data + 0xcu) == 20.0f && getF208(data + 0x10u) == 30.0f);
                // the translation plus four times the third row
                GA2T_CHECK(getF208(data + 0x14u) == 18.0f && getF208(data + 0x18u) == 8.0f && getF208(data + 0x1cu) == 32.0f);
                GA2T_CHECK(getF208(data + 0x24u) == 0.75f && get32(data + 0x2cu) == 1u);
                GA2T_CHECK(get32(data + 0x30u) == 0xfeedbeefu && get32(data + 0x34u) == 0u && get32(data + 0x38u) == 0u);
                GA2T_CHECK(get32(object + 0xa0u) == 0u && get32(object + 0xa4u) == 0u && get32(object + 0xa8u) == 0u);
                GA2T_CHECK(getF208(object + 0xacu) == 1.0f);
                GA2T_CHECK(get32(kValue + 0x1dcu) == 0xfffffffcu);
            }
        }

        // ------------------------------------------------------------------------------------------ C06824
        void cameraSetCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                const auto seed = [&] {
                    seed208(env);
                    std::memset(mem(kSlots), 0, 0x40u);
                    std::memset(mem(kGame), 0, 0x1000u);
                };
                seed();
                const uint32_t object = static_cast<uint32_t>(
                    invoke<&Game_CreateCameraSetTask_C06824>(env, guest, kAddr_Game_CreateCameraSetTask_C06824));
                GA2T_CHECK(!guest || env.preserved());
                object208(object, 0x86u, pick208(0x166280u, 0u, 0x167d20u, 0u, 0u),
                          pick208(0x166028u, 0u, 0x167ac8u, 0u, 0u));
                GA2T_CHECK(get32(kSlots + 0x18u) == 0xffffffffu);
                const std::vector<uint8_t> heap(mem(kHeapBlock), mem(kHeapBlock) + kHeapSize);
                std::vector<uint32_t> slots;
                for (uint32_t i = 0; i < 6u; ++i)
                    slots.push_back(get32(kSlots + 4u * i));

                // the same allocations and constructors in the listing's order leave the same cameras in the same places
                seed();
                const uint32_t task = C00059(0x160u).addr;
                (void)Common_ConstructObjBase_C01461(gptr<void>(task), 0x86u,
                                                     pick208(0x166280u, 0u, 0x167d20u, 0u, 0u), 0u);
                put32(kData_ObjCounter_t208, 6u);
                put32(task + 8u, kData_ObjVtbl8_t208);
                put32(task + 0x2cu, kData_ObjVtbl2C_t208);
                put32(task + 0x24u, kData_ObjVtbl24_t208);
                put32(task + 0x50u, pick208(0x166028u, 0u, 0x167ac8u, 0u, 0u));
                GA2T_CHECK(task == object);
                const uint32_t sizes[6] = {0x190u, 0x170u, 0x160u, 0x190u, 0x180u, 0x1c0u};
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    const uint32_t camera = C00059(sizes[i]).addr;
                    const gptr<void> at(camera);
                    if (i == 0u)
                        Game_ConstructMapViewCamera_C02583(at, 0.0f, 0.0f, 0.0f);
                    else if (i == 1u)
                        Game_ConstructRearViewCamera_C07018(at);
                    else if (i == 2u)
                        Game_ConstructCockpitViewCamera_C07019(at);
                    else if (i == 3u)
                        Game_ConstructCameraViewCamera_C07027(at);
                    else if (i == 4u)
                        Game_ConstructDemoViewCamera_C07168(at);
                    else
                        Game_ConstructHyperWeaponCamera_C07030(at);
                    GA2T_CHECK(camera == slots[i]);
                }
                GA2T_CHECK(std::memcmp(heap.data(), mem(kHeapBlock), kHeapSize) == 0);
            }
        }
#else
        // ------------------------------------------------------------------------------------------ C01972
        void crestCases(Env &env)
        {
            const uint32_t shift = pick208(0u, 0u, 0u, 0x100u, 0u);
            for (const bool guest : {false, true})
            {
                const auto seed = [&] {
                    seed208(env);
                    std::memset(mem(kSelf), 0xa5, 0x1000u);
                    std::memset(mem(kGame), 0, 0x1000u);
                };
                seed();
                (void)invoke<&Game_ConstructCrestUnit_C01972>(env, guest, kAddr_Game_ConstructCrestUnit_C01972,
                                                              gptr<void>(kSelf));
                GA2T_CHECK(!guest || env.preserved());
                const std::vector<uint8_t> got(mem(kSelf), mem(kSelf) + 0x1000u);

                seed();
                CUnitCrest_CUnitCrest(gptr<void>(kSelf));
                const uint32_t base = kSelf + shift;
                put32(kSelf + 8u, kData_CrestVtbl8_t208);
                put32(kSelf + 0x2cu, kData_CrestVtbl2C_t208);
                put32(kSelf + 0x24u, kData_CrestVtbl24_t208);
                CHGObjAnime_CHGObjAnime(gptr<void>(base + 0xcc0u));
                CHGObjAnime_CHGObjAnime(gptr<void>(base + 0xce4u));
                const auto zero = [&](uint32_t from, uint32_t to) {
                    for (uint32_t at = from; at < to; at += 4u)
                        put32(base + at, 0u);
                };
                const auto zeroVector = [&](uint32_t at) {
                    zero(at, at + 0xcu);
                    put32(base + at + 0xcu, 0x3f800000u);
                };
                zero(0xaa0u, 0xabcu);
                zero(0xabcu, 0xadcu);
                for (uint32_t i = 0; i < 8u; ++i)
                    zeroVector(0xae0u + 0x10u * i);
                zero(0xb60u, 0xb80u);
                for (uint32_t at = 0xb80u; at <= 0xbb0u; at += 0x10u)
                    zeroVector(at);
                put32(base + 0xc40u, 0x3f800000u);
                put32(base + 0xc44u, 0x42340000u);
                put32(base + 0xc48u, 0x3f733333u);
                zero(0xc4cu, 0xc78u);
                zero(0xc78u, 0xca4u);
                zero(0xcb8u, 0xcbcu);
                put32(base + 0xcbcu, 1u);
                zero(0xd08u, 0xd0cu);
                GA2T_CHECK(std::memcmp(got.data(), mem(kSelf), 0x1000u) == 0);
                GA2T_CHECK(get32(base + 0xcbcu) == 1u);
            }
        }
#endif
    }

    int runW208Objects()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        modelTaskCases(env);
        effectTaskCases(env);
        plainTaskCases(env);
#if GA2_FAMILY_IS(A)
        partTaskCases(env);
        cameraSetCases(env);
#else
        crestCases(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Objects);
}
GA2_END_DISC_NS
