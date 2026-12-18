// t78: the two timer-object readers of the asn_vm / axl_pkt gap range. Each reads the object's tick count exactly like
// Timer_ReadTicks (C04567: the +0x18 sign test, DIntr, the count register, the mode register, the +0x10 high part, EIntr only
// when interrupts were enabled; the compiler inlined it), takes the clock-source bits of the object with C04570 and tail-calls a
// tick-to-float conversion (J with the frame popped in its delay slot), so the float result of the converter is the result.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00223828, mugen-1 0x0023d280, mugen-2 0x002252d8, eigou-1 0x00249f80, eigou-2 0x0023e2f0; cluster C04568
// The current tick count of the timer object (the inlined body of Timer_ReadTicks) converted by Timer_ConvertTicksFolded
// (C04560) with the clock-source field of the object.
float Timer_ElapsedFolded_C04568(gptr<void> timer)
{
    const uint64_t ticks = Timer_ReadTicks(timer);
    const uint32_t clock = Axl_GetLow2BitsOfIndirectWord(timer);
    return Timer_ConvertTicksFolded(ticks, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clock))));
}

// orig zettai 0x002238d0, mugen-1 0x0023d328, mugen-2 0x00225380, eigou-1 0x0024a028, eigou-2 0x0023e398; cluster C04569
// As C04568 with Timer_ConvertTicksScaled (C04561).
float Timer_ElapsedScaled_C04569(gptr<void> timer)
{
    const uint64_t ticks = Timer_ReadTicks(timer);
    const uint32_t clock = Axl_GetLow2BitsOfIndirectWord(timer);
    return Timer_ConvertTicksScaled(ticks, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clock))));
}
GA2_END_DISC_NS
