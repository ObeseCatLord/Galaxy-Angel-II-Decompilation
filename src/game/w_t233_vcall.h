// t233: the deleting destructor the listings call through a vtable slot: halfword this-adjustment and function word at
// `table` + 8, a1 = 3; some listings also leave the object in a2.
#pragma once
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t233
{
    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    inline uint32_t adjusted(uint32_t object, uint32_t slot)
    {
        return object + static_cast<uint32_t>(static_cast<int32_t>(::ga2::at<int16_t>(slot)));
    }
    // a0 and a1 only
    inline void destroy2(uint32_t object, uint32_t tableAt)
    {
        const uint32_t slot = ::ga2::at<uint32_t>(object + tableAt) + 8u;
        const uint32_t self = adjusted(object, slot);
        const uint32_t function = ::ga2::at<uint32_t>(slot + 4u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(function, sx(self), 3u);
    }
    // a0, a1 and a2 = the object
    inline void destroy3(uint32_t object, uint32_t tableAt)
    {
        const uint32_t slot = ::ga2::at<uint32_t>(object + tableAt) + 8u;
        const uint32_t self = adjusted(object, slot);
        const uint32_t function = ::ga2::at<uint32_t>(slot + 4u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(function, sx(self), 3u, sx(object));
    }
}
GA2_END_DISC_NS
