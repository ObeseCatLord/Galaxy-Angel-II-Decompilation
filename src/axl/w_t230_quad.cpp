// t230: one render state quadword queued only when it changes. Name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x002417b0, mugen-1 0x0025b3b0, mugen-2 0x00243260, eigou-1 0x002680b0, eigou-2 0x0025c420; cluster C04974
// Descriptive name. The state block: +8 a mode (0: nothing), +0x10 a kind (above 4: nothing). The table on the frame picks
// a value for (mode * 4 + kind); -1 queues nothing. Otherwise the quadword {value, 0x1, 0x21 or |4, 0, 0} is queued unless
// its first two words are the current pair (C04733). v0: -1 nothing to do, else 1. Frame 0x50: quadword +0, table
// +0x10..+0x2c, pair +0x30/+0x34, ra +0x40.
int32_t Axl_QueueStateQuad_C04974()
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t state = kData_State_Plugin_t230;
    const uint32_t mode = load<uint32_t>(state + 8u);
    if (mode == 0u)
        return -1;
    const uint32_t kind = load<uint32_t>(state + 0x10u);
    if (!(kind < 5u))
        return -1;
    store<uint32_t>(sp + 0x20u, 0xau);
    store<uint32_t>(sp + 0x10u, 0xffffffffu);
    store<uint32_t>(sp + 0x24u, 0x1f4u);
    store<uint32_t>(sp + 0x2cu, 0x3e8u);
    store<uint32_t>(sp + 0x14u, 0xffffffffu);
    store<uint32_t>(sp + 0x18u, 0xffffffffu);
    store<uint32_t>(sp + 0x1cu, 0xffffffffu);
    store<uint32_t>(sp + 0x28u, 0x3e8u);
    const uint32_t offset = ((mode << 2) + kind) << 2;
    const uint32_t value = load<uint32_t>(sp + offset + 0x10u);
    if (value == 0xffffffffu)
        return -1;
    store<uint32_t>(sp, value);
    uint32_t flags = (kind == 1u || kind == 3u) ? 0x21u : 1u;
    if (kind - 2u < 2u)
        flags |= 4u;
    store<uint32_t>(sp + 4u, flags);
    store<uint32_t>(sp + 8u, 0u);
    store<uint32_t>(sp + 0xcu, 0u);
    Axl_GetPair(gptr<uint32_t>(sp + 0x30u), gptr<uint32_t>(sp + 0x34u));
    if (load<uint32_t>(sp) != load<uint32_t>(sp + 0x30u) || load<uint32_t>(sp + 4u) != load<uint32_t>(sp + 0x34u))
        Axl_QueueQuadword(gptr<void>(sp));
    return 1;
}
GA2_END_DISC_NS
