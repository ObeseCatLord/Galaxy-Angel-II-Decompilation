// t228: the two model tasks (C06987, C02450), the unit gauge part (C02672) and CUnitOCTrick's destructor (C02044), each
// compared over all guest memory with the listing's callees and stores written out.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t228.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228m
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;
        constexpr uint32_t kObject = kBase, kHandles = kBase + 0x1000u;

        void clear() { std::memset(mem(kBase), 0, kBaseSize); }

        // the end of both model tasks
        void advance(uint32_t animation)
        {
            EffectModelAnimUpdate(gptr<void>(kModel), 0.5f);
            Common_UpdateObjectFrames(gptr<void>(kModel));
            if ((animation & 1u) == 0u)
                Common_QueueTreeOfWord30_C00090(gptr<void>(kSelf));
        }
        void seedModelTask(uint32_t animation)
        {
            clear();
            put32(kData_Word_C00090_HandleTable_t131, kHandles);
            put32(kSelf + 0x64u, kModel);
            diagonal(kModel + 0x10u, 7.0f, 7.0f, 7.0f);
            put32(kHeader, animation);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------- C06987
        void followCases()
        {
            constexpr uint32_t kTarget = kBase + 0x2000u;
            for (const uint32_t mode : {0u, 1u, 0x80000000u})
                for (const uint32_t animation : {0u, 1u})
                    same(
                        [&] {
                            seedModelTask(animation);
                            put32(kData_Ptr_GameObject_t228, kObject);
                            put32(kObject + 0x448u, mode);
                            put32(kSelf + 0x68u, kTarget);
                            put32(kSelf + 0x6cu, 0x0badc0deu);
                            put3(kTarget + 0x180u, 1024.0f, 2048.0f, 4096.0f);
                        },
                        [](Env &env) {
                            (void)invoke<&Game_UpdateFollowModelTask_C06987>(
                                env, true, kAddr_Game_UpdateFollowModelTask_C06987, gptr<void>(kSelf), 0.5f);
                        },
                        [&] {
                            identity(kModel + 0x10u);
                            put32(kSelf + 0x6cu, mode);
                            if (mode == 0u)
                            {
                                const float small = ::ga2::floatFromBits(0x3a83126eu);
                                diagonal(kModel + 0x10u, small, small, small);
                                put3(kModel + 0x40u, 1024.0f * small, 0.0f, 4096.0f * small);
                            }
                            else
                                put3(kModel + 0x40u, 1024.0f, 2048.0f, 4096.0f);
                            advance(animation);
                        });
        }
#endif

        // ------------------------------------------------------------------------------------------------- C02450
        void unitModelCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMatrixAt = 0x870u, kRecords = 0xb64u;
#elif GA2_FAMILY_IS(A)
            constexpr uint32_t kMatrixAt = 0x710u, kRecords = 0x984u;
#else
            constexpr uint32_t kMatrixAt = 0x780u, kRecords = 0xa64u;
#endif
            constexpr uint32_t kSource = kBase + 0x2000u, kMatrixData = kBase + 0x2100u, kUnit = kBase + 0x3000u,
                               kRecord = kBase + 0x5000u;
            for (const bool hasUnit : {false, true})
                for (const uint32_t animation : {0u, 1u})
                    same(
                        [&] {
                            seedModelTask(animation);
                            put32(kSelf + 0x68u, kSource);
                            put32(kSource + 8u, kMatrixData);
                            put32(kSelf + 0x6cu, hasUnit ? kUnit : 0u);
                            put32(kSelf + 0x70u, 3u);
                            put32(kUnit + kRecords + 12u, kRecord);
                            for (uint32_t i = 0; i < 16u; ++i)
                            {
                                putF(kMatrixData + 4u * i, 100.0f + static_cast<float>(i));
                                putF(kUnit + kMatrixAt + 4u * i, 200.0f + static_cast<float>(i));
                            }
                            put3(kRecord + 0x90u + 0x30u, 11.0f, 12.0f, 13.0f);
                        },
                        [](Env &env) {
                            (void)invoke<&Game_UpdateUnitModelTask_C02450>(
                                env, true, kAddr_Game_UpdateUnitModelTask_C02450, gptr<void>(kSelf), 0.5f);
                        },
                        [&] {
                            sceVu0UnitMatrix(gptr<float>(kModel + 0x10u));
                            std::memcpy(mem(kModel + 0x10u), mem(hasUnit ? kUnit + kMatrixAt : kMatrixData), 0x40u);
                            if (hasUnit)
                                put3(kModel + 0x40u, 11.0f, 12.0f, 13.0f);
                            advance(animation);
                        });
        }

        // ------------------------------------------------------------------------------------------------- C02672
        void gaugePartCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kUnitAt = 0xdcu, kGaugeAt = 0x2fcu, kFlagAt228 = 0x1d4u, kFull = 0x1ccu, kNow = 0x1d0u,
                               kStateAt = 0x168u, kShownState = 10u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kUnitAt = 0xacu, kGaugeAt = 0x360u, kFlagAt228 = 0x214u, kFull = 0x200u, kNow = 0x208u,
                               kStateAt = 0x16cu, kShownState = 0x14u;
