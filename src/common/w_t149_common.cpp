// Wave t149, common: the lowest-set-bit search C05713 and the KeepBase constructor of the space sound source control C00865.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t149.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0026e500, mugen-1 0x0028a108, mugen-2 0x0026ffb0, eigou-1 0x00296e88, eigou-2 0x0028b178; cluster C05713
// descriptive name: the number of trailing zero bits of the 32-bit value (steps of 16, 8, 4, 2 and 1 bits, each shifting the value
// right when its low part is zero); a non-zero value is stored shifted down to its lowest set bit (an odd number) at *out and the
// bit index is returned; zero gives 0x20 and stores nothing.
int32_t Common_FindLowestSetBitAndShift_C05713(gptr<uint32_t> out, uint32_t value)
{
    int32_t count = 0;
    if ((value & 0xffffu) == 0u)
    {
        count = 0x10;
        value = value >> 16;
    }
    if ((value & 0xffu) == 0u)
    {
        count = count + 8;
        value = value >> 8;
    }
    if ((value & 0xfu) == 0u)
    {
        count = count + 4;
        value = value >> 4;
    }
    if ((value & 0x3u) == 0u)
    {
        count = count + 2;
        value = value >> 2;
    }
    if ((value & 0x1u) != 0u)
    {
        at<uint32_t>(out.addr) = value;
        return count;
    }
    value = value >> 1;
    count = count + 1;
    if (value == 0u)
        return 0x20;
    at<uint32_t>(out.addr) = value;
    return count;
}

// orig zettai 0x00131748, mugen-1 0x001320c8, mugen-2 0x00131e08, eigou-1 0x00132228, eigou-2 0x001320c8; cluster C00865
// descriptive name: the constructor of CSpaceSoundSourceControlKeepBase (vtbl_CSpaceSoundSourceControlKeepBase in the Ghidra
// database, db/classes.tsv): CSpaceSoundSourceControlImp::CSpaceSoundSourceControlImp(self, a1, a3, f12), then the word t0 at +0x50,
// the low word of a2 at +0x24 and the KeepBase virtual table at +0. When a2 (whole register) is zero the quadword at (word +0x10)
// & ~15 is copied (lq / sq) to (self + 0x30) & ~15 and the floats at +0x40, +0x48 and +0x44 are cleared, in that order.
// The Imp constructor takes b as 0/1 (a2 != 0 of its whole register), so the register a3 reaches it as (a3 != 0).
void Common_ConstructSoundSourceControlKeepBase_C00865(gptr<void> self, uint32_t a1, uint64_t a2, uint64_t a3, uint32_t t0, float c)
{
    CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(self, a1, a3 != 0u ? 1 : 0, c);
    field<uint32_t>(self, 0x50) = t0;
    field<uint32_t>(self, 0x24) = static_cast<uint32_t>(a2);
    field<uint32_t>(self, 0) = kData_Vtbl_CSpaceSoundSourceControlKeepBase_t149;
    if (a2 == 0u)
    {
        const uint32_t from = field<uint32_t>(self, 0x10) & ~0xfu;
        const uint32_t to = (self.addr + 0x30u) & ~0xfu;
        const uint64_t lo = at<uint64_t>(from);
        const uint64_t hi = at<uint64_t>(from + 8u);
        at<uint64_t>(to) = lo;
        at<uint64_t>(to + 8u) = hi;
        field<uint32_t>(self, 0x48) = 0u;
        field<uint32_t>(self, 0x40) = 0u;
        field<uint32_t>(self, 0x44) = 0u;
    }
}
GA2_END_DISC_NS
