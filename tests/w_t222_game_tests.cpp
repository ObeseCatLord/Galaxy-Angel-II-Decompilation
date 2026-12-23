// t222: the handle releases (C03095, C03183), the homing step (C02016), the model task update (C06972), the target
// gathering (C02084), the choice labels (C01110) and the two unit searches (C01958, C02144). Most cases compare the
// memory image with the one the listing's sequence of callees leaves (w_t213_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_wave_t42.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"
#include "w_t157_support.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t213test;

    namespace
    {
        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;

        // the image comparison of t213, with the callee spies of one case in `hooks`
        void clear222() { std::memset(mem(kBase), 0, kBaseSize); }

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        // ------------------------------------------------------------------------------------------ C03095, C03183
        constexpr uint32_t kOwnerList222 = kBase, kList222 = kBase + 0x100u, kSentinel222 = kBase + 0x200u,
                           kObject222 = kBase + 0x300u, kVtable222 = kBase + 0x400u, kTables222 = kBase + 0x1000u,
                           kClumpA = kBase + 0x3000u, kClumpB = kBase + 0x3100u, kClumpHead = kBase + 0x3200u,
                           kPool222 = kBase + 0x4000u, kPool2 = kBase + 0x5000u, kRecord222 = kBase + 0x6000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kClumpsAt = 0x734u;
#else
        constexpr uint32_t kClumpsAt = 0x670u;
#endif
        void seedRelease222(uint32_t nullWord, uint32_t first, bool object, uint32_t number)
        {
            clear222();
            put32(kData_Ptr_Game_t222, kGame);
            put32(kData_Ptr_HandleOwner_t222, kOwnerList222);
            put32(kOwnerList222 + 4u, kList222);
            put32(kList222 + 0x28u + 4u, kSentinel222);
            put32(kSentinel222, kSentinel222);
            put32(kSentinel222 + 4u, kSentinel222);
            put32(kData_Ptr_HandleTables_t222, kTables222);
            put32(nullWord, 0x0badc0deu);
            put32(kSelf + 0x60u, object ? kObject222 : 0u);
            put32(kObject222 + 0x1cu, kVtable222);
            put16(kVtable222 + 8u, 0x10u);
            put32(kVtable222 + 0xcu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kSelf + 0xc0u + 4u * i, i == 2u ? 0x0badc0deu : 0x100u + i);
            put32(kSelf + 0x60u + first, kClumpA);
            put32(kSelf + 0x60u + first + 4u, kClumpB);
            AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt), kPool222, 0x400, 0x100);
            AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt + 0x18u), kPool2, 0x400, 0x100);
            put32(kSelf + 0x60u + 0x2cu, kRecord222);
            put32(kSelf + 0x60u + 0x30u, kRecord222 + 0x400u);
            put32(kRecord222 + 0x170u, number);
            put32(kRecord222 + 0x400u + 0x170u, number);
            put32(kGame + 0xb80u, 0xffffffffu);
        }

        void releaseModel222(uint32_t nullWord, uint32_t first, bool object, uint32_t number, uint32_t record)
        {
            Common_RemoveWordFromList28_C00429(gptr<void>(kList222), object ? kObject222 : 0u);
            if (object)
                ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(stubAddress(0), kObject222 + 0x10u, 3u,
                                                                 uint64_t{kObject222});
            for (uint32_t i = 0; i < 4u; ++i)
            {
                if (i == 2u)
                    continue;
                Common_QueueTreeOfHandle_C00102(uint64_t{kTables222}, 0x100u + i);
                put32(kSelf + 0xc0u + 4u * i, 0x0badc0deu);
            }
            (void)first;
            Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumpsAt), gptr<void>(kClumpA));
            Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumpsAt), gptr<void>(kClumpB));
#if GA2_DISC_IS(EIGOU_1)
            (void)record;
            if (number >= 1u && number <= 15u)
                put32(kGame + 0xb80u, 0xffffffffu & ~(1u << number));
#else
            (void)number;
            (void)record;
