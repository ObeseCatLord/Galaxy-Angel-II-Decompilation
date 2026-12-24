// t241: two small Axl packet senders, siblings of C04548 and C04550 (w_t178_small.cpp). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t241.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00222ff0, mugen-1 0x0023ca48, mugen-2 0x00224aa0, eigou-1 0x00249748, eigou-2 0x0023dab8; cluster C04557
// Unless the cached word (+0xC of the block) already names the fixed GS packet, submits it as a call tag without data
// and caches it. Returns 1. Frame 0x20: s0 +0, s1 +8, ra +0x10. (The `return 0` leaf behind it is another entry.)
int32_t Axl_SubmitFixedPacketOnce_C04557()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t cache = kData_Obj_SpriteObject_t173 + 0xcu;
    if (load<uint32_t>(cache) != kData_Data_FixedPacket_t241)
    {
        (void)Axl_SubmitCallPacket(gptr<void>(0u), 0, kData_Data_FixedPacket_t241);
        store<uint32_t>(cache, kData_Data_FixedPacket_t241);
    }
    return 1;
}

// orig zettai 0x00223058, mugen-1 0x0023cab0, mugen-2 0x00224b08, eigou-1 0x002497b0, eigou-2 0x0023db20; cluster C04559
// Only while the busy word is 0 (else -1): queues a quadword whose first word is 10 unless the queue's pair
// (Axl_GetPair) already equals the frame's first two words. The words +4, +8 and +0xC are never written: the
// comparison and the quadword take what the stack holds there. Returns 1. Frame 0x30: quadword +0, pair +0x10, ra +0x20.
int32_t Axl_QueueTenWhenIdle_C04559()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kRa);
    if (load<uint32_t>(kData_Word_QueueTenBusy_t241) != 0u)
        return -1;
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, 10u);
    Axl_GetPair(gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x14u));
    if (load<uint32_t>(sp) != load<uint32_t>(sp + 0x10u) || load<uint32_t>(sp + 4u) != load<uint32_t>(sp + 0x14u))
        Axl_QueueQuadword(gptr<void>(sp));
    return 1;
}
GA2_END_DISC_NS
