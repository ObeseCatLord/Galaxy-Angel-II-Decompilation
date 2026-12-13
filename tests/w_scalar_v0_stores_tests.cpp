// Synthetic coverage for the scalar store-order leaves; each expectation follows raw words, not a captured snapshot.
#include "ga2gen.h"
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
        constexpr uint32_t kObject = 0x00100000u;
        constexpr uint32_t kPattern = 0xa5c39e71u;
        uint8_t R8(uint32_t a) { return mem(a)[0]; }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void Fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kConfigVtable = 0x002d4528u;
        constexpr uint32_t kGameOverVtable = 0x002d49c0u;
        constexpr uint32_t kOmakeVtable = 0x002d4738u;
        [[maybe_unused]] constexpr uint32_t kTutorialVtable = 0u;
        constexpr uint32_t kInitOneOff = 0x238u, kInitTwoOff = 0x234u;
        constexpr uint32_t kClearOff = 0x9b4u, kSetOff = 0x9b0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kConfigVtable = 0x002f0b78u;
        constexpr uint32_t kGameOverVtable = 0x002f1010u;
        constexpr uint32_t kOmakeVtable = 0x002f0d88u;
        [[maybe_unused]] constexpr uint32_t kTutorialVtable = 0x002f1250u;
        constexpr uint32_t kInitOneOff = 0x264u, kInitTwoOff = 0x244u;
        constexpr uint32_t kClearOff = 0xaa4u, kSetOff = 0xaa0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kConfigVtable = 0x002d6028u;
        constexpr uint32_t kGameOverVtable = 0x002d64c0u;
        constexpr uint32_t kOmakeVtable = 0x002d6238u;
        [[maybe_unused]] constexpr uint32_t kTutorialVtable = 0u;
        constexpr uint32_t kInitOneOff = 0x238u, kInitTwoOff = 0x234u;
        constexpr uint32_t kClearOff = 0x9b4u, kSetOff = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kConfigVtable = 0x002fec78u;
        constexpr uint32_t kGameOverVtable = 0x002ff1a0u;
        [[maybe_unused]] constexpr uint32_t kOmakeVtable = 0u;
        [[maybe_unused]] constexpr uint32_t kTutorialVtable = 0u;
        constexpr uint32_t kInitOneOff = 0x264u, kInitTwoOff = 0x244u;
        constexpr uint32_t kClearOff = 0xba4u, kSetOff = 0xba0u;
#else
        constexpr uint32_t kConfigVtable = 0x002f1c38u;
        constexpr uint32_t kGameOverVtable = 0x002f20d0u;
        constexpr uint32_t kOmakeVtable = 0x002f1e48u;
        constexpr uint32_t kTutorialVtable = 0x002f2310u;
        constexpr uint32_t kInitOneOff = 0x264u, kInitTwoOff = 0x244u;
        constexpr uint32_t kClearOff = 0xaa4u, kSetOff = 0xaa0u;