#endif
        }

        void releaseCases()
        {
            for (const uint32_t number : {0u, 1u, 15u, 16u})
                for (const bool object : {true, false})
                {
                    same([&] { seedRelease222(kData_Word_NullHandle_t222, 4u, object, number); },
                         [&](Env &env) {
                             (void)invoke<&Game_ReleaseEffectHandles_C03095>(
                                 env, true, kAddr_Game_ReleaseEffectHandles_C03095, gptr<void>(kSelf));
                             GA2T_CHECK(stubs().seen.size() == (object ? 1u : 0u));
                             if (object && !stubs().seen.empty())
                                 GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kObject222 + 0x10u &&
                                            stubs().seen[0].a1 == 3u);
                             for (uint32_t i = 0; i < 4u; ++i)
                                 GA2T_CHECK(get32(kSelf + 0xc0u + 4u * i) == 0x0badc0deu);
                         },
                         [&] { releaseModel222(kData_Word_NullHandle_t222, 4u, object, number, 0x2cu); });
#if GA2_DISC_IS(EIGOU_1)
                    same([&] { seedRelease222(kData_Word_NullHandleB_t222, 8u, object, number); },
                         [&](Env &env) {
                             (void)invoke<&Game_ReleaseEffectHandles_C03183>(
                                 env, true, kAddr_Game_ReleaseEffectHandles_C03183, gptr<void>(kSelf));
                         },
                         [&] { releaseModel222(kData_Word_NullHandleB_t222, 8u, object, number, 0x30u); });
#endif
                }
        }
#endif

        // ------------------------------------------------------------------------------------------------- C02016
        void homingCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kMatrixAt = 0x710u, kPosition = 0x180u, kForward = 0x190u, kSpeed = 0x1a8u,
                               kRate = 0x20cu, kTurn = 0x214u;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t kMatrixAt = 0x780u, kPosition = 0x190u, kForward = 0x1a0u, kSpeed = 0x1b8u,
                               kRate = 0x248u, kTurn = 0x250u;
#else
            constexpr uint32_t kMatrixAt = 0x870u, kPosition = 0x190u, kForward = 0x1a0u, kSpeed = 0x1b8u,
                               kRate = 0x254u, kTurn = 0x25cu;
