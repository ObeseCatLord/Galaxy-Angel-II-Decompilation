#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
struct C01259Globals { uint32_t source, destination; };
constexpr C01259Globals kC01259Globals[5]={
    {0x2b645cu,0x2bcf28u},
    {0x2d295cu,0x2d9428u},
    {0x2b7f5cu,0x2bea28u},
    {0x2e09dcu,0x2e74a8u},
    {0x2d39dcu,0x2da4d0u}
};
}

// orig zettai 0x149478, mugen-1 0x14c6e0, mugen-2 0x149ce0, eigou-1 0x14db38, eigou-2 0x14d2f8; cluster C01259
// CScene_Adv::vfn_1: copy the disc-local transition word in the jal delay slot, then call C01255(self, mode).
void CScene_Adv_vfn_1_C01259(gptr<void> self, int64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kRa);
    store<uint32_t>(kC01259Globals[GA2_DISC].destination,static_cast<uint32_t>(load<int32_t>(kC01259Globals[GA2_DISC].source)));
    C01255(self,mode);
}
#endif
GA2_END_DISC_NS
