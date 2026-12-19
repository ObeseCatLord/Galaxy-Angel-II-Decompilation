// Wave t117, game: C03885 (is a point inside one of an object's rectangles or ring sectors). No symbols: the name is descriptive.
// The listings of the five discs differ in addresses only.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
    uint32_t freg(unsigned number)
    {
        const float value = ::ga2::g_env.ctx->f[number];
        uint32_t bits;
        __builtin_memcpy(&bits, &value, 4);
        return bits;
    }
}

// orig zettai 0x001f0c60, mugen-1 0x0020a088, mugen-2 0x001f2718, eigou-1 0x002166b0, eigou-2 0x0020ade8; cluster C03885
// Descriptive name: 1 when the point (x, y) lies in one of the object's shapes, else 0. First the `count` (signed word at +0x18)
// rectangles of 0x10 bytes from +0x1c (x, y, width, height): inside when rx <= x < rx + width and ry <= y < ry + height. Then
// the `count` (signed word at +0x3c) ring sectors of 0x14 bytes from +0x40 (centre x, centre y, radius, lower angle, upper
// angle): inside when (x - cx)^2 + (y - cy)^2 < radius^2 and the heading atan2(y - cy, x - cx) (Libc_Atan2fWrapper_C05484),
// brought by whole turns of 2pi (0x40c90fda) into the interval, is at most the upper angle: a heading below the lower angle gets
// 2pi added until it is not below it, then must be <= upper; otherwise 2pi is subtracted while it is above the upper angle, then
// it must be >= lower. The original keeps x in f21 and y in f20 (saved at +0x28 and +0x20 of its 0x30 frame; s0 at 0, s1 at 8,
// s2 at 0x10, ra at 0x18). Float comparisons are the plain single-precision ones.
uint32_t Game_PointInShapes_C03885(gptr<void> self, float x, float y)
{
    ::ga2::GuestFrame frame(0x30u);
    store<uint64_t>(frame.addr() + 8u, reg(17u));
    store<uint32_t>(frame.addr() + 0x28u, freg(21u));
    store<uint32_t>(frame.addr() + 0x20u, freg(20u));
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 0x10u, reg(18u));
    store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    const int32_t rectangles = field<int32_t>(self, 0x18u);
    for (int32_t index = 0; index < rectangles; ++index)
    {
        const uint32_t record = self.addr + 0x1Cu + 0x10u * static_cast<uint32_t>(index);
        const float left = ::ga2::at<float>(record);
        if (!(left <= x))
            continue;
        if (!(x < left + ::ga2::at<float>(record + 8u)))
            continue;
        const float top = ::ga2::at<float>(record + 4u);
        if (!(top <= y))
            continue;
        if (y < top + ::ga2::at<float>(record + 0xCu))
            return 1u;
    }
    const int32_t sectors = field<int32_t>(self, 0x3Cu);
    for (int32_t index = 0; index < sectors; ++index)
    {
        const uint32_t record = self.addr + 0x40u + 0x14u * static_cast<uint32_t>(index);
        const float dx = x - ::ga2::at<float>(record);
        const float dy = y - ::ga2::at<float>(record + 4u);
        const float radius = ::ga2::at<float>(record + 8u);
        const float radiusSquared = radius * radius;
        const float distanceSquared = dx * dx + dy * dy;
        if (!(distanceSquared < radiusSquared))
            continue;
        float heading = Libc_Atan2fWrapper_C05484(dy, dx);
        const float lower = ::ga2::at<float>(record + 0xCu);
        const float twoPi = floatFromBits(0x40C90FDAu);
        const float upper = ::ga2::at<float>(record + 0x10u);
        if (heading < lower)
        {
            heading = heading + twoPi;
            while (heading < lower)
                heading = heading + twoPi;
            if (heading <= upper)
                return 1u;
        }
        else
        {
            if (!(upper < heading))
                return 1u;
            heading = heading - twoPi;
            while (upper < heading)
                heading = heading - twoPi;
            if (lower <= heading)
                return 1u;
        }
    }
    return 0u;
}

GA2_END_DISC_NS
