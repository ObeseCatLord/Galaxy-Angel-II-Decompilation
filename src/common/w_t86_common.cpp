// Small common-area routines of wave t86 (no symbols, so the names are descriptive): the keyed slot lookup C00922 and the
// deleting wrapper of the string reader C00272 (common/cstrread.cpp). Every number that differs between the discs is taken from
// that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t86.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00132a18, mugen-1 0x001333b0, mugen-2 0x001330d8, eigou-1 0x00133510, eigou-2 0x001333b0; cluster C00922
// Descriptive name: looks `key` up in the table the global word points to: slot (key & 0x1ff) holds a key word at +0x82c + 4 * slot
// and a pointer at +0x2c + 4 * slot; when the key word is equal to `key` (the sign-extended word against the whole register) and the
// pointer is not 0, returns the word +0x20 of the object it points to, else 0. The first argument (a0) is not used.
int32_t Common_LookupKeyedSlotWord20_C00922(uint64_t unk_a0, uint64_t key)
{
    (void)unk_a0;
    const uint32_t table = at<uint32_t>(kData_KeyedTablePtr_2badf0);
    const uint32_t offset = (static_cast<uint32_t>(key) & 0x1FFu) << 2;
    uint64_t slot = 0u; // v0
    // (sltiu 0x200 on the masked index is always true)
    if (widen(at<uint32_t>(table + offset + 0x82Cu)) == key)
        slot = widen((table + 0x28u) + offset + 4u);
    uint64_t object = 0u; // v1
    if (static_cast<uint32_t>(slot) != 0u)
        object = widen(at<uint32_t>(static_cast<uint32_t>(slot)));
    if (static_cast<uint32_t>(object) == 0u)
        return 0;
    return static_cast<int32_t>(at<uint32_t>(static_cast<uint32_t>(object) + 0x20u));
}

// orig zettai 0x00110960, mugen-1 0x001109c8, mugen-2 0x001109e0, eigou-1 0x001109c8, eigou-2 0x001109c8; cluster C00272
// Descriptive name (common/cstrread.cpp, as Common_StrReadRelease_C00273): the deleting wrapper of the string reader: releases
// its blocks (C00273), then releases the object itself through C00060 (a tail jump) when bit 0 of flags is set; v0 is not
// defined on the other path.
void Common_StrReadDelete_C00272(gptr<void> self, uint32_t flags)
{
    Common_StrReadRelease_C00273(self);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