#endif
            constexpr uint32_t kShip = kBase, kRows = kData_Table_RandomRows_C02035;
            struct Case
            {
                float age, limit, rateFloor, speedFloor, near, nearFloor, weight;
                float highest, rate, turn;
                bool newRow;
            };
            const Case cases[] = {
                {1.0f, 8.0f, 1.0f, 1.0f, 10.0f, 1.0f, 1.0f, 4.0f, 10.0f, 5.0f, false},
                {8.0f, 8.0f, 100.0f, 64.0f, 1.0f, 1.0f, 128.0f, 64.0f, 125.0f, 2.0f, true},
                {1.0f, 8.0f, 1.0f, 1.0f, 10.0f, 16.0f, 1.0f, 16.0f, 10.0f, 5.75f, false},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    clear222();
                    put32(kSelf + 0x54u, kShip);
                    diagonal(kShip + kMatrixAt, 2.0f, 2.0f, 2.0f);
                    put3(kShip + kPosition, 10.0f, 20.0f, 30.0f);
                    putF(kShip + kPosition + 12u, 1.0f);
                    put3(kShip + kForward, 1.0f, 0.0f, 0.0f);
                    putF(kShip + kForward + 12u, 0.0f);
                    putF(kShip + kSpeed, 2.0f);
                    putF(kShip + kRate, 2.0f);
                    putF(kShip + kTurn, 4.0f);
                    put3(kSelf + 0xd0u, 1.0f, 2.0f, 3.0f);
                    putF(kSelf + 0xdcu, 1.0f);
                    put3(kSelf + 0xa0u, 11.0f, 20.0f, 36.0f);
                    putF(kSelf + 0xf0u, k.weight);
                    putF(kSelf + 0xf4u, 0.5f);
                    putF(kSelf + 0xf8u, k.age);
                    // the new random row (C02035): row 0 of the table with no spread gives the same offset again
                    put3(kRows, 1.0f, 2.0f, 3.0f);
                    put32(kData_Float_RandomScale_C02035, 0u);
                    putF(kData_F32_HomeAge_t222, k.limit);
                    putF(kData_F32_HomeRateScale_t222, 4.0f);
                    putF(kData_F32_HomeRateFloor_t222, k.rateFloor);
                    putF(kData_F32_HomeSpeedScale_t222, 2.0f);
                    putF(kData_F32_HomeSpeedFloor_t222, k.speedFloor);
                    putF(kData_F32_HomeLowest_t222, 0.25f);
                    putF(kData_F32_HomeNear_t222, k.near);
                    putF(kData_F32_HomeNearFloor_t222, k.nearFloor);
                    putF(kData_F32_HomeDistanceScale_t222, 0.5f);
                    putF(kData_F32_HomeTurnLow_t222, 2.0f);
                    putF(kData_F32_HomeTurnHigh_t222, 6.0f);
                    putF(kData_F32_HomeMark_t222, 7.0f);
                };
                same(seed,
                     [&](Env &env) {
                         (void)invoke<&Game_HomeOnModel_C02016>(env, true, kAddr_Game_HomeOnModel_C02016,
                                                                gptr<void>(kSelf), 0.5f);
                     },
                     [&] {
                         putF(kSelf + 0xf8u, k.age + 0.5f);
                         if (k.newRow)
                             (void)Game_RandomizeFloatRow_C02035(gptr<void>(kSelf));
                         // twice the offset from the position, then two times speed times dt along the forward vector
                         put3(kSelf + 0xb0u, 14.0f, 24.0f, 36.0f);
                         putF(kSelf + 0xbcu, 1.0f);
                         Game_SteerToPoint_C02036(gptr<void>(kSelf), gptr<float>(kSelf + 0xb0u), 0.5f, 0.25f, k.highest,
                                                  k.newRow ? k.rate * 2.0f * getF(kSelf + 0xf4u) : k.rate, 7.0f, 7.0f,
                                                  k.turn);
                         Game_TurnTowardTarget_C02025(gptr<void>(kSelf), 0.5f);
                     });
            }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------- C06972
        void modelTaskCases()
        {
            constexpr uint32_t kFollow = kBase, kParent = kBase + 0x100u, kHandles = kBase + 0x1000u;
            struct Case
            {
                uint32_t mode, view, follow, parent;
                float delay;
                uint32_t animation; // word 0 of the model's header
            };
            const Case cases[] = {
                {0u, 0u, 0u, 0u, 2.0f, 1u},      {0u, 0u, 0u, 0u, 0.0f, 1u},   {1u, 0u, kFollow, 0u, 2.0f, 0u},
                {1u, 0u, 0u, 0u, 2.0f, 1u},      {1u, 0u, 0u, kParent, 0.0f, 1u}, {1u, 1u, 0u, kParent, 0.0f, 1u},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    clear222();
                    put32(kData_Ptr_Game_t222, kGame);
                    put32(kGame + 0x708u, k.mode);
                    put32(kGame + 0x448u, k.view);
                    put32(kData_Word_C00090_HandleTable_t131, kHandles);
                    put32(kSelf + 0x64u, kModel);
                    put32(kSelf + 0x68u, k.follow);
                    put32(kSelf + 0x6cu, k.parent);
                    diagonal(kSelf + 0x70u, 2.0f, 3.0f, 4.0f);
                    put3(kSelf + 0xa0u, 5.0f, 6.0f, 7.0f);
                    putF(kSelf + 0xb0u, k.delay);
                    diagonal(kFollow, 9.0f, 9.0f, 9.0f);
                    put3(kParent + 0x180u, 1024.0f, 2048.0f, 4096.0f);
                    putF(kParent + 0x18cu, 1.0f);
                    diagonal(kModel + 0x10u, 7.0f, 7.0f, 7.0f);
                    put32(kHeader, k.animation);
                };
                same(seed,
                     [&](Env &env) {
                         (void)invoke<&Game_UpdateModelTask_C06972>(env, true, kAddr_Game_UpdateModelTask_C06972,
                                                                    gptr<void>(kSelf), 0.5f);
                     },
                     [&] {
                         if (k.mode == 0u && 0.0f < k.delay)
                         {
                             putF(kSelf + 0xb0u, k.delay - 0.5f);
                             return;
                         }
                         const uint32_t matrix = kModel + 0x10u;
                         identity(matrix);
                         if (k.follow != 0u)
                             std::memcpy(mem(matrix), mem(kFollow), 0x40u);
                         else if (k.parent == 0u)
                             std::memcpy(mem(matrix), mem(kSelf + 0x70u), 0x40u);
                         else
                         {
                             put32(kSelf + 0xb4u, k.view);
                             const float s = k.view == 0u ? floatOf(0x3a83126eu) : 1.0f;
                             diagonal(matrix, 2.0f * s, 3.0f * s, 4.0f * s);
                             put3(kModel + 0x40u, 1024.0f, 2048.0f, 4096.0f);
                             if (k.view == 0u)
                             {
                                 putF(kModel + 0x40u, 1024.0f * s);
                                 put32(kModel + 0x44u, 0u);
                                 putF(kModel + 0x48u, 4096.0f * s);
                             }
                         }
                         EffectModelAnimUpdate(gptr<void>(kModel), 0.5f);
                         Common_UpdateObjectFrames(gptr<void>(kModel));
                         if ((k.animation & 1u) == 0u)
                             Common_QueueTreeOfWord30_C00090(gptr<void>(kSelf));
                     });
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------- C02084
        constexpr uint32_t kCarrier222 = kBase, kCarrierTable = kBase + 0x100u, kUnit222 = 0x00640000u,
                           kUnitSize = 0x800u, kCarried = 0x00930000u, kMatrixHook = 0x002bfd00u;
        std::vector<uint64_t> &asked222()
        {
            static std::vector<uint64_t> seen;
            return seen;
        }
        void matrixHook222(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            asked222().push_back(get(*ctx, 4u));
            set(*ctx, 2u, kCarried);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kPosition = 0x180u, kTarget = 0x2fcu, kState = 0x9b0u, kFirst = 0x9c8u, kCurrent = 0x9dcu,
                           kCount = 0x9e0u, kLimit = 0x9e4u, kModels = 0x9f0u, kCarrierAt = 0x624u, kAlive = 0x364u,
                           kHealth = 0x1d0u, kUnits = 0x50u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kPosition = 0x190u, kTarget = 0x340u, kState = 0xaa0u, kFirst = 0xab8u, kCurrent = 0xaccu,
                           kCount = 0xad0u, kLimit = 0xad4u, kModels = 0xae0u, kCarrierAt = 0x684u, kAlive = 0x3bcu,
                           kHealth = 0x204u, kUnits = 0x50u;
#else
        constexpr uint32_t kPosition = 0x190u, kTarget = 0x360u, kState = 0xba0u, kFirst = 0xbb8u, kCurrent = 0xbccu,
                           kCount = 0xbd0u, kLimit = 0xbd4u, kModels = 0xbe0u, kCarrierAt = 0x764u, kAlive = 0x3ecu,
                           kHealth = 0x208u, kUnits = 0x64u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTable174 = 0x178u;
#else
        constexpr uint32_t kTable174 = 0x174u;
#endif
#if GA2_FAMILY_IS(B)
        constexpr uint32_t kUnitTable = 0x178u;
#else
        constexpr uint32_t kUnitTable = kTable174;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDesc222 = 0x5b4u, kPools222 = 0x5c0u, kNameA = 0xfcu, kNameB = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDesc222 = 0x728u, kPools222 = 0x734u, kNameA = 0xdcu, kNameB = 0xe0u;
#else
        constexpr uint32_t kDesc222 = 0x664u, kPools222 = 0x670u, kNameA = 0xdcu, kNameB = 0xe0u;
#endif

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagTable = 0x76cu;
#else
        constexpr uint32_t kFlagTable = 0x6a8u;
#endif

        // the model construction world of the t196 and t201 task tests
        void seedModels222()
        {
            constexpr uint32_t kSystem = 0x00700000u, kDesc = 0x00800000u, kClumpData = 0x00801000u,
                               kFrames = 0x00802000u, kMaterials = 0x00803000u, kElements = 0x00804000u,
                               kAtoms2 = 0x00805000u, kKeys = 0x00806000u, kState196 = 0x00807000u,
                               kMotion = 0x00808000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                               kTable = 0x00809000u, kRoot = 0x00920000u, kSentinel = 0x00920100u,
                               kHandles = 0x00940000u, kSlots = 0x00942000u, kTags = 0x00942100u,
                               kFree = 0x00942200u;
            seedDefaultHeap();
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
            put32(kData_Ptr_DrawRoot_t196, kRoot);
            put32(kRoot + 4u, kRoot + 0x40u);
            put32(kRoot + 0x40u + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            std::memset(mem(kSystem), 0, 0x1000u);
            put32(kData_Ptr_GameSystem_t196, kSystem);
            put32(kData_Ptr_Game_t222, kSystem);
            put32(0x00000000u, 0u);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools222), kObjects, 2 * 0x400, 0x400);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPools222 + 0x18u), kAtoms, 4 * 0x800, 0x800);
            put32(kSystem + kDesc222, kTable);
            put32(kTable + kNameA, kDesc);
            put32(kTable + kNameB, kDesc);
            put32(kDesc + 0xcu, kClumpData);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClumpData + 4u, kFrames);
            put32(kClumpData + 8u, 1u);
            put32(kClumpData + 0x10u, kMaterials);
            put32(kClumpData + 0x14u, 1u);
            put32(kClumpData + 0x18u, kAtoms2);
            put32(kClumpData + 0x1cu, 1u);
            put32(kClumpData + 0x20u, kState196);
            put32(kFrames, 1u);
            put32(kFrames + 0x1cu, 2u);
            put32(kMaterials, 0xaa01u);
            put32(kMaterials + 0x50u, kElements + 0x10u);
            put32(kMaterials + 0x54u, kElements + 0x10u);
            put32(kMaterials + 0x58u, 1u);
            put32(kElements + 0x10u, kMaterials + 0x50u);
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            put32(kAtoms2 + 0x10u, kKeys);
            put32(kAtoms2 + 0x14u, kKeys + 4u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kCarried + 4u * i, 0x40000000u + i);
        }

        void gatherCases()
        {
            constexpr uint32_t kSystem = 0x00700000u;
            struct Case
            {
                float far, near, scale, floor;
                int32_t limit;
                float range;                 // what the constants make of the distance
                std::vector<uint32_t> taken; // family A: indices of the units listed after the target
            };
            // the target is at distance 10; units 1..4 at 5, 8, 8.5 and 20 from it
            const Case cases[] = {
                {10.0f, 5.0f, 4.0f, 1.0f, 8, 8.0f, {1u, 2u}},       // 2 * 4
                {45.0f, 5.0f, 16.0f, 1.0f, 8, 16.0f, {1u, 2u, 3u}},  // 4, raised to the scale 16
                {45.0f, 5.0f, 4.0f, 100.0f, 8, 100.0f, {1u, 2u, 3u, 4u}}, // 1, raised to the floor 100
                {45.0f, 5.0f, 4.0f, 100.0f, 3, 100.0f, {1u, 2u}},     // the list is full
                {45.0f, 5.0f, 4.0f, 100.0f, 1, 100.0f, {}},
            };
            const float places[] = {10.0f, 15.0f, 18.0f, 18.5f, 30.0f};
            for (const Case &k : cases)
            {
                t181test::Fixture f;
                GA2T_CHECK(f.env.ok);
                if (!f.env.ok)
                    return;
                (void)f.env.scope.runtime.registerFunction(kMatrixHook, &matrixHook222);
                asked222().clear();
                std::memset(mem(kSelf), 0, 0x1000u);
                clear222();
                std::memset(mem(kUnit222), 0, 0x10u * kUnitSize);
                seedModels222();
                put32(kData_GamePtr_2cca6c, kSystem);
                put32(kSelf + kCarrierAt, kCarrier222);
                put32(kCarrier222, kCarrierTable);
                put16(kCarrierTable + 0x78u, 0x20u);
                put32(kCarrierTable + 0x7cu, kMatrixHook);
                put3(kSelf + kPosition, 0.0f, 0.0f, 0.0f);
                put32(kSelf + 0x168u, 200u);
                put32(kSelf + 0x174u, 4u);
                // units 0 (the target) .. 6; unit 5 is dead, unit 6 has no health
                for (uint32_t i = 0; i < 7u; ++i)
                {
                    const uint32_t unit = kUnit222 + kUnitSize * i;
                    put32(kSystem + kUnitTable + 4u * i, unit);
                    put32(unit + 0x168u, i);
                    put32(unit + 0x364u, 1u);
                    put32(unit + kAlive, i == 5u ? 0u : 1u);
                    put32(unit + kHealth, i == 6u ? 0u : 10u);
                    put3(unit + kPosition, i < 5u ? places[i] : 10.0f, 0.0f, 0.0f);
                }
                put32(kSelf + kTarget, kUnit222);
                std::vector<uint32_t> taken = k.taken;
#if !GA2_FAMILY_IS(A)
                // C02181 reads the game's flag (row of self, column of the unit): unit 1's is clear, so it is left out
                // and the next one in range moves up
                for (uint32_t i = 0; i < 7u; ++i)
                {
                    put32(kUnit222 + kUnitSize * i + 0x174u, i);
                    put32(kSystem + kFlagTable + 4u * (4u * 3u + i), i == 1u ? 0u : 1u);
                }
                taken.clear();
                for (uint32_t i = 2u; i < 5u && taken.size() + 1u < static_cast<uint32_t>(k.limit); ++i)
                    if (places[i] - 10.0f <= k.range)
                        taken.push_back(i);
#endif
                putF(kData_F32_AimRangeFar_t222, k.far);
                putF(kData_F32_AimRangeNear_t222, k.near);
                putF(kData_F32_AimRangeScale_t222, k.scale);
                putF(kData_F32_AimRangeFloor_t222, k.floor);
                put32(kData_Word_AimTargetLimit_t222, static_cast<uint32_t>(k.limit));
                const uint32_t first = get32(kSystem + kPools222 + 0x10u);
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                (void)invoke<&Game_GatherTargets_C02084>(f.env, true, kAddr_Game_GatherTargets_C02084,
                                                         gptr<void>(kSelf));
                GA2T_CHECK(f.env.preserved());
                GA2T_CHECK(get32(kSelf + kFirst) == kUnit222);
                for (uint32_t i = 0; i < taken.size(); ++i)
                    GA2T_CHECK(get32(kSelf + kFirst + 4u * (i + 1u)) == kUnit222 + kUnitSize * taken[i]);
                GA2T_CHECK(get32(kSelf + kCount) == 1u + taken.size());
                GA2T_CHECK(get32(kSelf + kCurrent) == 0u);
                GA2T_CHECK(get32(kSelf + kLimit) == static_cast<uint32_t>(k.limit));
                GA2T_CHECK(get32(kSelf + kState) == 3u);
                const uint64_t owner = kCarrier222 + 0x20u;
                GA2T_CHECK(asked222() == (std::vector<uint64_t>{owner, owner}));
                const uint32_t one = get32(kSelf + kModels), two = get32(kSelf + kModels + 4u);
                GA2T_CHECK(one != 0u && two != 0u && one != two);
                GA2T_CHECK(get32(one + 0x68u) == kCarried && get32(two + 0x68u) == kCarried);
                GA2T_CHECK(get32(one + 0x64u) == first);
            }
            (void)kUnits;
        }

