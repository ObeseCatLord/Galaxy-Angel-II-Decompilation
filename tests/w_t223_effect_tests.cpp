// t223 tests of the effect functions C06988/C02413, C02490, C07007, C02465 and C02471. Each native is compared with a
// model that makes the listing's stores and callee calls from the same state; offsets and constants are read off each
// disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t195.h"
#include "w_t181_support.h"
#include "w_t211_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t211test;

    namespace
    {
        constexpr uint32_t kSelfFx = 0x00660000u, kModelFx = 0x00661000u, kInfoFx = 0x00662000u, kData223 = 0x00663000u,
                           kListFx = 0x00664000u, kAtomicsFx = 0x00665000u, kRenderObjectFx = 0x00666000u,
                           kClumpFx = 0x00667000u, kFrameFx = 0x00668000u, kSourceFx = 0x00670000u,
                           kOwnerGameFx = 0x00680000u, kRootFx = 0x00681000u, kObjectsFx = 0x00681100u,
                           kTargetFx = 0x00682000u, kOffsetFx = 0x00683000u, kQueueFx = 0x00684000u,
                           kHolderFx = 0x00601000u, kOwnerFx = 0x00602000u, kSentinelFx = 0x00603000u,
                           kManagerFx = 0x00640000u, kNodesFx = 0x00650000u,
                           kParamFx = 0x00690000u; // the 64 bytes render parameter 7 copies
        constexpr uint32_t kBlockFx = kSelfFx + 0x60u;

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kSourceAt = 0x180u, kSlotFx = 4u;
#else
        constexpr uint32_t kSourceAt = 0x190u, kSlotFx = 5u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMatrixAt = 0x870u, kParamAt = 0x2f9680u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kMatrixAt = 0x780u, kParamAt = 0x2ec640u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kMatrixAt = 0x780u, kParamAt = 0x2eb580u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMatrixAt = 0x710u, kParamAt = 0x2d0a80u;
#else
        constexpr uint32_t kMatrixAt = 0x710u, kParamAt = 0x2cef80u;
#endif

        uint64_t sxFx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // handle tables, a default heap, the scene's draw list and the sprite manager's free nodes
        void seedSceneFx()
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
            put32(kData_Ptr_SceneHolder_t195, kHolderFx);
            put32(kData_Word_C01905, kHolderFx);
            put32(kHolderFx + 4u, kOwnerFx);
            put32(kOwnerFx + 0x2cu, kSentinelFx);
            put32(kSentinelFx, kSentinelFx);
            put32(kSentinelFx + 4u, kSentinelFx);
            put32(kData_Word_ObjSerial_t195, 0x100u);
            put32(kData_Ptr_ObjMgr_t195, kManagerFx);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFreeHead = 0xeb8u;
#elif GA2_FAMILY_IS(A)
            constexpr uint32_t kFreeHead = 0x814u;
#else
            constexpr uint32_t kFreeHead = 0xcccu;
#endif
            put32(kManagerFx + kFreeHead, kNodesFx);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kNodesFx + 0x100u * i + 0x74u, i == 3u ? 0u : kNodesFx + 0x100u * (i + 1u));
            put32(kData_Table_ModelSlots_t195 + 32u * kSlotFx + 0xcu, 2u);
        }

        // The object, its model (a running animation without channels, 1000 frames long), two atomics drawn through
        // stub 0 (the first with the additive frame word) and the clump's one frame.
        void seedModelFx(uint32_t finished)
        {
            openPacket();
            put32(kGamePtr, kOwnerGameFx);
            std::memset(mem(kSelfFx), 0, 0x100u);
            put32(kSelfFx + 0x30u, 0x77u);
            put32(kData_Word_C00090_HandleTable_t131, kQueueFx);
            put32(kBlockFx + 4u, kModelFx);
            put32(kBlockFx + 8u, kSourceFx);
            std::memset(mem(kModelFx), 0, 0x100u);
            for (uint32_t o = 0x10u; o < 0x50u; o += 4u)
                put32(kModelFx + o, 0x41000000u + o);
            put32(kModelFx, kClumpFx);
            put32(kModelFx + 4u, kInfoFx);
            put32(kModelFx + 8u, kListFx);
            std::memset(mem(kInfoFx), 0, 0x40u);
            put32(kInfoFx, finished != 0u ? 2u : 1u);
            put32(kInfoFx + 0x1cu, kData223);
            std::memset(mem(kData223), 0, 0x100u);
            putHalf(kData223 + 0x20u, 1000u);

            std::memset(mem(kClumpFx), 0, 0x40u);
            put32(kClumpFx + 0xcu, kFrameFx);
            put32(kClumpFx + 0x1cu, 2u);
            std::memset(mem(kFrameFx), 0, 0x100u);
            for (uint32_t i = 0; i < 4u; ++i)
                putF(kFrameFx + 0x30u + 0x14u * i, 1.0f);
            std::memset(mem(kRenderObjectFx), 0, 0x100u);
            put32(kRenderObjectFx + 0x70u, stubAddress(0));
            // it is the current object already (C04725's force flag clear), so no switch callback runs
            put32(kData_Obj_C04725, kRenderObjectFx);
            put32(kData_Obj_C04725 + 0x4cu, 0u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t node = kListFx + 0x40u * i, atomic = kAtomicsFx + 0x40u * i;
                put32(node, atomic);
                put32(node + 0x18u, i == 0u ? kListFx + 0x40u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRenderObjectFx);
                put32(atomic + 0x10u, atomic + 0x20u);
                put32(atomic + 0x24u, i == 0u ? 0x4e20u : 0x4e21u);
            }
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                putF(kSourceFx + kMatrixAt + o, 0.25f * static_cast<float>(o + 4u));
            putF(kSourceFx + kSourceAt, 2000.0f);
            putF(kSourceFx + kSourceAt + 4u, 3.5f);
            putF(kSourceFx + kSourceAt + 8u, -7000.0f);
            put32(kParamAt, kParamFx);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParamFx + i, 0x5a000000u + i);
        }

        // the listing's placement of a model whose word is zero, and of one that follows the source
        void shrinkModel()
        {
            const float scale = floatOf(0x3a83126eu);
            put32(kModelFx + 0x10u, 0x3a83126eu);
            put32(kModelFx + 0x24u, 0x3a83126eu);
            put32(kModelFx + 0x38u, 0x3a83126eu);
            put32(kModelFx + 0x44u, 0u);
            putF(kModelFx + 0x40u, 2000.0f * scale);
            putF(kModelFx + 0x48u, -7000.0f * scale);
        }
        void followModel()
        {
            putF(kModelFx + 0x40u, 2000.0f);
            putF(kModelFx + 0x44u, 3.5f);
            putF(kModelFx + 0x48u, -7000.0f);
        }
        void animateModel(float delta)
        {
            EffectModelAnimUpdate(gptr<void>(kModelFx), delta);
            Common_UpdateObjectFrames(gptr<void>(kModelFx));
        }
        void queueIfFinished()
        {
            if ((get32(kInfoFx) & 1u) == 0u)
                Common_QueueTreeOfWord30_C00090(gptr<void>(kSelfFx));
        }

        // ---------------------------------------------------------------- C06988 / C02413 and C02490
        struct DrawCase
        {
            uint32_t kept, now; // the object's copy and the game's word
            int32_t count;      // the model's atomic count
        };

        void drawModel(const DrawCase &c, bool additive, uint32_t keyAt)
        {
            if (c.kept != c.now)
            {
                sceVu0UnitMatrix(gptr<float>(kModelFx + 0x10u));
                put32(kBlockFx + keyAt, c.now);
                if (c.now == 0u)
                    shrinkModel();
                else
                    followModel();
                animateModel(0.0f);
            }
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            if (additive)
                (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(sxFx(kParamFx));
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(kClumpFx, gptr<float>(kModelFx + 0x10u));
            for (int32_t i = 0; i < c.count; ++i)
            {
                if (!additive)
                    (void)Gs_SetAlphaPreset(0u, i == 0 ? 1u : 0u);
                (void)AxlAtomicRender(sxFx(kAtomicsFx + 0x40u * static_cast<uint32_t>(i)));
            }
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void drawCases223(Env &env, bool additive)
        {
#if GA2_FAMILY_IS(A)
            const auto first = [] { return Game_UpdateAndDrawEffect_C06988(gptr<void>(kSelfFx)); };
#else
            const auto first = [] { return Game_UpdateAndDrawEffect_C02413(gptr<void>(kSelfFx)); };
#endif
            const uint32_t keyAt = additive ? 0x10u : 0xcu;
            const DrawCase cases[] = {{5u, 5u, 2}, {0u, 0u, 2}, {5u, 0u, 0}, {0u, 9u, 0}, {5u, 9u, 0},
                                      {5u, 5u, 0}, {5u, 5u, -1}, {5u, 5u, 1}};
            for (const DrawCase &c : cases)
            {
                const auto seed = [&] {
                    seedModelFx(0u);
                    put32(kOwnerGameFx + kState, c.now);
                    put32(kBlockFx + keyAt, c.kept);
                    put32(kBlockFx + (additive ? 0xcu : 0x10u), 0x1111u);
                    // the atomic list is the model's node list too; a placement runs with no atomics
                    put32(kClumpFx + 0x1cu, static_cast<uint32_t>(c.count));
                    // each render records how far the packet had got
                    stubs().peekAddress = kData_StateBlock_7f8d20 + 0x64u;
                };
                int32_t result = 0;
                same(env, seed, [&] { result = additive ? Game_UpdateAndDrawAdditiveEffect_C02490(gptr<void>(kSelfFx)) : first(); },
                     [&] { drawModel(c, additive, keyAt); }, __LINE__);
                GA2T_CHECK(result == 1);
                GA2T_CHECK(get32(kBlockFx + keyAt) == c.now);
                GA2T_CHECK(packetUsed());
                // same() left the model's run in the record: run the native alone and compare the atomics it drew
                const std::vector<Seen> wanted = stubs().seen;
                clearState();
                stubs().reset();
                fresh(env);
                seed();
                (void)(additive ? Game_UpdateAndDrawAdditiveEffect_C02490(gptr<void>(kSelfFx)) : first());
                const size_t drawn = c.count > 0 ? static_cast<size_t>(c.count) : 0u;
                GA2T_CHECK(stubs().seen.size() == drawn);
                GA2T_CHECK(wanted.size() == drawn);
                for (size_t i = 0; i < stubs().seen.size() && i < wanted.size(); ++i)
                {
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[i].a0) == kAtomicsFx + 0x40u * i);
                    GA2T_CHECK(stubs().seen[i].peek == wanted[i].peek);
                }
                if (c.kept != c.now)
                    GA2T_CHECK(get32(kInfoFx + 4u) == 0u); // animated by no time
            }
        }

        // ---------------------------------------------------------------- C07007
