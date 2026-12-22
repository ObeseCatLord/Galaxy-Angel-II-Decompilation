// t208: task constructors: two with a draw record of the same layout (C06950 on zettai and mugen-2, C02361 on the other
// discs), the camera set of the battle, a plain task, and the constructor of a unit class derived from CUnitCrest.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_FAMILY_IS(A)
#define GA2_T208_EFFECT Game_CreateEffectTaskA_C06950
#else
#define GA2_T208_EFFECT Game_CreateEffectTaskB_C02361
#endif

// orig zettai 0x190f40, mugen-2 0x1929e0; cluster C06950
// orig mugen-1 0x19e780, eigou-1 0x1a3c40, eigou-2 0x19f308; cluster C02361
// A task of group 0x8e with a draw record: its data keeps the two words, the six floats (the first three twice) and a
// zero, and bit 0 of the object's flags (+0x3c) is set while the game's count is positive.
// Frame 0x70: s0..s4 +0, ra +0x28, f20..f26 +0x30.
gptr<void> GA2_T208_EFFECT(uint32_t first, uint32_t second, float a, float b, float c, float d, float e, float f)
{
    ::ga2::GuestFrame frame(0x70u);
    w208::saveRegisters(frame, 5u, 0x28u);
    w208::saveFloats(frame, 7u, 0x30u);
    const uint32_t object = w208::newObject(0x8eu, w208::pick(0x1907b0u, 0x19de90u, 0x192250u, 0x1a3330u, 0x19ea18u),
                                            w208::pick(0x191138u, 0x19e978u, 0x192bd8u, 0x1a3e38u, 0x19f500u));
    const uint32_t record = w208::newRecord(object);
    const uint32_t data = object + 0x60u;
    w208::armRecord(record, object, w208::pick(0x1909b0u, 0x19e0a0u, 0x192450u, 0x1a3560u, 0x19ec28u));
    w208::sw(data + 0x30u, second);
    w208::sw(data + 4u, first);
    w208::sf(data + 8u, a);
    w208::sf(data + 0xcu, b);
    w208::sf(data + 0x10u, c);
    w208::sf(data + 0x20u, d);
    w208::sf(data + 0x24u, e);
    w208::sf(data + 0x28u, f);
    w208::sf(data + 0x2cu, 0.0f);
    w208::sf(data + 0x14u, a);
    w208::sf(data + 0x18u, b);
    w208::sf(data + 0x1cu, c);
    const uint32_t game = w208::lw(kData_GamePtr_t208);
    if (static_cast<int32_t>(w208::lw(game + w208::pick(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu))) > 0)
        w208::sw(object + 0x3cu, w208::lw(object + 0x3cu) | 1u);
    return gptr<void>(object);
}
#undef GA2_T208_EFFECT

#if GA2_FAMILY_IS(A)
// orig zettai 0x1660c8, mugen-2 0x167b68; cluster C06824
// A task of group 0x86 that builds the six cameras of the views and puts them into slots 0..5.
// Frame 0x20: s0..s2 +0, ra +0x18.
gptr<void> Game_CreateCameraSetTask_C06824()
{
    ::ga2::GuestFrame frame(0x20u);
    w208::saveRegisters(frame, 3u, 0x18u);
    const uint32_t object = w208::newObject(0x86u, w208::pick(0x166280u, 0u, 0x167d20u, 0u, 0u),
                                            w208::pick(0x166028u, 0u, 0x167ac8u, 0u, 0u));
    const auto place = [](int32_t slot, uint32_t camera) {
        const uint32_t owner = w208::lw(w208::lw(kData_ListOwner_t208) + 0xcu);
        Common_ReplaceSlotObject_C00464(w208::ptr(owner), slot, w208::ptr(camera));
    };
    uint32_t camera = C00059(0x190u).addr;
    Game_ConstructMapViewCamera_C02583(w208::ptr(camera), 0.0f, 0.0f, 0.0f);
    place(0, camera);
    camera = C00059(0x170u).addr;
    Game_ConstructRearViewCamera_C07018(w208::ptr(camera));
    place(1, camera);
    camera = C00059(0x160u).addr;
    Game_ConstructCockpitViewCamera_C07019(w208::ptr(camera));
    place(2, camera);
    camera = C00059(0x190u).addr;
    Game_ConstructCameraViewCamera_C07027(w208::ptr(camera));
    place(3, camera);
    camera = C00059(0x180u).addr;
    Game_ConstructDemoViewCamera_C07168(w208::ptr(camera));
    place(4, camera);
    camera = C00059(0x1c0u).addr;
    Game_ConstructHyperWeaponCamera_C07030(w208::ptr(camera));
    place(5, camera);
    return gptr<void>(object);
}
#endif

