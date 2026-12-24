// t238: the deleting destructors. Each runs as a guest entry on a seeded object and its memory image is compared with the one
// the listing's stores and callees leave (w_t213_support.h). The class table addresses are written out per disc from the
// listings and checked in the object as well.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t195.h"
#include "w_t238_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t238test
{
    namespace
    {
        constexpr uint32_t kHolder = kW + 0x100u, kOwner = kW + 0x200u, kEmpty = kW + 0x300u;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSharp[3] = {0x2d55a0u, 0x2d5618u, 0x2d5600u}, kLucky[3] = {0x2d5630u, 0x2d56a8u, 0x2d5690u},
                           kFriend[3] = {0x2d56c0u, 0x2d5718u, 0x2d5700u}, kTvBase = 0x2d5e78u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSharp[3] = {0x2f1d18u, 0x2f1da0u, 0x2f1d88u}, kLucky[3] = {0x2f1db8u, 0x2f1e40u, 0x2f1e28u},
                           kFriend[3] = {0x2f1e58u, 0x2f1ed0u, 0x2f1eb8u}, kTvBase = 0x2f2690u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSharp[3] = {0x2d70e8u, 0x2d7160u, 0x2d7148u}, kLucky[3] = {0x2d7178u, 0x2d71f0u, 0x2d71d8u},
                           kFriend[3] = {0x2d7208u, 0x2d7260u, 0x2d7248u}, kTvBase = 0x2d79c0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSharp[3] = {0x2fff18u, 0x2fffb0u, 0x2fff98u}, kLucky[3] = {0x2fffc8u, 0x300060u, 0x300048u},
                           kFriend[3] = {0x300078u, 0x300100u, 0x3000e8u}, kTvBase = 0x3008d0u;
#else
        constexpr uint32_t kSharp[3] = {0x2f2dd8u, 0x2f2e60u, 0x2f2e48u}, kLucky[3] = {0x2f2e78u, 0x2f2f00u, 0x2f2ee8u},
                           kFriend[3] = {0x2f2f18u, 0x2f2f90u, 0x2f2f78u}, kTvBase = 0x2f3750u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlock0 = 0xb24u, kUnitBytes = 0xc00u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBlock0 = 0xa1cu, kUnitBytes = 0xb00u;
#else
        constexpr uint32_t kBlock0 = 0x938u, kUnitBytes = 0xb00u;
#endif

        // handle tables with free slots, the heap and an empty draw list: what a unit's destructor walks
        void seedScene()
        {
            begin();
            seedHandles();
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kEmpty);
            put32(kEmpty, kEmpty);
            put32(kEmpty + 4u, kEmpty);
        }

        // a unit on the heap with its two heap blocks
        uint32_t seedUnit()
        {
            seedScene();
            const uint32_t self = t181test::heapTake(kUnitBytes);
            std::memset(mem(self), 0, kUnitBytes);
            (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
            put32(self + kBlock0, t181test::heapTake(0x400u));
            put32(self + kBlock0 + 4u, t181test::heapTake(0x400u));
            return self;
        }

        template <auto Fn, class Base>
        void unitCases(uint32_t entry, const uint32_t (&tables)[3], Base baseDestructor)
        {
            for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu})
            {
                uint32_t self = 0u;
                same([&] { self = seedUnit(); },
                     [&](Env &env) {
                         (void)invoke<Fn>(env, true, entry, gptr<void>(self), flags);
                         // the base destructors put their own tables there, so only the release leaves them readable
                     },
                     [&] {
                         put32(self + 8u, tables[0]);
                         put32(self + 0x24u, tables[1]);
                         put32(self + 0x2cu, tables[2]);
                         baseDestructor(gptr<void>(self));
                         if ((flags & 1u) != 0u)
                             (void)C00060(gptr<void>(self));
                     });
            }
        }

        // AdvMode::CTvEffect: the node goes back to the manager at +0x48 of the object of +0
        void tvCases()
        {
            constexpr uint32_t kOwnerWord = kW + 0x1000u, kManager = kW + 0x1100u;
            for (const uint32_t flags : {0u, 1u, 2u, 0xffffffffu})
                for (const bool node : {true, false})
                {
                    uint32_t self = 0u;
                    same(
                        [&] {
                            seedScene();
                            self = t181test::heapTake(0x40u);
                            std::memset(mem(self), 0, 0x40u);
                            put32(self, kOwnerWord);
                            put32(self + 0x18u, 0x12345678u);
                            put32(self + 0x1cu, node ? t181test::cgNode(1u) : 0u);
                            put32(kOwnerWord + 0x48u, kManager);
                        },
                        [&](Env &env) {
                            (void)invoke<&AdvMode_CTvEffect_vfn_1>(env, true, kAddr_AdvMode_CTvEffect_vfn_1,
                                                                   gptr<void>(self), flags);
                            GA2T_CHECK(t181test::freedCg().size() == (node ? 1u : 0u));
                            if ((flags & 1u) == 0u)
                                GA2T_CHECK(get32(self + 0x18u) == kTvBase);
                        },
                        [&] {
                            Common_ReleaseCgNode_C00549(gptr<void>(kManager),
                                                        gptr<void>(node ? t181test::cgNode(1u) : 0u));
                            put32(self + 0x18u, kTvBase);
                            if ((flags & 1u) != 0u)
                                (void)C00060(gptr<void>(self));
                        });
                }
        }

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPageBase = 0x2fef60u, kNodeOwnerWord = kW + 0x1200u;

        // The two omake pages with their release of the word `word` set and clear.
        template <auto Fn, class Release>
        void pageCases(uint32_t entry, uint32_t word, Release release)
        {
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
                for (const uint32_t loaded : {0u, 1u, 0x80000000u})
                {
                    uint32_t self = 0u;
                    same(
                        [&] {
                            seedScene();
                            self = t181test::heapTake(0xc00u);
                            std::memset(mem(self), 0, 0xc00u);
                            put32(self + 4u, kNodeOwnerWord);
                            put32(self + 0x10u, 0x12345678u);
                            put32(self + word, loaded);
                            if (word == 0xb78u)
                            {
                                put32(self + 0x14u, t181test::cgNode(0u));
                                put32(self + 0x18u, t181test::cgNode(1u));
                            }
                            else
                            {
                                put32(self + 0x14u, t181test::cgNode(0u));
                                put32(self + 0x18u, t181test::cgNode(1u));
                                put32(self + 0x1cu, t181test::cgNode(2u));
                                put32(self + 0x58u, t181test::heapTake(0x40u));
                            }
                        },
                        [&](Env &env) {
                            (void)invoke<Fn>(env, true, entry, gptr<void>(self), flags);
                            const size_t freed = loaded == 0u ? 0u : word == 0xb78u ? 2u : 3u;
                            GA2T_CHECK(t181test::freedCg().size() == freed);
                            if ((flags & 1u) == 0u)
                                GA2T_CHECK(get32(self + 0x10u) == kPageBase);
                        },
                        [&] {
                            if (loaded != 0u)
                                release(gptr<void>(self));
                            put32(self + 0x10u, kPageBase);
                            if ((flags & 1u) != 0u)
                                (void)C00060(gptr<void>(self));
                        });
                }
        }
