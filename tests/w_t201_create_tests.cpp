// t201: the task constructors C02515 and C03015, and the two indexed wrappers C06979 and C02403. Expected values come
// from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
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
        constexpr uint32_t kSystem = 0x00700000u, kDesc = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u,
                           kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u,
                           kState196 = 0x00807000u, kMotion = 0x00808000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                           kTable = 0x00809000u, kRoot = 0x00920000u, kSentinel = 0x00920100u, kMatrix = 0x00930000u,
                           kHolder = 0x00931000u, kOwnerList = 0x00931100u, kSceneList = 0x00931200u, kParams = 0x00932000u,
                           kOwner = 0x00933000u, kVector = 0x00934000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kDesc201 = 0x5b4u, kPools201 = 0x5c0u, kName201 = 0x100u;
        constexpr uint32_t kTaskC = 0x0019ea90u, kHandlerC = 0x0019e838u, kDrawC = 0x0019e708u;
        constexpr uint32_t kTaskS = 0x001c2dd0u, kHandlerS = 0x001c39f0u, kDrawS = 0x001c32f8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kDesc201 = 0x664u, kPools201 = 0x670u, kName201 = 0xe0u;
        constexpr uint32_t kTaskC = 0x001ac7f8u, kHandlerC = 0x001ac5a0u, kDrawC = 0x001ac470u;
        constexpr uint32_t kTaskS = 0x001c73b8u, kHandlerS = 0x001c8058u, kDrawS = 0x001c7968u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDesc201 = 0x5b4u, kPools201 = 0x5c0u, kName201 = 0x100u;
        constexpr uint32_t kTaskC = 0x001a0530u, kHandlerC = 0x001a02d8u, kDrawC = 0x001a01a8u;
        constexpr uint32_t kTaskS = 0x001c4870u, kHandlerS = 0x001c5490u, kDrawS = 0x001c4d98u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDesc201 = 0x728u, kPools201 = 0x734u, kName201 = 0xe0u;
        constexpr uint32_t kTaskC = 0x001b1d98u, kHandlerC = 0x001b1b40u, kDrawC = 0x001b1a10u;
        constexpr uint32_t kTaskS = 0x001ce9d0u, kHandlerS = 0x001cf680u, kDrawS = 0x001cef90u;
#else
        constexpr uint32_t kDesc201 = 0x664u, kPools201 = 0x670u, kName201 = 0xe0u;
        constexpr uint32_t kTaskC = 0x001ad380u, kHandlerC = 0x001ad128u, kDrawC = 0x001acff8u;
        constexpr uint32_t kTaskS = 0x001c7f50u, kHandlerS = 0x001c8bf0u, kDrawS = 0x001c8500u;
