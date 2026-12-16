// Constructors of the SLG camera classes (wave t38). Each runs the CCamera base initialisation (Game_InitCamera_C01835),
// stores its class vtable at +0xc8 and its default members, and ends by Common_SetAngleA0AndScaleBC with the field-of-view
// angle (a tail call in the original). Class names come from db/classes.tsv (RTTI); the vtable addresses are the
// kData_Vtbl_* objects of db/wave/t38.data.tsv.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001a51e0, mugen-2 0x001a6c80; cluster C07018
// CRearViewCamera constructor: the vtable, 10.0 at +0x168, 0.25 at +0x15c, the position words and flags cleared and the three
// global words at kData_Word_2cd420 .. 8 cleared; field-of-view angle 0x3f490fd9.
void Game_ConstructRearViewCamera_C07018(gptr<void> self)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CRearViewCamera_2d59b8;
    field<float>(self, 0x168) = floatFromBits(0x41200000u); // 10.0
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x158) = 0;
    field<uint32_t>(self, 0x160) = 0;
    field<uint32_t>(self, 0x164) = 0;
    field<uint32_t>(self, 0x16C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    at<uint32_t>(kData_Word_2cd420) = 0;
    at<uint32_t>(kData_Word_2cd424) = 0;
    at<uint32_t>(kData_Word_2cd428) = 0;
    field<float>(self, 0x15C) = floatFromBits(0x3E800000u); // 0.25
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3F490FD9u));
}

// orig zettai 0x001a7620, mugen-2 0x001a90c0; cluster C07019
// CCockpitViewCamera constructor: the vtable, 1.0 at +0x158, the other members cleared; field-of-view angle 0x3f490fd9.
void Game_ConstructCockpitViewCamera_C07019(gptr<void> self)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CCockpitViewCamera_2d5a28;
    field<float>(self, 0x158) = floatFromBits(0x3F800000u); // 1.0
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3F490FD9u));
}

// orig zettai 0x001abde8, mugen-2 0x001ad888; cluster C07027
// CCameraViewCamera constructor: the vtable, Game_StoreFloatConstants_C02717 on the sub-object at +0x178, 1.0 at +0xc and
// 0.1 (0x3dcccccc) at +0x158, the other members cleared; field-of-view angle 0x3fa78d35.
void Game_ConstructCameraViewCamera_C07027(gptr<void> self)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CCameraViewCamera_2d5a98;
    Game_StoreFloatConstants_C02717(gptr<void>(self.addr + 0x178u));
    field<uint32_t>(self, 0x0) = 0;
    field<float>(self, 0xC) = floatFromBits(0x3F800000u);
    field<float>(self, 0x158) = floatFromBits(0x3DCCCCCCu);
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3FA78D35u));
}

// orig zettai 0x001acbe0, mugen-2 0x001ae680; cluster C07030
// CHyperWeaponCamera constructor: the vtable, 1.0 at +0xc and 1.8 (0x3fe66666) at +0x158, the other members cleared;
// field-of-view angle 0x3f490fd9.
void Game_ConstructHyperWeaponCamera_C07030(gptr<void> self)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CHyperWeaponCamera_2d5ac0;
    field<float>(self, 0xC) = floatFromBits(0x3F800000u);
    field<float>(self, 0x158) = floatFromBits(0x3FE66666u);
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0x174) = 0;
    field<uint32_t>(self, 0x178) = 0;
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3F490FD9u));
}

// orig zettai 0x001be968, mugen-2 0x001c0408; cluster C07168
// CDemoViewCamera constructor: members +0x150/+0x154 cleared, the vtable, +0x158/+0x15c cleared; field-of-view angle
// 0x3fa78d35.
void Game_ConstructDemoViewCamera_C07168(gptr<void> self)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CDemoViewCamera_2d5b30;
    field<uint32_t>(self, 0x158) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3FA78D35u));
}
#endif

// orig zettai 0x001a2e78, mugen-1 0x001b0910, mugen-2 0x001a4918, eigou-1 0x001b63d8, eigou-2 0x001b14a8; cluster C02583
// CMapViewCamera constructor. Zettai and mugen-2: no arguments; stores the vtable, -pi/2 (0xbfc90fda) at +0x10 and -10.0 at +4,
// clears +0, +8, +0x150, +0x154, +0x174, sets the angle 0x3f860a91 and stores 0.1 (0x3dcccccc) at +0xac. The other discs take the
// angle in f12 and two floats in f13 and f14 that are stored at +0xac and +0xb0 after the angle is set.
void Game_ConstructMapViewCamera_C02583(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)angle;
    (void)value_ac;
    (void)value_b0;
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CMapViewCamera_2d5948;
    field<float>(self, 0x10) = floatFromBits(0xBFC90FDAu);
    field<float>(self, 0x4) = floatFromBits(0xC1200000u);
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0x174) = 0;
    Common_SetAngleA0AndScaleBC(self, floatFromBits(0x3F860A91u));
    field<float>(self, 0xAC) = floatFromBits(0x3DCCCCCCu);
