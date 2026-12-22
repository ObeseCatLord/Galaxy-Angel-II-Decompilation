// t189: installs the render parameters that the feature bits ask for and that are not installed yet. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    uint64_t sxParam189(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // Feature bits (word +4) 0xc00: parameter 8 from +0x230; 4: parameter 5 from +0x240; 0x100: parameter 9 from +0x2a0.
    // Each once (bits 1, 2, 4 of the block's word +0).
    void installParams189()
    {
        const uint32_t block = kData_Obj_ParamState_t189;
        const uint32_t features = kData_Obj_ParamFlags_t189 + 4u;
        if ((at<uint32_t>(features) & 0xc00u) != 0u && (at<uint32_t>(block) & 1u) == 0u)
        {
            (void)Axl_SetRenderParam8_C04748(sxParam189(block + 0x230u));
            at<uint32_t>(block) = at<uint32_t>(block) | 1u;
        }
        if ((at<uint32_t>(features) & 4u) != 0u && (at<uint32_t>(block) & 2u) == 0u)
        {
            (void)Axl_SetRenderParam_C04723(5u, sxParam189(block + 0x240u));
            at<uint32_t>(block) = at<uint32_t>(block) | 2u;
        }
        if ((at<uint32_t>(features) & 0x100u) != 0u && (at<uint32_t>(block) & 4u) == 0u)
        {
            (void)Axl_SetRenderParam_C04723(9u, sxParam189(block + 0x2a0u));
            at<uint32_t>(block) = at<uint32_t>(block) | 4u;
        }
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0023f2e0, mugen-2 0x00240d90; cluster C07256
// v0 = 1. Frame 0x20.
int32_t Axl_InstallRenderParams_C07256()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    installParams189();
    return 1;
}
#else
// orig mugen-1 0x002583d0, eigou-1 0x002650d0, eigou-2 0x00259440; cluster C04929
// As C07256, then once (bit 0x10): parameter 3 from the three rows at +0x150 (stride 0x10, x y z), row i divided by the
// length of the vector +0x10 + 0x10*i (VU0 vsqrt); the rows are built on the frame at +0 (their w words are not written).
// v0 = 1. Frame 0x60.
int32_t Axl_InstallRenderParamsAndAxes_C04929()
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t sp = frame.addr();
    installParams189();
    const uint32_t block = kData_Obj_ParamState_t189;
    if ((at<uint32_t>(block) & 0x10u) == 0u)
    {
        for (uint32_t i = 0; i < 3u; ++i)
        {
            vu::Vec vf4 = vu::lqc2(block + 0x10u + 0x10u * i);
            vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
            vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
            vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
            vu::set(4, vf4);
            vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
            t35vu::setGprLow(25, vu::bits(vu::q())); // cfc2.ni t9, Q
            const float inverse = ::ga2::fdivS(1.0f, vu::q());
            const uint32_t source = block + 0x150u + 0x10u * i;
            const uint32_t row = sp + 0x10u * i;
            const float y = at<float>(source + 4u);
            const float x = at<float>(source);
            const float z = at<float>(source + 8u);
            at<float>(row + 8u) = z * inverse;
            at<float>(row) = x * inverse;
            at<float>(row + 4u) = y * inverse;
        }
        (void)Axl_SetRenderParam_C04723(3u, sxParam189(sp));
        at<uint32_t>(block) = at<uint32_t>(block) | 0x10u;
    }
    return 1;
}
#endif
GA2_END_DISC_NS
