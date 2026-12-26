#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct C01295Data { uint32_t sceneVtable, taskVtable, groupVtable, floatOffset, minusOneOffset, zeroOffsets[9]; };
#if GA2_DISC_IS(ZETTAI)
constexpr C01295Data kC01295{0x2d4920u,0x2d4960u,0x2d4948u,0x17cu,0x188u,{0x158u,0x15cu,0x160u,0x170u,0x174u,0x178u,0x184u,0x18cu,0xe34u}};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C01295Data kC01295{0x2f0f70u,0x2f0fb0u,0x2f0f98u,0x1a4u,0x1b0u,{0x180u,0x184u,0x188u,0x198u,0x19cu,0x1a0u,0x1acu,0x1b4u,0xe68u}};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C01295Data kC01295{0x2d6420u,0x2d6460u,0x2d6448u,0x17cu,0x188u,{0x158u,0x15cu,0x160u,0x170u,0x174u,0x178u,0x184u,0x18cu,0xe34u}};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C01295Data kC01295{0x2ff100u,0x2ff140u,0x2ff128u,0x1b4u,0x1c0u,{0x190u,0x194u,0x198u,0x1a8u,0x1acu,0x1b0u,0x1bcu,0x1c4u,0x96cu}};
#else
constexpr C01295Data kC01295{0x2f2030u,0x2f2070u,0x2f2058u,0x1a4u,0x1b0u,{0x180u,0x184u,0x188u,0x198u,0x19cu,0x1a0u,0x1acu,0x1b4u,0xe68u}};
#endif
}

// C01295: task wrapper; a1 is retained at +0x48, while a2 is the reader passed to C01276.
void C01295(gptr<void> self, gptr<void> payload, gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kRa);

    (void)Common_ConstructTaskBase_C00086(self,0u,0u);
    store<uint32_t>(self.addr+0x48u,payload.addr);
    store<uint32_t>(self.addr+0x08u,kC01295.sceneVtable);
    store<uint32_t>(self.addr+0x24u,kC01295.taskVtable);
    store<uint32_t>(self.addr+0x2cu,kC01295.groupVtable);
    store<float>(self.addr+kC01295.floatOffset,-1.0f);
    store<uint32_t>(self.addr+kC01295.minusOneOffset,0xffffffffu);
    for (uint32_t offset:kC01295.zeroOffsets) store<uint32_t>(self.addr+offset,0u);
    C01276(self,reader);
}
GA2_END_DISC_NS
