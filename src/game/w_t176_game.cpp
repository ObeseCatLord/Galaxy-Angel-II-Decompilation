#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x207c38, mugen-1 0x221468, mugen-2 0x2096e8, eigou-1 0x22e168, eigou-2 0x2224d8; cluster C04220
// descriptive name: when flag bit 0 of word +0x48 is set and the named node's state is 1, turns bit 0 into bit 1 and keeps the
// state block's doubleword at +0x68. 1 when it did.
int32_t Game_LatchAdvNodeTime_C04220(::ga2::gptr<void> self)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x10u);
    if ((field<uint32_t>(self, 0x48u) & 1u) == 0u)
        return 0;
    if (Game_IsAdvNodeStateOne_C04209(self) == 0)
        return 0;
    field<uint32_t>(self, 0x48u) = (field<uint32_t>(self, 0x48u) & 0xfffffffeu) | 2u;
    field<uint64_t>(self, 0x68u) = Axl_GetState64();
    return 1;
}
GA2_END_DISC_NS
