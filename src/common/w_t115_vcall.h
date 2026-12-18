#pragma once
// t115: helpers shared by the natives that call through an object's vtable slot (the pattern
//   lw v1, 0(obj); addiu v1, v1, slot; lh a0, 0(v1); lw v0, 4(v1); jalr v0 with a0 = obj + a0)
// and that save callee-saved registers in a frame around the call. Private to the t115 files.
#include "ga2gen.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t115
{
    inline R5900Context *context() { return ::ga2::g_env.ctx; }
    inline uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(context()->r[reg])); }
    // LW's result: the 32-bit word sign-extended to the 64-bit register.
    inline uint64_t word(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // sd reg, offset(sp): the caller's register stored in the frame the original builds (the callee runs below it).
    inline void spill(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, gpr(reg));
    }
    // swc1 f<n>, offset(sp)
    inline void spillFloat(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned n)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(context()->f[n]));
    }

    // The slot of `object`'s vtable at byte offset `slot`: lh adjust at +0, function word at +4. `self` is
    // object + adjust (addu, 32 bits); returns the function address.
    struct Slot
    {
        uint32_t self;
        uint32_t function;
    };
    // The same for a table entry address already computed (`entry` = table + slot).
    inline Slot slotIn(uint32_t object, uint32_t entry)
    {
        const int16_t adjust = ::ga2::at<int16_t>(entry); // lh a0,0(v1)
        return Slot{object + static_cast<uint32_t>(static_cast<int32_t>(adjust)), ::ga2::at<uint32_t>(entry + 4u)};
    }
    inline Slot slotOf(uint32_t object, uint32_t slot)
    {
        return slotIn(object, ::ga2::at<uint32_t>(object) + slot); // lw v1,0(obj); addiu v1,v1,slot
    }
}
GA2_END_DISC_NS