#endif

        void seedWorld201()
        {
            seedDefaultHeap();
            // handle tables of the task base
            constexpr uint32_t kHandles = 0x00940000u, kSlots = 0x00942000u, kTags = 0x00942100u, kFree = 0x00942200u;
            std::memset(mem(kHandles), 0, 0x3000u);
            put32(kHandles + 4u, kSlots);
            put32(kHandles + 8u, kSlots + 0x10u);
            put32(kHandles + 0x14u, kTags);
            put32(kHandles + 0x18u, kTags + 0x10u);
            put32(kHandles + 0x20u, kFree);
            put32(kHandles + 0x24u, kFree);
            put32(kHandles + 0x28u, kFree + 0x10u);
            put32(kHandles + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kHandles);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            // the draw list
            put32(kData_Ptr_DrawRoot_t196, kRoot);
            put32(kRoot + 4u, kRoot + 0x40u);
            put32(kRoot + 0x40u + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_SlgObjCount_t196, 5u);
            // the game system and its model pools
            std::memset(mem(kSystem), 0, 0x800u);
            put32(kData_Ptr_GameSystem_t196, kSystem);
            put32(kSystem + 0x448u, 0xfeed0448u);
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools201), kObjects, 2 * 0x400, 0x400);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools201 + 0x18u), kAtoms, 4 * 0x800, 0x800);
            // one model
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 1u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 1u);
            put32(kClump + 0x20u, kState196);
            put32(kFrames, 1u);
            put32(kFrames + 0x1cu, 2u);
            put32(kMaterials, 0xaa01u);
            put32(kMaterials + 0x50u, kElements + 0x10u);
            put32(kMaterials + 0x54u, kElements + 0x10u);
            put32(kMaterials + 0x58u, 1u);
            put32(kElements + 0x10u, kMaterials + 0x50u);
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            put32(kAtomics + 0x10u, kKeys);
            put32(kAtomics + 0x14u, kKeys + 4u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x40000000u + i);
        }


        // the scene list the shot object's draw record joins
        void seedScene201()
        {
            std::memset(mem(kHolder), 0, 0x400u);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwnerList);
            put32(kOwnerList + 0x2cu, kSceneList);
            put32(kSceneList, kSceneList);
            put32(kSceneList + 4u, kSceneList);
        }

        void machine201(Fixture &f)
        {
            f.env.prepare();
            f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        }

        void checkTask(uint32_t object, uint32_t group, uint32_t task, uint32_t handler, uint32_t draw)
        {
            GA2T_CHECK(get32(object + 8u) == kData_Vtbl_SlgObjA_t196);
            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_SlgObjB_t196);
            GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_SlgObjC_t196);
            GA2T_CHECK(get32(object + 0x34u) == group && get32(object + 0x4cu) == task);
            GA2T_CHECK(get32(object + 0x50u) == handler);
            GA2T_CHECK(get32(kData_Word_SlgObjCount_t196) == 6u);
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(record != 0u && record != object);
            GA2T_CHECK(get32(record) == 3u && get32(record + 4u) == 0u && get32(record + 8u) == 0u);
            GA2T_CHECK(get32(record + 0xcu) == 0u && get32(record + 0x1cu) == kData_Vtbl_CallbackDrawObj_t196);
            GA2T_CHECK(get32(record + 0x10u) == 1u && get32(record + 0x14u) == 0u && get32(record + 0x18u) == 1u);
            GA2T_CHECK(get32(record + 0x20u) == draw && get32(record + 0x24u) == object);
            const uint32_t node = get32(kSentinel);
            GA2T_CHECK(node != kSentinel && get32(node + 8u) == record);
        }

        void checkModel(uint32_t object, uint32_t model)
        {
            GA2T_CHECK(get32(object + 0x64u) == model);
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(model + 0x10u + 4u * i) == 0x40000000u + i);
            const uint32_t frame = get32(model + 4u);
            GA2T_CHECK(frame != 0u && get32(frame) == 1u && get32(frame + 4u) == 0u);
        }

        // ------------------------------------------------------------------------------------------ C02515, C06979
        void modelCases()
        {
            { // C02515
                Fixture f;
                seedWorld201();
                put32(kSystem + kDesc201, kTable);
                put32(kTable + kName201, kDesc);
                machine201(f);
                for (unsigned r = 4u; r < 8u; ++r)
                    f.env.ctx.vu0_vf[r] = _mm_set_ps(9.0f, 9.0f, 9.0f, 9.0f);
                const uint32_t next = get32(kSystem + kPools201 + 0x10u);
                const uint32_t object = Game_CreateModelTask_C02515(gptr<const void>(kMatrix)).addr;
                checkTask(object, 0x82u, kTaskC, kHandlerC, kDrawC);
                checkModel(object, next);
                GA2T_CHECK(get32(object + 0x68u) == kMatrix);
                for (unsigned r = 0u; r < 4u; ++r)
                {
                    float lanes[4];
                    _mm_storeu_ps(lanes, f.env.ctx.vu0_vf[4u + r]);
                    for (unsigned k = 0u; k < 4u; ++k)
                        GA2T_CHECK(floatBitsOf(lanes[k]) == (k == 3u - r ? 0x3f800000u : 0u));
                }
            }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            { // C06979: the third entry of the table
                Fixture f;
                seedWorld201();
                put32(kSystem + kDesc201, kTable);
                put32(kTable + 8u, kDesc);
                machine201(f);
                const uint32_t next = get32(kSystem + kPools201 + 0x10u);
                const uint32_t object = Game_CreateIndexedModelTask_C06979(2, gptr<void>(kMatrix), 2.5f).addr;
                GA2T_CHECK(get32(object + 0x34u) == 0x82u);
                checkModel(object, next);
                GA2T_CHECK(get32(object + 0x68u) == kMatrix && get32(object + 0xb0u) == floatBitsOf(2.5f));
            }
#endif
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------ C02403
        void cloneCases201()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIndex = 0x4f0u;
#else
            constexpr uint32_t kIndex = 0x450u;
#endif
            const auto seed = [] {
                seedWorld201();
                seedScene201();
                put32(kData_Word_ObjSerial_t195, 0x100u);
                put32(kData_Ptr_ObjMgr_t195, kSystem);
                put32(kSystem + kIndex, 0x2bu);
                put32(kSystem + kDesc201, kTable);
                put32(kTable + 8u, kDesc);
            };
            std::vector<uint8_t> got, want;
            uint32_t made = 0u, other = 0u;
            {
                Fixture f;
                seed();
                machine201(f);
                made = Game_NewIndexedCloneSprite_C02403(2, gptr<const void>(kMatrix), 0xabcdu, 7u, 0x89abcdefu, 1.5f, 2.5f,
                                                         -3.5f)
                           .addr;
                got.assign(mem(0x00700000u), mem(0x00c00000u));
                GA2T_CHECK(made != 0u && get32(made + 0x6cu) == 0xabcdu);
                const uint32_t model = get32(made + 0x64u);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(model + 0x10u + 4u * i) == 0x40000000u + i &&
                               get32(made + 0x70u + 4u * i) == 0x40000000u + i);
            }
            {
                Fixture f;
                clearArena();
#ifdef runNative
                ::origcheck::readOnlyData(); // both sides of the comparison start with it
#endif
                seedNodePool();
                seedCgPool();
                seed();
                machine201(f);
                other = Game_NewCloneSprite_C02401(gptr<void>(kDesc), 0u, 7u, 0x89abcdefu, 1.5f, 2.5f, -3.5f).addr;
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    put32(get32(other + 0x64u) + 0x10u + 4u * i, 0x40000000u + i);
                    put32(other + 0x70u + 4u * i, 0x40000000u + i);
                }
                put32(other + 0x6cu, 0xabcdu);
                want.assign(mem(0x00700000u), mem(0x00c00000u));
            }
            GA2T_CHECK(made == other);
            GA2T_CHECK(got == want);
        }
