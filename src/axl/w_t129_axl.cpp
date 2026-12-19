// t129, axl: C04865 (a call through slot +0x38 of the object word at +0xC).
#include "ga2gen.h"

#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x239ff0, mugen-1 0x253a70, mugen-2 0x23baa0, eigou-1 0x260770, eigou-2 0x254ae0; cluster C04865
// Descriptive name. With the object pointer word at +0xC and the word at +0x1C both not zero, and a function pointer at +0x38 of
// the +0xC object not zero, calls it (jalr, ga2::call) with a0 = self + 8 (addiu: the sign-extended 32 bit sum), a1 = the word at
// +8 of the +0x1C object and a2 = the whole second argument, and returns its v0; otherwise 0. Frame 0x10: ra at 0.
uint64_t Axl_CallSlot38OfWord0C_C04865(uint64_t self, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const gptr<void> object(static_cast<uint32_t>(self));
    const uint32_t first = field<uint32_t>(object, 0x0cu);
    if (first == 0u)
        return 0u;
    const uint32_t second = field<uint32_t>(object, 0x1cu);
    if (second == 0u)
        return 0u;
    const uint32_t function = field<uint32_t>(gptr<void>(first), 0x38u);
    if (function == 0u)
        return 0u;
    const uint64_t a0 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object.addr + 8u)));
    const uint64_t a1 = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(second), 8u)));
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, a0, a1, arg);
}
GA2_END_DISC_NS
