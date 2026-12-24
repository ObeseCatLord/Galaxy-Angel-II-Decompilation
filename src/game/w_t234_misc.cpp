// t234: a number drawn on a sprite, the CObj3dBase constructor, a gauge sprite and a CG node release.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t234.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x00153480, eigou-1 0x00154fd8, eigou-2 0x00154098; cluster C01332
// Draws the number of self+0xf0 (eigou-1 +0x124) with its digits scaled by sin(t * pi/2), t being the float of
// self+0x10c (eigou-1 +0x144) which is also the alpha; the position is the sprite's floats +0x1c and +0x18. A number of
// -1 draws nothing.
void Game_DrawFadingNumberOnSprite_C01332(gptr<void> self, uint32_t unusedA1, uint32_t unusedA2, uint32_t unusedA3,
                                          gptr<void> sprite)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPhaseAt = 0x144u, kNumberAt = 0x124u;
#else
    constexpr uint32_t kPhaseAt = 0x10cu, kNumberAt = 0xf0u;
#endif
    (void)unusedA1;
    (void)unusedA2;
    (void)unusedA3;
    const uint32_t s = self.addr, sheet = sprite.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const float scale = Axl_Sin(load<float>(s + kPhaseAt) * ::ga2::floatFromBits(0x3fc90fdau));
    const int32_t number = load<int32_t>(s + kNumberAt);
    if (number != -1)
    {
        const float y = load<float>(sheet + 0x18u);
        const float alpha = load<float>(s + kPhaseAt);
        const float x = load<float>(sheet + 0x1cu);
        Game_DrawNumber_C01315(gptr<void>(s + 0x14u), 1, number, 1, 0, x, y, 15.0f, scale, alpha);
    }
}

// orig mugen-1 0x001b86c0, eigou-1 0x001be128, eigou-2 0x001b9258; cluster C02693
// Sets the sprite to 640 x 480 at the origin, then draws it when 99 * value / total + 1 is at least 11; total is the word
// +0x200 and value the word +0x204 (eigou-1 +0x208) of the record of owner+0x10c. A zero total breaks.
void Game_DrawFullScreenGauge_C02693(uint32_t unusedA0, uint32_t unusedA1, uint32_t unusedA2, gptr<void> sprite,
                                     gptr<void> owner)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kValueAt = 0x208u;
#else
    constexpr uint32_t kValueAt = 0x204u;
#endif
    (void)unusedA0;
    (void)unusedA1;
    (void)unusedA2;
    const uint32_t s = sprite.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t record = load<uint32_t>(owner.addr + 0x10cu);
    store<float>(s + 0x1cu, 640.0f);
    const uint32_t value = load<uint32_t>(record + kValueAt);
    const uint32_t total = load<uint32_t>(record + 0x200u);
    store<float>(s + 0x20u, 480.0f);
    const uint32_t scaled = value * 99u;
    store<uint32_t>(s + 0xcu, 0u);
    store<uint32_t>(s + 0x14u, 0u);
    store<uint32_t>(s + 0x18u, 0u);
    const int32_t quotient = trap::divLo(static_cast<int32_t>(scaled), static_cast<int32_t>(total));
    if (total == 0u)
        trap::breakAt(kAddr_Game_DrawFullScreenGauge_C02693 + 0x54u, kAddr_Game_DrawFullScreenGauge_C02693 + 0x50u);
    if (static_cast<int32_t>(static_cast<uint32_t>(quotient) + 1u) >= 11)
        Common_DrawSpriteObject_C00527(gptr<void>(s));
}
#endif

// orig zettai 0x001564b8, mugen-1 0x0015c148, mugen-2 0x00157f50, eigou-1 0x0015e1b0, eigou-2 0x0015cb78; cluster C01467
// CObj3dBase constructor: CObjBase with no argument, the class vtables, +0x48 = 2 and the words +0x160..+0x18c cleared.
// v0 is left holding the address of the second vtable.
uint32_t Common_ConstructObj3dBase_C01467(gptr<void> self, uint32_t group, uint64_t handler)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    (void)Common_ConstructObjBase_C01461(self, group, handler, 0u);
    store<uint32_t>(s + 0x24u, kData_Vtbl_Obj3dBaseB_t234);
    store<uint32_t>(s + 8u, kData_Vtbl_Obj3dBaseA_t234);
    store<uint32_t>(s + 0x2cu, kData_Vtbl_Obj3dBaseC_t234);
    store<uint32_t>(s + 0x48u, 2u);
    store<uint32_t>(s + 0x18cu, 0u);
    store<uint32_t>(s + 0x160u, 0u);
    store<uint32_t>(s + 0x164u, 0u);
    store<uint32_t>(s + 0x168u, 0u);
    for (uint32_t at = 0x170u; at <= 0x188u; at += 4u)
        store<uint32_t>(s + at, 0u);
    return kData_Vtbl_Obj3dBaseB_t234;
}

// orig zettai 0x001d0cc8, mugen-1 0x001e87d8, mugen-2 0x001d2768, eigou-1 0x001f2790, eigou-2 0x001e93b8; cluster C03292
// Releases the CG nodes +0x4c and +0x50.. (4 words, eigou-1 6) from the owner of +0x48, then the pool nodes of the 26
// words from +0x60 (eigou-1: 30 words from +0x68), clearing each word.
void Game_ReleaseCgAndPoolNodes_C03292(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNodes = 6u, kPoolAt = 0x68u, kPoolWords = 30u;
#else
    constexpr uint32_t kNodes = 4u, kPoolAt = 0x60u, kPoolWords = 26u;
#endif
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(s + 0x48u)), gptr<void>(load<uint32_t>(s + 0x4cu)));
    store<uint32_t>(s + 0x4cu, 0u);
    for (uint32_t i = 0; i < kNodes; ++i)
    {
        const uint32_t at = s + 0x50u + 4u * i;
        const uint32_t node = load<uint32_t>(at);
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(s + 0x48u)), gptr<void>(node));
        store<uint32_t>(at, 0u);
    }
    for (uint32_t i = 0; i < kPoolWords; ++i)
    {
        const uint32_t at = s + kPoolAt + 4u * i;
        Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(at)))));
        store<uint32_t>(at, 0u);
    }
}
GA2_END_DISC_NS
