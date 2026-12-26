#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
constexpr uint32_t kC04053SelfSlot[5] = {
    0x2cdb80u, 0x2ea1b0u, 0x2cf6a0u, 0x2f82b0u, 0x2eb260u
};
}

// orig zettai 0x149560, mugen-1 0x14c7c8, mugen-2 0x149dc8, eigou-1 0x14dc68, eigou-2 0x14d3e0; cluster C01264
// CScene_Adv::vfn_4: reload the registered post-effect object and forward a1 unchanged to C04053.
void CScene_Adv_vfn_4_C01264(gptr<void>, uint64_t argument)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kRa);
    C04053(gptr<void>(load<uint32_t>(kC04053SelfSlot[GA2_DISC])),argument);
}
#endif
GA2_END_DISC_NS
