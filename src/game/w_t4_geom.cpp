// Screen projection and the map segment test of the game proper (wave t4). Names are descriptive (no symbols); the
// objects are named by offset only.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig zettai 0x001655c8, mugen-1 0x0016f890, mugen-2 0x00167068, eigou-1 0x00173560, eigou-2 0x001703b0; cluster C01708
// Projects the point v by the matrix Game_FieldAddr4C0(the game object, the word kData_GamePtr_2cca6c) names (sceVu0ApplyMatrix
// into a frame local) and stores the screen position: out[0] = x / w - 2048.0 + 320.0, out[1] = y / w - 2048.0 + 240.0, both 0
// when w is 0. The first argument is not used.
void Game_ProjectPointToScreen(gptr<void> self, gptr<float> v, gptr<float> out)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the transformed point is at sp + 0
    const gptr<float> p = frame.ptr<float>(0);
    sceVu0ApplyMatrix(p, gptr<float>(Game_FieldAddr4C0(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c))).addr), v);
    const float w = field<float>(gptr<void>(p.addr), 0xC);
    if (w == 0.0f)
    {
        const float zero = floatFromBits(0u);
        out[1] = zero;
        out[0] = zero;
    }
    else
    {
        const float f2048 = floatFromBits(0x45000000u);
        float f0 = ::ga2::fdivS(field<float>(gptr<void>(p.addr), 4), w);
        float f1 = ::ga2::fdivS(field<float>(gptr<void>(p.addr), 0), w);
        f0 = f0 - f2048;
        f0 = f0 + floatFromBits(0x43700000u); // 240.0
        f1 = f1 - f2048;
        out[1] = f0;
        f1 = f1 + floatFromBits(0x43A00000u); // 320.0
        out[0] = f1;
    }
}

// orig zettai 0x00166f50, mugen-1 0x001718e8, mugen-2 0x001689f0, eigou-1 0x001755b8, eigou-2 0x00172408; cluster C01768
// slg_sys_mapattr (program path in the cluster table): walks the records of 0x20 bytes (count at +0x1c, array pointer at +0x18;
// +0x24 and +0x20 on mugen-1, eigou-1 and eigou-2) and returns 1 for the first whose segment (floats 0..3: x1, y1, x2, y2)
// crosses the segment (ax, ay)-(bx, by), by the two products of cross-product signs, copying the record's floats 4 and 5 to
// out when out is not 0; 0 when none does.
int32_t Game_FindCrossingMapSegment(float ax, float ay, float bx, float by, gptr<void> self, gptr<float> out)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kArray = 0x18, kCount = 0x1C;
#else
    constexpr uint32_t kArray = 0x20, kCount = 0x24;
#endif
    const int32_t count = field<int32_t>(self, kCount);
    if (count <= 0)
        return 0;
    uint32_t rec = field<uint32_t>(self, kArray);
    const float zero = floatFromBits(0u);
    int32_t i = 0;
    do
    {
        const gptr<void> r(rec);
        const float f7 = field<float>(r, 0), f6 = field<float>(r, 4), f9 = field<float>(r, 8), f8 = field<float>(r, 0xC);
        float f3 = f7 - ax;
        float f0 = ay - f6;
        float f2 = f9 - f7;
        float f1 = f8 - f6;
        float f4 = by - f6;
        float f5 = f7 - bx;
        f0 = f2 * f0;
        f3 = f1 * f3;
        f2 = f2 * f4;
        f1 = f1 * f5;
        f0 = f0 + f3;
        f3 = f2 + f1;
        f0 = f0 * f3;
        int32_t hit = 0;
        if (!(zero < f0))
        {
            f2 = bx - ax;
            f1 = by - ay;
            f5 = f6 - ay;
            f4 = ax - f7;
            f3 = f8 - ay;
            f0 = ax - f9;
            f3 = f2 * f3;
            f0 = f1 * f0;
            f2 = f2 * f5;
            f1 = f1 * f4;
            f3 = f3 + f0;
            f0 = f2 + f1;
            f0 = f0 * f3;
            if (!(zero < f0))
                hit = 1;
        }
        if (hit != 0)
        {
            if (out.addr != 0u)
            {
                out[0] = field<float>(r, 0x10);
                out[1] = field<float>(r, 0x14);
            }
            return 1;
        }
        ++i;
        rec += 0x20u;
    } while (i < count);
    return 0;
}
GA2_END_DISC_NS
