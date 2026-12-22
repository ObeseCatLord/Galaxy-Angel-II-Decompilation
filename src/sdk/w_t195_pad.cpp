// t195: scePadSetReqState (name from the SDK symbol database).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0024aa20, mugen-1 0x00264620, mugen-2 0x0024c4d0, eigou-1 0x00271398, eigou-2 0x00265690; cluster C05177
// scePadSetReqState (SDK symbol database match): stores the request state byte in the pad's DMA data and writes the block
// back from the data cache with interrupts off. 0 when the port is not open. Frame 0x50.
int32_t scePadSetReqState(int32_t port, int32_t slot, uint64_t state)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    const uint32_t entry = kData_Ptr_PadDmaTable_t190 + static_cast<uint32_t>(slot) * 0x1cu + static_cast<uint32_t>(port) * 0x70u;
    if (load<uint32_t>(entry + 0x10u) == 0u)
        return 0;
    const int32_t wasEnabled = DIntr();
    const uint32_t data = scePadGetDmaStr(port, slot, 0u).addr;
    store<uint8_t>(data + 0x71u, static_cast<uint8_t>(state));
    const auto wide = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
    (void)Sce_WriteBackDataCacheRange_C05809(wide(data), wide(data + 0x7fu));
    if (wasEnabled == 1)
        (void)EIntr();
    return 1;
}
GA2_END_DISC_NS
