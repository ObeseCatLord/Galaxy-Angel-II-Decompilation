// t57: two routines of the common library's program state block (the screambank / qcol gap): sealing two buffers with
// their CRC-32 and a name lookup in a table of 0x30 byte records.
#include "ga2gen.h"

#include <cstdint>
#include <cstring>

#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t57.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The unaligned 32-bit store of the original's swl / swr pair (the same four bytes, little endian).
    void store32u(uint32_t address, uint32_t value)
    {
        std::memcpy(gptr<void>(address).get(), &value, 4);
    }
}

// orig zettai 0x1380f8, mugen-1 0x138c70, mugen-2 0x138920, eigou-1 0x138dd0, eigou-2 0x139970; cluster C00962
// descriptive name: records its arguments (a0 in Word_7ea944, a1 in Word_2bcab8) and seals two buffers with their CRC-32:
// the CRC-32 (Common_Crc32) of the first buffer a1 over Word_2bce78 - 4 bytes goes into its last four bytes (a1 + Word_2bce78
// - 4, unaligned: lwl/lwr then swl/swr of the original), then the same for the second buffer a2 over Word_2bce74 - 4 bytes
// (the size is read after the first store). Sets Word_2bcac0 to 5 and returns 1.
int32_t Common_SealTwoBuffers_C00962(uint32_t a0, gptr<void> first, gptr<void> second)
{
    const uint32_t firstSize = field<uint32_t>(gptr<void>(kData_Word_2bce78), 0);
    field<uint32_t>(gptr<void>(kData_Word_7ea944), 0) = a0;
    field<uint32_t>(gptr<void>(kData_Word_2bcab8), 0) = first.addr;
    const uint32_t firstCrc = Common_Crc32(gptr<const void>(first.addr), static_cast<int32_t>(firstSize - 4u));
    store32u(first.addr + firstSize - 4u, firstCrc);
    const uint32_t secondSize = field<uint32_t>(gptr<void>(kData_Word_2bce74), 0);
    const uint32_t secondCrc = Common_Crc32(gptr<const void>(second.addr), static_cast<int32_t>(secondSize - 4u));
    store32u(second.addr + secondSize - 4u, secondCrc);
    field<uint32_t>(gptr<void>(kData_Word_2bcac0), 0) = 5u;
    return 1;
}

// orig zettai 0x138400, mugen-1 0x138f78, mugen-2 0x138c28, eigou-1 0x1390d8, eigou-2 0x139c90; cluster C00969
// descriptive name: looks name up in the table of 0x30 byte records that the word State_2bcea0 points to (the record's name
// is its first bytes; the table ends at the first record whose first byte is 0, and the pointer is read again for every
// record). Returns the index of the first record whose name equals name (strcmp 0), else -1.
int32_t Common_FindRecordByName_C00969(gptr<const char> name)
{
    const gptr<void> holder(kData_State_2bcea0);
    if (field<int8_t>(gptr<void>(field<uint32_t>(holder, 0)), 0) == 0)
        return -1;
    int32_t index = 0;
    uint32_t offset = 0u;
    for (;;)
    {
        const uint32_t record = field<uint32_t>(holder, 0) + offset;
        offset += 0x30u;
        if (Libc_strcmp(gptr<const char>(record), name) == 0)
            return index;
        if (field<int8_t>(gptr<void>(field<uint32_t>(holder, 0) + offset), 0) == 0)
            return -1;
        ++index;
    }
}
GA2_END_DISC_NS