#if GA2_FAMILY_IS(A)
        void attachedCases223(Env &env)
        {
            struct Case
            {
                uint32_t word, offset, hold, finished;
            };
            const Case cases[] = {{1u, 0u, 0u, 0u}, {2u, 0u, 0u, 0u}, {0u, 1u, 0u, 0u},
                                  {2u, 1u, 7u, 0u}, {3u, 0u, 1u, 1u}, {1u, 1u, 0u, 1u}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedSceneFx();
                    seedModelFx(c.finished);
                    put32(kOwnerGameFx + 0x448u, c.word);
                    put32(kOwnerGameFx + 0x708u, c.hold);
                    put32(kMapPtr, kRootFx);
                    put32(kRootFx + 0xcu, kObjectsFx);
                    put32(kObjectsFx + 4u * c.word, kTargetFx);
                    for (uint32_t i = 0; i < 16u; ++i)
                        putF(kTargetFx + 0x60u + 4u * i, 0.5f * static_cast<float>(i + 1u));
                    putQ(kBlockFx + 0x10u, 11.0f, 12.0f, 13.0f, 14.0f);
                    put32(kBlockFx + 0x20u, c.offset != 0u ? kOffsetFx : 0u);
                    putQ(kOffsetFx + 0x180u, 100.0f, 200.0f, 300.0f, 400.0f);
                };
                same(env, seed, [&] { Game_UpdateAttachedEffect_C07007(gptr<void>(kSelfFx), 0.25f); },
                     [&] {
                         sceVu0UnitMatrix(gptr<float>(kModelFx + 0x10u));
                         if (c.word == 2u)
                             for (const uint32_t at : {0x10u, 0x24u, 0x38u})
                                 putF(kModelFx + at, floatOf(0x3e999999u));
                         sceVu0MulMatrix(gptr<float>(kModelFx + 0x10u), gptr<float>(kTargetFx + 0x60u),
                                         gptr<float>(kModelFx + 0x10u));
                         if (c.offset != 0u)
                             putQ(kModelFx + 0x40u, 111.0f, 212.0f, 313.0f, 400.0f);
                         else
                             putQ(kModelFx + 0x40u, 11.0f, 12.0f, 13.0f, 14.0f);
                         if (c.hold == 0u)
                             animateModel(0.25f);
                         queueIfFinished();
                     },
                     __LINE__);
                GA2T_CHECK(getF(kModelFx + 0x40u) == (c.offset != 0u ? 111.0f : 11.0f));
                GA2T_CHECK(getF(kInfoFx + 4u) == (c.hold == 0u ? 0.25f : 0.0f));
                GA2T_CHECK(env.preserved());
            }
        }
