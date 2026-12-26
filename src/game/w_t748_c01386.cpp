#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C01386Layout {
    uint32_t singletonSlot;
    uint32_t frameworkSlot;
    uint32_t instanceSize;
    uint32_t resetOffset;
};

#if GA2_DISC_IS(ZETTAI)
constexpr C01386Layout kC01386{0x2bcf40u,0x2bcf3cu,0xf3cu,0xce8u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C01386Layout kC01386{0x2d9444u,0x2d9440u,0x1078u,0xe24u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C01386Layout kC01386{0x2bea40u,0x2bea3cu,0xf3cu,0xce8u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C01386Layout kC01386{0x2e74e0u,0x2e74dcu,0x12e8u,0x1090u};
#elif GA2_DISC_IS(EIGOU_2)
constexpr C01386Layout kC01386{0x2da4ecu,0x2da4e8u,0x107cu,0xe28u};
#else
#error C01386 is not present on this disc
#endif
}

// Lazily constructs the save/load scene singleton. mode is forwarded intact
// to C01340; an existing singleton makes this call a no-op.
void C01386(uint32_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);

    if(load<uint32_t>(kC01386.singletonSlot)!=0u)
        return;

    const gptr<void> framework=C00059(8u);
    Common_ListInit(framework);
    store<uint32_t>(kC01386.frameworkSlot,framework.addr);

    const gptr<void> instance=C00059(kC01386.instanceSize);
    store<uint32_t>(instance.addr+kC01386.resetOffset,0u);
    store<uint32_t>(instance.addr,load<uint32_t>(kC01386.frameworkSlot));
    C01340(instance,mode);
    store<uint32_t>(kC01386.singletonSlot,instance.addr);
}

GA2_END_DISC_NS
