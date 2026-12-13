#pragma once
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
namespace detail
{
    // A parked scan returns through a separately dispatched caller continuation.
    uint32_t scanGap(::ga2::gptr<void> self, float t, bool &fragmented);
}
GA2_END_DISC_NS