#else
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CMapViewCamera_2d5948;
    field<float>(self, 0x10) = floatFromBits(0xBFC90FDAu);
    field<float>(self, 0x4) = floatFromBits(0xC1200000u);
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0x174) = 0;
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<float>(self, 0xB0) = value_b0;
#endif
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// The constructors of the other discs take the field-of-view angle in f12 and two floats in f13 and f14 (kept in f20 .. f22
// across the base initialisation); the two floats are stored at +0xac and +0xb0 after Common_SetAngleA0AndScaleBC.

// orig mugen-1 0x001b2bb8, eigou-1 0x001b8670, eigou-2 0x001b3750; cluster C02637
// CRearViewCamera constructor (see C07018 for the members).
void Game_ConstructRearViewCamera_C02637(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CRearViewCamera_2d59b8;
    field<float>(self, 0x168) = floatFromBits(0x41200000u); // 10.0
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x158) = 0;
    field<uint32_t>(self, 0x160) = 0;
    field<uint32_t>(self, 0x164) = 0;
    field<uint32_t>(self, 0x16C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    at<uint32_t>(kData_Word_2cd420) = 0;
    at<uint32_t>(kData_Word_2cd424) = 0;
    at<uint32_t>(kData_Word_2cd428) = 0;
    field<float>(self, 0x15C) = floatFromBits(0x3E800000u); // 0.25
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<float>(self, 0xB0) = value_b0;
}

// orig mugen-1 0x001b4f58, eigou-1 0x001baa10, eigou-2 0x001b5af0; cluster C02668
// CCockpitViewCamera constructor (see C07019).
void Game_ConstructCockpitViewCamera_C02668(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CCockpitViewCamera_2d5a28;
    field<float>(self, 0x158) = floatFromBits(0x3F800000u); // 1.0
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<float>(self, 0xB0) = value_b0;
}

// orig mugen-1 0x001ba080, eigou-1 0x001bfae8, eigou-2 0x001bac18; cluster C02712
// CCameraViewCamera constructor (see C07027); after the angle it also sets +0x190 to -1 and clears +0x188, +0x184, +0x18c.
void Game_ConstructCameraViewCamera_C02712(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CCameraViewCamera_2d5a98;
    Game_StoreFloatConstants_C02717(gptr<void>(self.addr + 0x178u));
    field<uint32_t>(self, 0x0) = 0;
    field<float>(self, 0xC) = floatFromBits(0x3F800000u);
    field<float>(self, 0x158) = floatFromBits(0x3DCCCCCCu);
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<int32_t>(self, 0x190) = -1;
    field<float>(self, 0xB0) = value_b0;
    field<uint32_t>(self, 0x188) = 0;
    field<uint32_t>(self, 0x184) = 0;
    field<uint32_t>(self, 0x18C) = 0;
}

// orig mugen-1 0x001bc2f0, eigou-1 0x001c1d58, eigou-2 0x001bce88; cluster C02750
// CHyperWeaponCamera constructor (see C07030).
void Game_ConstructHyperWeaponCamera_C02750(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CHyperWeaponCamera_2d5ac0;
    field<float>(self, 0xC) = floatFromBits(0x3F800000u);
    field<float>(self, 0x158) = floatFromBits(0x3FE66666u);
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0x174) = 0;
    field<uint32_t>(self, 0x178) = 0;
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<float>(self, 0xB0) = value_b0;
}

// orig mugen-1 0x001c2458, eigou-1 0x001c9a58, eigou-2 0x001c2ff0; cluster C02943
// CDemoViewCamera constructor (see C07168); after the angle it also clears +0x1a4, +0x180, +0x184, +0x188, +0x190, +0x194,
// +0x198 and +0x1a0.
void Game_ConstructDemoViewCamera_C02943(gptr<void> self, float angle, float value_ac, float value_b0)
{
    Game_InitCamera_C01835(self);
    field<uint32_t>(self, 0x150) = 0;
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CDemoViewCamera_2d5b30;
    field<uint32_t>(self, 0x154) = 0;
    field<uint32_t>(self, 0x158) = 0;
    field<uint32_t>(self, 0x15C) = 0;
    Common_SetAngleA0AndScaleBC(self, angle);
    field<float>(self, 0xAC) = value_ac;
    field<float>(self, 0xB0) = value_b0;
    field<uint32_t>(self, 0x1A4) = 0;
    field<uint32_t>(self, 0x180) = 0;
    field<uint32_t>(self, 0x184) = 0;
    field<uint32_t>(self, 0x188) = 0;
    field<uint32_t>(self, 0x190) = 0;
    field<uint32_t>(self, 0x194) = 0;
    field<uint32_t>(self, 0x198) = 0;
    field<uint32_t>(self, 0x1A0) = 0;
}
#endif
GA2_END_DISC_NS
