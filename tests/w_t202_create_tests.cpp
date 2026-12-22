// t202: the two task constructors (C02426, C03009), on the seeded heap, handle tables, draw list and model pools of the
// t199 constructor tests.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;

    namespace
    {
        constexpr uint32_t kGame = 0x00c00000u, kModels = 0x00c08000u, kDescs = 0x00c09000u, kMotions = 0x00c0b000u,
                           kClump = 0x00c0d000u, kFrames = 0x00c0d100u, kMaterials = 0x00c0d200u, kAtomics = 0x00c0d300u,
                           kState = 0x00c0d400u, kObjects = 0x00c10000u, kAtoms = 0x00c14000u, kDrawOwnerAt = 0x00c18000u,
                           kDrawOwner = 0x00c18100u, kSentinel = 0x00c18200u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModelTable = 0x728u, kModelPools = 0x734u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kModelTable = 0x664u, kModelPools = 0x670u;
#else
        constexpr uint32_t kModelTable = 0x5b4u, kModelPools = 0x5c0u;
#endif
        constexpr uint32_t pick202(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
        {
            const uint32_t values[5] = {z, m1, m2, e1, e2};
            return values[GA2_DISC];
        }

        void seed202(Env &env)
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
            put32(kData_ObjCounter_t199, 5u);
            put32(kData_ListOwner_t199, kDrawOwnerAt);
            put32(kDrawOwnerAt + 4u, kDrawOwner);
            put32(kDrawOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_GamePtr_t199, kGame);
            put32(kData_Word_ShotScale_t195, 0x41234567u);
            put32(kData_Word_HeapFree_t195, 0x200000u);
        }
        void seedModels202()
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

        void object202(uint32_t object, uint32_t handler, uint32_t destroy)
        {
            GA2T_CHECK(object > kHeapBlock && object < kHeapBlock + kHeapSize);
            GA2T_CHECK(get32(object + 8u) == kData_SlgObjVtbl8_t199);
            GA2T_CHECK(get32(object + 0x2cu) == kData_SlgObjVtbl2C_t199);
            GA2T_CHECK(get32(object + 0x24u) == kData_SlgObjVtbl24_t199);
            GA2T_CHECK(get32(object + 0x4cu) == handler && get32(object + 0x50u) == destroy);
            GA2T_CHECK(get32(object + 0x34u) == 0x82u);
        }

        // ------------------------------------------------------------------------------------------ C02426
        void ownerCases(Env &env)
        {
            const uint32_t count = pick202(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu);
            for (const bool guest : {false, true})
                for (const int32_t value : {1, 0x7fffffff, 0, -1})
                {
                    seed202(env);
                    put32(kGame + count, static_cast<uint32_t>(value));
                    const uint32_t object = static_cast<uint32_t>(t115test::invoke<&Game_CreateOwnerTask_C02426>(
                        env, guest, kAddr_Game_CreateOwnerTask_C02426, uint32_t{0x00123450u}));
                    object202(object, pick202(0x198f70u, 0x1a6fd8u, 0x19aa10u, 0x1ac578u, 0x1a7b60u),
                              pick202(0x199390u, 0x1a73f8u, 0x19ae30u, 0x1ac998u, 0x1a7f80u));
                    GA2T_CHECK(get32(kData_ObjCounter_t199) == 6u);
                    GA2T_CHECK(get32(object + 0x64u) == 0x00123450u && get32(object + 0x60u) == 0u &&
                               get32(object + 0x68u) == 0u);
                    GA2T_CHECK(get32(object + 0x3cu) == (value > 0 ? 1u : 0u));
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C03009
        void shotCases(Env &env)
        {
            const uint32_t modelEntry = pick202(0xb4u, 0xa0u, 0xb4u, 0xa0u, 0xa0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kMatrixAt = 0x1a0u, kValue = 0x214u, kShotSize = 0x240u;
#else
            constexpr uint32_t kMatrixAt = 0x1b0u, kValue = 0x224u, kShotSize = 0x270u;
#endif
            for (const bool guest : {false, true})
            {
                seed202(env);
                seedModels202();
                const uint32_t object = static_cast<uint32_t>(t115test::invoke<&Game_CreateShotTask_C03009>(
                    env, guest, kAddr_Game_CreateShotTask_C03009, uint32_t{0x111u}, uint32_t{0x222u}, uint32_t{0x333u},
                    uint32_t{0x444u}, 1.5f, -2.5f, 3.25f, -4.75f, 5.125f, -6.0625f));
                const uint32_t data = object + 0x60u;
                object202(object, pick202(0x1c23d0u, 0x1c69a8u, 0x1c3e70u, 0x1cdf98u, 0x1c7540u),
                          pick202(0x1c29e8u, 0x1c6fd0u, 0x1c4488u, 0x1ce5e8u, 0x1c7b68u));
                const uint32_t record = get32(object + 0x60u);
                GA2T_CHECK(get32(record) == 3u && get32(record + 0x18u) == 1u && get32(record + 0x10u) == 1u &&
                           get32(record + 0x14u) == 0u && get32(record + 0x24u) == object);
                GA2T_CHECK(get32(record + 0x1cu) == kData_RecordVtbl_t199);
                GA2T_CHECK(get32(record + 0x20u) == pick202(0x1c28c0u, 0x1c6ea8u, 0x1c4360u, 0x1ce4c0u, 0x1c7a40u));
                const float position[3] = {1.5f, -2.5f, 3.25f}, second[3] = {-4.75f, 5.125f, -6.0625f};
                GA2T_CHECK(get32(data + 8u) == 0x111u && get32(data + 0x34u) == 0x222u && get32(data + 0x38u) == 0x333u);
                GA2T_CHECK(get32(data + 0x40u) == 0x444u && get32(data + 0x44u) == 1u && get32(data + 0x30u) == 0u);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    GA2T_CHECK(get32(data + 0xcu + 4u * i) == floatBitsOf(position[i]));
                    GA2T_CHECK(get32(data + 0x18u + 4u * i) == floatBitsOf(position[i]));
                    GA2T_CHECK(get32(data + 0x24u + 4u * i) == floatBitsOf(second[i]));
                }
                const uint32_t model = get32(data + 4u);
                GA2T_CHECK(model >= kObjects && model < kObjects + 0x1000u);
                const uint32_t anim = get32(model + 4u);
                GA2T_CHECK(get32(anim + 0x1cu) == kMotions + 0x20u * (modelEntry / 4u));
                GA2T_CHECK(get32(anim) == 1u && get32(anim + 4u) == 0u);
                uint32_t matrix[16];
                for (uint32_t i = 0; i < 16u; ++i)
                    matrix[i] = i % 5u == 0u ? 0x3f800000u : 0u;
                for (uint32_t i = 0; i < 3u; ++i)
                    matrix[12u + i] = floatBitsOf(position[i]);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(model + 0x10u + 4u * i) == matrix[i]);
                const uint32_t shot = get32(data + 0x3cu);
                GA2T_CHECK(shot > kHeapBlock && shot + kShotSize <= kHeapBlock + kHeapSize);
                // the parameter block as the shot keeps it
                const uint32_t params[13] = {0x41200000u, 0xf0u, 0xf0u, 0xf0u, 0u, 0u, 0x10u,
                                             pick202(8u, 8u, 8u, 0x10u, 8u), 0x3dccccccu, 0u, 1u, 0x44960000u, 0x41000000u};
                for (uint32_t i = 0; i < 13u; ++i)
                    GA2T_CHECK(get32(shot + 0x164u + 4u * i) == params[i]);
#if GA2_FAMILY_IS(B)
                GA2T_CHECK(get32(shot + 0x198u) == 1u);
#endif
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(shot + kMatrixAt + 4u * i) == matrix[i]);
                GA2T_CHECK(get32(shot + kValue) == 0u);
                GA2T_CHECK(!guest || env.preserved());
            }
        }
    }

    int runW202Tasks()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
        {
            ownerCases(env);
            shotCases(env);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Tasks);
}
GA2_END_DISC_NS
