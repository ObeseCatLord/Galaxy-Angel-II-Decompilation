// t241: a sibling of the header marker check C04370 (w_t78_header_check.cpp).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t78.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x002159d8, mugen-1 0x0022f208, mugen-2 0x00217488, eigou-1 0x0023bf08, eigou-2 0x00230278; cluster C04371
// Descriptive name. C04259 fills `self` with the copied globals; then, when the source word equals the out word and the
// current word equals the previous one, the current word goes to self +0xAC, the source word to self +0xA8 and the
// result is 0; else -1. Frame 0x10: s0 +0, ra +8.
int32_t Game_StoreSettledHeaderWords_C04371(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t pc = ::ga2::g_env.ctx->pc; // C04259 leaves ctx->pc at its return address
    (void)Game_CopyFourTables_C04259(self);
    ::ga2::g_env.ctx->pc = pc;
    const uint32_t source = load<uint32_t>(kData_Word_C04370_Source);
    if (source != load<uint32_t>(kData_Word_C04370_Out))
        return -1;
    const uint32_t current = load<uint32_t>(kData_Word_C04370_Cur);
    if (current != load<uint32_t>(kData_Word_C04370_Prev))
        return -1;
    store<uint32_t>(self.addr + 0xacu, current);
    store<uint32_t>(self.addr + 0xa8u, source);
    return 0;
}
GA2_END_DISC_NS
