// Wave t163, sdk: sceSdTransToIOP (C05233).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t163.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0024d840, mugen-1 0x00267440, mugen-2 0x0024f2f0, eigou-1 0x002741b8, eigou-2 0x002684b0; cluster C05233
// SDK symbol database match: sceSdTransToIOP. A zero mode (whole register) returns -1; else the DMA descriptor (source,
// destination, size, attribute 0) is filled and queued (-1 when the queue gives no id); mode 1 waits until sceSifDmaStat
// turns negative. Returns 0.
int32_t sceSdTransToIOP_C05233(uint32_t source, uint32_t destination, uint32_t size, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    if (mode == 0u)
        return -1;
    ::ga2::store<uint32_t>(kData_Data_SdDmat_t163, source);
    ::ga2::store<uint32_t>(kData_Data_SdDmat_t163 + 4u, destination);
    ::ga2::store<uint32_t>(kData_Data_SdDmat_t163 + 8u, size);
    ::ga2::store<uint32_t>(kData_Data_SdDmat_t163 + 0xCu, 0u);
    const uint64_t id = static_cast<uint64_t>(static_cast<int64_t>(sceSifSetDma(kData_Data_SdDmat_t163, 1u)));
    if (id == 0u)
        return -1;
    if (mode != 1u)
        return 0;
    while (sceSifDmaStat(id) >= 0)
        ::ga2::abi::spin(); // UNVERIFIED: the runtime completes transfers at once, so the tests never take the back edge.
    return 0;
}
GA2_END_DISC_NS
