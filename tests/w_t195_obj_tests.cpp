// t195 tests: the two sprite constructors, the shot object's constructor and CUnit's constructor and destructor.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kHolder = 0x00601000u, kOwner = 0x00602000u, kSentinel = 0x00603000u,
                           kManager = 0x00640000u, kNodes = 0x00650000u, kMatrix = 0x00660000u, kParams = 0x00661000u,
                           kSnap = 0x01f00000u;
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        void words(uint32_t at, std::initializer_list<uint32_t> list)
        {
            for (const uint32_t w : list)
            {
                put32(at, w);
                at += 4u;
            }
        }
        // handle tables with free slots, the default heap, and the scene's draw list
        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            words(kPool + 4u, {kSlots, kSlots + 0x10u});
            words(kPool + 0x14u, {kTags, kTags + 0x10u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }
        // the record the scene's list got last
        uint32_t listed() { return get32(get32(kSentinel + 4u) + 8u); }
        bool identityAt(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                if (get32(at + 4u * i) != (i % 5u == 0u ? 0x3f800000u : 0u))
                    return false;
            return true;
        }
        void clean(Env &env)
        {
            clearArena();
            stubs().reset();
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kUpdate = 0x001c0af8u, kRelease = 0x001bf730u, kDraw = 0x001c0ba8u, kFreeHead = 0x814u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kUpdate = 0x001c5120u, kRelease = 0x001c31b8u, kDraw = 0x001c51d0u, kFreeHead = 0xcccu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kUpdate = 0x001c2598u, kRelease = 0x001c11d0u, kDraw = 0x001c2648u, kFreeHead = 0x814u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUpdate = 0x001cc6c0u, kRelease = 0x001ca758u, kDraw = 0x001cc770u, kFreeHead = 0xeb8u;
#else
        constexpr uint32_t kUpdate = 0x001c5cb8u, kRelease = 0x001c3d50u, kDraw = 0x001c5d68u, kFreeHead = 0xcccu;
#endif

        void checkSprite(uint32_t object, uint32_t update, uint32_t release, uint32_t draw)
        {
            GA2T_CHECK(get32(object + 8u) == kData_Vtbl_ModelSpriteBase_t195);
            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_ModelSpriteSecond_t195);
            GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_ModelSpriteThird_t195);
            GA2T_CHECK(get32(object + 0x34u) == 0x82u);
            GA2T_CHECK(get32(object + 0x4cu) == update && get32(object + 0x50u) == release);
            GA2T_CHECK(get32(kData_Word_ObjSerial_t195) == 0x101u);
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(listed() == record);
            const uint32_t want[] = {3u, 0u, 0u, 0u, 1u, 0u, 1u, kData_Vtbl_DrawRecord_t195, draw, object};
            for (uint32_t i = 0; i < 10u; ++i)
                GA2T_CHECK(get32(record + 4u * i) == want[i]);
        }

        // ------------------------------------------------------------------------------------------ C02970
        void slotCases(Env &env)
        {
            for (const uint32_t slot : {0u, 3u})
                for (const int32_t count : {0, 2})
                {
                    clean(env);
                    seedScene();
                    put32(kData_Word_ObjSerial_t195, 0x100u);
                    put32(kData_Ptr_ObjMgr_t195, kManager);
                    put32(kData_Table_ModelSlots_t195 + 32u * slot + 0xcu, static_cast<uint32_t>(count));
                    put32(kManager + kFreeHead, kNodes);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kNodes + 0x100u * i + 0x74u, i == 3u ? 0u : kNodes + 0x100u * (i + 1u));
                    env.prepare();
                    const uint32_t object =
                        Game_NewSlotSprite_C02970(slot, 0x89abcdefu, 1.25f, -3.5f, floatOf(0x7fc00001u)).addr;
                    GA2T_CHECK(env.preserved());
                    checkSprite(object, kUpdate, kRelease, kDraw);
                    const uint32_t part = object + 0x60u;
                    const uint32_t want[] = {kData_Table_ModelSlots_t195 + 32u * slot, kNodes, 0u, 0u, 0u, 0u,
                                             0x3fa00000u, 0xc0600000u, 0x7fc00001u, 0x89abcdefu, 0u};
                    for (uint32_t i = 0; i < 11u; ++i)
                        GA2T_CHECK(get32(part + 4u + 4u * i) == want[i]);
                    // a count of 0 takes the list's head alone without moving the head
                    GA2T_CHECK(get32(kManager + kFreeHead) == (count == 2 ? kNodes + 0x200u : kNodes));
                    GA2T_CHECK(get32(kNodes + (count == 2 ? 0x100u : 0u) + 0x74u) == 0u);
                }
        }

        // ------------------------------------------------------------------------------------------ C02401
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kCloneUpdate = 0x001a4890u, kCloneRelease = 0x001a4eb0u, kCloneDraw = 0x001a4b00u;
        constexpr uint32_t kPools = 0x670u, kIndex = 0x450u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCloneUpdate = 0x001a9e10u, kCloneRelease = 0x001aa440u, kCloneDraw = 0x001aa090u;
        constexpr uint32_t kPools = 0x734u, kIndex = 0x4f0u;
