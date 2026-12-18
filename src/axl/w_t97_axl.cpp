// Wave t97, axl area: C04661, the bounded copy of a string into a fixed buffer. The name is descriptive (no symbol).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t97.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x00229558, mugen-1 0x00242fb0, mugen-2 0x0022b008, eigou-1 0x0024fcb0, eigou-2 0x00244020; cluster C04661
// descriptive name: when Libc_strlen(s) is below 0x80 the string is copied into the buffer kData_ShortStringBuf_2ceef8_t97 with
// Libc_strcpy and 1 is returned; otherwise nothing is copied and the result is 0.
uint32_t Axl_StoreShortString_C04661(gptr<const char> s)
{
    if (Libc_strlen(s) >= 0x80u)
        return 0u;
    (void)Libc_strcpy(gptr<char>(kData_ShortStringBuf_2ceef8_t97), s);
    return 1u;
}
GA2_END_DISC_NS
