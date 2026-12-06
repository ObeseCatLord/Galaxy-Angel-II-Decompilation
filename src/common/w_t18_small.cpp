// Small leaf functions of the common area whose cluster the clustering could not place (wave t18): a masked byte table, two
// word accessors, two indexed address setters and the copy of two pieces into a two-segment buffer. The area is the one the
// callers belong to (db/clusters.tsv: C04302, C04451, C05043, C05044 are called by common functions only). Names are
// descriptive (no symbols); offsets and limits that differ between the discs are taken from each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00212988, mugen-1 0x0022c1b8, mugen-2 0x00214438, eigou-1 0x00238eb8, eigou-2 0x0022d228; cluster C04302
// For idx < 0x30 (unsigned, the whole 64-bit register): -1 when bit idx of the 48-bit mask (bits 0-23 in the word
// Word_2ce400, bits 24-47 in the word after it) is clear, else the byte idx of the table Table_2ce130 (0..255). -1 for idx >= 0x30.
int32_t Common_LookupMaskedByte48(uint64_t idx)
{
    if (!(idx < 0x30u))
        return -1;
    if (static_cast<int64_t>(idx) < 0x18)
    {
        const uint64_t mask = at<uint32_t>(kData_Word_2ce400);
        if (((mask >> (idx & 63u)) & 1u) == 0u)
            return -1;
    }
    else
    {
        const uint64_t mask = at<uint32_t>(kData_Word_2ce404);
        const uint32_t shift = static_cast<uint32_t>(idx) - 0x18u;
        if (((mask >> (shift & 63u)) & 1u) == 0u)
            return -1;
    }
    return at<uint8_t>(kData_Table_2ce130 + static_cast<uint32_t>(idx));
}

// orig zettai 0x00216a78, mugen-1 0x002302a8, mugen-2 0x00218528, eigou-1 0x0023cfa8, eigou-2 0x00231318; cluster C04393
// The word at the data address kData_Word_2cdc60 (0x2cdc60 on zettai). Placement evidence: the callers are 3 common
// functions, 1 game function and 4 of the multistream-ee library (db/clusters.tsv); the common ones are the most numerous
// of the callers that belong to a library of this tree.
uint32_t Common_GetGlobalWord_2cdc60()
{
    return at<uint32_t>(kData_Word_2cdc60);
}

// orig zettai 0x0021aae0, mugen-1 0x00234310, mugen-2 0x0021c590, eigou-1 0x00241010, eigou-2 0x00235380; cluster C04451
// The word at +0x9c.
uint32_t Common_GetWord9C(gptr<void> self)
{
    return field<uint32_t>(self, 0x9C);
}

namespace
{
    // Shared body of C05043 and C05044: the static object at kData_Obj_2cfa28 has an entry count (+0x60, +0x64 on eigou-1), a
    // base (+0x54, +0x58) and two sizes (+0x1c4, +0x1c8); for 0 <= idx < count the word at `dstOff` becomes
    // base + ((((size1 >> 4) * size2) >> 4) * idx << 10), all in 32-bit unsigned arithmetic (mult keeps the low 32 bits).
    // idx is the whole 64-bit register (bltz, slt): an index with upper bits set is negative or out of range.
    void setIndexedAddr(int64_t idx, uint32_t dstOff)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCountOff = 0x64u;
        constexpr uint32_t kBaseOff = 0x58u;
#else
        constexpr uint32_t kCountOff = 0x60u;
        constexpr uint32_t kBaseOff = 0x54u;
#endif
        const gptr<void> obj(kData_Obj_2cfa28);
        if (idx < 0)
            return;
        const int32_t count = field<int32_t>(obj, kCountOff);
        if (!(idx < static_cast<int64_t>(count)))
            return;
        const uint32_t size1 = field<uint32_t>(obj, 0x1C4) >> 4;
        const uint32_t size2 = field<uint32_t>(obj, 0x1C8);
        const uint32_t base = field<uint32_t>(obj, kBaseOff);
        const uint32_t step = (size1 * size2) >> 4;
        const uint32_t off = (step * static_cast<uint32_t>(idx)) << 10;
        field<uint32_t>(obj, dstOff) = base + off;
    }
}

