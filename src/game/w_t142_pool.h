#pragma once
// Wave t142: the pieces the slg_sys_modelcol_to_rescache gap routines share (an effect manager at object + 0x60 with a
// free list head at +8 and an active list tail at +0xC; the nodes carry prev at +0x70, next at +0x74 and a vtable at +0x78).
// The names are descriptive (no symbols for this area); every number is the listing's.
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

namespace t142
{
    using ::ga2::at;
    using ::ga2::gptr;

    inline uint64_t gpr(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }

    // The listing's sequence: a1 = [m + 8]; with a1 == 0 the result is 0; else the node leaves the free list
    // ([m + 8] = [a1 + 0x74]), joins the active list as its new tail ([tail + 0x70] = a1 when there is a tail; [a1 + 0x74] =
    // tail; [a1 + 0x70] = 0; [m + 0xC] = a1) and its vtable entry at +0x10 (short adjustment, function) is called with
    // a0 = a1 + adjustment. Returns the node (s-register value of the original).
    inline uint32_t popAndConstruct(uint32_t m)
    {
        const uint32_t a1 = at<uint32_t>(m + 8u);
        if (a1 == 0u)
            return 0u;
        uint32_t v0 = at<uint32_t>(a1 + 0x74u);
        uint32_t v1 = at<uint32_t>(m + 0xCu);
        at<uint32_t>(m + 8u) = v0;
        if (v1 != 0u)
        {
            at<uint32_t>(v1 + 0x70u) = a1;
            v1 = at<uint32_t>(m + 0xCu);
        }
        v0 = at<uint32_t>(a1 + 0x78u);
        at<uint32_t>(a1 + 0x74u) = v1;
        v0 += 0x10u;
        at<uint32_t>(a1 + 0x70u) = 0u;
        const int32_t adjust = at<int16_t>(v0);
        at<uint32_t>(m + 0xCu) = a1;
        const uint32_t target = at<uint32_t>(v0 + 4u);
        ::ga2::call<void(gptr<void>)>(target, gptr<void>(a1 + static_cast<uint32_t>(adjust)));
        return a1;
    }
}
