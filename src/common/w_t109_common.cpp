// Wave t109, common: two routines of the file cache and its sibling table walkers (names descriptive, no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0010d180, mugen-1 0x0010d1e8, mugen-2 0x0010d200, eigou-1 0x0010d1e8, eigou-2 0x0010d1e8; cluster C00210
// descriptive name (string common/fcache.c of the file cache, wave t9): 1 when the cache is enabled (flag word kData_FcacheEnabled_4e90e8
// non-zero) and an entry of the list (head word kData_FcacheHead_4e90ec, next at +0x88) has the name `name` (Libc_strcmp of name with
// the entry itself equal to 0); 0 otherwise. The sibling of the lookup helper in C00206 / C00211.
uint32_t Common_FcacheHasEntry_C00210(gptr<const char> name)
{
    if (at<uint32_t>(kData_FcacheEnabled_4e90e8) == 0u)
        return 0u;
    uint32_t entry = at<uint32_t>(kData_FcacheHead_4e90ec);
    while (entry != 0u)
    {
        if (Libc_strcmp(name, gptr<const char>(entry)) == 0)
            return 1u;
        entry = field<uint32_t>(gptr<void>(entry), 0x88);
    }
    return 0u;
}

// orig zettai 0x001074f0, mugen-1 0x00107550, mugen-2 0x00107578, eigou-1 0x00107550, eigou-2 0x00107550; cluster C00141
// descriptive name: self holds a vector of 16 byte elements (begin at +4, end at +8); Common_WalkTreeHandleValues_C00129 runs on every
// element in order. The begin word is read again before every element (the call can move it); the count is the signed difference of
// the words shifted right by four (arithmetic, 32 bit). Returns nothing (the original leaves the last compare in v0).
void Common_WalkTreesOfVector16_C00141(gptr<void> self)
{
    const int32_t count = (static_cast<int32_t>(field<uint32_t>(self, 8) - field<uint32_t>(self, 4))) >> 4;
    if (count <= 0)
        return;
    int32_t index = 0;
    uint32_t begin = field<uint32_t>(self, 4);
    do
    {
        const uint32_t offset = static_cast<uint32_t>(index) << 4;
        index += 1;
        Common_WalkTreeHandleValues_C00129(gptr<void>(begin + offset));
        begin = field<uint32_t>(self, 4);
    } while (index < count);
}
GA2_END_DISC_NS