#endif
    }

    int runW238Destructors()
    {
        const int before = ::ga2test::counters().failures;
        // the classes' own tables are overwritten by the base destructors, so their addresses are checked against the listings
        GA2T_CHECK(kData_Vtbl_OCSharpA_t238 == kSharp[0] && kData_Vtbl_OCSharpB_t238 == kSharp[1] &&
                   kData_Vtbl_OCSharpC_t238 == kSharp[2]);
        GA2T_CHECK(kData_Vtbl_OCLuckyA_t238 == kLucky[0] && kData_Vtbl_OCLuckyB_t238 == kLucky[1] &&
                   kData_Vtbl_OCLuckyC_t238 == kLucky[2]);
        GA2T_CHECK(kData_Vtbl_UnitFriendA_t238 == kFriend[0] && kData_Vtbl_UnitFriendB_t238 == kFriend[1] &&
                   kData_Vtbl_UnitFriendC_t238 == kFriend[2]);
        GA2T_CHECK(kData_Vtbl_AdvEffectBase_t238 == kTvBase);
        unitCases<&CUnitOCSharp_vfn_1>(kAddr_CUnitOCSharp_vfn_1, kSharp,
                                       [](gptr<void> self) { CUnitOldCrest_vfn_1(self, 0u); });
        unitCases<&CUnitOCLucky_vfn_1>(kAddr_CUnitOCLucky_vfn_1, kLucky,
                                       [](gptr<void> self) { CUnitOldCrest_vfn_1(self, 0u); });
        unitCases<&CUnitFriend_vfn_1>(kAddr_CUnitFriend_vfn_1, kFriend,
                                      [](gptr<void> self) { CUnit_vfn_1(self, 0u); });
        tvCases();
#if GA2_DISC_IS(EIGOU_1)
        pageCases<&COmakeChapterSelectPage_vfn_1>(kAddr_COmakeChapterSelectPage_vfn_1, 0xb78u,
                                                  [](gptr<void> self) { Game_ReleaseOmakeSceneNodes_C01106(self); });
        pageCases<&COmakeSoundTest_vfn_1>(kAddr_COmakeSoundTest_vfn_1, 0x5cu,
                                          [](gptr<void> self) { Game_ReleaseSoundTest_C01204(self); });
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW238Destructors);
}
GA2_END_DISC_NS
