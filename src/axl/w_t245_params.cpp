// Multitexture clump parameter initialization.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t228.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x240638, mugen-2 0x2420e8; cluster C07262
// Initialize render parameter 10 once when the multitexture flag is set.
uint32_t Axl_InitMultiTextureParams_C07262()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    constexpr uint32_t flags = kData_Word_ParamFeatures_t228, object = kData_Obj_ParamState_t228;
    if ((::ga2::load<uint32_t>(flags) & 0x80u) != 0u && (::ga2::load<uint32_t>(object) & 8u) == 0u)
    {
        (void)Axl_SetRenderParam_C04723(10u, object + 0x2e0u);
        ::ga2::store<uint32_t>(object, ::ga2::load<uint32_t>(object) | 8u);
    }
    return 1u;
}
#endif
GA2_END_DISC_NS
