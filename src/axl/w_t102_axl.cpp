// t102, axl: the 32-bit product leaf at the second entry of the jump table block of eigou-2.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x00249444 (a nop word, then 0x00249448: jr ra with mult v0, a1, a2 in the delay slot); cluster C07376
// Descriptive name: v0 = low 32 bits of a1 * a2 (signed multiply, sign-extended result; HI/LO are not caller-visible); a0 is unused.
int32_t Axl_MulLow32_C07376(uint64_t unk_a0, int32_t a, int32_t b)
{
    (void)unk_a0;
    return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b));
}
#endif
GA2_END_DISC_NS
