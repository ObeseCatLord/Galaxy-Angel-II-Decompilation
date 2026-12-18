// Wave t91, common: the four-entry flag test C00670. The name is descriptive (no symbol).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00127130, mugen-1 0x00127320, mugen-2 0x001271b0, eigou-1 0x00127460, eigou-2 0x00127320; cluster C00670
// Descriptive name: 1 when bit 0 of the first word of any of the four entries (0x48 bytes apart, from self + 0xa8; self + 0xd0 on
// eigou-1) is set, else 0.
int32_t Common_AnyEntryActive_C00670(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0xD0u;
#else
    constexpr uint32_t kFirst = 0xA8u;
#endif
    uint32_t entry = self.addr + kFirst;
    for (int32_t index = 0; index < 4; ++index)
    {
        if ((::ga2::field<uint32_t>(::ga2::gptr<void>(entry), 0) & 1u) != 0u)
            return 1;
        entry += 0x48u;
    }
    return 0;
}

GA2_END_DISC_NS
