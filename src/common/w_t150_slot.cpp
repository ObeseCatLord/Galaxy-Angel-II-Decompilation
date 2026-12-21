// Wave t150, common: C00356 (calls vtable slot 0x58 of each of sixteen member objects).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1145a8, mugen-1 0x114670, mugen-2 0x114628, eigou-1 0x114670, eigou-2 0x114670; cluster C00356
// descriptive name: unless the word +0x40 of self is non-zero, goes through the sixteen words at self+0 .. +0x3c; each non-null one
// is an object whose vtable entry at +0x58 (halfword adjustment, function word at +4) is called (jalr) with the object adjusted by
// the halfword in a0. The next word is read after the call. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Common_CallSlot58OfSixteenObjects_C00356(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    if (field<uint32_t>(self, 0x40u) != 0u)
        return;
    for (uint32_t index = 0; index < 16u; ++index)
    {
        const uint32_t object = at<uint32_t>(self.addr + 4u * index);
        if (object == 0u)
            continue;
        const uint32_t entry = at<uint32_t>(object) + 0x58u;
        const int16_t adjust = at<int16_t>(entry);
        ::ga2::call<uint64_t(int32_t)>(at<uint32_t>(entry + 4u), static_cast<int32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    }
}
GA2_END_DISC_NS