#else
            constexpr uint32_t kUnitAt = 0xacu, kGaugeAt = 0x340u, kFlagAt228 = 0x208u, kFull = 0x200u, kNow = 0x204u,
                               kStateAt = 0x16cu, kShownState = 10u;
#endif
            constexpr uint32_t kUnit = kBase + 0x2000u, kGauge = kBase + 0x3000u, kTable = kBase + 0x4000u,
                               kClip = kBase + 0x4100u, kDesc = kBase + 0x4200u, kSprite = kBase + 0x5000u,
                               kManager = kBase + 0x6000u;
            struct Case
            {
                int64_t kind;
                uint32_t flag, state;
                float share; // 1: not cut
                bool cutDraw, fullDraw;
            };
            const Case cases[] = {
                {0x20, 1u, kShownState, 0.75f, true, false}, {0x20, 0u, kShownState, 1.0f, false, false},
                {0x1f, 1u, kShownState, 1.0f, false, true},  {0xc, 1u, kShownState, 1.0f, false, true},
                {0xf, 1u, kShownState, 1.0f, false, true},   {0x10, 1u, kShownState, 1.0f, false, false},
                {0xb, 1u, kShownState, 1.0f, false, false},  {0x20, 1u, 3u, 0.75f, false, false},
                {0x1f, 1u, 0u, 1.0f, false, false},          {0x10000000cll, 1u, kShownState, 1.0f, false, true}};
            for (const Case &k : cases)
                same(
                    [&] {
                        clear();
                        put32(kSelf + 0x60u + kUnitAt, kUnit);
                        put32(kUnit + kGaugeAt, kGauge);
                        put32(kUnit + kFlagAt228, k.flag);
                        put32(kGauge + kFull, 100u);
                        put32(kGauge + kNow, 25u);
                        put32(kGauge + kStateAt, k.state);
                        putF(kSelf + 0x60u + 0x48u, 0.5f);
                        put32(kSelf + 0x84u + 4u, kTable);
                        put32(kSelf + 0x84u + 0x10u, 2u);
                        put32(kTable + 8u, kClip);
                        put32(kClip + 8u, 4u);
                        put32(kClip + 0x28u, kDesc);
                        put16(kDesc + 0xeu, 600u);
                        std::memset(mem(kSprite), 0, 0x60u);
                        put32(kSprite + 0xcu, kTexA);
                        put32(kSprite + 0x10u, 0x80808080u);
                        putF(kSprite + 0x14u, 100.0f);
                        putF(kSprite + 0x18u, 50.0f);
                        putF(kSprite + 0x1cu, 300.0f);
                        putF(kSprite + 0x20u, 70.0f);
                        putF(kSprite + 0x38u, 1.0f);
                        putF(kSprite + 0x3cu, 1.0f);
                        stubs().effect = nullptr;
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawUnitGaugePart_C02672>(env, true, kAddr_Game_DrawUnitGaugePart_C02672,
                                                                     gptr<void>(kManager), 0u, k.kind,
                                                                     gptr<void>(kSprite), gptr<void>(kSelf));
                        GA2T_CHECK(getF(kClip + 0x30u) == 0.5f);
                        GA2T_CHECK(getF(kSprite + 0x1cu) == (k.cutDraw ? 150.0f : 300.0f));
                    },
                    [&] {
                        (void)Cg_SetTime(0.5f, gptr<void>(kManager), gptr<void>(kClip));
                        if (k.cutDraw)
                        {
                            putF(kSprite + 0x1cu, 300.0f - 200.0f * k.share);
                            Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                        }
                        if (k.fullDraw)
                            Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                    });
        }

        // ------------------------------------------------------------------------------------------------- C02044
        void trickDestructorCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kVector = 0xba0u, kBlock0 = 0xb24u, kBytes = 0xc00u;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t kVector = 0xaa0u, kBlock0 = 0xa1cu, kBytes = 0xb00u;