#endif

        // ------------------------------------------------------------------------------------------ C03015
        void shotCases201()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kStock = 0x1dcu, kShotBytes = 0x240u, kShotMatrix = 0x1a0u, kShotSecond = 0x19cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kStock = 0x21cu, kShotBytes = 0x270u, kShotMatrix = 0x1b0u, kShotSecond = 0x1a0u;
#else
            constexpr uint32_t kStock = 0x210u, kShotBytes = 0x270u, kShotMatrix = 0x1b0u, kShotSecond = 0x1a0u;
#endif
            for (const float speed : {60.0f, -7.5f})
            {
                Fixture f;
                seedWorld201();
                put32(kData_Word_HeapFree_t195, 0x200000u);
                float m[16];
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    m[i] = 1.5f * static_cast<float>(i) - 7.0f;
                    put32(kMatrix + 4u * i, floatBitsOf(m[i]));
                }
                std::memset(mem(kParams), 0, 0x80u);
                for (uint32_t i = 0; i < 13u; ++i)
                    put32(kParams + 0x2cu + 4u * i, 0x1000u + i);
                put32(kParams + 0x44u, 2u); // word 6 of the shot block: the number of matrices
                put32(kParams + 0x1cu, floatBitsOf(speed));
                put32(kParams + 0x20u, 30u);
                put32(kOwner + kStock, 100u);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kVector + 4u * i, 0x5000u + i);
                machine201(f);
                const uint32_t object = Game_NewShotTask_C03015(gptr<const void>(kParams), gptr<void>(kOwner), 0x1234u,
                                                                gptr<const void>(kMatrix), gptr<const void>(kVector))
                                            .addr;
                checkTask(object, 0x8du, kTaskS, kHandlerS, kDrawS);
                const float thirtieth = floatOf(0x3d088888u);
                float position[3];
                for (uint32_t i = 0; i < 3u; ++i)
                    position[i] = m[12u + i] + m[8u + i] * speed * thirtieth;
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    const float want = i >= 12u && i < 15u ? position[i - 12u] : m[i];
                    GA2T_CHECK(get32(object + 0x70u + 4u * i) == floatBitsOf(want));
                }
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t want = i < 3u ? floatBitsOf(position[i]) : floatBitsOf(1.0f);
                    GA2T_CHECK(get32(object + 0xb0u + 4u * i) == want && get32(object + 0xc0u + 4u * i) == want);
                    GA2T_CHECK(get32(object + 0xf0u + 4u * i) == 0x5000u + i);
                }
                GA2T_CHECK(get32(object + 0xd0u) == floatBitsOf(speed) && get32(object + 0xd4u) == 0u);
                GA2T_CHECK(get32(object + 0xd8u) == kOwner && get32(object + 0xdcu) == 0x1234u);
                GA2T_CHECK(get32(object + 0xe0u) == kParams && get32(object + 0x100u) == 0u);
                GA2T_CHECK(get32(kOwner + kStock) == 70u);
                const uint32_t shot = get32(object + 0xe4u);
                GA2T_CHECK(shot != 0u && get32(shot + 0x34u) == 0x83u);
                if (get32(shot - 0xcu) != kShotBytes)
                    std::fprintf(stderr, "t201 shot header %x %x %x %x\n", get32(shot - 0x10u), get32(shot - 0xcu),
                                 get32(shot - 8u), get32(shot - 4u));
                GA2T_CHECK(get32(shot - 0xcu) == kShotBytes);
                for (uint32_t i = 0; i < 13u; ++i)
                    GA2T_CHECK(get32(shot + 0x164u + 4u * i) == (i == 6u ? 2u : 0x1000u + i));
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                GA2T_CHECK(get32(shot + 0x198u) == 1u);
#endif
                GA2T_CHECK(get32(shot + kShotSecond) == object + 0x70u);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(shot + kShotMatrix + 4u * i) == get32(object + 0x70u + 4u * i));
            }
        }
    }

    int runW201Create()
    {
        modelCases();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        cloneCases201();
#endif
        shotCases201();
        return 0;
    }
    GA2T_REGISTER(runW201Create);
}
GA2_END_DISC_NS
