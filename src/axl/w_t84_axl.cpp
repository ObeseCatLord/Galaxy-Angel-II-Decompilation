// AXL routines of wave t84: C04604 (axl_pkt.c) and the multistream slot release C04414 (multistream/axl_ms.c). Per-disc data address from data_addr_wave_t84.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::store;
}

// orig zettai 0x00217d08, mugen-1 0x00231538, mugen-2 0x002197b8, eigou-1 0x0023e238, eigou-2 0x002325a8; cluster C04414
// Descriptive name (multistream/axl_ms.c): releases slot `index` of the state block (zettai 0x7f6400): when index is
// non-negative, below the signed count at +0x14 and bit (index & 63) of the doubleword at +8 is set, the bit is cleared and
// the words at +0x24 + 4*index and +0xe4 + 4*index are zeroed; then the limit (word +0x18, unsigned compare) is raised to
// word[i] + word2[i] + 0x40 for every set bit i below 0x30 whose sum exceeds it, and stored at +0x20. Nothing is written
// when the slot is not in use. The index is a whole register (slt / bltz / dsrlv / dsllv use it as a 64-bit value; the
// shifts take its low six bits, the table offset its low 32 bits).
void Axl_ReleaseMsSlot_C04414(int64_t index)
{
    const uint32_t block = kData_MsState_7f6400;
    uint32_t limit = load<uint32_t>(block + 0x18u); // t0
    if (index < 0)
        return;
    if (!(index < static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(block + 0x14u)))))
        return;
    const uint64_t mask = load<uint64_t>(block + 0x8u);
    const unsigned shift = static_cast<unsigned>(index) & 63u;
    if (((mask >> shift) & 1u) == 0u)
        return;
    const uint64_t cleared = mask & ~(uint64_t{1} << shift);
    const uint32_t rowOffset = static_cast<uint32_t>(index) << 2;
    const uint32_t row = block + 4u + rowOffset;
    store<uint64_t>(block + 0x8u, cleared);
    store<uint32_t>(row + 0x20u, 0u);
    store<uint32_t>(row + 0xe0u, 0u);
    uint32_t a1 = block + 0xe4u;
    uint32_t i = 0;
    do
    {
        const uint64_t bit = (cleared >> i) & 1u;
        ++i;
        if (bit != 0u)
        {
            const uint32_t sum = load<uint32_t>(a1 - 0xc0u) + load<uint32_t>(a1);
            const uint32_t raised = sum + 0x40u;
            if (limit < sum)
                limit = raised;
        }
        a1 += 4u;
    } while (static_cast<int32_t>(i) < 0x30);
    store<uint32_t>(block + 0x20u, limit);
}

// orig zettai 0x00224e10, mugen-1 0x0023e868, mugen-2 0x002268c0, eigou-1 0x0024b568, eigou-2 0x0023f8d8; cluster C04604
// Descriptive name: when Axl_TestStateBit0 (bit 0 of the state block word +0) is clear, shifts the words +0x60..+0x6f of the
// state block (zettai 0x7f8d20) up to +0x70..+0x7f (two doublewords), sets bits 0 and 1 of word +0, stores `value` at +0x60
// and +0x64, clears +0x68 and +0x6c and returns 1; when it is set, returns 0 and writes nothing.
int32_t Axl_PushStateWord_C04604(uint32_t value)
{
    if (Axl_TestStateBit0() != 0u)
        return 0;
    const uint32_t block = kData_AxlState_7f8d20;
    const uint32_t flags = ::ga2::load<uint32_t>(block);
    const uint64_t low = ::ga2::load<uint64_t>(block + 0x60u);
    const uint64_t high = ::ga2::load<uint64_t>(block + 0x68u);
    ::ga2::store<uint64_t>(block + 0x70u, low);
    ::ga2::store<uint64_t>(block + 0x78u, high);
    ::ga2::store<uint32_t>(block + 0x60u, value);
    ::ga2::store<uint32_t>(block, flags | 3u);
    ::ga2::store<uint32_t>(block + 0x64u, value);
    ::ga2::store<uint32_t>(block + 0x68u, 0u);
    ::ga2::store<uint32_t>(block + 0x6cu, 0u);
    return 1;
}

GA2_END_DISC_NS
