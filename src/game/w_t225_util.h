// t225: register saves and the unsigned-to-float conversion shared by the natives of this slice.
#pragma once
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w225
{
    inline uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The compiler's unsigned-to-float: a value with the sign bit set is halved (keeping the low bit), converted and
    // doubled.
    inline float u32ToFloat(uint32_t v)
    {
        if (static_cast<int32_t>(v) >= 0)
            return static_cast<float>(static_cast<int32_t>(v));
        const float half = static_cast<float>(static_cast<int32_t>((v >> 1) | (v & 1u)));
        return half + half;
    }

    // swc1 $f<number>, offset($sp) of the prologue.
    inline void saveFloat(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }
}
GA2_END_DISC_NS
