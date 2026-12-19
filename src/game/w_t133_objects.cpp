// Wave t133, game/common objects: C03702 (AdvMode::CIntefaceMgr::vfn_1, deleting destructor) and C00049 (CSceneControl::vfn_12).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t133.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x001e6670, mugen-1 0x001fed50, mugen-2 0x001e8118, eigou-1 0x00209618, eigou-2 0x001ff950; cluster C03702
// RTTI virtual slot 1 of AdvMode::CIntefaceMgr (db/vtables.tsv, name hint AdvMode::CIntefaceMgr::vfn_1): deleting destructor.
// Stores the class's vtable (db/classes.tsv) at +0, releases the RA handle words with Game_ReleaseRaHandleWords_C03703 (its last
// instruction leaves v0 = 0) and, when bit 0 of flags is set, tail-jumps to C00060(self) (result returned, frame popped first).
// Frame 0x20: s0 at +0, s1 at +8, ra at +0x10.
uint64_t AdvMode_CIntefaceMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        field<uint32_t>(self, 0) = kData_Vtbl_CIntefaceMgr_t133;
        Game_ReleaseRaHandleWords_C03703(self);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00103338, mugen-1 0x00103398, mugen-2 0x001033c0, eigou-1 0x00103398, eigou-2 0x00103398; cluster C00049
// RTTI virtual slot 12 of CSceneControl (db/vtables.tsv, name hint CSceneControl::vfn_12): the pointer range of the vector at
// +0x18 (begin) / +0x1c (end) is released backwards through Common_ReleasePointerRecordsBackward_C06079 on stack copies of the
// two words (end at +0, begin at +0x10 of the 0x40 byte frame), the (empty) element walk is kept, and end := end - (end - begin)
// from the words read again after the call (the iterator word at +0x20 of the frame is a dead store). v0 = that new end.
// Frame 0x40: s0 at +0x30, ra at +0x38.
int32_t CSceneControl_vfn_12(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x38, w114::kRa);
    const uint32_t s0 = self.addr + 0x14u;
    ::ga2::store<uint32_t>(frame.addr(), at<uint32_t>(s0 + 8u));
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, at<uint32_t>(s0 + 4u));
    (void)Common_ReleasePointerRecordsBackward_C06079(gptr<uint32_t>(frame.addr()), gptr<uint32_t>(frame.addr() + 0x10u), 0u);
    const uint32_t begin = at<uint32_t>(s0 + 4u);
    const uint32_t end = at<uint32_t>(s0 + 8u);
    ::ga2::store<uint32_t>(frame.addr() + 0x20u, begin);
    if (begin != end)
    {
        uint32_t walk = begin + 8u;
        while (walk != end)
            walk += 8u;
    }
    const uint32_t result = at<uint32_t>(s0 + 8u) - (end - begin);
    at<uint32_t>(s0 + 8u) = result;
    return static_cast<int32_t>(result);
}

GA2_END_DISC_NS
