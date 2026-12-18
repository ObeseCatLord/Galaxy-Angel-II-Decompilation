// Small functions of the common area (wave t87): the table entry fetch with a range diagnostic C04320. Descriptive name (no
// symbol); the two diagnostic strings are the per-disc rodata objects named in db/wave/t87.data.tsv.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x002136d0, mugen-1 0x0022cf00, mugen-2 0x00215180, eigou-1 0x00239c00, eigou-2 0x0022df70; cluster C04320
// Fetches entry `index` of the table `table` (a0: words +0 / +4 / +8 are a header whose word +8 is the entry count; 16 byte entries
// start at +0xc) into the record `out` (a1): the header words +0, +4, +8 are copied to out +0, +4, +8 first, then, when the whole
// register `index` (a2) is below the sign-extended count (unsigned compare), the entry words 0, 1, 2, 3 go to out +0x10, +0xc, +0x14,
// +0x18 and 0 is returned. Otherwise two diagnostics go through Libc_PrintBufferedDiagnostic_C05848 (a message, then a second one
// with the count word of out +8) and -1 is returned. The entry address is made with 32 bit arithmetic (index << 4 is sll).
int32_t Common_FetchTableEntry_C04320(gptr<void> table, gptr<void> out, uint64_t index)
{
    field<uint32_t>(out, 0) = field<uint32_t>(table, 0);
    const uint32_t second = field<uint32_t>(table, 4);
    uint32_t entry = (table.addr + 0xCu) + (static_cast<uint32_t>(index) << 4);
    field<uint32_t>(out, 4) = second;
    const uint32_t count = field<uint32_t>(table, 8);
    const bool inRange = index < widen(count);
    field<uint32_t>(out, 8) = count;
    if (!inRange)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e71b8), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7188), widen(field<uint32_t>(out, 8)), 0u, 0u,
                                                  0u, 0u, 0u, 0u);
        return -1;
    }
    const uint32_t word0 = field<uint32_t>(gptr<void>(entry), 0);
    entry += 4u;
    field<uint32_t>(out, 0x10) = word0;
    const uint32_t word1 = field<uint32_t>(gptr<void>(entry), 0);
    entry += 4u;
    field<uint32_t>(out, 0xC) = word1;
    const uint32_t word2 = field<uint32_t>(gptr<void>(entry), 0);
    field<uint32_t>(out, 0x14) = word2;
    const uint32_t word3 = field<uint32_t>(gptr<void>(entry), 4);
    field<uint32_t>(out, 0x18) = word3;
    return 0;
}
GA2_END_DISC_NS
