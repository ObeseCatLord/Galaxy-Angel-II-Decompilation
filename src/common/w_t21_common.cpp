// Common-library function of wave t21 (C00669, present on mugen-1, eigou-1 and eigou-2 only).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig mugen-1 0x00127298, eigou-1 0x001273d8, eigou-2 0x00127298; cluster C00669
// Classifies slot (id & 0xff) of the four 0x48-byte slots of the object: 0 when id is 0 (the whole 64-bit register), the
// slot number is not below 4, the slot's id word differs from id (the sign-extended word is compared with the whole
// register), or neither flag bit is set; 3 when flag bit 1 is set; otherwise Common_LookupMaskedByte48 of the slot's
// index word decides: 2 when it returned 1, else 1 (flag bit 0). Descriptive name; the slot layout differs on eigou-1
// (flags +0xd0, id +0xd8, index word +0xfc) from mugen-1/eigou-2 (flags +0xa8, id +0xb0, index word +0xd4).
int32_t Common_ClassifySlot(gptr<void> self, int64_t id)
{
    if (id == 0)
        return 0;
    const uint32_t slot = static_cast<uint32_t>(id) & 0xffu;
    if (!(slot < 4u))
        return 0;
    const uint32_t entry = self.addr + slot * 0x48u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlags = 0xd0u, kId = 0xd8u, kIndex = 0xfcu;
#else
    constexpr uint32_t kFlags = 0xa0u + 8u, kId = 0xa0u + 0x10u, kIndex = 0xd4u;
#endif
    if (static_cast<int64_t>(at<int32_t>(entry + kId)) != id)
        return 0;
    const uint32_t flags = at<uint32_t>(entry + kFlags);
    if ((flags & 2u) != 0u)
        return 3;
    if ((flags & 1u) == 0u)
        return 0;
    const int32_t result = Common_LookupMaskedByte48(static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(entry + kIndex))));
    return result != 1 ? 1 : 2;
}
#endif
GA2_END_DISC_NS
