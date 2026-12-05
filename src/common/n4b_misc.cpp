// Small accessors and helpers of the common library (N4, group B): word getters, the device controller's mask lookup,
// a float accumulator, a packed-byte setter and a keyed float store. Names are descriptive (the objects' classes are
// not decompiled yet) except CDeviceController::vfn_2, which is a virtual slot of a class in db/classes.tsv.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x001028a0, mugen-1 0x00102900, mugen-2 0x00102928, eigou-1 0x00102900, eigou-2 0x00102900; cluster 35
// The word at +0xc. (The cluster's 56 byte Ghidra function also contains the two entry points that follow this 8 byte
// accessor; the code that is entered at the cluster's address is only the load and the return.)
uint32_t Common_GetWord0C(gptr<void> self)
{
    return field<uint32_t>(self, 0xc);
}

// orig zettai 0x00113c78, mugen-1 0x00113d28, mugen-2 0x00113cf8, eigou-1 0x00113d28, eigou-2 0x00113d28; cluster 334
// CDeviceController virtual slot 2 (RTTI class 17CDeviceController, db/vtables.tsv): with i the word at +4, the mask
// ANDed with the first table's word i and the complement of the second table's word i. Both tables are in the program's
// data (two words each).
uint32_t CDeviceController_vfn_2(gptr<void> self, uint32_t mask)
{
    const uint32_t i = field<uint32_t>(self, 4) << 2;
    const uint32_t b = at<uint32_t>(kData_DeviceControllerTableB + i);
    const uint32_t a = at<uint32_t>(kData_DeviceControllerTableA + i);
    return (a & ~b) & mask;
}

// orig zettai 0x00117348, mugen-1 0x00117420, mugen-2 0x001173c8, eigou-1 0x00117420, eigou-2 0x00117420; cluster 404
// Follows the current entry (the array at +0x44, index at +0x50) to its table index, looks that up in the array of
// records at +0x58 and returns word idx of the table the record's word +4 names (the sibling of
// Common_CurrentRecordWord4, which reads the records through +0x24).
uint32_t Common_CurrentEntryWord(gptr<void> self, int32_t idx)
{
    const uint32_t entry = at<uint32_t>(field<uint32_t>(self, 0x44) + field<uint32_t>(self, 0x50) * 4u);
    const uint32_t record = at<uint32_t>(field<uint32_t>(self, 0x58) + at<uint32_t>(entry) * 4u);
    const uint32_t table = at<uint32_t>(record + 4u);
    return at<uint32_t>(table + static_cast<uint32_t>(idx) * 4u);
}

// orig zettai 0x00117410, mugen-1 0x001174e8, mugen-2 0x00117490, eigou-1 0x001174e8, eigou-2 0x001174e8; cluster 410
// Adds delta to the float at +0x104. wrap == 0: the sum is limited to 0 .. limit and the result is 0 when it was
// limited (it hit a bound), 1 otherwise. wrap != 0: the sum is brought into 0 .. limit by adding or subtracting limit
// as often as needed (the original loops; limit 0 would never end) and the result is always 1.
uint32_t Common_AdvanceFloat104(float delta, float limit, gptr<void> self, int32_t wrap)
{
    float f0 = field<float>(self, 0x104);
    float f1 = f0 + delta;
    field<float>(self, 0x104) = f1;
    if (wrap == 0)
    {
        f0 = 0.0f;
        if (!(f0 <= delta))
        {
            // delta negative (or not a number): the lower bound
            if (!(f1 <= f0))
                return 1u;
            field<float>(self, 0x104) = f0;
            return 0u;
        }
        if (!(limit <= f1))
            return 1u;
        field<float>(self, 0x104) = limit;
        return 0u;
    }
    f0 = 0.0f;
    if (!(f0 <= delta))
    {
        // (the delay slot of the likely branch reloads f1 from the word just stored: the same value)
        f1 = field<float>(self, 0x104);
        while (f1 <= f0)
        {
            f0 = f1 + limit;
            field<float>(self, 0x104) = f0;
            f1 = field<float>(self, 0x104);
            f0 = 0.0f;
        }
        return 1u;
    }
    if (!(limit <= f1))
        return 1u;
    do
    {
        f0 = field<float>(self, 0x104);
        f0 = f0 - limit;
        field<float>(self, 0x104) = f0;
    } while (limit <= f0);
    return 1u;
}

// orig zettai 0x001174d0, mugen-1 0x001175a8, mugen-2 0x00117550, eigou-1 0x001175a8, eigou-2 0x001175a8; cluster 411
// Stores value at +0xec and the three low bytes of a, b, c as 0x00aabbcc (a << 16, b << 8, c) at +0xf0.
void Common_SetWordECAndPackedF0(gptr<void> self, uint32_t value, uint32_t a, uint32_t b, uint32_t c)
{
    const uint32_t packed = ((a & 0xffu) << 16) + ((b & 0xffu) << 8) + (c & 0xffu);
    field<uint32_t>(self, 0xec) = value;
    field<uint32_t>(self, 0xf0) = packed;
}

// orig zettai 0x0012a5c0, mugen-1 0x0012ae38, mugen-2 0x0012ac80, eigou-1 0x0012af98, eigou-2 0x0012ae38; cluster 742
// The word at +0x80.
uint32_t Common_GetWord80(gptr<void> self)
{
    return field<uint32_t>(self, 0x80);
}

// orig zettai 0x0012a5c8, mugen-1 0x0012ae40, mugen-2 0x0012ac88, eigou-1 0x0012afa0, eigou-2 0x0012ae40; cluster 743
// Stores the words at +0x34 and +0x24 through the two pointers (in that order).
void Common_GetWords34And24(gptr<void> self, gptr<uint32_t> out34, gptr<uint32_t> out24)
{
    *out34 = field<uint32_t>(self, 0x34);
    *out24 = field<uint32_t>(self, 0x24);
}

// orig zettai 0x00132368, mugen-1 0x00132ce8, mugen-2 0x00132a28, eigou-1 0x00132e48, eigou-2 0x00132ce8; cluster 900
// The global pointer names a table of 512 slots: entry pointers from +0x2c and keys from +0x82c. When the slot
// (id & 0x1ff) holds the key id, stores value as a float at +0x1c of the entry and returns 1; else 0. (a0 is not read.)
uint32_t Common_SetKeyedFloat1C(float value, uint32_t unk_a0, int32_t id)
{
    const uint32_t table = at<uint32_t>(kData_KeyedEntryTablePtr);
    const uint32_t offset = (static_cast<uint32_t>(id) & 0x1ffu) << 2;
    // (the original's range test of the masked index, sltiu 0x200, is always true)
    uint32_t slot = 0;
    if (at<int32_t>(table + offset + 0x82cu) == id)
        slot = table + 0x28u + offset + 4u;
    if (slot == 0u)
        return 0u;
    const uint32_t entry = at<uint32_t>(slot);
    at<float>(entry + 0x1cu) = value;
    return 1u;
}
GA2_END_DISC_NS
