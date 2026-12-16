// t40: memmgr.c heap front ends (common/memmgr.c is the source name string of both).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

namespace
{
    constexpr uint32_t kTimerCount = 0x10000000u; // the hardware timer 0 count register the original reads and discards
}

// orig zettai 0x101978, mugen-1 0x1019d8, mugen-2 0x101a00, eigou-1 0x1019d8, eigou-2 0x1019d8; cluster C00016
// Allocation front end of the default heap (any other heap gives 0): takes the block from the sub-heap whose pointer is
// kept in a global when C00006 finds room there (and marks it and its owning block with bit 25 of the header word +8),
// otherwise allocates from the default heap itself with bit 0 of its flag word +0x2c set for the duration of the call.
// A zero size makes no allocation and returns 0.
gptr<void> Common_AllocDefaultHeap_C00016(uint64_t heap, uint64_t size, uint64_t alignment, gptr<const char> label)
{
    Entry g(kAddr_Common_AllocDefaultHeap_C00016, 0x30);
    if (heap != kData_Obj_DefaultHeap)
    {
        g.put(V0, 0u);
        g.leave(0x130u);
        return gptr<void>(0u);
    }
    const uint32_t subHeap = field<uint32_t>(gptr<void>(kData_Word_C00016_subheap), 0);
    g.put32(A0, subHeap);
    bool useSubHeap = false;
    if (subHeap != 0u)
    {
        g.put(A1, size);
        g.put(A2, alignment);
        uint64_t ep = g.call(0x50u, kAddr_Common_HeapFindBlockA, 0x58u);
        const uint32_t room = Common_HeapFindBlockA(gptr<void>(subHeap), static_cast<uint32_t>(size),
                                                    static_cast<uint32_t>(alignment));
        if (!g.resume(ep))
            return gptr<void>(0u);
        useSubHeap = room != 0u;
    }
    if (useSubHeap)
    {
        g.put32(A0, subHeap);
        g.put32(T0, kData_Str_C00016_file);
        uint32_t block = 0u;
        if (size != 0u)
        {
            g.put(A1, size);
            g.put(A2, alignment);
            g.put32(A3, label.addr);
            g.put32(T1, 0xc68u);
            g.put32(T2, 1u);
            g.put32(T3, 0u);
            uint64_t ep = g.call(0x84u, kAddr_C00013, 0x8cu);
            block = C00013(gptr<void>(subHeap), static_cast<uint32_t>(size), alignment, label,
                           gptr<const char>(kData_Str_C00016_file), 0xc68u, 1u, 0u)
                        .addr;
            if (!g.resume(ep))
                return gptr<void>(0u);
        }
        // UNVERIFIED: a zero size reaches this marking with block 0, i.e. header words at 0xfffffff8 (the original does too).
        const uint32_t header = block - 0x10u;
        const uint32_t marked = ::ga2::load<uint32_t>(header + 8u) | 0x2000000u;
        ::ga2::store<uint32_t>(header + 8u, marked);
        const uint32_t offset = marked & 0xfffff0u;
        const uint32_t owner = offset != 0u ? block - offset - 0x10u : header;
        ::ga2::store<uint32_t>(owner + 8u, ::ga2::load<uint32_t>(owner + 8u) | 0x2000000u);
        g.put32(A1, block);
        g.put32(A0, owner);
        g.put32(A2, 0x2000000u);
        g.put32(V0, block);
        g.leave(0x130u);
        return gptr<void>(block);
    }
    // The default heap itself, flagged while it allocates.
    const uint32_t flags = field<uint32_t>(gptr<void>(static_cast<uint32_t>(heap)), 0x2c);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(heap)), 0x2c) = flags | 1u;
    g.put32(T0, kData_Str_C00016_file);
    uint32_t block = 0u;
    if (size != 0u)
    {
        g.put32(A0, static_cast<uint32_t>(heap));
        g.put(A1, size);
        g.put(A2, alignment);
        g.put32(A3, label.addr);
        g.put32(T1, 0xc77u);
        g.put32(T2, 1u);
        g.put32(T3, 0u);
        uint64_t ep = g.call(0x104u, kAddr_C00013, 0x10cu);
        block = C00013(gptr<void>(static_cast<uint32_t>(heap)), static_cast<uint32_t>(size), alignment, label,
                       gptr<const char>(kData_Str_C00016_file), 0xc77u, 1u, 0u)
                    .addr;
        if (!g.resume(ep))
            return gptr<void>(0u);
    }
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(heap)), 0x2c) = flags;
    g.put32(A1, block);
    g.put32(V0, block);
    g.leave(0x130u);
    return gptr<void>(block);
}

