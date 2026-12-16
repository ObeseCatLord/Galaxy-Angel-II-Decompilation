// Tests of the wave t38 camera constructors (art-free, synthetic guest memory; expected values from the instruction listings).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstdint>
#include <initializer_list>
#include <utility>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::floatFromBits;
        using ::ga2::gptr;

        constexpr uint32_t kSelf = 0x00810000u;
        constexpr uint32_t kFill = 0x5A5A5A5Au;
        constexpr uint32_t kWordsFill = 0x77777777u;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }

        // A fresh arena with the camera's use counter above zero (the base initialiser then allocates nothing) and the object
        // filled with a pattern.
        void prepare()
        {
            installArena();
            installContext();
            at<uint32_t>(kData_Counter_C01835) = 1u;
            for (uint32_t off = 0; off < 0x400; off += 4)
                at<uint32_t>(kSelf + off) = kFill;
            at<uint32_t>(kSelf + 0x1000) = kFill;
            for (uint32_t w : {kData_Word_2cd420, kData_Word_2cd424, kData_Word_2cd428})
                at<uint32_t>(w) = kWordsFill;
        }

        // The listed words of the object: (offset, value) pairs, then the angle word at +0xa0 and the sentinel after the object.
        void checkWords(std::initializer_list<std::pair<uint32_t, uint32_t>> expected, uint32_t angleBits)
        {
            for (const auto &p : expected)
                GA2T_CHECK(rd(kSelf + p.first) == p.second);
            GA2T_CHECK(rd(kSelf + 0xA0) == angleBits);
            GA2T_CHECK(rd(kSelf + 0x1000) == kFill);
        }

        // The result of Game_StoreFloatConstants_C02717 on a scratch block (the sub-object at +0x178 of the camera views).
        uint32_t scratchWord(uint32_t off)
        {
            constexpr uint32_t kScratch = 0x00830000u;
            for (uint32_t o = 0; o < 0x80; o += 4)
                at<uint32_t>(kScratch + o) = kFill;
            Game_StoreFloatConstants_C02717(gptr<void>(kScratch));
            return rd(kScratch + off);
        }

        // skipFrom .. skipTo: members of the camera written after the sub-object (+0x184 .. +0x190 of the mugen-1 form)
        void checkSubObject(uint32_t skipFrom = 0xFFFFFFFFu, uint32_t skipTo = 0)
        {
            for (uint32_t o = 0; o < 0x60; o += 4)
                if (o < skipFrom || o > skipTo)
                    GA2T_CHECK(rd(kSelf + 0x178 + o) == scratchWord(o));
        }

        // Vtable addresses in the order Map, Rear, Cockpit, CameraView, HyperWeapon, Demo on zettai, mugen-1, mugen-2, eigou-1,
        // eigou-2 (the lui / addiu pairs of the listings).
        constexpr uint32_t kVtbl[5][6] = {
            {0x2D5948u, 0x2D59B8u, 0x2D5A28u, 0x2D5A98u, 0x2D5AC0u, 0x2D5B30u},
            {0x2F2120u, 0x2F2190u, 0x2F2200u, 0x2F2270u, 0x2F2298u, 0x2F2308u},
            {0x2D7490u, 0x2D7500u, 0x2D7570u, 0x2D75E0u, 0x2D7608u, 0x2D7678u},
            {0x300360u, 0x3003D0u, 0x300440u, 0x3004B0u, 0x3004D8u, 0x300548u},
            {0x2F31E0u, 0x2F3250u, 0x2F32C0u, 0x2F3330u, 0x2F3358u, 0x2F33C8u}};
        // The three cleared globals of the rear view camera: listings' lui / sw pairs.
        constexpr uint32_t kRearWords[5] = {0x2D0000u - 0x2BE0u, 0x2F0000u - 0x66C0u, 0x2D0000u - 0x10C0u, 0x2F0000u + 0x79F0u,
                                            0x2F0000u - 0x5610u};

        void checkVtablesAndWords()
        {
            GA2T_CHECK(kData_Vtbl_CMapViewCamera_2d5948 == kVtbl[GA2_DISC][0]);
            GA2T_CHECK(kData_Vtbl_CRearViewCamera_2d59b8 == kVtbl[GA2_DISC][1]);
            GA2T_CHECK(kData_Vtbl_CCockpitViewCamera_2d5a28 == kVtbl[GA2_DISC][2]);
            GA2T_CHECK(kData_Vtbl_CCameraViewCamera_2d5a98 == kVtbl[GA2_DISC][3]);
            GA2T_CHECK(kData_Vtbl_CHyperWeaponCamera_2d5ac0 == kVtbl[GA2_DISC][4]);
            GA2T_CHECK(kData_Vtbl_CDemoViewCamera_2d5b30 == kVtbl[GA2_DISC][5]);
            GA2T_CHECK(kData_Word_2cd420 == kRearWords[GA2_DISC] && kData_Word_2cd424 == kRearWords[GA2_DISC] + 4u &&
                       kData_Word_2cd428 == kRearWords[GA2_DISC] + 8u);
        }
    } // namespace

    int runW38CameraData()
    {
        const int before = counters().failures;
        checkVtablesAndWords();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38CameraData);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW38CamerasA()
    {
        const int before = counters().failures;
        prepare();
        Game_ConstructRearViewCamera_C07018(gptr<void>(kSelf));
        checkWords({{0xC8, kVtbl[GA2_DISC][1]}, {0x168, 0x41200000u}, {0x15C, 0x3E800000u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x158, 0}, {0x160, 0}, {0x164, 0}, {0x16C, 0}, {0x150, 0}, {0x154, 0}},
                   0x3F490FD9u);
        for (uint32_t i = 0; i < 3; ++i)
            GA2T_CHECK(rd(kRearWords[GA2_DISC] + 4u * i) == 0u);

        prepare();
        Game_ConstructCockpitViewCamera_C07019(gptr<void>(kSelf));
        checkWords({{0xC8, kVtbl[GA2_DISC][2]}, {0x158, 0x3F800000u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0}, {0x14, 0}, {0x18, 0},
                    {0x150, 0}, {0x154, 0}},
                   0x3F490FD9u);

        prepare();
        Game_ConstructCameraViewCamera_C07027(gptr<void>(kSelf));
        checkWords({{0xC8, kVtbl[GA2_DISC][3]}, {0xC, 0x3F800000u}, {0x158, 0x3DCCCCCCu}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x15C, 0}, {0x150, 0}, {0x154, 0}},
                   0x3FA78D35u);
        checkSubObject();

        prepare();
        Game_ConstructHyperWeaponCamera_C07030(gptr<void>(kSelf));
        checkWords({{0xC8, kVtbl[GA2_DISC][4]}, {0xC, 0x3F800000u}, {0x158, 0x3FE66666u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x15C, 0}, {0x150, 0}, {0x154, 0}, {0x174, 0}, {0x178, 0}},
                   0x3F490FD9u);

        prepare();
        Game_ConstructDemoViewCamera_C07168(gptr<void>(kSelf));
        checkWords({{0xC8, kVtbl[GA2_DISC][5]}, {0x150, 0}, {0x154, 0}, {0x158, 0}, {0x15C, 0}}, 0x3FA78D35u);

        // the map view camera of these discs ignores its float registers
        prepare();
        Game_ConstructMapViewCamera_C02583(gptr<void>(kSelf), floatFromBits(0x3FC00000u), floatFromBits(0x40100000u),
                                           floatFromBits(0x40600000u));
        checkWords({{0xC8, kVtbl[GA2_DISC][0]}, {0x10, 0xBFC90FDAu}, {0x4, 0xC1200000u}, {0x0, 0}, {0x8, 0}, {0x150, 0},
                    {0x154, 0}, {0x174, 0}, {0xAC, 0x3DCCCCCCu}},
                   0x3F860A91u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38CamerasA);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW38CamerasB()
    {
        const int before = counters().failures;
        const float angle = floatFromBits(0x3FC00000u), a = floatFromBits(0x40100000u), b = floatFromBits(0x40600000u);
        constexpr uint32_t kA = 0x40100000u, kB = 0x40600000u;

        prepare();
        Game_ConstructMapViewCamera_C02583(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][0]}, {0x10, 0xBFC90FDAu}, {0x4, 0xC1200000u}, {0x0, 0}, {0x8, 0}, {0x150, 0},
                    {0x154, 0}, {0x174, 0}, {0xAC, kA}, {0xB0, kB}},
                   0x3FC00000u);

        prepare();
        Game_ConstructRearViewCamera_C02637(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][1]}, {0x168, 0x41200000u}, {0x15C, 0x3E800000u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x158, 0}, {0x160, 0}, {0x164, 0}, {0x16C, 0}, {0x150, 0}, {0x154, 0}, {0xAC, kA},
                    {0xB0, kB}},
                   0x3FC00000u);
        for (uint32_t i = 0; i < 3; ++i)
            GA2T_CHECK(rd(kRearWords[GA2_DISC] + 4u * i) == 0u);

        prepare();
        Game_ConstructCockpitViewCamera_C02668(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][2]}, {0x158, 0x3F800000u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0}, {0x14, 0}, {0x18, 0},
                    {0x150, 0}, {0x154, 0}, {0xAC, kA}, {0xB0, kB}},
                   0x3FC00000u);

        prepare();
        Game_ConstructCameraViewCamera_C02712(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][3]}, {0x0, 0}, {0xC, 0x3F800000u}, {0x158, 0x3DCCCCCCu}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x15C, 0}, {0x150, 0}, {0x154, 0}, {0xAC, kA}, {0xB0, kB}, {0x190, 0xFFFFFFFFu},
                    {0x188, 0}, {0x184, 0}, {0x18C, 0}},
                   0x3FC00000u);
        checkSubObject(0xC, 0x18);

        prepare();
        Game_ConstructHyperWeaponCamera_C02750(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][4]}, {0xC, 0x3F800000u}, {0x158, 0x3FE66666u}, {0x0, 0}, {0x4, 0}, {0x8, 0}, {0x10, 0},
                    {0x14, 0}, {0x18, 0}, {0x15C, 0}, {0x150, 0}, {0x154, 0}, {0x174, 0}, {0x178, 0}, {0xAC, kA}, {0xB0, kB}},
                   0x3FC00000u);

        prepare();
        Game_ConstructDemoViewCamera_C02943(gptr<void>(kSelf), angle, a, b);
        checkWords({{0xC8, kVtbl[GA2_DISC][5]}, {0x150, 0}, {0x154, 0}, {0x158, 0}, {0x15C, 0}, {0xAC, kA}, {0xB0, kB},
                    {0x1A4, 0}, {0x180, 0}, {0x184, 0}, {0x188, 0}, {0x190, 0}, {0x194, 0}, {0x198, 0}, {0x1A0, 0}},
                   0x3FC00000u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38CamerasB);
#endif
} // namespace tests
GA2_END_DISC_NS
