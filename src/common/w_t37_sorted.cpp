// t37: sorted record allocators drawing from the fixed pool at kData_FixedPool_2b6690 (siblings of
// Common_AllocSortedNode, C00551).
#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t addr) { return ::ga2::load<uint32_t>(addr); }
    void sw(uint32_t addr, uint32_t v) { ::ga2::store<uint32_t>(addr, v); }

    // The 0x80-byte copy of the original: four doublewords are read, then four are written, eight times over
    // (LDL/LDR + SDL/SDR when either address is not 8-byte aligned, LD/SD otherwise: the same bytes).
    void copyRecord(uint32_t dst, uint32_t src)
    {
        for (uint32_t off = 0; off != 0x80u; off += 0x20u)
        {
            uint64_t t[4];
            for (unsigned i = 0; i != 4u; ++i)
                t[i] = ::ga2::load<uint64_t>(src + off + 8u * i);
            for (unsigned i = 0; i != 4u; ++i)
                ::ga2::store<uint64_t>(dst + off + 8u * i, t[i]);
        }
    }

    // Header words after the copy: +0 and +4 cleared, +0x10 keeps its low nibble group (& 0xf0) and gets 0x60000000 when
    // flag is non-zero (else 0x40000000), +0x14 cleared. The flag is tested as a whole 64-bit register.
    void initHeader(uint32_t rec, uint64_t flag)
    {
        sw(rec + 0x0, 0u);
        sw(rec + 0x4, 0u);
        const uint32_t v1 = flag != 0u ? 0x60000000u : 0x40000000u;
        sw(rec + 0x10, (lw(rec + 0x10) & 0xf0u) | v1);
        sw(rec + 0x14, 0u);
    }

    // Links rec into the circular list headed at head in front of the first node whose key (+0xc) is above rec's key
    // (unsigned), or in front of the head. The empty list takes a separate path with the same links.
    void insertSorted(uint32_t head, uint32_t rec)
    {
        uint32_t a0 = lw(head);
        uint32_t v1 = lw(rec + 0xcu);
        if (head == a0)
        {
            sw(rec + 0, a0);
            sw(rec + 4, a0);
            const uint32_t v0 = lw(a0);
            sw(v0 + 4u, rec);
            sw(a0, rec);
            return;
        }
        for (;;)
        {
            if (head == a0)
            {
                v1 = lw(a0 + 4u);
                break;
            }
            const uint32_t v0 = lw(a0 + 0xcu);
            if (v1 < v0)
            {
                v1 = lw(a0 + 4u);
                break;
            }
            a0 = lw(a0);
        }
        sw(rec + 0, a0);
        sw(rec + 4, v1);
        const uint32_t prev = lw(a0 + 4u);
        sw(prev, rec);
        sw(a0 + 4u, rec);
    }
}

// orig zettai 0x0011f250, mugen-1 0x0011f468, mugen-2 0x0011f2d0, eigou-1 0x0011f468, eigou-2 0x0011f468; cluster C00544
// Takes a record from the fixed pool, copies the 0x80-byte template src into it, initialises its header (flag selects
// 0x60000000 or 0x40000000 in +0x10), clears +0x6c/+0x70/+0x74, counts a use of the object at +0x28 (word at its +0)
// and links it into the sorted list at head. Returns the record, or 0 when the pool is empty.
gptr<void> Common_NewSortedRecord_C00544(gptr<void> head, gptr<void> src, uint64_t flag)
{
    T37Entry g(kAddr_Common_NewSortedRecord_C00544, 0x20);
    g.w(A0, kData_FixedPool_2b6690);
    uint64_t ep = g.begin(0x24u, kAddr_AxlFixedMemPool_Alloc, 0x2cu);
    const gptr<void> rec = AxlFixedMemPool_Alloc(gptr<void>(kData_FixedPool_2b6690));
    if (!g.resume(ep))
        return rec;
    g.w(A0, rec.addr);
    if (rec.addr == 0u)
    {
        g.w(A1, 0u);
        g.w(V0, 0u);
        g.leave(0x1c0u);
        return gptr<void>(0);
    }
    copyRecord(rec.addr, src.addr);
    initHeader(rec.addr, flag);
    g.w(A1, rec.addr);
    sw(rec.addr + 0x6c, 0u);
    sw(rec.addr + 0x70, 0u);
    sw(rec.addr + 0x74, 0u);
    const uint32_t counter = lw(rec.addr + 0x28);
    sw(counter, lw(counter) + 1u);
    insertSorted(head.addr, rec.addr);
    g.w(V0, rec.addr);
    g.leave(0x1c0u);
    return rec;
}

// orig zettai 0x0011f060, mugen-1 0x0011f278, mugen-2 0x0011f0e0, eigou-1 0x0011f278, eigou-2 0x0011f278; cluster C00543
// As C00544, but instead of counting a use it calls Axl_AddRef on each non-null object of the three words at +0x28,
// +0x2c and +0x30 of the new record.
gptr<void> Common_NewSortedRecordRefs_C00543(gptr<void> head, gptr<void> src, uint64_t flag)
{
    T37Entry g(kAddr_Common_NewSortedRecordRefs_C00543, 0x30);
    g.w(A0, kData_FixedPool_2b6690);
    uint64_t ep = g.begin(0x2cu, kAddr_AxlFixedMemPool_Alloc, 0x34u);
    const gptr<void> rec = AxlFixedMemPool_Alloc(gptr<void>(kData_FixedPool_2b6690));
    if (!g.resume(ep))
        return rec;
    g.w(A0, rec.addr);
    if (rec.addr == 0u)
    {
        g.w(A1, src.addr);
        g.w(V0, 0u);
        g.leave(0x1e4u);
        return gptr<void>(0);
    }
    copyRecord(rec.addr, src.addr);
    initHeader(rec.addr, flag);
    sw(rec.addr + 0x6c, 0u);
    sw(rec.addr + 0x70, 0u);
    sw(rec.addr + 0x74, 0u);
    uint32_t slot = rec.addr + 0x28u;
    int32_t left = 2;
    do
    {
        const uint32_t object = lw(slot);
        slot += 4u;
        if (object != 0u)
        {
            g.w(A0, object);
            ep = g.begin(0x154u, kAddr_Axl_AddRef, 0x15cu);
            Axl_AddRef(gptr<void>(object));
            if (!g.resume(ep))
                return rec;
        }
        left -= 1;
    } while (left >= 0);
    insertSorted(head.addr, rec.addr);
    g.w(V0, rec.addr);
    g.leave(0x1e4u);
    return rec;
}
GA2_END_DISC_NS
