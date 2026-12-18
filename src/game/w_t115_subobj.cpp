// t115: three small game routines that reach the sub-object pointer of the game object (+0x624 on family A, +0x684 on
// family B, +0x764 on eigou-1) through its vtable. First of the jalr slices: each one calls through the vtable slot with
// ga2::call, the original's frame around the call included.
#include "ga2gen.h"

#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001859a0, mugen-1 0x001927e8, mugen-2 0x00187440, eigou-1 0x00197e70, eigou-2 0x00193348; cluster C02217
// Descriptive name. Clears the word that the sub-object's vtable slot 0x60 (adjusted this at +0x60, function at +0x64) hands
// out the address of. The sub-object pointer is not tested for null; the callee's v0 is the address stored to (low 32 bits).
void Game_ClearSubObjectWord_C02217(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kSubObject = 0x624u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kSubObject = 0x684u;
#else
        constexpr uint32_t kSubObject = 0x764u;
#endif
    t115::spill(frame, 0u, 31u);
    const uint32_t sub = ::ga2::field<uint32_t>(self, kSubObject);
    const t115::Slot slot = t115::slotOf(sub, 0x60u);
    const uint64_t address = ::ga2::call<uint64_t(gptr<void>)>(slot.function, gptr<void>(slot.self));
    ::ga2::store<uint32_t>(static_cast<uint32_t>(address), 0u);
}

// orig zettai 0x00185958, mugen-1 0x001927a0, mugen-2 0x001873f8, eigou-1 0x00197e28, eigou-2 0x00193300; cluster C02216
// Descriptive name. When the sub-object pointer is set: calls its vtable slot 0x18 (adjusted this at +0x18, function at
// +0x1c) and clears the pointer afterwards; nothing happens otherwise.
void Game_ReleaseSubObject_C02216(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kSubObject = 0x624u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kSubObject = 0x684u;
#else
        constexpr uint32_t kSubObject = 0x764u;
#endif
    t115::spill(frame, 0u, 16u);
    t115::spill(frame, 8u, 31u);
    const uint32_t sub = ::ga2::field<uint32_t>(self, kSubObject);
    if (sub == 0u)
        return;
    const t115::Slot slot = t115::slotOf(sub, 0x18u);
    (void)::ga2::call<uint64_t(gptr<void>)>(slot.function, gptr<void>(slot.self));
    ::ga2::field<uint32_t>(self, kSubObject) = 0u;
}

// orig zettai 0x00181858, mugen-1 0x0018cdd0, mugen-2 0x001832f8, eigou-1 0x001923c0, eigou-2 0x0018d8f0; cluster C02178
// Descriptive name. Copies the quadword at +0x20 of the record the sub-object's vtable slot 0x78 (adjusted this at +0x78,
// function at +0x7c) returns to `out`. LQ/SQ ignore the low four address bits of both addresses.
void Game_CopySubObjectQuad_C02178(gptr<void> self, gptr<void> out)
{
    ::ga2::GuestFrame frame(0x10u);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kSubObject = 0x624u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kSubObject = 0x684u;
#else
        constexpr uint32_t kSubObject = 0x764u;
#endif
    t115::spill(frame, 0u, 16u);
    t115::spill(frame, 8u, 31u);
    const uint32_t sub = ::ga2::field<uint32_t>(self, kSubObject);
    const t115::Slot slot = t115::slotOf(sub, 0x78u);
    const uint64_t record = ::ga2::call<uint64_t(gptr<void>)>(slot.function, gptr<void>(slot.self));
    const uint32_t source = (static_cast<uint32_t>(record) + 0x20u) & ~0xfu;
    const uint32_t target = out.addr & ~0xfu;
    const uint64_t lo = ::ga2::load<uint64_t>(source);
    const uint64_t hi = ::ga2::load<uint64_t>(source + 8u);
    ::ga2::store<uint64_t>(target, lo);
    ::ga2::store<uint64_t>(target + 8u, hi);
}
GA2_END_DISC_NS