#endif

        // ---------------------------------------------------------------- C02465 and C02471
        void placeModel(uint32_t word, float delta)
        {
            sceVu0UnitMatrix(gptr<float>(kModelFx + 0x10u));
            put32(kBlockFx + 0x10u, word);
            if (word == 0u)
                shrinkModel();
            else
            {
                sceVu0MulMatrix(gptr<float>(kModelFx + 0x10u), gptr<float>(kModelFx + 0x10u),
                                gptr<float>(kSourceFx + kMatrixAt));
                followModel();
            }
            animateModel(delta);
        }

        void spriteEffectCases223(Env &env)
        {
            struct Case
            {
                uint32_t word, made, finished;
            };
            const Case cases[] = {{0u, 0u, 0u}, {4u, 1u, 0u}, {0u, 1u, 1u}, {4u, 0u, 1u}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedSceneFx();
                    seedModelFx(c.finished);
                    put32(kOwnerGameFx + kState, c.word);
                    put32(kBlockFx + 0xcu, c.made);
                };
                same(env, seed, [&] { Game_UpdateEffectWithSprite_C02465(gptr<void>(kSelfFx), 0.25f); },
                     [&] {
                         if (c.made == 0u)
                         {
                             (void)Game_NewSlotSprite_C02970(kSlotFx, kSourceFx, 2000.0f, 3.5f, -7000.0f);
                             put32(kBlockFx + 0xcu, 1u);
                         }
                         placeModel(c.word, 0.25f);
                         queueIfFinished();
                     },
                     __LINE__);
                GA2T_CHECK(get32(kBlockFx + 0xcu) == 1u);
                GA2T_CHECK(get32(kBlockFx + 0x10u) == c.word);
                GA2T_CHECK(getF(kInfoFx + 4u) == 0.25f);
                // one sprite made: the manager's serial counts it
                GA2T_CHECK(get32(kData_Word_ObjSerial_t195) == (c.made == 0u ? 0x101u : 0x100u));
                GA2T_CHECK(env.preserved());
            }
        }

        void timedEffectCases223(Env &env)
        {
            struct Case
            {
                uint32_t word, finished;
                float timer, delta, after;
                bool queued;
            };
            const Case cases[] = {{0u, 0u, 0.5f, 0.25f, 0.75f, false}, {4u, 0u, 1.75f, 0.25f, 2.0f, false},
                                  {4u, 1u, 0.5f, 0.25f, 0.75f, false}, {0u, 1u, 1.75f, 0.25f, 2.0f, true},
                                  {4u, 1u, 1.9f, 0.5f, 2.0f, true},    {4u, 1u, 2.0f, 0.0f, 2.0f, true}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedSceneFx();
                    seedModelFx(c.finished);
                    put32(kOwnerGameFx + kState, c.word);
                    putF(kBlockFx + 0x14u, c.timer);
                };
                same(env, seed, [&] { Game_UpdateTimedEffect_C02471(gptr<void>(kSelfFx), c.delta); },
                     [&] {
                         placeModel(c.word, c.delta);
                         putF(kBlockFx + 0x14u, c.after);
                         if (c.queued)
                             queueIfFinished();
                     },
                     __LINE__);
                GA2T_CHECK(getF(kBlockFx + 0x14u) == c.after);
                GA2T_CHECK(env.preserved());
            }
        }
    }

    int runW223EffectTests()
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        drawCases223(env, false);
        drawCases223(env, true);
#if GA2_FAMILY_IS(A)
        attachedCases223(env);
#endif
        spriteEffectCases223(env);
        timedEffectCases223(env);
        return 0;
    }
    GA2T_REGISTER(runW223EffectTests);
}
GA2_END_DISC_NS
