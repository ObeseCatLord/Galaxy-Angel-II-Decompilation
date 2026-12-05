// Angle tables of the common library (wave t9): both functions run Common_UnwrapAngles5 on five input angles into 16 keys
// and then interpolate the 16 ints of kData_AngleKeyTable_2bae00 over the whole circle, one entry per degree (C00935) or per
// half degree (C00936). Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The table search both functions share: the interpolated float for position `pos` (the original's f0), 0 when no
    // interval of the 16 keys holds it. The keys are compared as signed ints (slt), the table ints are converted to float.
    float interpolate(gptr<int32_t> keys, int32_t pos)
    {
        float f0 = 0.0f;
        uint32_t a1 = 0u;
        uint32_t a3 = kData_AngleKeyTable_2bae00;
        uint32_t v1 = keys.addr;
        for (;;)
        {
            const int32_t a2 = at<int32_t>(v1);
            if (pos < a2)
                a1 = a1 + 1u;
            else
            {
                const int32_t a0 = at<int32_t>(v1 + 4u);
                if (a0 < pos)
                    a1 = a1 + 1u;
                else
                {
                    const int32_t t0 = at<int32_t>(a3);
                    const int32_t t1 = at<int32_t>(a3 + 4u);
                    const float f2 = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(pos) - static_cast<uint32_t>(a2)));
                    const float f3 = static_cast<float>(t0);
                    const float f1 = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(a0) - static_cast<uint32_t>(a2)));
                    float f0v = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(t1) - static_cast<uint32_t>(t0)));
                    f0v = f0v * f2;
                    f0v = ::ga2::fdivS(f0v, f1);
                    f0 = f0v + f3;
                    return f0;
                }
            }
            a3 = a3 + 4u;
            if (!(a1 < 0xfu))
                return f0;
            v1 = v1 + 4u;
        }
    }
}

// orig zettai 0x00133608, mugen-1 0x00134060, mugen-2 0x00133cc8, eigou-1 0x001341c0, eigou-2 0x00134060; cluster C00935
// Common_UnwrapAngles5(local keys, in) (a1 is passed on untouched); 0 when it rejects the input. Else for each of 360 entries:
// the interpolated table value (see interpolate), brought into [0, 360) by adding or subtracting 360.0, rounded to the
// nearest int (truncation, then +1 when the fraction is at least 0.5) with 360 becoming 0; stored as a word in out. Returns 1.
uint32_t Common_BuildAngleTable360(gptr<int32_t> out, gptr<const int32_t> in)
{
    ::ga2::GuestFrame frame(0x50); // the original's frame size; the 16 keys are at sp + 0
    const gptr<int32_t> keys = frame.ptr<int32_t>(0);
    if (Common_UnwrapAngles5(keys, in) == 0u)
        return 0u;
    uint32_t dst = out.addr;
    int32_t t0 = 0;
    do
    {
        float f1 = interpolate(keys, t0);
        while (f1 < 0.0f)
            f1 = f1 + 360.0f;
        while (360.0f <= f1)
            f1 = f1 - 360.0f;
        int32_t a0 = ::ga2::cvtWS(f1);
        const float f0 = f1 - static_cast<float>(a0);
        if (0.5f <= f0)
            a0 = static_cast<int32_t>(static_cast<uint32_t>(a0) + 1u);
        t0 = t0 + 1;
        if (a0 == 0x168)
            a0 = 0;
        at<int32_t>(dst) = a0;
        dst = dst + 4u;
    } while (t0 < 0x168);
    return 1u;
}

// orig zettai 0x001337b0, mugen-1 0x00134208, mugen-2 0x00133e70, eigou-1 0x00134368, eigou-2 0x00134208; cluster C00936
// Common_UnwrapAngles5(local keys, in) (a1 is passed on untouched); 0 when it rejects the input. Else for each of 720 entries
// (position i, in half degrees): the interpolated table value brought into [0, 720) by adding or subtracting 720.0; the angle
// (value + 90.0) * 0.017453292 * 0.5 (radians, as the bits 0x3c8efa34 are) gives the pair (Axl_Cos, Axl_Sin) stored as two
// floats at out + 8 * i. Returns 1.
uint32_t Common_BuildCosSinTable720(gptr<float> out, gptr<const int32_t> in)
{
    ::ga2::GuestFrame frame(0x90); // the original's frame size; the 16 keys are at sp + 0
    const gptr<int32_t> keys = frame.ptr<int32_t>(0);
    if (Common_UnwrapAngles5(keys, in) == 0u)
        return 0u;
    const float f21 = ::ga2::floatFromBits(0x3c8efa34u);
    uint32_t dst = out.addr;
    int32_t s1 = 0;
    do
    {
        float f0 = interpolate(keys, s1);
        while (f0 < 0.0f)
            f0 = f0 + 720.0f;
        while (720.0f <= f0)
            f0 = f0 - 720.0f;
        float f20 = f0 + 90.0f;
        s1 = s1 + 1;
        f20 = f20 * f21;
        f20 = f20 * 0.5f;
        const float c = Axl_Cos(f20);
        at<float>(dst) = c;
        const float s = Axl_Sin(f20);
        at<float>(dst + 4u) = s;
        dst = dst + 8u;
    } while (s1 < 0x2d0);
    return 1u;
}
GA2_END_DISC_NS
