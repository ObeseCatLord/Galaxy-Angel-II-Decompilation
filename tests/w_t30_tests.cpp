// Art-free synthetic-memory checks for the t30 native bodies. Expected words, addresses and branch outcomes are taken
// independently from each dossier's instruction listings, including the JR delay-slot loads and disc variants.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t30.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kSrc = 0x00810000u;
        constexpr uint32_t kOut = 0x00820000u;
        constexpr uint32_t kRec = 0x00830000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void Wf(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        float Rf(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }

        uint32_t gamePtrAddr()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002e8fbcu;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x002ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002f7070u;
#else
            return 0x002ea06cu;
#endif
        }

        void testSmallInitializersAndFlags()
        {
            installArena();
            W32(kObj + 4u, 0xaaaaaaaa); W32(kObj + 8u, 0xaaaaaaaa); W32(kObj + 0xcu, 0xaaaaaaaa);
            W32(kObj + 0x10u, 0xaaaaaaaa);
            Game_InitSceneAngelSelect(gptr<void>(kObj));
            GA2T_CHECK(kData_SceneAngelSelectVtable_t30 == R32(kObj + 4u));
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(R32(kObj + 4u) == 0x002d4978u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(R32(kObj + 4u) == 0x002f0fc8u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(R32(kObj + 4u) == 0x002d6478u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 4u) == 0x002ff158u);
#else
            GA2T_CHECK(R32(kObj + 4u) == 0x002f2088u);
#endif
            GA2T_CHECK(R32(kObj + 8u) == 0 && R32(kObj + 0xcu) == 0 && R32(kObj + 0x10u) == 0);
            Game_InitSceneState4(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x6cu) == 4 && R32(kObj + 0x7cu) == 1);
            Game_InitSceneState5(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x6cu) == 5 && R32(kObj + 0x7cu) == 1);
            W32(kObj + 0x48u, 0x12345678u);
            Game_SetFlag100(gptr<void>(kObj), INT64_C(0x100000000));
            GA2T_CHECK(R32(kObj + 0x48u) == 0x12345778u);
            Game_SetFlag100(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x48u) == 0x12345678u);
#if GA2_DISC_IS(ZETTAI)
            Game_InitSceneTitle(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 4u) == 0x002d4398u && R32(kObj + 8u) == 1 && R32(kObj + 0xcu) == 0);
            GA2T_CHECK(R32(kObj + 0x10u) == 0 && R32(kObj + 0x14u) == 0 && R32(kObj + 0x18u) == 0);
#endif
        }

        void testGlobalReturnAndSceneStates()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t a = 0x002bcf34u, b = 0x002bcf38u, c = 0x002bcf30u, ret = 0x002ccfccu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t a = 0x002d9438u, b = 0x002d943cu, c = 0x002d9434u, ret = 0x002e9554u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t a = 0x002bea34u, b = 0x002bea38u, c = 0x002bea30u, ret = 0x002ceaecu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t a = 0x002e74d4u, b = 0x002e74d8u, c = 0x002e74d0u, ret = 0x002f7604u;
#else
            constexpr uint32_t a = 0x002da4e0u, b = 0x002da4e4u, c = 0x002da4dcu, ret = 0x002ea604u;
#endif
            W32(a, 0xa1b2c3d4u); W32(b, 0x11223344u); W32(c, 0xfedcba98u); W32(ret, 0x98765432u);
            GA2T_CHECK(kData_GameObjPtr_2cca6c_t30 == gamePtrAddr());
            GA2T_CHECK(kData_PostEffectGlobalFirst_t30 == a && kData_PostEffectGlobalSecond_t30 == b && kData_PostEffectGlobalReturn_t30 == c);
            GA2T_CHECK(kData_SceneSaveLoadGlobalWord_t30 == ret);
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_CgOutputGlobalPtr_t30 == 0x002b6640u && kData_ParticleManagerPtr_t30 == 0x002b68e0u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_CgOutputGlobalPtr_t30 == 0x002d2b40u && kData_ParticleManagerPtr_t30 == 0x002d2de0u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_CgOutputGlobalPtr_t30 == 0x002b8140u && kData_ParticleManagerPtr_t30 == 0x002b83e0u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_CgOutputGlobalPtr_t30 == 0x002e0bc0u && kData_ParticleManagerPtr_t30 == 0x002e0e60u);
#else
            GA2T_CHECK(kData_CgOutputGlobalPtr_t30 == 0x002d3bc0u && kData_ParticleManagerPtr_t30 == 0x002d3e60u);
