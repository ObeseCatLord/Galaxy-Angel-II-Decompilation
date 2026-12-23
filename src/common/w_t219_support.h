// t219: the frame saves and the integer-to-float conversion shared by this slice's files.
#pragma once
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w219
{
    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    // swc1 $f<number>, offset($sp).
    inline void saveF(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }
    // bltz r; mtc1 r; cvt.s.w - and for a negative register the halve-and-double arm (the 64-bit sign decides, the
    // conversion reads the low word).
    inline float toFloat(int64_t r)
    {
        const uint32_t low = static_cast<uint32_t>(r);
        if (r >= 0)
            return static_cast<float>(static_cast<int32_t>(low));
        const float half = static_cast<float>(static_cast<int32_t>((low >> 1) | (low & 1u)));
        return half + half;
    }
}
GA2_END_DISC_NS
