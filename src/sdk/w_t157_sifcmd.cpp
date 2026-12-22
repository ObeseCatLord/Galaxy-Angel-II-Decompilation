// Wave t157, sdk: the body of the SIF command senders.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t157.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x2726f8, mugen-1 0x28e2f8, mugen-2 0x2741b8, eigou-1 0x29b078, eigou-2 0x28f378; cluster C05856
// SDK symbol database match: _sceSifSendCmd. Sends the packet (0x10..0x70 bytes, else returns 0), preceded by the extra
// data src -> dest when length is positive (length is tested as a whole register). The two DMA descriptors {source, dest,
// size, attribute} are at the bottom of the 0x80 byte frame. mode bit 2: write back the extra data's cache; bit 0: the
// interrupt-safe kernel call.
int32_t Sce_SifSendCmd_C05856(uint64_t command, uint64_t mode, ::ga2::gptr<void> packet, uint64_t size, ::ga2::gptr<void> src,
                              ::ga2::gptr<void> dest, int64_t length)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x30, w114::kS1);
    w114::save(frame, 0x60, w114::kS4);
    w114::save(frame, 0x50, w114::kS3);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x70, w114::kRa);
    w114::save(frame, 0x40, w114::kS2);
    const uint32_t sp = frame.addr();
    const uint32_t size32 = static_cast<uint32_t>(size);
    if (size32 - 0x10u >= 0x61u)
        return 0;
    uint32_t n = 0u;
    if (length <= 0)
    {
        const uint32_t header = ::ga2::load<uint8_t>(packet.addr);
        ::ga2::store<uint32_t>(packet.addr + 4u, 0u);
        ::ga2::store<uint32_t>(packet.addr, header);
    }
    else
    {
        const uint32_t header = ::ga2::load<uint8_t>(packet.addr);
        const uint32_t length32 = static_cast<uint32_t>(length);
        ::ga2::store<uint32_t>(packet.addr + 4u, dest.addr);
        n = 1u;
        ::ga2::store<uint32_t>(sp, src.addr);
        ::ga2::store<uint32_t>(packet.addr, header | (length32 << 8));
        ::ga2::store<uint32_t>(sp + 4u, dest.addr);
        ::ga2::store<uint32_t>(sp + 8u, length32);
        ::ga2::store<uint32_t>(sp + 0xcu, 0u);
        if ((mode & 4u) != 0u)
            Sce_SifWriteBackDCache(src, length);
    }
    const uint32_t data = ::ga2::load<uint32_t>(kData_Word_SifCmdData_t157);
    const uint32_t entry = sp + n * 0x10u;
    ::ga2::store<uint32_t>(entry, packet.addr);
    ::ga2::store<uint32_t>(entry + 4u, data);
    ::ga2::store<uint32_t>(entry + 8u, size32);
    ::ga2::store<uint32_t>(packet.addr + 8u, static_cast<uint32_t>(command));
    ::ga2::store<uint8_t>(packet.addr, static_cast<uint8_t>(size32));
    ::ga2::store<uint32_t>(entry + 0xcu, 0x44u);
    Sce_SifWriteBackDCache(packet, static_cast<int64_t>(size));
    ++n;
    if ((mode & 1u) != 0u)
        return isceSifSetDma(sp, n);
    return sceSifSetDma(sp, n);
}
GA2_END_DISC_NS
