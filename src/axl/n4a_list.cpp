// Axl library list, ring-buffer and slot-table helpers (N4, group A): the block table at zettai 0x7f96e8, the named node
// list, byte/word readers, the free list push and the big-number word array compare.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The block table: 16-byte entries from the table address (+4 flags word, +8 and +0xa shorts, +0xc a word); the shorts
    // at +0x2004 / +0x2008 / +0x200a hold the table's bounds.
    constexpr uint32_t kTable = kData_BlockTable_7f96e8;

    inline uint32_t entry(int32_t index)
    {
        return kTable + (static_cast<uint32_t>(index) << 4);
    }

    inline void publishReleaseRangeRegisters(uint64_t v0, uint64_t v1, uint64_t a0, uint64_t a1,
                                             uint64_t a2, uint64_t a3, uint64_t t0)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[2], v0);
        ::ga2::abi::setScalarReg(ctx->r[3], v1);
        ::ga2::abi::setScalarReg(ctx->r[4], a0);
        ::ga2::abi::setScalarReg(ctx->r[5], a1);
        ::ga2::abi::setScalarReg(ctx->r[6], a2);
        ::ga2::abi::setScalarReg(ctx->r[7], a3);
        ::ga2::abi::setScalarReg(ctx->r[8], t0);
    }
}

// orig zettai 0x0022c248, mugen-1 0x00245ca0, mugen-2 0x0022dcf8, eigou-1 0x002529a0, eigou-2 0x00246d10; cluster 4685
// bits / 32 (truncated toward 0) is the entry that starts a block. When it lies inside the bounds (shorts +0x2004 and
// +0x2008) and has flag 4: the entries of the block (count: short +0xa of the entry) are cleared (flags 0, short +8 = -1,
// short +0xa = 0, word +0xc = 0); when the block ended at the upper bound (+0x2008) the bound drops to one past the
// highest entry below with flag 1.
void Axl_ReleaseBlockEntries(int32_t bits)
{
    int32_t n = bits;
    if (n < 0)
        n = bits + 0x1f;
    n = n >> 5;
    const int32_t lo = at<int16_t>(kTable + 0x2004u);
    if (n < lo)
        return;
    const int32_t hi = at<int16_t>(kTable + 0x2008u);
    if (!(n < hi))
        return;
    const uint32_t e = entry(n);
    if ((at<uint32_t>(e + 4u) & 0x4u) == 0u)
        return;
    int32_t a1 = n;
    const int32_t count = at<int16_t>(e + 0xau);
    const int32_t end = n + count;
    if (a1 < end)
    {
        uint32_t p = e;
        a1 = end - a1;
        do
        {
            a1 = a1 - 1;
            at<uint32_t>(p + 4u) = 0u;
            at<int16_t>(p + 8u) = -1;
            at<int16_t>(p + 0xau) = 0;
            at<uint32_t>(p + 0xcu) = 0u;
            p += 0x10u;
        } while (a1 != 0);
    }
    if (end != at<int16_t>(kTable + 0x2008u))
        return;
    a1 = n - 1;
    const int32_t low = at<int16_t>(kTable + 0x2004u);
    if (low < a1)
    {
        uint32_t p = entry(a1) + 4u;
        if ((at<uint32_t>(p) & 0x1u) == 0u)
        {
            const int32_t floorIdx = low;
            a1 = a1 - 1;
            for (;;)
            {
                if (!(floorIdx < a1))
                    break;
                p -= 0x10u;
                if ((at<uint32_t>(p) & 0x1u) != 0u)
                    break;
                a1 = a1 - 1;
            }
        }
    }
    at<int16_t>(kTable + 0x2008u) = static_cast<int16_t>(a1 + 1);
}