#if GA2_DISC_IS(EIGOU_1)
        // ------------------------------------------------------------------------------------------------- C01110
        void labelCases()
        {
            constexpr uint32_t kParams = kBase, kCount = kBase + 0x100u, kName = kBase + 0x200u;
            const struct
            {
                float x, y;
                int32_t atX, atY;
            } cases[]{{100.25f, 200.5f, 100, 201}, {-10.5f, -3.25f, -11, -3}};
            for (const auto &k : cases)
            {
                const auto seed = [&] {
                    clear222();
                    putF(kParams + 0x14u, k.x);
                    putF(kParams + 0x18u, k.y);
                    mem(kParams + 0x13u)[0] = 0x80u;
                    put32(kSelf + 0x98u, 1u);
                    put32(kSelf + 0xa0u, 2u);
                    put32(kSelf + 0xa8u, 3u);
                    std::memcpy(mem(kSelf + 0xc0u + 15u * 0x20u), "ABC", 4u);
                    t157test::seedStdio();
                    std::memcpy(mem(kData_Str_CountFormat_t222), "%d", 3u);
                    std::memcpy(mem(kData_Str_NameFormat_t222), "%s", 3u);
                };
                same(seed,
                     [&](Env &env) {
                         (void)invoke<&Game_DrawChoiceLabels_C01110>(
                             env, true, kAddr_Game_DrawChoiceLabels_C01110, gptr<void>(kSelf), uint64_t{1}, uint64_t{2},
                             uint64_t{3}, gptr<void>(kParams));
                     },
                     [&] {
                         // the C library's first use writes its records in low memory: the same two calls
                         (void)Libc_sprintf_C05663(gptr<char>(kScratch),
                                                   gptr<const char>(kData_Str_CountFormat_t222), 2u, 0x808080u,
                                                   uint64_t{kParams}, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                   0.0f, 0.0f);
                         (void)Libc_sprintf_C05663(gptr<char>(kScratch + 0x20u),
                                                   gptr<const char>(kData_Str_NameFormat_t222),
                                                   uint64_t{kSelf + 0xc0u + 15u * 0x20u}, 2u, 0u, 0u, 0u, 0u, 0.0f,
                                                   0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                         GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(kScratch)), "2") == 0 &&
                                    std::strcmp(reinterpret_cast<const char *>(mem(kScratch + 0x20u)), "ABC") == 0);
                         const uint32_t color = 0x40808080u;
                         Common_DrawSjisTextNoOutline_C00288(0u, 0x14, color, gptr<const uint8_t>(kScratch),
                                                             static_cast<float>(k.atX - 1 * 5 + 8),
                                                             static_cast<float>(k.atY - 0x12));
                         Common_DrawSjisTextNoOutline_C00288(0u, 0x14, color, gptr<const uint8_t>(kScratch + 0x20u),
                                                             static_cast<float>(k.atX - 3 * 5 + 8),
                                                             static_cast<float>(k.atY + 8));
                     });
            }
        }
