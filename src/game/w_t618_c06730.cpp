#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t239.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x13ec70u;
#else
constexpr uint32_t kEntry = 0x13f820u;
#endif

// orig zettai 0x13ec70, mugen-2 0x13f820; cluster C06730
// Initialize the config window fields, release its temporary frame, and tail-enter C06731.
void C06730(gptr<void> self, uint32_t field20, uint32_t field04, gptr<CIdxRead> reader)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
        store<uint32_t>(self.addr + 0x20u, field20);
        store<uint32_t>(self.addr + 4u, field04);
        store<uint32_t>(self.addr + 0x10u, static_cast<uint32_t>(w114::reg(8u)));
        store<uint32_t>(self.addr + 0x18u, kData_Vtbl_ConfigWin2_t239);
        store<uint32_t>(self.addr + 0x00u, 0u);
        store<uint32_t>(self.addr + 0x08u, 0u);
        store<uint32_t>(self.addr + 0x0cu, 0u);
        store<uint32_t>(self.addr + 0x14u, 0u);
        store<uint32_t>(self.addr + 0x1cu, 0u);
    }
    C06731(self, reader);
}
GA2_END_DISC_NS
#endif