#endif
            GA2T_CHECK(Game_CopyPostEffectGlobals(gptr<void>(kObj), gptr<void>(kObj + 4u)) == 0xfedcba98u);
            GA2T_CHECK(R32(kObj) == 0xa1b2c3d4u && R32(kObj + 4u) == 0x11223344u);
            GA2T_CHECK(Game_GetSceneSaveLoadGlobalWord() == 0x98765432u);
            Game_InitSceneMovie(gptr<void>(kObj));
            GA2T_CHECK(kData_SceneMovieVtable_t30 == R32(kObj + 4u));
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(R32(kObj + 4u) == 0x002d4a98u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(R32(kObj + 4u) == 0x002f10e8u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(R32(kObj + 4u) == 0x002d6598u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 4u) == 0x002ff278u);
#else
            GA2T_CHECK(R32(kObj + 4u) == 0x002f21a8u);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            Game_InitSceneDiscChange(gptr<void>(kObj));
#if GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(R32(kObj + 0x44u) == 0xffffffffu && R32(kObj + 4u) == 0x002d66b8u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(R32(kObj + 0x5cu) == 0xffffffffu && R32(kObj + 4u) == 0x002f1208u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 0x5cu) == 0xffffffffu && R32(kObj + 4u) == 0x002ff398u);
#else
            GA2T_CHECK(R32(kObj + 0x5cu) == 0xffffffffu && R32(kObj + 4u) == 0x002f22c8u);
#endif
#endif
        }

        void testSceneStateGlobals()
        {
            installArena();
            const uint32_t global = gamePtrAddr(), manager = 0x00840000u, object = 0x00850000u;
            W32(global, manager);
            GA2T_CHECK(kData_GameObjPtr_2cca6c_t30 == global);
#if GA2_DISC_IS(EIGOU_1)
            W32(manager + 0xc6cu, object);
#else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            W32(manager + 0x660u, object);
#else
            W32(manager + 0xb00u, object);
#endif
#endif
            GA2T_CHECK(Game_SetModelColState184() == 0u && R32(object + 0x184u) == 1u);
            GA2T_CHECK(Game_SetModelColState188() == 0u && R32(object + 0x188u) == 1u);
            constexpr uint32_t state = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x6f4u : 0xb98u;
            W32(manager + state, 0u);
            W32(object + state, 0x57ad21e4u);
            GA2T_CHECK(Game_SetModelColState6F4() == 0u && R32(manager + state) == 1u);
            GA2T_CHECK(R32(object + state) == 0x57ad21e4u);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            W32(manager + (GA2_DISC_IS(EIGOU_1) ? 0xeccu : 0xce0u), object);
            GA2T_CHECK(Game_ResetModelColResCache() == 0u);
            GA2T_CHECK(R32(object + 0x178u) == 2u && R32(object + 0x180u) == 0u && R32(object + 0x174u) == 0u && R32(object + 0x17cu) == 0u);
#endif
        }

        void testStreamSeekers()
        {
            installArena();
            const uint32_t manager = 0x00840000u, stream = 0x00850000u, table = 0x00860000u;
            W32(gamePtrAddr(), manager);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t sceneByteOffset = 0x164u;
            W8(manager + 0x164u, 5u);
#else
            constexpr uint32_t sceneByteOffset = 0x168u;
            W8(manager + 0x168u, 5u);
#endif
            W32(kObj, stream); W32(stream + 4u, 0x100u); W32(stream + 8u, table); W32(stream + 0x10u, 0xdeadbeefu);
            W8(table + 2u, 5u); W32(table + 4u, 0x20u);
            GA2T_CHECK(Game_SeekIfSceneTableByteMatches(gptr<void>(kObj)) == 0u);
            GA2T_CHECK(R32(stream + 8u) == 0x120u && R32(stream + 0x10u) == 0u);
            W32(stream + 8u, table); W8(manager + sceneByteOffset, 6u);
            GA2T_CHECK(Game_SeekIfSceneTableByteMatches(gptr<void>(kObj)) == 0u);
            GA2T_CHECK(R32(stream + 8u) == table);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            W32(stream + 8u, table); W32(manager + (GA2_DISC_IS(EIGOU_1) ? 0x600u : 0x558u), 0u);
            GA2T_CHECK(Game_SeekStreamIfReady(gptr<uint32_t>(kObj)) == 0u && R32(stream + 8u) == table);
            W32(manager + (GA2_DISC_IS(EIGOU_1) ? 0x600u : 0x558u), 1u);
            GA2T_CHECK(Game_SeekStreamIfReady(gptr<uint32_t>(kObj)) == 0u);
            GA2T_CHECK(R32(stream + 8u) == 0x120u && R32(stream + 0x10u) == 0u);
#endif
        }

        void testTableFloatSetup()
        {
            installArena();
            const uint32_t game = 0x00840000u, inner = 0x00850000u, table = 0x00860000u;
            const uint32_t outManager = 0x00870000u, outSub = 0x00880000u, output = 0x00890000u;
            W32(kData_GameObjPtr_2cca6c_t30, game);
            constexpr bool early = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
            constexpr uint32_t index = early ? 0x544u : GA2_DISC_IS(EIGOU_1) ? 0x5fcu : 0x554u;
            constexpr uint32_t base = early ? 0x174u : 0x178u;
            W32(game + index, 2u);
            W32(game + base + 8, kRec);
            W32(game + base - 4, 0u);
            W32(kObj, inner); W32(inner + 8u, table); W8(table + 2u, 0xffu); Wf(table + 4u, 3.25f);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t readyOff = 0x3ecu, recordOff = 0x190u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t readyOff = 0x3bcu, recordOff = 0x190u;
#else
            constexpr uint32_t readyOff = 0x364u, recordOff = 0x180u;
#endif
            W32(kRec + readyOff, 1u); Wf(kRec + recordOff, 0.5f); Wf(kRec + recordOff + 8u, 2.5f);
            W32(kData_CgOutputGlobalPtr_t30, outManager); W32(outManager + 0xcu, outSub); W32(outSub, output);
            W32(output, 0xdeadbeefu); W32(output + 4u, 0xdeadbeefu); W32(output + 8u, 0xdeadbeefu);
            GA2T_CHECK(Game_ApplySceneTableFloats(gptr<void>(kObj)) == 0u);
            const float scale = ::ga2::floatFromBits(0x3a83126eu);
            GA2T_CHECK(Rf(output) == (0.5f * scale) && Rf(output + 4u) == 3.25f &&
                       Rf(output + 8u) == (2.5f * scale));
            W8(table + 2u, 1u);
            W32(game + base + 4, 0u);
            W32(output, 0xdeadbeefu);
            GA2T_CHECK(Game_ApplySceneTableFloats(gptr<void>(kObj)) == 0u && R32(output) == 0xdeadbeefu);
            W32(game + base + 4, kRec);
            GA2T_CHECK(Game_ApplySceneTableFloats(gptr<void>(kObj)) == 0u && Rf(output + 4) == 3.25f &&
                       Rf(output) == 0.5f * scale);
            W32(kRec + readyOff, 0u); W32(output, 0xdeadbeefu);
            GA2T_CHECK(Game_ApplySceneTableFloats(gptr<void>(kObj)) == 0u && R32(output) == 0xdeadbeefu);
        }

        void testVisibleAndSlotCleanup()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t manager = 0x00840000u, object = 0x00850000u;
            W32(gamePtrAddr(), manager); W32(manager + (GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u), 0x00860000u);
            W32(kObj + 0x160u, object); W32(kObj + 0x16cu, 7u); W32(object + 8u, 0u);
            W32(object + 0x10u, 0x20000000u);
            GA2T_CHECK(Game_SetCgVisibleIfModeMatches(gptr<void>(kObj), INT64_C(0x100000007), 0) == 7u);
            GA2T_CHECK(Game_SetCgVisibleIfModeMatches(gptr<void>(kObj), 8, INT64_C(0x100000000)) == 1u);
            GA2T_CHECK((R32(object + 0x10u) & 0x20000000u) == 0u);
