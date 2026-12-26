#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x147e30, mugen-1 0x14abd8, mugen-2 0x148698, eigou-1 0x14beb0, eigou-2 0x14b760; cluster C01231
// Forward the frame delta and the child scene pointer stored at +0x10 to the scene-stack updater.
void C01231(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    C01150(dt, gptr<void>(load<uint32_t>(self.addr + 0x10u)));
}
GA2_END_DISC_NS
