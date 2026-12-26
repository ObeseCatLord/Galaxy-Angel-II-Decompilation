#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d4cc0u,0x2f13a0u,0x2d6808u,0x2ff530u,0x2f2460u};
constexpr uint32_t kBaseResource[5]={0x2d4d00u,0x2f13e0u,0x2d6848u,0x2ff570u,0x2f24a0u};
constexpr uint32_t kMenuData[5]={0x2d4ce8u,0x2f13c8u,0x2d6830u,0x2ff558u,0x2f2488u};
constexpr uint32_t kEntry[5]={0x1583d8u,0x15e828u,0x159e70u,0x160888u,0x15f258u};
}
// orig zettai 0x1583d8, mugen-1 0x15e828, mugen-2 0x159e70, eigou-1 0x160888, eigou-2 0x15f258; cluster C01513
// Construct a system menu task and initialize it with the selected menu resources.
void Game_ConstructSystemMenu_C01513(gptr<void> self,uint64_t message,uint64_t group,uint32_t source,uint32_t selection)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);
        w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);w114::save(frame,0x20u,w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self,static_cast<uint32_t>(group),0u);
        store<uint32_t>(self.addr+0x2cu,kMenuData[GA2_DISC]);
        store<uint32_t>(self.addr+0x48u,source);store<uint32_t>(self.addr+0x4cu,selection);
        store<uint32_t>(self.addr+0x08u,kVtable[GA2_DISC]);
        store<uint32_t>(self.addr+0x24u,kBaseResource[GA2_DISC]);
        store<uint32_t>(self.addr+0x6cu,0u);store<uint32_t>(self.addr+0x74u,0u);
        store<uint32_t>(self.addr+0x78u,0u);store<uint32_t>(self.addr+0x7cu,0u);
    }
    C01508(self,message);
}
GA2_END_DISC_NS