#endif
            W32(kData_ParticleManagerPtr_t30, 0x00870000u);
            for (uint32_t i = 0; i < 4u; ++i) W32(kObj + 0x5cu + i * 0xa0u, 0u);
            Game_ClearActiveParticleSlots(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x5cu) == 0u && R32(kObj + 0x23cu) == 0u);
        }

        void testByteFlags()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            Game_SetSceneByteFlagByIndex(gptr<void>(kObj), 7, 1);
            GA2T_CHECK(R8(kObj + 0x9344u + 21u) == 0x10u);
            W8(kObj + 0x9344u + 21u, 0x10u);
            Game_SetSceneByteFlagByIndex(gptr<void>(kObj), 7, 0);
            GA2T_CHECK(R8(kObj + 0x9344u + 21u) == 0u);
            W8(kObj + 0x9344u + 21u, 0u);
            Game_SetSceneByteFlagByIndex(gptr<void>(kObj), INT64_C(-4294967289), 1);
            GA2T_CHECK(R8(kObj + 0x9344u + 21u) == 0x10u);
            Game_SetSceneByteFlagByIndex(gptr<void>(kObj), -1, 1);
            GA2T_CHECK(R8(kObj + 0x9344u - 3u) == 0u);
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t base = 0x8554u;
            constexpr uint32_t firstIndex = 8u, lastIndex = 13u;