// orig zettai 0x002448f0, mugen-1 0x0025e4f0, mugen-2 0x002463a0, eigou-1 0x0026b1f8, eigou-2 0x0025f560; cluster C05043
// Sets the first indexed address of the static object (word at +0x58, +0x5c on eigou-1) for entry idx; nothing when idx is
// negative or not below the entry count. v0 is not meaningful (the callers ignore it).
void Common_SetIndexedAddrA(int64_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    setIndexedAddr(idx, 0x5Cu);
#else
    setIndexedAddr(idx, 0x58u);
#endif
}

// orig zettai 0x00244940, mugen-1 0x0025e540, mugen-2 0x002463f0, eigou-1 0x0026b248, eigou-2 0x0025f5b0; cluster C05044
// As Common_SetIndexedAddrA for the second address (word at +0x5c, +0x60 on eigou-1).
void Common_SetIndexedAddrB(int64_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    setIndexedAddr(idx, 0x60u);
#else
    setIndexedAddr(idx, 0x5Cu);
#endif
}

// orig zettai 0x00244a28, mugen-1 0x0025e628, mugen-2 0x002464d8, eigou-1 0x0026b340, eigou-2 0x0025f698; cluster C05048
// Writes the pieces src1 (len1 bytes) and src2 (len2 bytes) one after the other into a buffer made of two segments, dst1
// (size1 bytes) and dst2 (size2 bytes), with Libc_memcpy: 0 (nothing copied) when the segments are too small for
// len1 + len2 (32-bit sums), else len1 + len2. Case len1 >= size1: src1 fills dst1 and its rest and all of src2 go to
// dst2; case len2 < size1 - len1: both fit in dst1; otherwise src2 is split at the end of dst1. size1, len1 and len2 are
// compared as whole 64-bit registers (slt); size2 only feeds the 32-bit capacity sum. Placement evidence: none direct (the
// callers C05049 and C05050 are unplaced too); the adjacent clusters C05043 and C05044 are called by common functions.
int32_t Common_CopyTwoPartsToSplitBuffer(gptr<void> dst1, int64_t size1, gptr<void> dst2, int32_t size2, gptr<const void> src1,
                                         int64_t len1, gptr<const void> src2, int64_t len2)
{
    const uint32_t end = static_cast<uint32_t>(len1) + static_cast<uint32_t>(len2);
    const int32_t capacity = static_cast<int32_t>(static_cast<uint32_t>(size1) + static_cast<uint32_t>(size2));
    const bool tooSmall = capacity < static_cast<int32_t>(end);
    const bool firstShort = len1 < size1;
    if (tooSmall)
        return 0;
    if (!firstShort)
    {
        Libc_memcpy(dst1, src1, static_cast<uint32_t>(size1));
        Libc_memcpy(dst2, gptr<const void>(src1.addr + static_cast<uint32_t>(size1)),
                    static_cast<uint32_t>(len1) - static_cast<uint32_t>(size1));
        Libc_memcpy(gptr<void>(dst2.addr + static_cast<uint32_t>(len1) - static_cast<uint32_t>(size1)), src2,
                    static_cast<uint32_t>(len2));
        return static_cast<int32_t>(end);
    }
    const int32_t rest = static_cast<int32_t>(static_cast<uint32_t>(size1) - static_cast<uint32_t>(len1));
    if (len2 < static_cast<int64_t>(rest))
    {
        Libc_memcpy(dst1, src1, static_cast<uint32_t>(len1));
        Libc_memcpy(gptr<void>(dst1.addr + static_cast<uint32_t>(len1)), src2, static_cast<uint32_t>(len2));
        return static_cast<int32_t>(end);
    }
    Libc_memcpy(dst1, src1, static_cast<uint32_t>(len1));
    Libc_memcpy(gptr<void>(dst1.addr + static_cast<uint32_t>(len1)), src2, static_cast<uint32_t>(rest));
    Libc_memcpy(dst2, gptr<const void>(src2.addr + static_cast<uint32_t>(size1) - static_cast<uint32_t>(len1)),
                static_cast<uint32_t>(len2) - static_cast<uint32_t>(rest));
    return static_cast<int32_t>(end);
}
GA2_END_DISC_NS
