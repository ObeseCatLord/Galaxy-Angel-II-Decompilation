#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00159e20, mugen-1 0x001607d8, mugen-2 0x0015b8c0, eigou-1 0x001628d0, eigou-2 0x00161250; cluster C01583
// Copies the selected 0x124-byte record and writes its two halfword keys; out-of-range returns the pre-subtraction sum in v0.
uint32_t Game_CopyPostEffectRecord_C01583(gptr<void> self, uint32_t a1, uint32_t a2)
{
    const uint32_t sum = (a1 << 2) + a2;
    const uint32_t idx = sum - 6u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t count = 0x30u, srcOff = 0x5B60u, destOff = 0x5C84u, keyOff = 0x5DA0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t count = 0x24u, srcOff = 0x5B20u, destOff = 0x5C44u, keyOff = 0x5D60u;
#else
    constexpr uint32_t count = 0x28u, srcOff = 0x5B20u, destOff = 0x5C44u, keyOff = 0x5D60u;
#endif
    if (idx >= count)
        return sum;

    const uint32_t src = self.addr + srcOff;
    const uint32_t dst = self.addr + idx * 0x124u + destOff;
    // Both raw copy paths move the same bytes. Keep each group of four loaded words together before storing them,
    // matching the original's load-all-then-store-all behavior for overlapping regions.
    for (uint32_t off = 0; off < 0x120u; off += 0x20u)
    {
        uint64_t chunk[4];
        for (uint32_t i = 0; i < 4; ++i)
            chunk[i] = ::ga2::load<uint64_t>(src + off + i * 8u);
        for (uint32_t i = 0; i < 4; ++i)
            ::ga2::store<uint64_t>(dst + off + i * 8u, chunk[i]);
    }
    const uint32_t tail = ::ga2::load<uint32_t>(src + 0x120u);
    ::ga2::store<uint32_t>(dst + 0x120u, tail);

    const uint32_t keyRecord = self.addr + idx * 0x124u + keyOff;
    ::ga2::store<uint16_t>(keyRecord + 6u, static_cast<uint16_t>(a2));
    ::ga2::store<uint16_t>(keyRecord + 4u, static_cast<uint16_t>(a1));
    return keyRecord;
}

// orig zettai 0x001e8008, mugen-1 0x002006e8, mugen-2 0x001e9ab0, eigou-1 0x0020b090, eigou-2 0x002012e8; cluster C03727
// Copies the listed unaligned 8-byte chunks from a1 into the record beginning at a0+0xb0.
void Game_CopyRamblingRenderData_C03727(gptr<void> self, gptr<const uint8_t> source)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t length = 0x3Cu;
    constexpr uint32_t firstGroup = 0x20u;
#else
    constexpr uint32_t length = 0x18u;
    constexpr uint32_t firstGroup = 0x18u;
#endif
    uint8_t blocks[4][8]{};
    for (uint32_t offset = 0; offset < firstGroup; offset += 8u)
        for (uint32_t byte = 0; byte < 8u; ++byte)
            blocks[offset / 8u][byte] = field<uint8_t>(source, offset + byte);
    for (uint32_t offset = 0; offset < firstGroup; ++offset)
        field<uint8_t>(self, 0xB0u + offset) = blocks[offset / 8u][offset % 8u];

    if (length > firstGroup)
    {
        for (uint32_t offset = firstGroup; offset < length; offset += 8u)
            for (uint32_t byte = 0; byte < 8u && offset + byte < length; ++byte)
                blocks[(offset - firstGroup) / 8u][byte] = field<uint8_t>(source, offset + byte);
        for (uint32_t offset = firstGroup; offset < length; ++offset)
            field<uint8_t>(self, 0xB0u + offset) = blocks[(offset - firstGroup) / 8u][offset % 8u];
    }
}

GA2_END_DISC_NS