// orig zettai 0x0022c358, mugen-1 0x00245db0, mugen-2 0x0022de08, eigou-1 0x00252ab0, eigou-2 0x00246e20; cluster 4686
// Clears the entries start .. start+count-1 (all entries between the bounds +0x2008 and +0x200a when count is
// negative; otherwise clamped to them). The range is first widened to whole blocks: a start entry with flag 1 moves to
// the entry named by its short +8, an end entry (the one before the end) with flag 1 moves the end to short +8 plus
// short +0xa. Every entry with flag 1 is cleared (a flag 2 entry also clears bit 4 of the word its word +0xc points to).
void Axl_ReleaseBlockRange(int32_t start, int32_t count)
{
    (void)start;
    (void)count;
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint64_t entryA0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4]));
    const uint64_t entryA1 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5]));
    auto s32 = [](uint32_t value) -> uint64_t
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    auto s16 = [](int16_t value) -> uint64_t
    {
        return static_cast<uint64_t>(static_cast<int64_t>(value));
    };

    uint64_t v0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2]));
    uint64_t v1 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[3]));
    uint64_t a0 = entryA0;
    uint64_t a1 = entryA1;
    uint64_t a2 = entryA0; // daddu in the bgez delay slot
    uint64_t a3 = 0;
    uint64_t t0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[8]));
    uint32_t lastBranchPc = kAddr_Axl_ReleaseBlockRange;

    if (static_cast<int64_t>(entryA1) < 0)
    {
        const int32_t hi = at<int16_t>(kTable + 0x200au);
        const int32_t lo = at<int16_t>(kTable + 0x2008u);
        t0 = s32(0x00800000u); // lui $t0, 0x80
        v0 = s32(kTable);      // addiu $v0, $t0, per-disc table displacement
        a3 = s16(static_cast<int16_t>(hi));
        lastBranchPc = kAddr_Axl_ReleaseBlockRange + 0x14u; // unconditional b to the common bound path
        a2 = s16(static_cast<int16_t>(lo));                 // delay slot
    }
    else
    {
        t0 = s32(kTable & 0xffff0000u); // lui $t0, per-disc upper half
        a3 = s32(static_cast<uint32_t>(entryA0) + static_cast<uint32_t>(entryA1));
        const int32_t hiMax = at<int16_t>(kTable + 0x200au);
        const int32_t loMin = at<int16_t>(kTable + 0x2008u);
        a0 = s16(static_cast<int16_t>(hiMax));
        a1 = s16(static_cast<int16_t>(loMin));
        v1 = static_cast<int64_t>(a0) < static_cast<int64_t>(a3) ? 1u : 0u;
        v0 = static_cast<int64_t>(a2) < static_cast<int64_t>(a1) ? 1u : 0u;
        if (v1 != 0u)
            a3 = a0; // movn $a3, $a0, $v1
        if (v0 != 0u)
            a2 = a1; // movn $a2, $a1, $v0
    }

    // Common start-bound flag check. The address additions and LUI/ADDIU results are 32-bit sign-extended.
    a1 = s32(kTable);
    a0 = s32(static_cast<uint32_t>(a2) << 4);
    t0 = s32(kTable + 4u);
    v1 = s32(static_cast<uint32_t>(a0) + static_cast<uint32_t>(t0));
    v0 = s32(at<int32_t>(static_cast<uint32_t>(v1)));
    v0 = static_cast<uint32_t>(v0) & 0x1u; // andi
    lastBranchPc = kAddr_Axl_ReleaseBlockRange + 0x5cu;
    const uint64_t startEntry = s32(static_cast<uint32_t>(a0) + static_cast<uint32_t>(a1)); // beqz delay slot
    v0 = startEntry;
    if ((at<uint32_t>(static_cast<uint32_t>(v1)) & 0x1u) != 0u)
        a2 = s16(at<int16_t>(static_cast<uint32_t>(startEntry) + 8u));

    // Common end-bound flag check, including the end entry's short count and first index.
    a0 = s32((static_cast<uint32_t>(a3) << 4) - 0x10u);
    v1 = s32(static_cast<uint32_t>(a0) + static_cast<uint32_t>(t0));
    v0 = s32(at<int32_t>(static_cast<uint32_t>(v1)));
    v0 = static_cast<uint32_t>(v0) & 0x1u;
    lastBranchPc = kAddr_Axl_ReleaseBlockRange + 0x7cu;
    const uint64_t endEntry = s32(static_cast<uint32_t>(a0) + static_cast<uint32_t>(a1)); // beqz delay slot
    v0 = endEntry;
    if ((at<uint32_t>(static_cast<uint32_t>(v1)) & 0x1u) != 0u)
    {
        a0 = s16(at<int16_t>(static_cast<uint32_t>(endEntry) + 0xau));
        v1 = s16(at<int16_t>(static_cast<uint32_t>(endEntry) + 8u));
        a3 = s32(static_cast<uint32_t>(v1) + static_cast<uint32_t>(a0));
    }

    // The signed 64-bit comparison and SLL delay slot decide whether the loop is entered.
    a0 = a2;
    v0 = static_cast<int64_t>(a0) < static_cast<int64_t>(a3) ? 1u : 0u;
    lastBranchPc = kAddr_Axl_ReleaseBlockRange + 0x98u;
    v0 = s32(static_cast<uint32_t>(a0) << 4); // delay slot
    const uint32_t flagsBase = kTable + 4u;
    if (static_cast<int64_t>(a0) < static_cast<int64_t>(a3))
    {
        int32_t n = static_cast<int32_t>(static_cast<uint32_t>(a3) - static_cast<uint32_t>(a0));
        uint32_t p = static_cast<uint32_t>(v0) + flagsBase;
        a0 = s32(static_cast<uint32_t>(n));
        a1 = s32(p);
        a2 = s32(0xffffffffu);
        a3 = s32(0xfffffffbu);
        do
        {
            const uint32_t flags = at<uint32_t>(p);
            v0 = flags & 0x1u;
            v1 = flags & 0x2u;
            if ((flags & 0x1u) != 0u)
            {
                if ((flags & 0x2u) != 0u)
                {
                    const uint32_t target = at<uint32_t>(p + 8u);
                    const uint32_t w = at<uint32_t>(target);
                    const uint32_t cleared = w & 0xfffffffbu;
                    at<uint32_t>(target) = cleared;
                    v0 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(cleared)));
                    v1 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(target)));
                }
                at<uint32_t>(p) = 0u;
                at<int16_t>(p + 4u) = -1;
                at<int16_t>(p + 6u) = 0;
                at<uint32_t>(p + 8u) = 0u;
            }
            n = n - 1;
            p += 0x10u;
            a0 = s32(static_cast<uint32_t>(n));
            a1 = s32(p);
            publishReleaseRangeRegisters(v0, v1, a0, a1, a2, a3, t0);
            if (n != 0)
            {
                // C04686's taken BNE at +0xf0 reaches +0xb0 after its delay-slot pointer increment.
                R5900Context *const ctx = ::ga2::g_env.ctx;
                ctx->pc = kAddr_Axl_ReleaseBlockRange + 0xb0u;
                ctx->branch_pc = kAddr_Axl_ReleaseBlockRange + 0xf0u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin();
            }
        } while (n != 0);
        lastBranchPc = kAddr_Axl_ReleaseBlockRange + 0xf0u;
    }

    publishReleaseRangeRegisters(v0, v1, a0, a1, a2, a3, t0);
    ctx->branch_pc = lastBranchPc;
    ctx->in_delay_slot = false;
}

