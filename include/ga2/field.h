#pragma once
// A member of a guest object at a documented byte offset: a reference into the guest arena, typed by the member's own
// width. For objects whose structure is not defined in include/ga2/types/ (a handful of members used by one function)
// the offset is the name: `ga2::field<uint32_t>(self, 0x10)` is the original's `*(uint32_t *)(self + 0x10)`.
#include "ga2/guest.h"

namespace ga2
{
    template <class T, class P>
    inline T &field(gptr<P> base, uint32_t byteOffset)
    {
        return *gptr<T>(base.addr + byteOffset);
    }
    // The same for a block at a fixed address (the program's static data).
    template <class T>
    inline T &at(uint32_t address)
    {
        return *gptr<T>(address);
    }
}
