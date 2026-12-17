// Wave t45, game: the first triangle record a ray hits (cluster C01788).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00167840, mugen-1 0x00172228, mugen-2 0x001692e0, eigou-1 0x00175ef8, eigou-2 0x00172d48; cluster C01788
// descriptive name: the word at self is a header whose word +0xc is a record count and +8 the records (0x40 bytes each, the
// inverse basis of Game_RayTriangleDistance_C01789). For each record in turn the distance to the ray (origin p, direction
// d, largest distance limit) is taken; the first one that is not below 0.0 is returned. When none is (or there is no record)
// the last distance (-1.0 for no record) is returned. The original copies the twelve basis words the callee reads to its
// frame (dead stack); the record itself is passed here. (The callee's register use: the basis is read through the second
// integer argument register of the original, the first one is not used.)
float Game_FirstRayHit_C01788(float limit, gptr<void> self, gptr<float> p, gptr<float> d)
{
    float result = -1.0f;
    int32_t i = 0;
    const gptr<void> header0(field<uint32_t>(self, 0));
    if (field<int32_t>(header0, 0xc) <= 0)
        return result;
    for (;;)
    {
        const gptr<void> header(field<uint32_t>(self, 0));
        const gptr<void> record(field<uint32_t>(header, 8) + (static_cast<uint32_t>(i) << 6));
        i += 1;
        result = Game_RayTriangleDistance_C01789(limit, 0u, record, p, d);
        if (0.0f <= result)
            return result;
        const gptr<void> again(field<uint32_t>(self, 0));
        if (!(i < field<int32_t>(again, 0xc)))
            return result;
    }
}
GA2_END_DISC_NS
