// C04058: reset the adventure state and start an interface motion.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t103.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1febf0, mugen-1 0x218238, mugen-2 0x200698, eigou-1 0x224f18, eigou-2 0x219210; cluster C04058
// Reset the adventure state, lazily construct the event mode, and start the requested motion.
void C04058(gptr<void> self, gptr<const char> name, uint64_t motionName)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 4; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x20u, 31u);
    C04045(self);
    const uint32_t eventSlot = kData_Ptr_2d4814_t103;
    uint32_t eventMode = load<uint32_t>(eventSlot);
    store<uint32_t>(self.addr + 0x4cu, 1u);
    if (eventMode == 0u) {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t eventSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t eventSize = 0x138u;
#else
        constexpr uint64_t eventSize = 0xf8u;
#endif
        eventMode = C00059(eventSize).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(eventMode));
        store<uint32_t>(eventSlot, eventMode);
    }
    C03718(gptr<void>(eventMode), name, motionName, 0u);
}
GA2_END_DISC_NS