#else
        constexpr uint32_t kCloneUpdate = 0x001a5418u, kCloneRelease = 0x001a5a38u, kCloneDraw = 0x001a5688u;
        constexpr uint32_t kPools = 0x670u, kIndex = 0x450u;
#endif
        void cloneCases(Env &env)
        {
            constexpr uint32_t kDesc = 0x00800000u, kClump = 0x00801000u, kMotion = 0x00808000u, kObjects = 0x00810000u,
                               kAtoms = 0x00820000u;
            for (const uint64_t matrix : {uint64_t{0}, uint64_t{kMatrix}, uint64_t{0x100000000ull} | kMatrix})
            {
                clean(env);
                seedScene();
                put32(kData_Word_ObjSerial_t195, 0x100u);
                put32(kData_Ptr_ObjMgr_t195, kManager);
                put32(kManager + kIndex, 0x2bu);
                put32(kData_Word_2cf7a4, 0x21u);
                put32(kData_Word_2cf78c, 0x31u);
                AxlFixedMemPool_Init(gptr<void>(kManager + kPools), kObjects, 0x800, 0x400);
                AxlFixedMemPool_Init(gptr<void>(kManager + kPools + 0x18u), kAtoms, 0x2000, 0x800);
                put32(kDesc + 0xcu, kClump);
                put32(kDesc + 0x1cu, kMotion);
                put32(kMotion + 0x10u, 0x5f544d41u);
                put32(kMotion + 0x14u, 1u);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kMatrix + 4u * i, 0x3f000000u + i);
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint32_t object = Game_NewCloneSprite_C02401(gptr<void>(kDesc), matrix, 7u, 0x89abcdefu, 1.5f, 2.5f,
                                                                   -4.0f)
                                            .addr;
                GA2T_CHECK(env.preserved());
                checkSprite(object, kCloneUpdate, kCloneRelease, kCloneDraw);
                const uint32_t part = object + 0x60u, clone = get32(part + 4u), first = get32(clone + 4u);
                GA2T_CHECK(clone >= kObjects && clone < kObjects + 0x800u);
                GA2T_CHECK(get32(first) == 7u && get32(first + 4u) == 0x40200000u); // word, b
                GA2T_CHECK(get32(part + 8u) == static_cast<uint32_t>(matrix));
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    const uint32_t id = i % 5u == 0u ? 0x3f800000u : 0u;
                    GA2T_CHECK(get32(clone + 0x10u + 4u * i) == (matrix != 0u ? 0x3f000000u + i : id));
                    GA2T_CHECK(get32(object + 0x70u + 4u * i) == (matrix != 0u ? 0x3f000000u + i : 0u));
                }
                GA2T_CHECK(get32(part + 0xcu) == 0u && get32(part + 0x58u) == 0u);
                GA2T_CHECK(get32(part + 0x50u) == 0x3fc00000u && get32(part + 0x54u) == 0xc0800000u);
                GA2T_CHECK(get32(part + 0x5cu) == 0x89abcdefu && get32(part + 0x60u) == 0x2bu);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------ C01900
        constexpr uint32_t kBlockWords = 14u;
        void seedShot(uint32_t count)
        {
            seedScene();
            std::memset(mem(kObj), 0xc3, 0x300u);
            for (uint32_t i = 0; i < kBlockWords; ++i)
                put32(kParams + 4u * i, 0x1000u + i);
            put32(kParams + 0x18u, count);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x3f000000u + i);
            put32(kData_Word_ShotScale_t195, 0x41234567u);
        }
        void checkShotCommon(uint32_t count)
        {
            GA2T_CHECK(get32(kObj + 8u) == kData_Vtbl_ShotBase_t195);
            GA2T_CHECK(get32(kObj + 0x24u) == kData_Vtbl_ShotSecond_t195);
            GA2T_CHECK(get32(kObj + 0x2cu) == kData_Vtbl_ShotThird_t195);
            GA2T_CHECK(get32(kObj + 0x34u) == 0x83u);
            for (uint32_t i = 0; i < 13u; ++i)
                GA2T_CHECK(get32(kObj + 0x164u + 4u * i) == (i == 6u ? count : 0x1000u + i));
        }
        bool vectorW(uint32_t at)
        {
            return get32(at) == 0u && get32(at + 4u) == 0u && get32(at + 8u) == 0u && get32(at + 12u) == 0x3f800000u;
        }

        void shotCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            struct Case
            {
                uint32_t free, count;
                bool allocates;
            };
            for (const Case &k : {Case{0x180000u, 0u, false}, Case{0x180001u, 2u, true}, Case{0x80000000u, 1u, true},
                                  Case{0x100u, 2u, false}, Case{0x200000u, 0u, false}})
            {
                clean(env);
                seedShot(k.count);
                put32(kData_Word_HeapFree_t195, k.free);
                const uint32_t used = t181test::heapUsed();
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                Game_ConstructShotObject_C01900(gptr<void>(kObj), gptr<const void>(kParams), 0x1234567887654321ull,
                                                0x1111111122222222ull);
                GA2T_CHECK(env.preserved());
                checkShotCommon(k.count);
                const uint32_t matrices = get32(kObj + 0x1f0u), more = get32(kObj + 0x1f4u);
                GA2T_CHECK((matrices != 0u) == k.allocates && (more != 0u) == k.allocates);
                if (!k.allocates)
                    GA2T_CHECK(t181test::heapUsed() == used); // no blocks, no draw record
                for (uint32_t i = 0; i < k.count && k.allocates; ++i)
                    GA2T_CHECK(identityAt(matrices + 0x40u * i));
                GA2T_CHECK(get32(kObj + 0x19cu) == 0x87654321u && get32(kObj + 0x198u) == 0x22222222u);
                GA2T_CHECK(identityAt(kObj + 0x1a0u) && vectorW(kObj + 0x1e0u) && vectorW(kObj + 0x220u));
                for (uint32_t o = 0x1f8u; o <= 0x21cu; o += 4u)
                    GA2T_CHECK(get32(kObj + o) == 0u);
                GA2T_CHECK(get32(kObj + 0x230u) == 0u && get32(kObj + 0x234u) == 0u && get32(kObj + 0x238u) == 0u);
                GA2T_CHECK(get32(kObj + 0x23cu) == 0xc3c3c3c3u);
                if (k.allocates)
                    GA2T_CHECK(listed() == get32(kObj + 0x160u));
                else
                    GA2T_CHECK(get32(kObj + 0x160u) == 0xc3c3c3c3u);
            }
