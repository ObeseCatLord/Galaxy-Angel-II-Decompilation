// Small common functions of slice t185: a deleting destructor over a node list and the lazily created scream bank object.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x121440, mugen-1 0x121658, mugen-2 0x1214c0, eigou-1 0x121658, eigou-2 0x121658; cluster C00578
// Descriptive name: deleting destructor of a node list: releases the unflagged CG nodes, then with bit 0 of flags
// releases the object (C00060, tail jump). v0 is not meaningful. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Common_DeleteCgNodeList_C00578(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        Common_ReleaseUnflaggedCgNodes_C00550(self);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x131dd8, mugen-1 0x132758, mugen-2 0x132498, eigou-1 0x1328b8, eigou-2 0x132758; cluster C00890
// Descriptive name: the scream bank object of the pointer word, created on first use (0x1830 bytes,
// Common_InitScreamBank_C00851, then +0x14 = -32, +0x18 = -4, +0x1c = -1, +0x10 = 0xff). Frame 0x20: s0 +0, s1 +8, ra +0x10.
gptr<void> Common_GetScreamBank_C00890()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    const uint32_t word = kData_Ptr_2badf0_t119;
    const uint32_t current = at<uint32_t>(word);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    if (current != 0u)
        return gptr<void>(current);
    const uint32_t bank = C00059(0x1830u).addr;
    Common_InitScreamBank_C00851(gptr<void>(bank));
    at<uint32_t>(word) = bank;
    at<uint32_t>(bank + 0x14u) = 0xffffffe0u;
    at<uint32_t>(bank + 0x18u) = 0xfffffffcu;
    at<uint32_t>(bank + 0x1cu) = 0xffffffffu;
    at<uint32_t>(bank + 0x10u) = 0xffu;
    return gptr<void>(bank);
}
GA2_END_DISC_NS
