#pragma once
// SpuBus over the software SPU2 (ga2::spu::Device, the runtime tree's ps2xIOP/spu2core): register accesses go to the
// device's register file at the SPU2 window (IOP physical 0x1F900000), block transfers through Device::transfer settled
// at once (the shim completes DMA synchronously, see libsd_host.h). The owner advances the device's clock
// (Device::advanceTo) before it lets libsd code run, as the IOP emulator does before every SPU access.
#include "ga2/snd/libsd_host.h"

namespace ga2::spu
{
    class Device;
}

namespace ga2::snd
{
    class DeviceBus final : public SpuBus
    {
    public:
        explicit DeviceBus(ga2::spu::Device &device) : m_device(device) {}
        uint16_t read16(uint32_t offset) override;
        void write16(uint32_t offset, uint16_t value) override;
        bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) override;
        bool adma(uint8_t core, uint32_t iopAddress, std::span<uint16_t> words) override;
        uint8_t takeAdmaCompletions() override;
        void cancelAdma(uint8_t core) override;

    private:
        ga2::spu::Device &m_device;
    };
}