#else
            constexpr uint32_t base = 0x89e4u;
            constexpr uint32_t firstIndex = 6u, lastIndex = 11u;
#endif
            W8(kObj + base, 0x23u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), 0, INT64_C(0x100000000));
            GA2T_CHECK(R8(kObj + base) == 0x33u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), 0, 0);
            GA2T_CHECK(R8(kObj + base) == 0x23u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), 51, 1);
            GA2T_CHECK(R8(kObj + base + firstIndex * 3u) == 0x10u);
            W8(kObj + base + lastIndex * 3u, 0x10u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), 56, 0);
            GA2T_CHECK(R8(kObj + base + lastIndex * 3u) == 0u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), 57, 1);
            GA2T_CHECK(R8(kObj + base + (lastIndex + 1u) * 3u) == 0u);
            W8(kObj + base + firstIndex * 3u, 0u);
            Game_SetSceneByteFlagForSlot(gptr<void>(kObj), INT64_C(0x100000033), 1);
            GA2T_CHECK(R8(kObj + base + firstIndex * 3u) == 0x10u);
#endif
        }

        void testRandomAndColor()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr auto rng = kData_RngState_7fd890;
            W32(rng, 0); W32(rng + 8, 42); W32(rng + 12, 35);
            W32(kObj, 7u); W32(kObj + 4u, 7u); W32(kOut, 0xdeadbeefu);
            auto pick = [](uint64_t mode) {
                return Game_SetRandomSlotInRange(0, 0, 0, mode, gptr<const int32_t>(kObj), gptr<int32_t>(kOut));
            };
            GA2T_CHECK(pick(2) == 0 && R32(kOut) == 7 && R32(rng) == 0);
            GA2T_CHECK(pick(0x100000002ull) == 0 && R32(kOut) == 21 && R32(rng) == 1);
            W32(kObj, 8); W32(kObj + 4, 3);
            GA2T_CHECK(pick(2) == 0 && R32(kOut) == 8 && R32(rng) == 2);
#endif
            W32(kObj, 0x00860000u); W32(kObj + 4u, 0x00870000u);
            W32(kObj + 8u, 0u); Wf(kObj + 0xcu, 0.0f);
            W32(0x00870008u, 0u); W32(0x00870038u, 0x55aa55aau);
            Game_SetCgColorAndScale(gptr<void>(kObj), 0x11223344u, 0x80000001u, 0.5f);
            GA2T_CHECK(Rf(kObj + 0xcu) == 0.5f && R32(kObj + 8u) == 2u);
            GA2T_CHECK(R32(0x00870038u) == 0x11443322u);
        }

        void testMergeWords()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(kObj), gptr<const uint32_t>(kSrc));
            W32(kObj + 4u, 1u); W32(kSrc + 4u, 2u);
#if GA2_DISC_IS(EIGOU_1)
            W32(kObj + 0x1540u, 7u); W32(kSrc + 0x1540u, 9u);
            W32(kObj + 0x1834u, 9u); W32(kSrc + 0x1834u, 7u);
#else
            W32(kObj + 0x11f0u + 0x10u, 7u); W32(kSrc + 0x11f0u + 0x10u, 9u);
            W32(kObj + 0x14fcu, 9u); W32(kSrc + 0x14fcu, 7u);
#endif
            Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(kObj), gptr<const uint32_t>(kSrc));
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 4u) == 3u && R32(kObj + 0x1540u) == 9u && R32(kObj + 0x1834u) == 7u);
#else
            GA2T_CHECK(R32(kObj + 4u) == 3u && R32(kObj + 0x1200u) == 9u && R32(kObj + 0x14fcu) == 7u);
#endif
#else
            Game_MergeSceneRecordFlags(gptr<uint32_t>(kObj), gptr<const uint32_t>(kSrc));
            W32(kObj + 4u, 1u); W32(kSrc + 4u, 2u);
            W32(kObj + 0x34u, 9u); W32(kSrc + 0x34u, 11u);
            Game_MergeSceneRecordFlags(gptr<uint32_t>(kObj), gptr<const uint32_t>(kSrc));
            GA2T_CHECK(R32(kObj + 4u) == 3u && R32(kObj + 0x34u) == 11u);
#endif
        }
    }

    int runWt30Game()
    {
        const int before = counters().failures;
        testSmallInitializersAndFlags();
        testGlobalReturnAndSceneStates();
        testSceneStateGlobals();
        testStreamSeekers();
        testTableFloatSetup();
        testVisibleAndSlotCleanup();
        testByteFlags();
        testRandomAndColor();
        testMergeWords();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt30Game);
} // namespace tests
GA2_END_DISC_NS
