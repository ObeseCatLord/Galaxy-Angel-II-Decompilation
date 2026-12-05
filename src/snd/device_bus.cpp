#include "ga2/snd/device_bus.h"

#include <ga2/spu_device.h>

namespace ga2::snd
{
    namespace
    {
        constexpr uint32_t kSpu2Window = 0x1F900000u;
    }

    uint16_t DeviceBus::read16(uint32_t offset) { return m_device.read16(kSpu2Window + offset); }

    void DeviceBus::write16(uint32_t offset, uint16_t value) { m_device.write16(kSpu2Window + offset, value); }

    bool DeviceBus::dma(uint8_t core, bool toSpu, std::span<uint16_t> words)
    {
        ga2::spu::OrdinaryDma transfer;
        transfer.core = core;
        transfer.direction = toSpu ? ga2::spu::DmaDirection::ToSpuRam : ga2::spu::DmaDirection::FromSpuRam;
        transfer.words = words;
        const ga2::spu::DmaResult result = m_device.transfer(transfer);
        if (result.status != ga2::spu::DmaStatus::Consumed || result.words_transferred != words.size())
            return false;
        return m_device.settleOrdinaryDma(core);
    }
}

namespace ga2::snd
{
    bool DeviceBus::adma(uint8_t core, uint32_t iopAddress, std::span<uint16_t> words)
    {
        ga2::spu::OrdinaryDma transfer;
        transfer.core = core;
        transfer.direction = ga2::spu::DmaDirection::ToSpuRam;
        transfer.canonical_guest_address = iopAddress;
        transfer.words = words;
        transfer.auto_dma = true;
        const ga2::spu::DmaResult result = m_device.transfer(transfer);
        return result.status == ga2::spu::DmaStatus::Consumed && result.words_transferred == words.size();
    }

    uint8_t DeviceBus::takeAdmaCompletions() { return m_device.takeAutoDmaCompletions(); }

    void DeviceBus::cancelAdma(uint8_t core) { (void)m_device.cancelAutoDma(core); }
}