#else
            struct Case
            {
                uint32_t count;
                uint64_t third;
            };
            for (const Case &k : {Case{0u, 0u}, Case{2u, 0u}, Case{1u, 0x100000000ull}, Case{3u, 5u}})
            {
                clean(env);
                seedShot(k.count);
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                Game_ConstructShotObject_C01900(gptr<void>(kObj), gptr<const void>(kParams), kMatrix, k.third);
                GA2T_CHECK(env.preserved());
                checkShotCommon(k.count);
                GA2T_CHECK(get32(kObj + 0x198u) == 0x100du);
                const uint32_t matrices = get32(kObj + 0x200u), more = get32(kObj + 0x204u);
                // a count of 0 gets no block: the constructor then stops before the draw record
                GA2T_CHECK((matrices != 0u) == (k.count != 0u) && (more != 0u) == (k.count != 0u));
                for (uint32_t i = 0; i < k.count; ++i)
                    GA2T_CHECK(identityAt(matrices + 0x40u * i));
                GA2T_CHECK(get32(kObj + 0x1a0u) == kMatrix);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kObj + 0x1b0u + 4u * i) == 0x3f000000u + i);
                // +0x1f0 then gets +0x1e0, the last row of that copy
                for (uint32_t i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(kObj + 0x1f0u + 4u * i) == 0x3f00000cu + i);
                GA2T_CHECK(get32(kObj + 0x19cu) == static_cast<uint32_t>(k.third));
                for (uint32_t o = 0x208u; o <= 0x224u; o += 4u)
                    GA2T_CHECK(get32(kObj + o) == 0u);
                GA2T_CHECK(get32(kObj + 0x228u) == 0x3f800000u && get32(kObj + 0x22cu) == 0u && vectorW(kObj + 0x230u));
                const uint32_t tail[] = {0u, 0u, 0x41234567u, 0u, 0x3e4cccccu};
                for (uint32_t i = 0; i < 5u; ++i)
                    GA2T_CHECK(get32(kObj + 0x240u + 4u * i) == tail[i]);
                GA2T_CHECK(get32(kObj + 0x254u) == (k.third != 0u ? 0x3fc00000u : 0x40000000u));
                GA2T_CHECK(get32(kObj + 0x258u) == 0u && get32(kObj + 0x25cu) == 0u && get32(kObj + 0x260u) == 1u);
                GA2T_CHECK(get32(kObj + 0x264u) == 0u && get32(kObj + 0x268u) == 1u);
                if (k.count != 0u)
                    GA2T_CHECK(listed() == get32(kObj + 0x160u));
                else
                    GA2T_CHECK(get32(kObj + 0x160u) == 0xc3c3c3c3u);
            }