#endif
    }

    int runWScalarV0Stores()
    {
        installArena();

        Fill(kObject, 0x300u, 0xa5u);
        Common_ClearWords_8_0_4_C00271(gptr<void>(kObject));
        GA2T_CHECK(R32(kObject + 8u) == 0 && R32(kObject) == 0 && R32(kObject + 4u) == 0);
        GA2T_CHECK(R32(kObject + 12u) == 0xa5a5a5a5u);

        Fill(kObject, 0x40u, 0xa5u);
        GA2T_CHECK(Game_InitSceneConfig_C01091(gptr<void>(kObject)) == kConfigVtable);
        GA2T_CHECK(R32(kObject + 0x10u) == 0 && R32(kObject + 0x0cu) == 0);
        GA2T_CHECK(R32(kObject + 4u) == kConfigVtable && R32(kObject + 8u) == 0xa5a5a5a5u);

#if GA2_DISC_IS(EIGOU_1)
        Game_StoreThreeWords_C01224(gptr<void>(kObject), 0x11112222u, 0x33334444u, 0x55556666u);
        GA2T_CHECK(R32(kObject + 0x24u) == 0x55556666u && R32(kObject + 0x1cu) == 0x11112222u && R32(kObject + 0x20u) == 0x33334444u);
#else
        Game_StoreThreeWords_C01224(gptr<void>(kObject), 0x11112222u, 0x33334444u, 0x55556666u);
        GA2T_CHECK(R32(kObject + 0x20u) == 0x55556666u && R32(kObject + 0x18u) == 0x11112222u && R32(kObject + 0x1cu) == 0x33334444u);
#endif

        Fill(kObject, 0x30u, 0xa5u);
        GA2T_CHECK(Game_InitSceneGameOver_C01311(gptr<void>(kObject)) == kGameOverVtable);
        GA2T_CHECK(R32(kObject + 0x0cu) == 0 && R32(kObject + 8u) == 0);
        GA2T_CHECK(R32(kObject + 4u) == kGameOverVtable && R32(kObject + 0x10u) == 0xa5a5a5a5u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        Fill(kObject, 0x20u, 0xa5u);
        GA2T_CHECK(Game_InitByteFields_C01566(gptr<void>(kObject)) == 1);
        GA2T_CHECK(R8(kObject + 0x0au) == 0 && R8(kObject + 9u) == 1 && R8(kObject) == 0 && R8(kObject + 1u) == 1 && R8(kObject + 8u) == 0);
        GA2T_CHECK(R8(kObject + 7u) == 0xa5 && R8(kObject + 0x0bu) == 0xa5);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        W32(kObject + 0x164u, kPattern);
#if GA2_DISC_IS(EIGOU_1)
        W32(kObject + 0xbb0u, kPattern); W32(kObject + 0xbb4u, kPattern);
#else
        W32(kObject + 0xaa4u, kPattern); W32(kObject + 0xaa8u, kPattern);
#endif
        Game_ClearThreeWords_C01756(gptr<void>(kObject));
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(R32(kObject + 0x164u) == 0 && R32(kObject + 0xbb0u) == 0 && R32(kObject + 0xbb4u) == 0);
#else
        GA2T_CHECK(R32(kObject + 0x164u) == 0 && R32(kObject + 0xaa4u) == 0 && R32(kObject + 0xaa8u) == 0);
#endif
#endif

        W32(kObject + 0x184u, kPattern); W32(kObject + 0x164u, kPattern);
        Game_ClearWords184And164_C01832(gptr<void>(kObject));
        GA2T_CHECK(R32(kObject + 0x184u) == 0 && R32(kObject + 0x164u) == 0);

        W32(kObject + kInitOneOff, kPattern); W32(kObject + kInitTwoOff, kPattern);
        GA2T_CHECK(Game_SetTwoWordsOne_C01910(gptr<void>(kObject)) == 1);
        GA2T_CHECK(R32(kObject + kInitOneOff) == 1 && R32(kObject + kInitTwoOff) == 1);

        W32(kObject + kClearOff, kPattern); W32(kObject + kSetOff, kPattern);
        GA2T_CHECK(Game_ClearAndSetWords_C02108(gptr<void>(kObject)) == 1);
        GA2T_CHECK(R32(kObject + kClearOff) == 0 && R32(kObject + kSetOff) == 1);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        W32(kObject + 0x16b4u, kPattern); W32(kObject + 0x16a8u, kPattern);
        Game_StoreAndClearWords_C03198(gptr<void>(kObject), 0xdeadbeefu);
        GA2T_CHECK(R32(kObject + 0x16b4u) == 0xdeadbeefu && R32(kObject + 0x16a8u) == 0);
#endif

        constexpr int32_t oldWord = static_cast<int32_t>(0x80000001u);
        W32(kObject + 4u, static_cast<uint32_t>(oldWord));
        GA2T_CHECK(Game_SetWordBit2_C03952(gptr<void>(kObject)) == static_cast<int32_t>(0x80000005u));
        GA2T_CHECK(R32(kObject + 4u) == 0x80000005u);
        W32(kObject + 4u, static_cast<uint32_t>(oldWord));
        GA2T_CHECK(Game_SetWordBit8_C03953(gptr<void>(kObject)) == static_cast<int32_t>(0x80000101u));
        GA2T_CHECK(R32(kObject + 4u) == 0x80000101u);

        // Wrapped base verifies MIPS 32-bit effective-address arithmetic in the native stores.
        const gptr<void> wrapped(0xfffffff0u);
        W32(0x30u, kPattern); W32(0x2cu, kPattern);
        Unknown_StoreTwoWords_C04527(wrapped, 0x11223344u, 0x55667788u);
        GA2T_CHECK(R32(0x30u) == 0x55667788u && R32(0x2cu) == 0x11223344u);

        W32(0x40u, 0x80000011u);
        GA2T_CHECK(Unknown_StoreWord50ReturnOld_C05102(wrapped, 0xabcdef12u) == static_cast<int32_t>(0x80000011u));
        GA2T_CHECK(R32(0x40u) == 0xabcdef12u);

        Fill(kObject, 0x20u, 0xa5u);
        CConfigWinBase_vfn_2(gptr<void>(kObject));
        GA2T_CHECK(R32(kObject + 0x14u) == 0 && R32(kObject + 8u) == 0 && R32(kObject + 0x0cu) == 0);
        GA2T_CHECK(R32(kObject + 0x10u) == 0xa5a5a5a5u);

#if !GA2_DISC_IS(EIGOU_1)
        Fill(kObject, 0x30u, 0xa5u);
        GA2T_CHECK(Game_InitSceneOmake_C06760(gptr<void>(kObject)) == kOmakeVtable);
        GA2T_CHECK(R32(kObject + 0x0cu) == 0 && R32(kObject + 8u) == 0 && R32(kObject + 4u) == kOmakeVtable);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        W32(kObject + 0xab4u, kPattern);
        GA2T_CHECK(Game_SetWordAB4ToOne_C06868(gptr<void>(kObject)) == 1 && R32(kObject + 0xab4u) == 1);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Fill(kObject, 0x40u, 0xa5u);
        Game_ClearHalfAndThreeWords_C07192(gptr<void>(kObject));
        GA2T_CHECK(R16(kObject + 0x36u) == 0 && R32(kObject) == 0 && R32(kObject + 4u) == 0 && R32(kObject + 8u) == 0);
        GA2T_CHECK(R16(kObject + 0x34u) == 0 && R8(kObject + 0x32u) == 0xa5 && R8(kObject + 0x38u) == 0xa5);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        Fill(kObject, 0x20u, 0xa5u);
        GA2T_CHECK(Game_InitSceneTutorial_C07290(gptr<void>(kObject)) == kTutorialVtable);
        GA2T_CHECK(R32(kObject + 0x0cu) == 0 && R32(kObject + 8u) == 0 && R32(kObject + 4u) == kTutorialVtable);
#endif
        return 0;
    }

    GA2T_REGISTER(runWScalarV0Stores);
}
GA2_END_DISC_NS
