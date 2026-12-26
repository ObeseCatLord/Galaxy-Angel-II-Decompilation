#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace { }
// orig zettai 0x155468, mugen-1 0x159380, mugen-2 0x155d60, eigou-1 0x15b348, eigou-2 0x15a1f0; cluster C01413
// Forward the CScene_MatTest controller and frame delta to its update routine.
void CScene_MatTest_vfn_2_C01413(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, 31u);
    C01401(gptr<void>(load<uint32_t>(self.addr + 8u)), dt);
}
GA2_END_DISC_NS