// orig zettai 0x101b98, mugen-1 0x101bf8, mugen-2 0x101c20, eigou-1 0x101bf8, eigou-2 0x101bf8; cluster C00018
// Frees the page at +4 of a pool object: unlinks its 103 records of 0x14 bytes (next link at +0x10) from the list headed
// at +8, releases the page through C00014 (the sub-heap instead of the object's heap when the object's heap is the default
// heap, a sub-heap exists and the page header carries bit 25), reads the hardware timer, links the page's own next word
// back into +4 and decrements the page count at +0x18.
void Common_FreePoolPage_C00018(gptr<void> self)
{
    Entry g(kAddr_Common_FreePoolPage_C00018, 0x20);
    const uint32_t page = field<uint32_t>(self, 4);
    if (page == 0u)
    {
        g.put(A1, 0u);
        g.put32(A0, 4u);
        g.leave(0x100u);
        return;
    }
    uint32_t record = page + 4u;
    for (int32_t remaining = 0x66; remaining >= 0; --remaining, record += 0x14u)
    {
        const uint32_t head = field<uint32_t>(self, 8);
        if (head == record)
            field<uint32_t>(self, 8) = field<uint32_t>(gptr<void>(record), 0x10);
        else
        {
            uint32_t previous = head;
            uint32_t next = field<uint32_t>(gptr<void>(previous), 0x10);
            while (next != record)
            {
                g.backedge(0x54u, 0x40u);
                previous = next;
                next = field<uint32_t>(gptr<void>(previous), 0x10);
            }
            field<uint32_t>(gptr<void>(previous), 0x10) = field<uint32_t>(gptr<void>(record), 0x10);
        }
        if (remaining != 0)
            g.backedge(0x68u, 0x28u);
    }
    const uint32_t nextPage = field<uint32_t>(gptr<void>(page), 0);
    const uint32_t heap = field<uint32_t>(self, 0);
    (void)::ga2::load<uint32_t>(kTimerCount);
    const uint32_t subHeap = field<uint32_t>(gptr<void>(kData_Word_C00016_subheap), 0);
    uint32_t count;
    g.put32(A2, kData_Str_C00016_file);
    if (heap == kData_Obj_DefaultHeap && subHeap != 0u &&
        (field<uint32_t>(gptr<void>(page - 8u), 0) & 0x2000000u) != 0u)
    {
        g.put32(A0, subHeap);
        g.put32(A1, page);
        g.put32(A3, 0xd0cu);
        uint64_t ep = g.call(0xbcu, kAddr_C00014, 0xc4u);
        (void)C00014(gptr<void>(subHeap), gptr<void>(page), kData_Str_C00016_file, 0xd0cu);
        if (!g.resume(ep))
            return;
        count = field<uint32_t>(self, 0x18);
    }
    else
    {
        g.put32(A0, heap);
        g.put32(A1, page);
        g.put32(A3, 0xd0cu);
        uint64_t ep = g.call(0xd4u, kAddr_C00014, 0xdcu);
        (void)C00014(gptr<void>(heap), gptr<void>(page), kData_Str_C00016_file, 0xd0cu);
        if (!g.resume(ep))
            return;
        (void)::ga2::load<uint32_t>(kTimerCount);
        count = field<uint32_t>(self, 0x18);
    }
    field<uint32_t>(self, 4) = nextPage;
    field<uint32_t>(self, 0x18) = count - 1u;
    g.put32(V0, count - 1u);
    g.leave(0x100u);
}
GA2_END_DISC_NS