// orig zettai 0x0022e9c0, mugen-1 0x00248418, mugen-2 0x00230470, eigou-1 0x00255118, eigou-2 0x00249488; cluster 4707
// Walks the circular list whose head is at the block address (first link at +0; the node of a link is link - 0x1c) and
// returns the first node whose name (the member at +0x34, Axl_AddrOf_34) compares equal to name with strcmp, else 0.
gptr<void> Axl_FindNodeByName(gptr<const char> name)
{
    const uint32_t head = kData_NodeList_7fb700;
    uint32_t link = at<uint32_t>(head);
    if (link == head)
        return gptr<void>(0u);
    uint32_t node = link - 0x1cu;
    for (;;)
    {
        const gptr<void> member = Axl_AddrOf_34(gptr<void>(node));
        const int32_t cmp = Libc_strcmp(gptr<const char>(member.addr), name);
        if (cmp == 0)
            return gptr<void>(node);
        link = at<uint32_t>(link);
        if (link == head)
            return gptr<void>(0u);
        node = link - 0x1cu;
    }
}

// orig zettai 0x0023d418, mugen-1 0x00256e98, mugen-2 0x0023eec8, eigou-1 0x00263b98, eigou-2 0x00257f08; cluster 4921
// The circular list whose head is at +0x24: 0 when the first link is the head itself, else first link + word +0x10.
uint32_t Axl_GetFirstListElementAddr(gptr<void> self)
{
    const uint32_t first = field<uint32_t>(self, 0x24);
    if (first == self.addr + 0x24u)
        return 0u;
    return first + field<uint32_t>(self, 0x10);
}