#endif

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        // ------------------------------------------------------------------------------------------ C01958, C02144
#if GA2_FAMILY_IS(B)
        constexpr uint32_t kOwner = 0x344u, kUnitCount = 0x2b8u, kRadiusScale = 0x860u, kMarks = 0x3d0u,
                           kAim = 0x340u, kReach = 0x3a0u, kChanged = 0x348u, kMode = 0x334u, kHasRandom = 0x22cu,
                           kTimer = 0x33cu, kBurst = 0x648u, kPhase = 0x234u, kRowSize = 0x50u, kList = 0x714u,
                           kBusy = 0x210u, kMotion = 0x648u;
#else
        constexpr uint32_t kOwner = 0x364u, kUnitCount = 0x308u, kRadiusScale = 0x968u, kMarks = 0x400u,
                           kAim = 0x360u, kReach = 0x3d0u, kChanged = 0x36cu, kMode = 0x354u, kHasRandom = 0x238u,
                           kTimer = 0x35cu, kBurst = 0x720u, kPhase = 0x240u, kRowSize = 0x64u, kList = 0x7d8u,
                           kBusy = 0x21cu, kMotion = 0x720u;
#endif
        constexpr uint32_t kOwnerAt = 0x00650000u, kVirtual = kBase + 0x400u, kFlags = kBase + 0x500u;

        struct Search
        {
            uint32_t owner = 1u;  // 0 none, 1 alive
            bool alive = true, healthy = true, present = true;
            uint32_t random = 0u;
            float reach = 100.0f;
            bool marked = true, current = false;
        };

        void seedSearch222(const Search &k)
        {
            clear222();
            std::memset(mem(kUnit222), 0, 0x8u * kUnitSize);
            std::memset(mem(kOwnerAt), 0, 0x1000u);
            put32(kData_Ptr_Game_t222, kGame);
            put32(kData_GamePtr_2cca6c, kGame);
            put32(kSelf + kOwner, k.owner != 0u ? kOwnerAt : 0u);
            put32(kOwnerAt + 0x184u, 1u);
            put32(kOwnerAt + kAlive, k.alive ? 1u : 0u);
            put32(kOwnerAt + kHealth, k.healthy ? 5u : 0u);
            put32(kSelf + kHasRandom, k.random);
            put32(kSelf + kMode, 1u);
            put32(kSelf + kTimer, 1u);
            put32(kSelf + kBurst, 1u);
            put32(kSelf + kPhase, 1u);
            putF(kSelf + kReach, k.reach);
            put32(kGame + kUnitCount, 3u);
            // the flag C01958 asks C02181 for: row 2 (self), column 0 (every unit's +0x174)
            put32(kGame + kFlagTable + 4u * (2u * 3u), 1u);
            put32(kSelf + 0x174u, 2u);
            const uint32_t list = kGame + 2u * kRowSize + kList;
            const uint8_t entries[]{0u, 1u, 2u, 3u, 0xffu};
            std::memcpy(mem(list), entries, sizeof entries);
            // unit 0 absent, unit 1 dead, units 2 and 3 at distances 3 and 4
            for (uint32_t i = 1; i < 4u; ++i)
            {
                const uint32_t unit = kUnit222 + kUnitSize * i;
                if (k.present)
                {
                    put32(kGame + kUnitTable + 4u * i, unit);
                }
                put32(unit + kAlive, i == 1u ? 0u : 1u);
                put32(unit + kHealth, 9u);
                put3(unit + kPosition, static_cast<float>(i + 1u), 0.0f, 0.0f);
                put32(kOwnerAt + kMarks + 4u * i, k.marked ? 1u : 0u);
            }
            put32(kSelf + kAim, k.current ? kUnit222 + kUnitSize * 2u : 0u);
        }

        void resetModel222(bool crest, uint32_t random)
        {
            put32(kSelf + kMode, 0u);
            put32(kSelf + kTimer, 0u);
            if (crest)
            {
                put32(kSelf + kBurst, 0u);
                put32(kSelf + kPhase, 0u);
            }
            put32(kSelf + kOwner, kSelf);
            put32(kSelf + kAim, kSelf);
            if (random != 0u)
                Game_RandomizeFloatPair(gptr<void>(kSelf));
        }

        void searchCases()
        {
            std::vector<Search> cases(10);
            cases[1].owner = 0u;
            cases[2].alive = false;
            cases[3].healthy = false;
            cases[3].random = 1u;
            cases[4].present = false;
            cases[5].marked = false;
            cases[6].reach = 0.0f;
            cases[7].current = true; // unit 2 is the target already: unit 3 is taken
            cases[8].reach = 3.5f;
            cases[8].current = true;
            cases[9].random = 1u;
            cases[9].owner = 0u;
            for (const Search &k : cases)
            {
                const bool live = k.owner != 0u && k.alive && k.healthy;
                // the distances are 3 and 4 (the self is at the origin, the radius is that of a zeroed unit)
                uint32_t found = 0u;
                for (uint32_t i = 2u; live && i < 4u && found == 0u; ++i)
                {
                    const float gap = static_cast<float>(i + 1u);
                    if (k.present && k.marked && !(k.current && i == 2u) && gap < k.reach)
                        found = kUnit222 + kUnitSize * i;
                }
                for (const bool crest : {true, false})
                {
                    const auto model = [&] {
                        if (!live)
                        {
                            resetModel222(crest, k.random);
                            return;
                        }
                        if (found != 0u)
                        {
                            put32(kSelf + kChanged, 1u);
                            put32(kSelf + kAim, found);
                            if (crest)
                                put32(kSelf + kMode, 5u);
                        }
                        Game_UnitAimUpdate_C02142(gptr<void>(kSelf), 0.5f);
                    };
                    if (crest)
                        same([&] { seedSearch222(k); },
                             [&](Env &env) {
                                 (void)invoke<&CUnitCrest_vfn_9_C01958>(env, true, kAddr_CUnitCrest_vfn_9_C01958,
                                                                        gptr<void>(kSelf), 0.5f);
                             },
                             model);
                    else
                        same([&] { seedSearch222(k); },
                             [&](Env &env) {
                                 (void)invoke<&CUnit_vfn_9_C02144>(env, true, kAddr_CUnit_vfn_9_C02144,
                                                                   gptr<void>(kSelf), 0.5f);
                             },
                             model);
                }
            }

            // C02144: the order to the target
            constexpr uint32_t kOrdered = kUnit222 + 4u * kUnitSize;
            const auto order = [&] {
                seedSearch222(Search{});
                put32(kSelf + 0x16cu, 0u);
                put32(kSelf + kAim, kOrdered);
                std::memset(mem(kOrdered), 0, kUnitSize);
                put32(kOrdered + 0x16cu, 1u);
                put32(kOrdered + kBusy, 0u);
                put32(kOrdered + kMotion, 0u);
                put32(kOrdered + kTimer, 7u);
                put32(kSelf + 8u, kVirtual);
                put16(kVirtual + 0x28u, 0x40u);
                put32(kVirtual + 0x2cu, stubAddress(0));
            };
            t181test::Fixture f;
            if (!f.env.ok)
                return;
            seedDraw();
            order();
            GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kSelf)) != 0u);
            GA2T_CHECK(Game_IsWord16COneOrConst(gptr<void>(kOrdered)) != 0u);
            f.env.prepare();
            (void)invoke<&CUnit_vfn_9_C02144>(f.env, true, kAddr_CUnit_vfn_9_C02144, gptr<void>(kSelf), 0.5f);
            GA2T_CHECK(f.env.preserved());
            GA2T_CHECK(get32(kOrdered + kMode) == 6u && get32(kOrdered + kTimer) == 0u);
            GA2T_CHECK(stubs().seen.size() == 1u);
            if (stubs().seen.size() == 1u)
                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kSelf + 0x40u &&
                           stubs().seen[0].f12 == floatBitsOf(0.5f));
            GA2T_CHECK(get32(kSelf + kAim) == kOrdered);
        }
#endif
    }

    int runW222Game()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        releaseCases();
        searchCases();
#endif
        homingCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        modelTaskCases();
#endif
        gatherCases();
#if GA2_DISC_IS(EIGOU_1)
        labelCases();
#endif
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW222Game);
}
GA2_END_DISC_NS
