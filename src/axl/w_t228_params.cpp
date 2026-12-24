// orig mugen-1 0x002598f8, eigou-1 0x002665f8, eigou-2 0x0025a968; cluster C04949
// Installs the render parameters the feature word asks for, once each: parameter 10 (feature 0x80, bit 8 of the state)
// and parameter 3 from the three normalised rows (bit 0x10). Returns 1.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int32_t Axl_InstallRenderParamsAndAxes_C04949()
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    const uint32_t state = kData_Obj_ParamState_t228;
    const uint32_t feature = at<uint32_t>(kData_Word_ParamFeatures_t228);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    if ((feature & 0x80u) != 0u && (at<uint32_t>(state) & 8u) == 0u)
    {
        (void)Axl_SetRenderParam_C04723(10u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(state + 0x2e0u))));
        at<uint32_t>(state) = at<uint32_t>(state) | 8u;
    }
    if ((at<uint32_t>(state) & 0x10u) != 0u)
        return 1;
    for (uint32_t i = 0; i < 3u; ++i)
    {
        vu::Vec vf4 = vu::lqc2(state + 0x10u + 0x10u * i);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25, vu::bits(vu::q())); // cfc2.ni t9, Q
        const float inverse = ::ga2::fdivS(1.0f, vu::q());
        const uint32_t source = state + 0x150u + 0x10u * i;
        const uint32_t row = sp + 0x10u * i;
        const float x = at<float>(source);
        const float y = at<float>(source + 4u);
        const float z = at<float>(source + 8u);
        at<float>(row + 8u) = z * inverse;
        at<float>(row) = x * inverse;
        at<float>(row + 4u) = y * inverse;
    }
    (void)Axl_SetRenderParam_C04723(3u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp))));
    at<uint32_t>(state) = at<uint32_t>(state) | 0x10u;
    return 1;
}
#endif
GA2_END_DISC_NS
