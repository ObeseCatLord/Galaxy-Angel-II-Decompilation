// An Axl slot-table function (wave t22): placed in the Axl area by its neighbours C05000 (Axl_ClearSlotEntry) and C05002
// (Axl_TestSlotValuePositive), which use the same flag table and the same (a * 4 + b) slot index.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t22.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x00242df0, mugen-1 0x0025c9f0, mugen-2 0x002448a0, eigou-1 0x002696f0, eigou-2 0x0025da60; cluster C05006
// Exchanges the word of entry (a, b) in the slot table kData_SlotTable_2cf990 (a < 2, b < 4, index (a * 4 + b) * 4; the
// table sits between the tables of Axl_ClearSlotEntry) for `value`, when the flag word of the same index in
// kData_SlotFlags_7fea00 (the flag table of Axl_TestSlotValuePositive) is not 0; returns the old word, or 0 and changes
// nothing when an index is out of range or the flag is 0. a and b are whole registers in the unsigned compares (sltiu).
uint32_t Axl_ExchangeSlotValue(uint64_t a, uint64_t b, uint32_t value)
{
    if (!(a < 2u))
        return 0u;
    if (!(b < 4u))
        return 0u;
    const uint32_t offset = ((static_cast<uint32_t>(a) << 2) + static_cast<uint32_t>(b)) << 2;
    if (at<uint32_t>(kData_SlotFlags_7fea00 + offset) == 0u)
        return 0u;
    const uint32_t old = at<uint32_t>(kData_SlotTable_2cf990 + offset);
    at<uint32_t>(kData_SlotTable_2cf990 + offset) = value;
    return old;
}
GA2_END_DISC_NS