#endif
        }

        // ------------------------------------------------------------------------------------------ C01915, C01916
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kAnimFirst = 0x974u, kAnimCount = 13u, kVectorA = 0x3c0u, kVectorB = 0x3d8u, kBlock0 = 0xb24u,
                           kBlock1 = 0xb28u, kUnitSize = 0xb50u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kAnimFirst = 0x86cu, kAnimCount = 13u, kVectorA = 0x390u, kVectorB = 0x3a8u, kBlock0 = 0xa1cu,
                           kBlock1 = 0xa20u, kUnitSize = 0xa50u;
#else
        constexpr uint32_t kAnimFirst = 0x7f4u, kAnimCount = 10u, kVectorA = 0x33cu, kVectorB = 0x354u, kBlock0 = 0x938u,
                           kBlock1 = 0x93cu, kUnitSize = 0x970u;
#endif
        constexpr uint32_t kStrideB = GA2_FAMILY_IS(A) ? 0x14u : 0x18u;
        constexpr uint32_t anim(uint32_t i) { return kAnimFirst + 0x24u * i + (i == kAnimCount - 1u ? 8u : 0u); }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // the listing's stores, between the calls
        void unitModel(uint32_t self)
        {
            const auto w = [self](uint32_t off, uint32_t v) { put32(self + off, v); };
            const auto zero = [&w](std::initializer_list<uint32_t> list) {
                for (const uint32_t off : list)
                    w(off, 0u);
            };
            const auto identity = [&w](uint32_t off) {
                for (uint32_t i = 0; i < 16u; ++i)
                    w(off + 4u * i, i % 5u == 0u ? 0x3f800000u : 0u);
            };
            const auto vf0 = [&w](uint32_t off) {
                for (uint32_t i = 0; i < 4u; ++i)
                    w(off + 4u * i, i == 3u ? 0x3f800000u : 0u);
            };
            (void)Common_ConstructObjBase_C01461(gptr<void>(self), 0x81u, 0u, 0u);
            w(8u, kData_Vtbl_UnitBase_t195);
            w(0x2cu, kData_Vtbl_UnitThird_t195);
            zero({kVectorA + 0xcu, kVectorB + 0xcu, kVectorA + 4u, kVectorA + 8u, kVectorB + 4u, kVectorB + 8u});
            w(0x24u, kData_Vtbl_UnitSecond_t195);
#if GA2_DISC_IS(EIGOU_1)
            CLODModel_CLODModel(gptr<void>(self + 0x768u));
            Game_ConstructLodModelList_C02328(gptr<void>(self + 0x790u));
            zero({0x950u, 0x958u, 0x95cu});
#else
            CLODModel_CLODModel(gptr<void>(self + 0x688u));
            Game_ConstructLodModelList_C02328(gptr<void>(self + 0x6b0u));
#endif
            for (uint32_t i = 0; i < 13u; ++i)
                CHGObjAnime_CHGObjAnime(gptr<void>(self + anim(i)));
            w(0x48u, 2u);
            w(0x168u, 0xffffffffu);
            w(0x16cu, 0xffffffffu);
            w(0x170u, 0xffffffffu);
            w(0x180u, 1u);
            vf0(0x190u);
            vf0(0x1a0u);
#if GA2_DISC_IS(EIGOU_1)
            w(0x760u, 0xffffffffu);
            w(0x184u, 1u);
            zero({0x164u, 0x174u, 0x178u, 0x17cu, 0x764u, 0x930u, 0x934u});
            identity(0x870u);
            w(0x3e8u, 0x41200000u);
            w(0x964u, 0x3f800000u);
            w(0x968u, 0x40000000u);
            w(0x248u, 1u);
            zero({0x270u, 0x274u, 0x278u, 0x27cu, 0x254u, 0x258u, 0x260u, 0x268u, 0x26cu, 0x280u, 0x284u, 0x288u, 0x28cu,
                  0x200u, 0x204u, 0x214u, 0x218u, 0x220u, 0x224u, 0x22cu, 0x230u, 0x234u, 0x238u, 0x23cu, 0x244u, 0x2b0u,
                  0x35cu, 0x360u, 0x364u, 0x368u});
            w(0x970u, 1u);
            w(0x3f0u, 1u);
            w(0x96cu, 1u);
            zero({0x394u, 0x3ecu, 0x3a4u, 0x3a8u, 0x1d8u, 0x3d0u});
            const uint32_t first = C00061(0x400u).addr;
            w(0x3d4u, 0u);
#else
            w(0x680u, 0xffffffffu);
            w(0x17cu, 1u);
            zero({0x164u, 0x174u, 0x178u, 0x684u, 0x840u, 0x844u});
            identity(0x780u);
            w(0x3b8u, 0x41200000u);
            w(0x85cu, 0x3f800000u);
            w(0x860u, 0x40000000u);
            w(0x228u, 1u);
            w(0x23cu, 1u);
            zero({0x264u, 0x268u, 0x26cu, 0x270u, 0x248u, 0x24cu, 0x254u, 0x25cu, 0x260u, 0x274u, 0x278u, 0x27cu, 0x280u,
                  0x200u, 0x208u, 0x20cu, 0x214u, 0x218u, 0x220u, 0x224u, 0x22cu, 0x230u, 0x238u, 0x2a0u, 0x33cu, 0x340u,
                  0x344u, 0x374u, 0x3bcu});
            w(0x868u, 1u);
            w(0x3c0u, 1u);
            w(0x864u, 1u);
            zero({0x384u, 0x388u, 0x1d8u, 0x3a0u});
            const uint32_t first = C00061(0x400u).addr;
            w(0x3a4u, 0u);
#endif
            w(kBlock0, first);
            w(kBlock1, C00061(0x400u).addr);
#if GA2_DISC_IS(EIGOU_1)
            for (uint32_t off = 0x2fcu; off <= 0x318u; off += 4u)
                w(off, 0u);
            w(0x940u, 0x3fb33333u);
            w(0x944u, 0x42480000u);
            w(0x948u, 0xffffffffu);
            w(0x94cu, Rng_NextGlobal() % 10u);
            w(0x2ccu, 1u);
            w(0x950u, get32(kData_Table_UnitWords_t195));
            zero({0x754u, 0x758u, 0x75cu, 0x20cu, 0x210u, 0x3b4u, 0x3b8u, 0x3bcu});
            w(0x958u, get32(kData_Table_UnitWords_t195));
            w(0x95cu, get32(kData_Table_UnitWords_t195));
            w(0x954u, 0u);
#else
            for (uint32_t off = 0x2e8u; off <= 0x304u; off += 4u)
                w(off, 0u);
            w(0x850u, 0x3fb33333u);
            w(0x854u, 0x42480000u);
            zero({0x674u, 0x678u, 0x67cu});
#endif
            Game_ResetLargeObject_C01917(gptr<void>(self));
        }

        void unitConstructCases(Env &env)
        {
            for (const uint32_t random : {0x12345678u, 0xfffffffdu})
            {
                const auto seed = [&] {
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    seedScene();
                    std::memset(mem(kObj), 0xc3, kUnitSize);
                    put32(kData_AxlBss + 0x1da0u, 4u);
                    put32(kData_AxlBss + 0x1da0u + 4u * 6u, random);
                    words(kData_Table_UnitWords_t195, {0x77770001u, 0x77770002u});
                };
                clean(env);
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                seed();
                CUnit_CUnit(gptr<void>(kObj));
                const std::vector<uint8_t> got(mem(0), mem(0) + kSnap);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get32(kObj + 8u) == kData_Vtbl_UnitBase_t195);
                GA2T_CHECK(get32(kObj + kBlock0) != 0u && get32(kObj + kBlock1) != 0u);
                GA2T_CHECK(get32(kObj + kBlock0) != get32(kObj + kBlock1));
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(get32(kObj + 0x94cu) == random % 10u);
                GA2T_CHECK(get32(kObj + 0x958u) == 0x77770001u && get32(kObj + 0x95cu) == 0x77770001u);
#endif
                clean(env);
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                seed();
                unitModel(kObj);
                size_t i = 0;
                while (i < kSnap && got[i] == mem(0)[i])
                    ++i;
                if (i != kSnap)
                    std::fprintf(stderr, "t195 unit: first difference at %zx: got %02x want %02x\n", i, got[i], mem(0)[i]);
                GA2T_CHECK(i == kSnap);
            }
        }
