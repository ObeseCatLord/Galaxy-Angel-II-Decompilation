#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kClearBytes = 0xa20u;
#else
constexpr uint32_t kClearBytes = 0x9e0u;
#endif

// orig zettai 0x159de8, mugen-1 0x1607a0, mugen-2 0x15b888, eigou-1 0x162898, eigou-2 0x161218; cluster C01582
// Clear the embedded resource-record area and repack its current aligned records.
void C01582(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kS0);
    w114::save(frame,8u,w114::kRa);
    const gptr<void> records(self.addr + 0x4f40u);
    (void)Libc_memset(records, 0, kClearBytes);
    (void)Game_PackAlignedResourceRecords_C03986(records);
}
GA2_END_DISC_NS
#endif
