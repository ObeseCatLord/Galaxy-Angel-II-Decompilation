// t164, common/game: the bounded VM word store C04511, the direction-to-angles conversion C00766 and the release of a listed
// object C02289.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/data_addr_wave_t164.h"
#include "ga2/field.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00189990, mugen-1 0x00196fc0, mugen-2 0x0018b430, eigou-1 0x0019c670, eigou-2 0x00197b20; cluster C02289
// descriptive name: the object word +0x60 leaves the list at +4 of the global holder (Common_RemoveWordFromList28_C00429); the
// object (word read again) is deleted through the thunk slot +8 of its vtable (+0x1c) with 3 (jalr); the pool node +0x64 is
// released (Common_ReleasePoolNode_C00195). Frame 0x10: s0 +0, ra +8.
void Game_ReleaseListedObject_C02289(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 31u);
    const uint32_t cursor = self.addr + 0x60u; // s0
    const uint32_t holder = at<uint32_t>(kData_Ptr_C02289_Holder_t164);
    Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(holder + 4u)), at<uint32_t>(cursor));
    if (const uint32_t object = at<uint32_t>(cursor); object != 0u)
    {
        const t115::Slot slot = t115::slotIn(object, at<uint32_t>(object + 0x1cu) + 8u);
        ::ga2::call<void(gptr<void>, int32_t)>(slot.function, gptr<void>(slot.self), 3);
    }
    if (const uint32_t node = at<uint32_t>(cursor + 4u); node != 0u)
        Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))));
}

// orig zettai 0x0012c450, mugen-1 0x0012ccc8, mugen-2 0x0012cb10, eigou-1 0x0012ce28, eigou-2 0x0012ccc8; cluster C00766
// descriptive name: pitch and yaw of the direction `in` (floats x +0, y +4, z +8) into `out`: out[2] = 0, out[1] = atan2f(x, z)
// (C05484), out[0] = -atan2f(y, sqrt.s(z*z + x*x)). `in` is read again after out[1] is stored.
void Common_PitchYawOfDirection_C00766(gptr<float> out, gptr<float> in)
{
    at<uint32_t>(out.addr + 8u) = 0u;
    const float x = at<float>(in.addr);
    const float z = at<float>(in.addr + 8u);
    at<float>(out.addr + 4u) = Libc_Atan2fWrapper_C05484(x, z);
    float zz = at<float>(in.addr + 8u);
    float xx = at<float>(in.addr);
    zz = zz * zz;
    xx = xx * xx;
    zz = zz + xx;
    const float horizontal = sqrtf(fabsf(zz)); // sqrt.s (FPU_SQRT_S)
    const float pitch = Libc_Atan2fWrapper_C05484(at<float>(in.addr + 4u), horizontal);
    at<float>(out.addr) = -pitch;
}

// orig zettai 0x00220b00, mugen-1 0x0023a528, mugen-2 0x002225b0, eigou-1 0x00247228, eigou-2 0x0023b598; cluster C04511
// descriptive name (asn/asn_vm.c; called by Asn_InitVm): when 0 <= index (whole register) < the count +0x6c, word `index` of the
// array +0x74 gets `value` and the result is 1; otherwise 0. (The cluster's span also holds the matching getter at +0x38, a
// function of its own that this entry does not reach.)
int32_t Asn_SetVmWord_C04511(gptr<void> vm, int64_t index, uint32_t value)
{
    if (index < 0)
        return 0;
    if (!(index < static_cast<int64_t>(field<int32_t>(vm, 0x6cu))))
        return 0;
    const uint32_t array = field<uint32_t>(vm, 0x74u);
    at<uint32_t>(array + (static_cast<uint32_t>(index) << 2)) = value;
    return 1;
}
GA2_END_DISC_NS
