// t115: routines over the sixteen (six) child object pointers at the start of a framework object, each calling one vtable
// slot of every child that is set. The listings of C00353 and C00346 are the same loop with a different slot.
#include "ga2gen.h"

#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001143c0, mugen-1 0x00114488, mugen-2 0x00114440, eigou-1 0x00114488, eigou-2 0x00114488; cluster C00353
// Descriptive name. Calls slot 0x40 (adjusted this at +0x40, function at +0x44) of each of the 16 children (the words at
// +0..+0x3c, skipping null ones) with the argument passed on whole, unless the word at +0x40 is set. The result starts as
// 0x80 when the low word of `arg` is 6 or 7 or the whole register is 4 or 5 (otherwise 0) and becomes the whole v0 of
// every call made; the last one stays.
uint64_t Common_BroadcastSlot40_C00353(gptr<void> self, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x30u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 31u);
    uint64_t result = 0u;
    if (static_cast<uint32_t>(arg) - 6u < 2u || arg == 4u || arg == 5u)
        result = 0x80u;
    if (::ga2::field<uint32_t>(self, 0x40u) != 0u)
        return result;
    for (uint32_t index = 0u; index != 16u; ++index)
    {
        const uint32_t child = ::ga2::field<uint32_t>(self, index * 4u);
        if (child == 0u)
            continue;
        const t115::Slot slot = t115::slotOf(child, 0x40u);
        result = ::ga2::call<uint64_t(gptr<void>, uint64_t)>(slot.function, gptr<void>(slot.self), arg);
    }
    return result;
}

// orig zettai 0x00113eb8, mugen-1 0x00113f80, mugen-2 0x00113f38, eigou-1 0x00113f80, eigou-2 0x00113f80; cluster C00346
// Descriptive name. Calls slot 8 (adjusted this at +8, function at +0xc) of each of the 16 children (null ones skipped) and
// returns 1 when any call's whole v0 was not zero, else 0; nothing is called, and 0 returned, when the word at +0x40 is
// set. When the word at +0x4c is zero bits 16..23 of the argument are cleared (mask 0xffffffffff00ffff on the whole
// register) before the calls.
uint32_t Common_AnyChildSlot8_C00346(gptr<void> self, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 31u);
    uint32_t result = 0u;
    if (::ga2::field<uint32_t>(self, 0x40u) != 0u)
        return result;
    if (::ga2::field<uint32_t>(self, 0x4cu) == 0u)
        arg &= 0xffffffffff00ffffull;
    for (uint32_t index = 0u; index != 16u; ++index)
    {
        const uint32_t child = ::ga2::field<uint32_t>(self, index * 4u);
        if (child == 0u)
            continue;
        const t115::Slot slot = t115::slotOf(child, 8u);
        if (::ga2::call<uint64_t(gptr<void>, uint64_t)>(slot.function, gptr<void>(slot.self), arg) != 0u)
            result = 1u;
    }
    return result;
}

// orig zettai 0x001193a0, mugen-1 0x001194f8, mugen-2 0x00119420, eigou-1 0x001194f8, eigou-2 0x001194f8; cluster C00462
// Descriptive name. `index` is a whole register. For an index other than -1 the child word at self + index * 4 (32-bit
// address arithmetic; the index is not range checked) is called if set, then the current-child word at +0x18 is set to -1 when
// it equals the index (compared as the sign-extended word against the whole register). For -1 all six children at
// +0..+0x14 (null skipped) are called and +0x18 is set to -1. The call goes through the vtable pointer at child +0xc8,
// slot 0x10 (adjusted this at +0x10, function at +0x14) with the float argument `dt` in f12. The original keeps dt in f20
// and saves the caller's f20 in the frame.
void Common_EndChildren_C00462(gptr<void> self, int64_t index, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    auto *ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    t115::spillFloat(frame, 0x20u, 20u);
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt;
    const auto endChild = [&](uint32_t child) {
        const t115::Slot slot = t115::slotIn(child, ::ga2::at<uint32_t>(child + 0xc8u) + 0x10u);
        ::ga2::call<void(gptr<void>, float)>(slot.function, gptr<void>(slot.self), dt);
    };
    if (index == -1)
    {
        for (uint32_t i = 0u; i != 6u; ++i)
        {
            const uint32_t child = ::ga2::field<uint32_t>(self, i * 4u);
            if (child != 0u)
                endChild(child);
        }
        ::ga2::field<uint32_t>(self, 0x18u) = 0xffffffffu;
    }
    else
    {
        const uint32_t child = ::ga2::field<uint32_t>(self, static_cast<uint32_t>(index) * 4u);
        if (child != 0u)
            endChild(child);
        if (t115::word(::ga2::field<uint32_t>(self, 0x18u)) == static_cast<uint64_t>(index))
            ::ga2::field<uint32_t>(self, 0x18u) = 0xffffffffu;
    }
    ctx->f[20] = savedF20;
}
GA2_END_DISC_NS
