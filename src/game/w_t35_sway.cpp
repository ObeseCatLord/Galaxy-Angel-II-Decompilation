// Wave t35, game: sway rotation of an object from two sine terms (cluster C01840).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    using t35vu::makeIdentity;

    // (value / 2pi) fractional part times 2pi, wrapped into (-pi, pi]
    float wrapAngle(float x, uint32_t scratch)
    {
        const float twoPi = floatFromBits(0x40C90FDAu);
        const float pi = floatFromBits(0x40490FDAu);
        float f = Libc_modff(::ga2::fdivS(x, twoPi), gptr<float>(scratch)) * twoPi;
        if (pi < f)
            f = f - twoPi;
        else if (f <= -pi)
            f = f + twoPi;
        return f;
    }
}

// orig zettai 0x0016b090, mugen-1 0x00175ab0, mugen-2 0x0016cb30, eigou-1 0x00179770, eigou-2 0x001765d0; cluster C01840
// descriptive name: builds in the object at +0xd0 (4x4 matrix) the product of two rotations that sway by sin(): the record
// is the 0x38 byte entry `slot` of the table at the word +4 of the 16 byte entry `table` of kData_Ptr_4e6598; when its word
// +8 is not 0 both amplitudes are scaled by 1 - time / its float +4. Rotation one turns by amp1 * sin(wrap(freq1 * time + the
// record float +0x20)) about the axis at the object +0x120, rotation two by amp2 * sin(wrap(freq2 * time + the record float
// +0x34)) about the axis at +0x130 (wrap: fraction of the angle / 2pi times 2pi, into (-pi, pi]). The stack matrices, vf4 .. vf9
// and ACC are left as the original leaves them.
void Game_BuildSwayMatrix_C01840(float time, float amp1, float freq1, float amp2, float freq2, gptr<void> object, int32_t table,
                                 int32_t slot)
{
    ::ga2::GuestFrame frame(0x1a0);
    const uint32_t sp = frame.addr();
    const uint32_t byTable = static_cast<uint32_t>(table) << 4;
    const uint32_t bySlot = static_cast<uint32_t>(slot) * 0x38u;
    auto record = [&]() {
        const uint32_t entry = at<uint32_t>(kData_Ptr_4e6598) + byTable;
        return gptr<void>(field<uint32_t>(gptr<void>(entry), 4) + bySlot);
    };
    makeIdentity(sp);
    makeIdentity(sp + 0x40u);
    float f21 = amp1, f23 = amp2;
    {
        const gptr<void> r = record();
        if (field<uint32_t>(r, 8) != 0u)
        {
            const float f0 = ::ga2::fdivS(time, field<float>(r, 4));
            const float f1 = floatFromBits(0x3F800000u) - f0;
            f23 = f23 * f1;
            f21 = f21 * f1;
        }
    }
    const uint32_t m90 = sp + 0x90u, quat = sp + 0x80u, scratch = sp + 0xd0u, me0 = sp + 0xe0u;
    makeIdentity(m90);
    Axl_QuatIdentity(gptr<float>(quat));
    {
        const float f1 = freq1 * time;
        const float f12 = f1 + field<float>(record(), 0x20);
        const float angle = wrapAngle(f12, scratch);
        const float s = Libc_sinf(angle);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(object.addr + 0x120u), f21 * s);
        Axl_QuatToMatrix(gptr<float>(m90), gptr<float>(quat));
    }
    makeIdentity(me0);
    Axl_QuatIdentity(gptr<float>(quat));
    {
        const float f1 = freq2 * time;
        const float f12 = f1 + field<float>(record(), 0x34);
        const float angle = wrapAngle(f12, scratch);
        const float s = Libc_sinf(angle);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(object.addr + 0x130u), f23 * s);
        Axl_QuatToMatrix(gptr<float>(me0), gptr<float>(quat));
    }
    makeIdentity(object.addr + 0xd0u);
    t35vu::multiplyRows(m90, me0, object.addr + 0xd0u, 4);
}
GA2_END_DISC_NS