#else
            constexpr uint32_t kVector = 0x9b0u, kBlock0 = 0x938u, kBytes = 0xb00u;
#endif
            constexpr uint32_t kChildren = kBase + 0x2000u, kVtable = kBase + 0x3000u, kHolder228 = kBase + 0x4000u,
                               kOwner228 = kBase + 0x4100u, kSentinel = kBase + 0x4200u, kSlots = kBase + 0x5000u,
                               kTags = kBase + 0x5100u, kFree = kBase + 0x5200u;
            const auto child = [](uint32_t i) { return kChildren + 0x100u * i; };
            struct Case
            {
                uint32_t records, flags;
                bool storage;
            };
            const Case cases[] = {{0u, 0u, false}, {0u, 1u, true}, {3u, 0u, true}, {3u, 1u, true}, {1u, 2u, true}};
            for (const Case &k : cases)
            {
                uint32_t self = 0u, storage = 0u;
                same(
                    [&] {
                        clear();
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
                        put32(kData_Ptr_SceneHolder_t195, kHolder228);
                        put32(kData_Ptr_Holder_t205, kHolder228);
                        put32(kHolder228 + 4u, kOwner228);
                        put32(kOwner228 + 0x2cu, kSentinel);
                        put32(kSentinel, kSentinel);
                        put32(kSentinel + 4u, kSentinel);
                        self = t181test::heapTake(kBytes);
                        std::memset(mem(self), 0, kBytes);
                        (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                        put32(self + kBlock0, t181test::heapTake(0x400u));
                        put32(self + kBlock0 + 4u, t181test::heapTake(0x400u));
                        storage = k.storage ? t181test::heapTake(0x20u) : 0u;
                        put32(self + kVector + 4u, storage);
                        put32(self + kVector + 8u, storage + 4u * k.records);
                        put16(kVtable + 8u, 0xfff0u);
                        put32(kVtable + 0xcu, stubAddress(0));
                        for (uint32_t i = 0; i < k.records; ++i)
                        {
                            put32(storage + 4u * i, i == 1u ? 0u : child(i));
                            put32(child(i) + 0x24u, kVtable);
                        }
                        stubs().effect = nullptr;
                    },
                    [&](Env &env) {
                        (void)invoke<&CUnitOCTrick_vfn_1>(env, true, kAddr_CUnitOCTrick_vfn_1, gptr<void>(self),
                                                          k.flags);
                        const size_t expected = k.records == 3u ? 2u : k.records;
                        GA2T_CHECK(stubs().seen.size() == expected);
                        if (!stubs().seen.empty())
                            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == child(0u) + 0x1cu - 0x10u &&
                                       stubs().seen[0].a1 == 3u &&
                                       static_cast<uint32_t>(stubs().seen[0].a2) == child(0u) + 0x1cu);
                    },
                    [&] {
                        put32(self + 8u, kData_Vtbl_OCTrickPrimary_t228);
                        put32(self + 0x24u, kData_Vtbl_OCTrickSecond_t228);
                        put32(self + 0x2cu, kData_Vtbl_OCTrickThird_t228);
                        for (uint32_t i = 0; i < k.records; ++i)
                            if (i != 1u)
                                ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(
                                    stubAddress(0), child(i) + 0xcu, 3u, child(i) + 0x1cu);
                        if (storage != 0u)
                            (void)C00024(gptr<void>(kData_Heap_OCTrick_t228), gptr<void>(storage),
                                         static_cast<uint64_t>(static_cast<int64_t>(
                                             static_cast<int32_t>(kData_Str_OCTrickFile_t228))),
                                         0x86u);
                        CUnitOldCrest_vfn_1(gptr<void>(self), 0u);
                        if ((k.flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                    });
            }
        }
    }

    int runW228Models()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        w228m::followCases();
#endif
        w228m::unitModelCases();
        w228m::gaugePartCases();
        w228m::trickDestructorCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Models);
}
GA2_END_DISC_NS