// orig zettai 0x002456d8, mugen-1 0x0025f2d8, mugen-2 0x00247188, eigou-1 0x0026c018, eigou-2 0x00260348; cluster 5066
// Two segments (start, length) of a ring buffer object: members +0x30 (offset), +0x34 (data), +0x38, +0x3c, +0x40.
// With the word +0 zero: (self + offset + 8, 0x28 - offset) and (word +0x34, word +0x40); otherwise the data from
// word +0x34 up to the nearer of two ends, and the rest.
void Axl_GetRingBufferSegments(gptr<void> self, gptr<uint32_t> outStart1, gptr<int32_t> outLen1, gptr<uint32_t> outStart2, gptr<int32_t> outLen2)
{
    if (field<uint32_t>(self, 0) == 0u)
    {
        const int32_t off = field<int32_t>(self, 0x30);
        const int32_t len = 0x28 - off;
        const uint32_t start = self.addr + static_cast<uint32_t>(off) + 8u;
        *outLen1 = len;
        *outStart1 = start;
        const int32_t w40 = field<int32_t>(self, 0x40);
        const uint32_t w34 = field<uint32_t>(self, 0x34);
        *outLen2 = w40;
        *outStart2 = w34;
        return;
    }
    const int32_t w40 = field<int32_t>(self, 0x40);
    const int32_t t2 = field<int32_t>(self, 0x38);
    const int32_t a0 = field<int32_t>(self, 0x3c);
    const int32_t t4 = w40 - t2;
    const int32_t t3 = w40 - a0;
    const uint32_t w34 = field<uint32_t>(self, 0x34);
    if (t4 < t3)
    {
        *outLen1 = t4;
        *outStart1 = w34 + static_cast<uint32_t>(t2);
        const int32_t w38 = field<int32_t>(self, 0x38);
        const int32_t w40b = field<int32_t>(self, 0x40);
        const uint32_t w34b = field<uint32_t>(self, 0x34);
        *outStart2 = w34b;
        *outLen2 = t3 - (w40b - w38);
        return;
    }
    *outLen1 = t3;
    *outLen2 = 0;
    *outStart1 = w34 + static_cast<uint32_t>(t2);
    *outStart2 = 0u;
}

// orig zettai 0x00246c40, mugen-1 0x00260840, mugen-2 0x002486f0, eigou-1 0x0026d580, eigou-2 0x002618b0; cluster 5093
// Returns word +0xc minus word +8; when that is not 0 also stores word +0 plus word +4 through outStart.
int32_t Axl_GetSpanLengthAndStart(gptr<void> self, gptr<uint32_t> outStart)
{
    const int32_t w8 = field<int32_t>(self, 8);
    const int32_t len = field<int32_t>(self, 0xc) - w8;
    if (len != 0)
    {
        const uint32_t w0 = field<uint32_t>(self, 0);
        *outStart = w0 + field<uint32_t>(self, 4);
    }
    return len;
}

// orig zettai 0x00246cf8, mugen-1 0x002608f8, mugen-2 0x002487a8, eigou-1 0x0026d638, eigou-2 0x00261968; cluster 5096
// Takes min(n, word +8) (signed) from the counter at +8 and returns the amount taken.
int32_t Axl_ConsumeFromSpan(gptr<void> self, int32_t n)
{
    const int32_t w = field<int32_t>(self, 8);
    int32_t taken = w;
    if (n < w)
        taken = n;
    field<int32_t>(self, 8) = w - taken;
    return taken;
}

