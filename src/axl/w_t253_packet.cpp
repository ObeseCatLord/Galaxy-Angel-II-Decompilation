// t253: packet words, DMA submission and copies of the float blocks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t253.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    void writeWord253(uint64_t value)
    {
        const uint32_t buffer = Axl_FlipPacketBuffer().addr;
        ::ga2::store128(buffer & ~0xfu, _mm_set_epi64x(0, static_cast<int64_t>(value)));
        Axl_SetPacketBase(buffer + 0x10u);
    }
}

// orig zettai 0x00225298, mugen-1 0x0023ecf0, mugen-2 0x00226d48, eigou-1 0x0024b9f0, eigou-2 0x0023fd60; cluster C04612
// Writes the tagged second word (OR 0x30000000) below the first word in the low half of the quadword.
int32_t Axl_WritePacketWord3_C04612(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    writeWord253((static_cast<uint64_t>(first) << 32) | (second | 0x30000000u));
    return 1;
}

// orig zettai 0x002252f8, mugen-1 0x0023ed50, mugen-2 0x00226da8, eigou-1 0x0024ba50, eigou-2 0x0023fdc0; cluster C04613
// Writes the tagged second word (OR 0x40000000) below the first word in the low half of the quadword.
int32_t Axl_WritePacketWord4_C04613(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    writeWord253((static_cast<uint64_t>(first) << 32) | (second | 0x40000000u));
    return 1;
}

// orig zettai 0x00225358, mugen-1 0x0023edb0, mugen-2 0x00226e08, eigou-1 0x0024bab0, eigou-2 0x0023fe20; cluster C04614
// Writes the second word followed by the first word, with the upper quadword half zero.
int32_t Axl_WritePacketWords_C04614(uint32_t high, uint32_t low)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    writeWord253((static_cast<uint64_t>(high) << 32) | low);
    return 1;
}

// orig zettai 0x00225750, mugen-1 0x0023f1a8, mugen-2 0x00227200, eigou-1 0x0024bea8, eigou-2 0x00240218; cluster C04621
// Sets bit 6 of the channel word from the third argument, then sends the second argument to that DMA channel.
uint32_t Axl_SendDmaTableChannel_C04621(uint64_t index, uint32_t address, uint64_t flag)
{
    uint32_t channel;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        // C05132 compares the whole register with 10; every larger value returns zero.
        channel = Sce_GetTable10Word(index < 10u ? static_cast<uint32_t>(index) : 10u);
        const uint32_t control = ::ga2::load<uint32_t>(channel);
        ::ga2::store<uint32_t>(channel, (control & 0xffffffbfu) | (flag != 0u ? 0x40u : 0u));
    }
    return sceDmaSend(gptr<void>(channel), address);
}

// orig zettai 0x00232898, mugen-1 0x0024c2f8, mugen-2 0x00234348, eigou-1 0x00258ff8, eigou-2 0x0024d368; cluster C04779
// Copies six quadwords from the block at 0x2cf440 on zettai.
gptr<void> Axl_CopyBlock6A_C04779()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Axl_CopyToPacket(gptr<void>(kData_FloatBlock_2cf440_t253), 6);
}

// orig zettai 0x002328c0, mugen-1 0x0024c320, mugen-2 0x00234370, eigou-1 0x00259020, eigou-2 0x0024d390; cluster C04780
// Copies six quadwords from the same block as C04779.
gptr<void> Axl_CopyBlock6B_C04780()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Axl_CopyToPacket(gptr<void>(kData_FloatBlock_2cf440_t253), 6);
}

// orig zettai 0x002331b8, mugen-1 0x0024cc18, mugen-2 0x00234c68, eigou-1 0x00259918, eigou-2 0x0024dc88; cluster C04792
// Copies eight quadwords from the block at 0x2cf6f0 on zettai.
gptr<void> Axl_CopyBlock8_C04792()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Axl_CopyToPacket(gptr<void>(kData_Block_2cf6f0), 8);
}
GA2_END_DISC_NS