// orig zettai 0x1ac078, mugen-1 0x1bb7d0, mugen-2 0x1adb18, eigou-1 0x1c1238, eigou-2 0x1bc368; cluster C02737
// A task of group 0x8c with its word +0x84 cleared. Frame 0x20: s0..s2 +0, ra +0x18.
gptr<void> Game_CreatePlainTask_C02737()
{
    ::ga2::GuestFrame frame(0x20u);
    w208::saveRegisters(frame, 3u, 0x18u);
    const uint32_t object = w208::newObject(0x8cu, w208::pick(0x1abf70u, 0x1bb698u, 0x1ada10u, 0x1c1100u, 0x1bc230u),
                                            w208::pick(0x1ac2b8u, 0x1bb9b0u, 0x1add58u, 0x1c1418u, 0x1bc548u));
    w208::sw(object + 0x84u, 0u);
    return gptr<void>(object);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x17ed50, eigou-1 0x182be0, eigou-2 0x17f870; cluster C01972
// The constructor of a unit class on top of CUnitCrest: its three vtable words, two CHGObjAnime members and its cleared
// fields. eigou-1's offsets are all 0x100 higher. Frame 0x10: s0 +0, ra +8.
void Game_ConstructCrestUnit_C01972(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x10u);
    w208::saveRegisters(frame, 1u, 8u);
    CUnitCrest_CUnitCrest(self);
    const uint32_t unit = self.addr;
    constexpr uint32_t kShift = w208::pick(0u, 0u, 0u, 0x100u, 0u);
    const uint32_t base = unit + kShift;
    w208::sw(unit + 8u, kData_CrestVtbl8_t208);
    w208::sw(unit + 0x2cu, kData_CrestVtbl2C_t208);
    w208::sw(unit + 0x24u, kData_CrestVtbl24_t208); // the delay slot of the first member's constructor call
    CHGObjAnime_CHGObjAnime(w208::ptr(base + 0xcc0u));
    CHGObjAnime_CHGObjAnime(w208::ptr(base + 0xce4u));
    for (const uint32_t at : {0xaa4u, 0xc88u, 0xc8cu, 0xc90u, 0xc94u, 0xc98u, 0xc9cu, 0xca0u, 0xaa0u})
        w208::sw(base + at, 0u);
    for (uint32_t at = 0xab8u; at >= 0xaa8u; at -= 4u)
        w208::sw(base + at, 0u);
    for (uint32_t i = 0u; i < 2u; ++i)
    {
        w208::sw(base + 0xb64u + 4u * i, 0u);
        w208::sw(base + 0xb6cu + 4u * i, 0u);
    }
    for (uint32_t i = 0u; i < 8u; ++i)
    {
        w208::sw(base + 0xabcu + 4u * i, 0u);
        vu::sqc2(base + 0xae0u + 0x10u * i, vu::reg(0u));
    }
    w208::sw(base + 0xcbcu, 1u);
    w208::sf(base + 0xc48u, w208::floatOf(0x3f733333u));
    for (const uint32_t at : {0xb60u, 0xcb8u, 0xd08u, 0xc4cu, 0xc50u, 0xc54u, 0xc58u, 0xc5cu, 0xc60u, 0xc64u, 0xc68u,
                              0xc6cu, 0xc70u, 0xc74u, 0xc80u, 0xc84u, 0xc78u, 0xc7cu, 0xb78u, 0xb7cu})
        w208::sw(base + at, 0u);
    for (uint32_t at = 0xb80u; at <= 0xbb0u; at += 0x10u)
        vu::sqc2(base + at, vu::reg(0u));
    w208::sf(base + 0xc40u, 1.0f);
    w208::sf(base + 0xc44u, 45.0f);
    w208::sw(base + 0xb74u, 0u);
}
#endif
GA2_END_DISC_NS
