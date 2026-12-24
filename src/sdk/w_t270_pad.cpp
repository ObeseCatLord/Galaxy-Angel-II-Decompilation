// t270: libpad mode and actuator requests.
#include "ga2gen.h"
#include "ga2/pad_host.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t206.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int32_t padRequest270(uint32_t sp)
    {
        const uint32_t packet = kData_Buf_PadPacket_t186;
        store<uint32_t>(sp, 0u);
        return sceSifCallRpc(gptr<void>(kData_Sif_ClientPad_t186), 1u, 0u, packet, 0x80, packet, 0x80, 0u, 0u);
    }

    int32_t padAnswer270(uint32_t port, uint32_t slot)
    {
        const uint32_t packet = kData_Buf_PadPacket_t186;
        int32_t answer = load<int32_t>(packet + 0x14u);
        if (answer == 1)
        {
            (void)scePadSetReqState(static_cast<int32_t>(port), static_cast<int32_t>(slot), 2u);
            answer = load<int32_t>(packet + 0x14u);
        }
        return answer;
    }
}

// orig zettai 0x24aed0, mugen-1 0x264ad0, mugen-2 0x24c980, eigou-1 0x271848, eigou-2 0x265b40; cluster C05181
// SDK scePadSetMainMode: request 6, with mode and lock. A reply of 1 marks the slot's request state.
int32_t scePadSetMainMode(uint32_t port, uint32_t slot, uint32_t mode, uint32_t lock)
{
    if (pad_host::useHost(kAddr_scePadSetMainMode))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadSetMainMode, port, slot, mode, lock);
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet + 0xcu, mode);
    store<uint32_t>(packet + 0x10u, lock);
    store<uint32_t>(packet, 6u);
    store<uint32_t>(packet + 4u, port);
    store<uint32_t>(packet + 8u, slot);
    if (padRequest270(frame.addr()) < 0)
        return 0;
    return padAnswer270(port, slot);
}

// orig zettai 0x24af88, mugen-1 0x264b88, mugen-2 0x24ca38, eigou-1 0x271900, eigou-2 0x265bf8; cluster C05182
// SDK scePadSetActDirect: copy six bytes into the DMA buffer and queue command 6. Return 1 if queued.
uint32_t scePadSetActDirect(uint32_t port, uint32_t slot, gptr<const uint8_t> data)
{
    if (pad_host::useHost(kAddr_scePadSetActDirect))
        return ::ga2::abi::callout<uint32_t>(kAddr_scePadSetActDirect, port, slot, data);
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x80u, w114::kS0);
    w114::save(frame, 0x90u, w114::kS1);
    w114::save(frame, 0xa0u, w114::kS2);
    w114::save(frame, 0xb0u, w114::kRa);
    (void)scePadGetDmaStr(static_cast<int32_t>(port), static_cast<int32_t>(slot), frame.addr());
    if (load<uint8_t>(frame.addr() + 0x72u) != 1u)
        return 0u;
    const uint32_t entry = kData_Ptr_PadDmaTable_t190 + port * 0x70u + slot * 0x1cu;
    const uint32_t block = load<uint32_t>(entry + 4u);
    for (uint32_t i = 0; i < 6u; ++i)
        store<uint8_t>(block + 0xcu + i, load<uint8_t>(data.addr + i));
    store<uint32_t>(block + 4u, 1u);
    store<uint32_t>(block + 8u, 6u);
    return _send_to_iop(port, slot) == 1 ? 1u : 0u;
}

// orig zettai 0x24b050, mugen-1 0x264c50, mugen-2 0x24cb00, eigou-1 0x2719c8, eigou-2 0x265cc0; cluster C05183
// SDK scePadSetActAlign: send six alignment bytes in request 8.
int32_t scePadSetActAlign(uint32_t port, uint32_t slot, gptr<const uint8_t> data)
{
    if (pad_host::useHost(kAddr_scePadSetActAlign))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadSetActAlign, port, slot, data);
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet, 8u);
    store<uint32_t>(packet + 4u, port);
    store<uint32_t>(packet + 8u, slot);
    for (uint32_t i = 0; i < 6u; ++i)
        store<uint8_t>(packet + 0xcu + i, load<uint8_t>(data.addr + i));
    if (padRequest270(frame.addr()) < 0)
        return 0;
    return padAnswer270(port, slot);
}

// orig zettai 0x24b308, mugen-1 0x264f08, mugen-2 0x24cdb8, eigou-1 0x271c80, eigou-2 0x265f78; cluster C05186
// SDK scePadEnterPressMode: request all button information for an open slot.
int32_t scePadEnterPressMode(uint32_t port, uint32_t slot)
{
    if (pad_host::useHost(kAddr_scePadEnterPressMode))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadEnterPressMode, port, slot);
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t entry = kData_Ptr_PadDmaTable_t190 + port * 0x70u + slot * 0x1cu;
    if (load<uint32_t>(entry + 0x10u) == 0u)
        return 0;
    return scePadSetButtonInfo(port, slot, 0xfffu);
}
GA2_END_DISC_NS
