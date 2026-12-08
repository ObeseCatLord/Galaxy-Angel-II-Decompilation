// Small functions of the common area (wave t22; owner "unknown" in the clustering, placed by neighbouring clusters, callers
// and the RTTI class of the virtual slot): word accessors and setters, an offset relocation, a copy of two pieces into a
// two-segment buffer, the FixString30 fill of 0x28-byte records. Names are descriptive except the RTTI virtual slot
// CSpaceSoundSourceControlKeepBase::vfn_6 (db/vtables.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The registers hold 32-bit values sign-extended after addiu/addu: the cursor after one step.
    uint64_t stepped(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }
}

// orig zettai 0x002136c8, mugen-1 0x0022cef8, mugen-2 0x00215178, eigou-1 0x00239bf8, eigou-2 0x0022df68; cluster C04319
// The word at +8 (neighbours C04314 and C04331 are common functions).
uint32_t Common_GetWord8(gptr<void> self)
{
    return field<uint32_t>(self, 8);
}

// orig zettai 0x00214978, mugen-1 0x0022e1a8, mugen-2 0x00216428, eigou-1 0x0023aea8, eigou-2 0x0022f218; cluster C04348
// Stores a word in the table kData_PairTab250 (the word table of Common_StorePairScaled, C04350) at index idx; v0 not
// meaningful.
void Common_SetPairTab250Word(uint32_t idx, uint32_t value)
{
    at<uint32_t>(kData_PairTab250 + (idx << 2)) = value;
}

// orig zettai 0x0021aad8, mugen-1 0x00234308, mugen-2 0x0021c588, eigou-1 0x00241008, eigou-2 0x00235378; cluster C04450
// Clears the word at +0x9c (the neighbour C04451 is Common_GetWord9C).
void Common_ClearWord9C(gptr<void> self)
{
    field<uint32_t>(self, 0x9c) = 0u;
}

// orig zettai 0x0021ae30, mugen-1 0x00234660, mugen-2 0x0021c8e0, eigou-1 0x00241360, eigou-2 0x002356d0; cluster C04456
// Turns the four offsets at +0x24, +0x2c, +0x34 and +0x3c into addresses (adds the object's own address to each); returns
// the object (the neighbour C04457 is Common_GetIndexedPtrBounded, which reads the same kind of block).
gptr<void> Common_RelocateOffsets(gptr<void> self)
{
    const uint32_t w24 = field<uint32_t>(self, 0x24);
    const uint32_t w2c = field<uint32_t>(self, 0x2c);
    const uint32_t w34 = field<uint32_t>(self, 0x34);
    const uint32_t w3c = field<uint32_t>(self, 0x3c);
    field<uint32_t>(self, 0x24) = self.addr + w24;
    field<uint32_t>(self, 0x2c) = self.addr + w2c;
    field<uint32_t>(self, 0x34) = self.addr + w34;
    field<uint32_t>(self, 0x3c) = self.addr + w3c;
    return self;
}

// orig zettai 0x00284990, mugen-1 0x002a0728, mugen-2 0x00286450, eigou-1 0x002ad4a8, eigou-2 0x002a17a8; cluster C06208
// Virtual slot 6 of CSpaceSoundSourceControlKeepBase (RTTI, db/vtables.tsv; slot 4 is in common/n5d_planes.cpp): returns 1;
// self is not used.
uint32_t CSpaceSoundSourceControlKeepBase_vfn_6(gptr<void>)
{
    return 1u;
}

// orig zettai 0x00246f58, mugen-1 0x00260b58, mugen-2 0x00248a08, eigou-1 0x0026d898, eigou-2 0x00261bc8; cluster C05106
// The same code as Common_CopyTwoPartsToSplitBuffer (C05048; another instantiation, other callers, among them common
// functions): writes src1 (len1 bytes) then src2 (len2 bytes) into the two segments dst1 (size1 bytes) and dst2 (size2
// bytes) with Libc_memcpy; 0 when the segments are too small for len1 + len2 (32-bit sums), else len1 + len2. size1, len1
// and len2 are whole registers in the slt tests; size2 only feeds the 32-bit capacity sum.
int32_t Common_CopyTwoPartsToSplitBuffer_C05106(gptr<void> dst1, int64_t size1, gptr<void> dst2, int32_t size2,
                                                gptr<const void> src1, int64_t len1, gptr<const void> src2, int64_t len2)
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

// orig zettai 0x00291bf0, mugen-1 0x002ae0a0, mugen-2 0x00293700, eigou-1 0x002bc0e8, eigou-2 0x002af120; cluster C06537
// Copy-constructs `count` FixString30 records of 0x28 bytes (RTTI class t10CFixString2ZUsUs_30_, vtable
// kData_VtblFixString30 at +0x24, length halfword at +0x20; the string starts at +0) at dest from the one record src:
// for a destination that is not 0 the vtable is stored, length + 1 bytes are copied with Libc_memcpy and the length
// halfword is stored (read again after the copy). Returns the end of the destination. The sibling of
// Common_FixString30_FillN (C06540, records of 0x2c bytes). dest and count are whole registers in the first tests; the
// loop counts the narrowed value down.
gptr<void> Common_FixString30_FillN28(uint64_t dest, int64_t count, gptr<const void> src)
{
    uint64_t dst = dest;
    if (count == 0)
        return gptr<void>(static_cast<uint32_t>(dst));
    int32_t n = static_cast<int32_t>(count);
    do
    {
        if (dst != 0u)
        {
            const uint32_t len = field<uint16_t>(src, 0x20);
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(dst)), 0x24) = kData_VtblFixString30;
            Libc_memcpy(gptr<void>(static_cast<uint32_t>(dst)), src, len + 1u);
            field<uint16_t>(gptr<void>(static_cast<uint32_t>(dst)), 0x20) = field<uint16_t>(src, 0x20);
        }
        n = static_cast<int32_t>(static_cast<uint32_t>(n) - 1u);
        dst = stepped(dst, 0x28u);
    } while (n != 0);
    return gptr<void>(static_cast<uint32_t>(dst));
}
GA2_END_DISC_NS