#endif

        void unitDestroyCases(Env &env)
        {
            for (const uint32_t flags : {0u, 1u, 2u})
                for (const bool filled : {false, true})
                {
                    clean(env);
                    seedScene();
                    const uint32_t empty = t181test::heapUsed();
                    const uint32_t self = t181test::heapTake(kUnitSize);
                    const uint32_t alone = t181test::heapUsed();
                    std::memset(mem(self), 0, kUnitSize);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                    const uint32_t before = t181test::heapUsed();
                    put32(self + kBlock0, t181test::heapTake(0x400u));
                    put32(self + kBlock1, t181test::heapTake(0x400u));
                    uint32_t beginA = 0u, beginB = 0u;
                    if (filled)
                    {
                        beginA = t181test::heapTake(0x40u);
                        beginB = t181test::heapTake(0x80u);
                        const uint32_t element = t181test::heapTake(0x30u);
                        words(beginA, {0u, element, 0u});
                        put32(self + kVectorA + 4u, beginA);
                        put32(self + kVectorA + 8u, beginA + 12u);
                        put32(self + kVectorB + 4u, beginB);
                        put32(self + kVectorB + 8u, beginB + 2u * kStrideB);
                        for (const uint32_t i : {0u, kAnimCount - 1u})
                        {
                            const uint32_t block = t181test::heapTake(0x20u);
                            put32(self + anim(i) + 4u, block);
                            put32(self + anim(i) + 8u, block + 8u);
                        }
                    }
                    env.prepare();
                    CUnit_vfn_1(gptr<void>(self), flags);
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(t181test::heapUsed() == ((flags & 1u) != 0u ? empty : before));
                    if ((flags & 1u) == 0u)
                    {
                        GA2T_CHECK(alone <= before);
                        GA2T_CHECK(get32(self + kVectorA + 8u) == beginA && get32(self + kVectorB + 8u) == beginB);
                        for (uint32_t i = 0; i < kAnimCount; ++i)
                            GA2T_CHECK(get32(self + anim(i) + 0x20u) == kData_Vtbl_CHGObjAnime);
                    }
                    // the vectors' begin pointers, kept at +0 and +4 of the 0x50 byte frame
                    GA2T_CHECK(get32(kStack - 0x50u) == beginA && get32(kStack - 0x4cu) == beginB);
                }
        }
    }

    int runW195Obj()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        slotCases(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        cloneCases(env);
        unitConstructCases(env);
#endif
        shotCases(env);
        unitDestroyCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW195Obj);
}
GA2_END_DISC_NS
