// Wave t132, common: a one-call virtual slot of CSceneControl (C00056).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00103838, mugen-1 0x00103898, mugen-2 0x001038c0, eigou-1 0x00103898, eigou-2 0x00103898; cluster C00056
// CSceneControl vtable slot 10 (db/vtables.tsv hint CSceneControl::vfn_10): the record range [word +0x18, word +0x1c) (the pointer
// pair at this + 0x14 + 4 / + 8; both lw, so compared and passed sign-extended) is walked by Common_CallVirtualOnPointerRecords_C06080
// with the value 0, unless it is empty. The original keeps ra at +0 of a 0x10 byte frame; no result.
void CSceneControl_vfn_10(::ga2::gptr<void> self)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const int32_t begin = field<int32_t>(self, 0x18u);
    const int32_t end = field<int32_t>(self, 0x1cu);
    if (begin != end)
        (void)Common_CallVirtualOnPointerRecords_C06080(static_cast<uint64_t>(static_cast<int64_t>(begin)),
                                                        static_cast<uint64_t>(static_cast<int64_t>(end)), 0u);
}

GA2_END_DISC_NS