// orig zettai 0x0025b080, mugen-1 0x00274c80, mugen-2 0x0025cb30, eigou-1 0x00281a00, eigou-2 0x00275cf0; cluster 5380
// Records array and count in two global words (addressed gp relative in the original: gp - 0x7ff0 and gp - 0x7fec) and
// clears array[count + 1] and array[0].
void Axl_InitFreeListArray(gptr<uint32_t> array, int32_t count)
{
    at<uint32_t>(kData_FreeListCount_4e6404) = static_cast<uint32_t>(count);
    at<uint32_t>(kData_FreeListHead_4e6400) = array.addr;
    const uint32_t v = (static_cast<uint32_t>(count) << 2) + array.addr;
    field<uint32_t>(gptr<void>(v), 4) = 0u;
    *array = 0u;
}

// orig zettai 0x0026e018, mugen-1 0x00289c20, mugen-2 0x0026fac8, eigou-1 0x002969a0, eigou-2 0x0028ac90; cluster 5705
// (Behaves as newlib's __ascii_mbtowc(reent, pwc, s, n); the first argument is unused.)
// 0 when src is 0, -1 when enable is 0; otherwise the byte at src is stored as a word through out (the original stores
// to a local when out is 0, which is not observable) and the result is whether the byte is not 0.
int32_t Libc_ascii_mbtowc(uint32_t unk_a0, gptr<uint32_t> out, gptr<uint8_t> src, uint32_t enable)
{
    if (src.addr == 0u)
        return 0;
    if (enable == 0u)
        return -1;
    const uint32_t b = *src;
    if (out.addr != 0u)
        *out = b;
    return *src != 0u ? 1 : 0;
}

// orig zettai 0x0026e1d8, mugen-1 0x00289de0, mugen-2 0x0026fc88, eigou-1 0x00296b60, eigou-2 0x0028ae50; cluster 5708
// (Behaves as newlib's _Bfree(reent, bigint): node = bigint, node[1] = its size class k, self = the reent.)
// node (not 0): pushes it on the singly linked free list whose head slot is heads[node[1]] (heads = word +0x4c of self):
// node[0] = old head, head = node.
void Libc_Bfree(gptr<void> self, gptr<uint32_t> node)
{
    if (node.addr == 0u)
        return;
    const uint32_t index = node[1];
    const uint32_t heads = field<uint32_t>(self, 0x4c);
    const uint32_t slot = heads + (index << 2);
    const uint32_t old = at<uint32_t>(slot);
    node[0] = old;
    at<uint32_t>(slot) = node.addr;
}

// orig zettai 0x0026ea20, mugen-1 0x0028a628, mugen-2 0x002704d0, eigou-1 0x002973a8, eigou-2 0x0028b698; cluster 5718
// (Behaves as newlib's __mcmp(a, b) on _Bigint values.)
// Compares two numbers stored as a length word (+0x10) and little-endian 32-bit words from +0x14: returns the length
// difference when the lengths differ, otherwise -1 / 1 for the first differing word (unsigned, from the top word down)
// and 0 when all are equal.
int32_t Libc_mcmp(gptr<void> a, gptr<void> b)
{
    const int32_t la = field<int32_t>(a, 0x10);
    const int32_t lb = field<int32_t>(b, 0x10);
    const int32_t diff = la - lb;
    if (diff != 0)
        return diff;
    const uint32_t bottom = a.addr + 0x14u;
    uint32_t pa = bottom + (static_cast<uint32_t>(lb) << 2);
    uint32_t pb = (b.addr + 0x14u) + (static_cast<uint32_t>(lb) << 2);
    pa -= 4u;
    for (;;)
    {
        pb -= 4u;
        const uint32_t wa = at<uint32_t>(pa);
        const uint32_t wb = at<uint32_t>(pb);
        const bool more = bottom < pa;
        const int32_t result = (wa < wb) ? -1 : 1;
        if (wa != wb)
            return result;
        if (!more)
            return 0;
        pa -= 4u;
    }
}
GA2_END_DISC_NS
