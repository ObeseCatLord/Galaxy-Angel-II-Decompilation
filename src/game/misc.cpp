// Small functions of the game proper (N1): a constructor and accessors.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x001e7c48, mugen-1 0x00200328, mugen-2 0x001e96f0, eigou-1 0x0020acd0, eigou-2 0x00200f28; cluster 3716
// AdvMode::CEventMode::CEventMode: clears +4, +8, +0xc and the seven words from +0x14, stores the virtual table.
void AdvMode_CEventMode_CEventMode(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0;
    field<uint32_t>(self, 8) = 0;
    field<uint32_t>(self, 0) = kVtbl_CEventMode;
    field<uint32_t>(self, 0xc) = 0;
    for (uint32_t i = 0; i < 7; ++i)
        field<uint32_t>(self, 0x14 + i * 4) = 0;
}

// orig zettai 0x001e7fd0, mugen-1 0x002006b0, mugen-2 0x001e9a78, eigou-1 0x0020b058, eigou-2 0x002012b0; cluster 3724
// Word idx of the seven-word table at +0x14; the shared default word for idx 7 and above.
uint32_t Game_GetTableWord14(gptr<void> self, uint32_t idx)
{
    if (6u < idx)
        return ::ga2::load<uint32_t>(kData_EventModeDefault);
    return field<uint32_t>(self, 0x14 + idx * 4u);
}

// orig zettai 0x001cc058, mugen-1 0x001e3b60, mugen-2 0x001cdaf8, eigou-1 0x001edaa0, eigou-2 0x001e4740; cluster 3238
// The word at +0x150.
uint32_t Game_GetWord150(gptr<void> self)
{
    return field<uint32_t>(self, 0x150);
}

// orig zettai 0x001e8070, mugen-1 0x00200750, mugen-2 0x001e9b18, eigou-1 0x0020b140, eigou-2 0x00201350; cluster 3728
// Bit 0 of the halfword at +6.
uint32_t Game_GetBit0Of16_6(gptr<void> self)
{
    return field<uint16_t>(self, 6) & 1u;
}

// orig zettai 0x0015a6c8, mugen-1 0x00161080, mugen-2 0x0015c168, eigou-1 0x001630c8, eigou-2 0x00161af8; cluster 1607
// Stores a word into element idx of the word array at self.
void Game_SetWordAt(gptr<void> self, int32_t idx, uint32_t value)
{
    field<uint32_t>(self, static_cast<uint32_t>(idx) * 4u) = value;
}

// orig zettai 0x001cbee8, mugen-1 0x001e39f0, mugen-2 0x001cd988, eigou-1 0x001ed930, eigou-2 0x001e45d0; cluster 3230
// The address of element idx (0x28 bytes each) of the array from the pointer at +0x2c; 0 when idx is out of range (the
// element count is the byte length between the pointers at +0x2c and +0x30 over 0x28, by multiplication with the
// inverse of 5).
gptr<void> Game_ElementAddr28(gptr<void> self, int32_t idx)
{
    if (idx < 0)
        return gptr<void>(0u);
    const uint32_t first = field<uint32_t>(self, 0x2c);
    const uint32_t addr = first + static_cast<uint32_t>(idx) * 0x28u;
    const int32_t span = static_cast<int32_t>(field<uint32_t>(self, 0x30) - first);
    const uint32_t count = static_cast<uint32_t>(span >> 3) * 0xcccccccdu;
    if (count <= static_cast<uint32_t>(idx))
        return gptr<void>(0u);
    return gptr<void>(addr);
}
GA2_END_DISC_NS
