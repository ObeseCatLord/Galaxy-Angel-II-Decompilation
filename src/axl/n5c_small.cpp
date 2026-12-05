// Small helpers of the Axl library (N5, group C): a global block initialiser, a table search, the library's random number
// shortcut, a flag bit setter and the accessors of a 0x20 byte record.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x0023efd0, mugen-1 0x00258be8, mugen-2 0x00240a80, eigou-1 0x002658e8, eigou-2 0x00259c58; cluster 4934
// Initialises the block at kData_GlobalBlock_2cf7c0 (+0x10 = 1, +4 = 0, +0xc = 0) and returns 1.
uint32_t Axl_InitGlobalBlock_2cf7c0()
{
    const gptr<void> blk(kData_GlobalBlock_2cf7c0);
    field<uint32_t>(blk, 0x10) = 1u;
    field<uint32_t>(blk, 0x4) = 0u;
    field<uint32_t>(blk, 0xc) = 0u;
    return 1u;
}

// orig zettai 0x0022f960, mugen-1 0x002493b8, mugen-2 0x00231410, eigou-1 0x002560b8, eigou-2 0x0024a428; cluster 4729
// Searches the table at kData_EntryTable_7fb780 (count at +4, array of entry pointers from +8) for the first entry whose
// first word equals key; returns the entry's address or 0.
gptr<void> Axl_FindEntryByFirstWord(int32_t key)
{
    const gptr<void> tbl(kData_EntryTable_7fb780);
    const int32_t count = field<int32_t>(tbl, 4);
    if (count <= 0)
        return gptr<void>(0u);
    int32_t i = 0;
    uint32_t slot = tbl.addr + 8u;
    uint32_t entry = field<uint32_t>(gptr<void>(slot), 0);
    for (;;)
    {
        const int32_t w = field<int32_t>(gptr<void>(entry), 0);
        slot += 4u;
        if (w == key)
            return gptr<void>(entry);
        i += 1;
        if (!(i < count))
            return gptr<void>(0u);
        entry = field<uint32_t>(gptr<void>(slot), 0);
    }
}

// orig zettai 0x00234f58, mugen-1 0x0024e9b8, mugen-2 0x00236a08, eigou-1 0x0025b6b8, eigou-2 0x0024fa28; cluster 4817
// Rng_Next on the generator state kData_RngState_7fd890 (the original jumps to it).
uint32_t Axl_NextRandomFromGlobalState()
{
    return Rng_Next(gptr<uint32_t>(kData_RngState_7fd890));
}

// orig zettai 0x0022f198, mugen-1 0x00248bf0, mugen-2 0x00230c48, eigou-1 0x002558f0, eigou-2 0x00249c60; cluster 4719
// Sets (set != 0) or clears bit 34 of the 64 bit word at p. The original leaves the new word in v0; nothing uses it (void).
void Axl_SetOrClearBit34(gptr<void> p, int32_t set)
{
    uint64_t v = field<uint64_t>(p, 0);
    if (set != 0)
        v = v | (static_cast<uint64_t>(0x8000u) << 19);
    else
        v = v & 0xfffffffbffffffffull;
    field<uint64_t>(p, 0) = v;
}

// orig zettai 0x0023caa0, mugen-1 0x00256520, mugen-2 0x0023e550, eigou-1 0x00263220, eigou-2 0x00257590; cluster 4905
// Clears a 0x20 byte record: the words at +0, +4, +0xc, +0x10, +0x14, +0x18, +0x1c and the halfwords at +8 and +0xa.
void Axl_ClearRecordFields(gptr<void> self)
{
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint32_t>(self, 0x0) = 0u;
    field<uint32_t>(self, 0x4) = 0u;
    field<uint16_t>(self, 0x8) = 0u;
    field<uint16_t>(self, 0xa) = 0u;
    field<uint32_t>(self, 0xc) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
}

// orig zettai 0x0023cac8, mugen-1 0x00256548, mugen-2 0x0023e578, eigou-1 0x00263248, eigou-2 0x002575b8; cluster 4906
// Stores the low halfword of value at +8.
void Axl_SetRecordHalf8(gptr<void> self, uint32_t value)
{
    field<uint16_t>(self, 0x8) = static_cast<uint16_t>(value);
}

// orig zettai 0x0023cad0, mugen-1 0x00256550, mugen-2 0x0023e580, eigou-1 0x00263250, eigou-2 0x002575c0; cluster 4907
// Stores value at +0x14.
void Axl_SetRecordWord14(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x14) = value;
}

// orig zettai 0x0023cad8, mugen-1 0x00256558, mugen-2 0x0023e588, eigou-1 0x00263258, eigou-2 0x002575c8; cluster 4908
// Stores the low halfword of value at +0xa.
void Axl_SetRecordHalfA(gptr<void> self, uint32_t value)
{
    field<uint16_t>(self, 0xa) = static_cast<uint16_t>(value);
}

// orig zettai 0x0023cae0, mugen-1 0x00256560, mugen-2 0x0023e590, eigou-1 0x00263260, eigou-2 0x002575d0; cluster 4909
// Stores value at +0x18.
void Axl_SetRecordWord18(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x18) = value;
}
GA2_END_DISC_NS
