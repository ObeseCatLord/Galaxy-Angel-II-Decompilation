// orig zettai 0x11f418, mugen-1 0x11f630, mugen-2 0x11f498, eigou-1 0x11f630, eigou-2 0x11f630; cluster C00545
// Takes a 0x80 byte node from the pool, fills it from a template, gives it its own copy of the template's data block and
// links it into a list that is kept sorted by the word at +0xc.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// The node's flag word (+0x10) keeps bits 4..7 and gets 0x60000000 (`flag` not 0, all 64 bits) or 0x40000000. The data
// block of the template (+0x28: used bytes = word +0x10 - block, extra halfwords = word +0x14 - word +0x10) is copied into
// a block of used + 2 * extra bytes from the allocator; a node of type 2 also has the next of its two buffers drawn once.
// Returns the node, or 0 when the pool is empty. Frame 0x40: s0..s5 +0, ra +0x30.
gptr<void> Common_CreateListNode_C00545(gptr<void> list, gptr<const void> source, int64_t flag)
{
    ::ga2::GuestFrame frame(0x40u);
    w208::saveRegisters(frame, 6u, 0x30u);
    const uint32_t node = AxlFixedMemPool_Alloc(w208::ptr(kData_MemPool_t208)).addr;
    if (node == 0u)
        return gptr<void>(0u);
    for (uint32_t at = 0u; at < 0x80u; at += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = ::ga2::load<uint64_t>(source.addr + at + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            ::ga2::store<uint64_t>(node + at + 8u * i, words[i]);
    }
    w208::sw(node, 0u);
    w208::sw(node + 4u, 0u);
    const uint32_t bits = flag != 0 ? 0x60000000u : 0x40000000u;
    w208::sw(node + 0x10u, (w208::lw(node + 0x10u) & 0xf0u) | bits);
    w208::sw(node + 0x14u, 0u);
    w208::sw(node + 0x6cu, 0u);
    w208::sw(node + 0x70u, 0u);
    w208::sw(node + 0x74u, 0u);

    const uint32_t block = w208::lw(source.addr + 0x28u);
    const uint32_t allocator = w208::lw(kData_AllocatorPtr_t208);
    const uint32_t usedEnd = w208::lw(block + 0x10u);
    const uint32_t extraEnd = w208::lw(block + 0x14u);
    const uint32_t owner = w208::lw(allocator);
    const uint32_t used = usedEnd - block;
    const uint32_t extra = extraEnd - usedEnd;
    const uint32_t function = w208::lw(allocator + 4u);
    const uint32_t copy = static_cast<uint32_t>(
        ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            function, w208::sx(owner), w208::sx(used + (extra << 1u)), 0x10u, kData_StrAllocFile_t208,
            kData_StrAllocName_t208, 0x7afu));
    (void)Libc_memcpy(w208::ptr(copy), gptr<const void>(block), used);
    const uint32_t usedCopyEnd = copy + used;
    const uint32_t extraCopyEnd = usedCopyEnd + extra;
    const uint32_t type = w208::lw(node + 8u);
    w208::sw(copy + 0x14u, extraCopyEnd);
    w208::sw(copy, 1u);
    w208::sw(copy + 0x10u, usedCopyEnd);
    w208::sw(node + 0x28u, copy);
    if (type == 2u)
    {
        const uint32_t next = static_cast<uint32_t>(::ga2::load<int8_t>(copy + 0x19u) + 1) & 1u;
        const int32_t count = ::ga2::load<int32_t>(copy + 8u);
        const int32_t kind = ::ga2::load<int32_t>(copy + 4u);
        ::ga2::store<uint8_t>(copy + 0x18u, static_cast<uint8_t>(next));
        (void)Common_DrawColorPoints_C00523(w208::ptr(w208::lw(copy + 0x10u + 4u * next)), kind, w208::ptr(copy + 0x1cu),
                                            count);
    }

    uint32_t at = w208::lw(list.addr);
    const uint32_t key = w208::lw(node + 0xcu);
    if (at == list.addr)
    {
        w208::sw(node, at);
        w208::sw(node + 4u, at);
        const uint32_t first = w208::lw(at);
        w208::sw(first + 4u, node);
        w208::sw(at, node);
    }
    else
    {
        while (at != list.addr && !(key < w208::lw(at + 0xcu)))
            at = w208::lw(at);
        const uint32_t previous = w208::lw(at + 4u);
        w208::sw(node, at);
        w208::sw(node + 4u, previous);
        const uint32_t before = w208::lw(at + 4u);
        w208::sw(before, node);
        w208::sw(at + 4u, node);
    }
    return gptr<void>(node);
}
GA2_END_DISC_NS
