// Small functions of the common library (wave t83): the keyed removal from the circular list at +0x28 (C00429) and the
// identity matrix initialiser with seven cleared words (C00774). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
}

// orig zettai 0x00117fb0, mugen-1 0x001180c8, mugen-2 0x00118030, eigou-1 0x001180c8, eigou-2 0x001180c8; cluster C00429
// Stores the key word on its frame (sp + 0) and removes from the circular list embedded at +0x28 of self every node whose
// value equals it (Common_ListRemoveEqualWord_C06160(self + 0x28, &key)). Only the low word of a1 is stored (SW).
void Common_RemoveWordFromList28_C00429(gptr<void> self, uint32_t key)
{
    ::ga2::GuestFrame frame(0x20);
    field<uint32_t>(frame.ptr<void>(0), 0) = key;
    Common_ListRemoveEqualWord_C06160(gptr<void>(self.addr + 0x28u), frame.ptr<const uint32_t>(0));
}

// orig zettai 0x0012c928, mugen-1 0x0012d1a0, mugen-2 0x0012cfe8, eigou-1 0x0012d300, eigou-2 0x0012d1a0; cluster C00774
// Clears the words +0x80, +0x84, +0x88, +0x98, +0x8c, +0x90, +0x94 of self and writes the identity matrix to its first four
// quadwords (row 0 at +0 .. row 3 at +0x30): vf4 = vf0 - vf0 with w = vf0.w, vf5 / vf6 / vf7 by VMR32 (each the one before
// rotated down a lane), stored at +0x30 / +0x20 / +0x10 / +0 (the stores use the registers in that order). vf4 .. vf7 stay
// as the original leaves them.
void Common_InitIdentityMatrixAndClear_C00774(gptr<void> self)
{
    field<uint32_t>(self, 0x80) = 0u;
    field<uint32_t>(self, 0x84) = 0u;
    field<uint32_t>(self, 0x88) = 0u;
    const vu0::Vec vf0 = vu0::reg(0);
    vu0::Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const vu0::Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
    const vu0::Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
    const vu0::Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::sqc2(self.addr + 0x30u, vf4);
    vu0::sqc2(self.addr + 0x20u, vf5);
    vu0::sqc2(self.addr + 0x10u, vf6);
    vu0::sqc2(self.addr + 0x00u, vf7);
    field<uint32_t>(self, 0x98) = 0u;
    field<uint32_t>(self, 0x8c) = 0u;
    field<uint32_t>(self, 0x90) = 0u;
    field<uint32_t>(self, 0x94) = 0u;
}
GA2_END_DISC_NS
