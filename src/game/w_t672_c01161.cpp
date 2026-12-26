#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kVtable=0x2d46f0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kVtable=0x2f0d40u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kVtable=0x2d61f0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kVtable=0x2feed0u;
#else
constexpr uint32_t kVtable=0x2f1e00u;
#endif
}
// orig zettai 0x146698, mugen-1 0x149410, mugen-2 0x146f00, eigou-1 0x14a4a8, eigou-2 0x149f80; cluster C01161
// Initialize the scene save/load object and tail-call its indexed resource initializer.
void C01161(gptr<void> self, uint32_t p1, uint32_t p2, gptr<CIdxRead> reader)
{
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame,0u,31u);
      store<uint32_t>(self.addr,p1);store<uint32_t>(self.addr+4u,p2);store<uint32_t>(self.addr+8u,0u);store<uint32_t>(self.addr+0xcu,0u);store<uint32_t>(self.addr+0x10u,kVtable); }
    C01102(self,reader);
}
GA2_END_DISC_NS
