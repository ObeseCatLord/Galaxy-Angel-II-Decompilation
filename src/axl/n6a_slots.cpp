// Axl slot tables (N6, group A): clears one entry of the small per-slot tables.
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x002428e8, mugen-1 0x0025c4e8, mugen-2 0x00244398, eigou-1 0x002691e8, eigou-2 0x0025d558; cluster 5000
// Clears entry (a, b) of the slot tables for a < 2 and b < 4 (anything else changes nothing): the words
// kData_SlotTableD, kData_SlotTableB and kData_SlotTableA at index a * 4 + b are set to 0 and kData_SlotTableC to -1, and the
// six bytes of kData_SlotBytes + (a * 12 + b * 3) * 2 (counting down from that address) to 0. Both arguments are unsigned
// 64-bit compares in the original.
void Axl_ClearSlotEntry(uint32_t a, uint32_t b)
{
    if (!(a < 2u && b < 4u))
        return;
    const uint32_t a2 = a << 2;
    const uint32_t offset = (a2 + b) << 2;
    const uint32_t bytes = (((a << 1) + a) << 2) + ((b << 1) + b);
    at<uint32_t>(kData_SlotTableD_2cf9f0 + offset) = 0u;
    at<uint32_t>(kData_SlotTableB_2cf9b0 + offset) = 0u;
    uint32_t p = kData_SlotBytes_7fea75 + (bytes << 1);
    at<uint32_t>(kData_SlotTableC_2cf9d0 + offset) = 0xffffffffu;
    int32_t i = 5;
    do
    {
        --i;
        at<uint8_t>(p) = 0;
        --p;
    } while (i >= 0);
    at<uint32_t>(kData_SlotTableA_2cf970 + ((a2 + b) << 2)) = 0u;
}
GA2_END_DISC_NS
