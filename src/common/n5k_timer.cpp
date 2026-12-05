// The game's tick counter (N5): a hardware timer extended to 64 bits in software. The timer object (the Axl state's
// member at +0x98, Axl_GetStateMember98OrNull) holds the addresses of an EE timer's mode and count registers and the
// software high part, which the timer's overflow interrupt advances. Members by offset (no layout is known beyond them):
//   +0x00 u32  address of Tn_MODE        +0x04 u32  address of Tn_COUNT
//   +0x10 u64  overflow count (high part) +0x18 i32  negative: a free-running counter (no high part)
// The registers are hardware addresses: they go through ga2::load (effects for the lockstep harness).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00223790, mugen-1 0x0023d1e8, mugen-2 0x00225240, eigou-1 0x00249ee8, eigou-2 0x0023e258; cluster 4567
// The current tick count of a timer object: with +0x18 negative the count register alone (zero-extended); else, with
// interrupts disabled, (high part << 16) | count, where a pending overflow (Tn_MODE bit 11, OVFF) not yet counted by the
// interrupt is added to the high part and the count read again.
uint64_t Timer_ReadTicks(gptr<void> timer)
{
    if (field<int32_t>(timer, 0x18) < 0)
        return static_cast<uint64_t>(::ga2::load<uint32_t>(field<uint32_t>(timer, 0x04)));
    const int32_t wasEnabled = DIntr();
    const uint32_t countReg = field<uint32_t>(timer, 0x04);
    const uint32_t modeReg = field<uint32_t>(timer, 0x00);
    uint32_t count = ::ga2::load<uint32_t>(countReg);
    const uint32_t mode = ::ga2::load<uint32_t>(modeReg);
    uint64_t high = field<uint64_t>(timer, 0x10);
    if ((mode & 0x800u) != 0u)
    {
        count = ::ga2::load<uint32_t>(countReg);
        high += 1u;
    }
    const uint64_t ticks = static_cast<uint64_t>(count) | (high << 16);
    if (wasEnabled != 0)
        EIntr();
    return ticks;
}

// orig zettai 0x001133e0, mugen-1 0x00113490, mugen-2 0x00113460, eigou-1 0x00113490, eigou-2 0x00113490; cluster 311
// The time since a start stamp (u64 ticks at +0x10 of `stamp`) in the units of Timer_ConvertTicks, as an unsigned
// integer: the game timer's current ticks minus the stamp, converted with the timer's clock-source field, then the float
// to unsigned conversion the compiler emits (values of 2^31 and more are converted after subtracting 2^31, and the top
// bit set again).
uint32_t Timer_ElapsedSince(gptr<void> stamp)
{
    const gptr<void> timer = Axl_GetStateMember98OrNull();
    const uint64_t now = Timer_ReadTicks(timer);
    const uint32_t clock = Axl_GetLow2BitsOfIndirectWord(timer);
    const float units = Timer_ConvertTicks(now - field<uint64_t>(stamp, 0x10), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clock))));
    const float k2p31 = 2147483648.0f; // 0x4f000000
    if (k2p31 <= units)
        return static_cast<uint32_t>(::ga2::cvtWS(units - k2p31)) | 0x80000000u;
    return static_cast<uint32_t>(::ga2::cvtWS(units));
}
GA2_END_DISC_NS
