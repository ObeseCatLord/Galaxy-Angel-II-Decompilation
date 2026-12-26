#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x155248, mugen-1 0x159160, mugen-2 0x155b40, eigou-1 0x15b128, eigou-2 0x159fd0; cluster C01409
// Release the prior CG node, resolve the selected list path, store the new node and index, and start its CG transition.
void C01409(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t manager = load<uint32_t>(self.addr);
    const uint32_t oldNode = load<uint32_t>(self.addr + 4u);
    if (oldNode != 0u)
        Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(oldNode));

    const uint32_t index = load<uint32_t>(self.addr + 0x18u);
    const uint32_t array = load<uint32_t>(self.addr + 0x0cu);
    const gptr<void> node = C00581(gptr<void>(manager), gptr<const char>(load<uint32_t>(array + index * 4u)),
                                  gptr<const char>(self.addr + 0x28u), 0u, 0u);
    store<uint32_t>(self.addr + 0x14u, index);
    store<uint32_t>(self.addr + 4u, node.addr);
    (void)Cg_Start(0.0f, gptr<void>(manager), node, 1);
}
GA2_END_DISC_NS
#endif
