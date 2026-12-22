// t173: flushing an object's render lists (C00424) and releasing a CG node of common/cgman.cpp (C00549).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sign173(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // a queued entry: its link lies at +4; the method table of the object holds the 16 bit this-adjustment at +0x10 and the
    // function at +0x14; a1 still holds the object
    void invoke173(uint32_t link)
    {
        const uint32_t object = link - 4u;
        const uint32_t slot = field<uint32_t>(gptr<void>(object), 0x1c) + 0x10u;
        const int16_t adjust = at<int16_t>(slot);
        const uint32_t function = at<uint32_t>(slot + 4u);
        ::ga2::call<void(uint64_t, uint64_t)>(function, sign173(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))),
                                              sign173(object));
    }
}

// orig zettai 0x00117be0, mugen-1 0x00117cb8, mugen-2 0x00117c60, eigou-1 0x00117cb8, eigou-2 0x00117cb8; cluster C00424
// Empties the two queues at self +0x30 and +0x38, walks the list at self +0x28/+0x2c (sentinel = the word at +0x2c) and
// queues each entry (C00425): a flagged object itself, else every record of an object with a word at +0xd0, after
// updating its depth. Then sets the frame mask to self +0x40, calls the draw method of every entry of the first queue and
// of the second, resets the mask to 0 and returns 1. mugen-1 and the eigou discs stop the second queue when less than
// 0x19000 of the frame's span is left (Axl_GetSelectedSpanAndWord: the second value minus 0x19000, against the span
// before each call). Descriptive name. Frame 0x70 (0x80 with the span test, whose two words are at +0x20 and +0x24).
int32_t Common_FlushRenderQueues_C00424(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x70u);
    constexpr uint32_t kSaved = 0x20u;
#else
    ::ga2::GuestFrame frame(0x80u);
    constexpr uint32_t kSaved = 0x30u;
#endif
    {
        constexpr unsigned kRegisters[10] = {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u, 31u};
        for (uint32_t i = 0; i < 10u; ++i)
            w114::save(frame, kSaved + 8u * i, kRegisters[i]);
    }
    const uint32_t first = self.addr + 0x30u;
    at<uint32_t>(first) = first;
    field<uint32_t>(self, 0x34) = first;
    const uint32_t second = self.addr + 0x38u;
    at<uint32_t>(second) = second;
    field<uint32_t>(self, 0x3c) = second;
    uint32_t end = field<uint32_t>(self, 0x2c);
    uint32_t node = at<uint32_t>(end);
    while (node != end)
    {
        const gptr<void> object(field<uint32_t>(gptr<void>(node), 0x8));
        if (field<uint32_t>(object, 0x0) != 0u)
        {
            Common_QueueInsert(self, gptr<void>(field<uint32_t>(gptr<void>(node), 0x8) + 4u));
        }
        else if (field<uint32_t>(object, 0xd0) != 0u)
        {
            const int32_t records = static_cast<int32_t>(Common_CurrentRecordTableWord1C(object));
            for (int32_t i = 0; i < records; ++i)
            {
                const gptr<void> record(Common_CurrentEntryWord(object, i));
                Common_UpdateAtomicDepth(record);
                Common_QueueInsert(self, gptr<void>(record.addr + 4u));
            }
        }
        node = at<uint32_t>(node);
        end = field<uint32_t>(self, 0x2c);
    }
    (void)Gs_SetFrameMask(0u, field<uint32_t>(self, 0x40));
#if !GA2_FAMILY_IS(A)
    const gptr<int32_t> span = frame.ptr<int32_t>(0x20u);
    const gptr<int32_t> limit = frame.ptr<int32_t>(0x24u);
    *span = 0;
    *limit = 0;
    (void)Axl_GetSelectedSpanAndWord(span, limit);
    *limit = static_cast<int32_t>(static_cast<uint32_t>(*limit) + 0xfffe7000u);
#endif
    for (uint32_t link = field<uint32_t>(self, 0x30); link != first; link = at<uint32_t>(link))
        invoke173(link);
    for (uint32_t link = field<uint32_t>(self, 0x38); link != second; link = at<uint32_t>(link))
    {
#if !GA2_FAMILY_IS(A)
        (void)Axl_GetSelectedSpanAndWord(span, gptr<int32_t>(0u));
        if (static_cast<int32_t>(static_cast<uint32_t>(*limit) - static_cast<uint32_t>(*span)) < 0)
            break;
#endif
        invoke173(link);
    }
    (void)Gs_SetFrameMask(0u, 0u);
    return 1;
}

// orig zettai 0x0011fa18, mugen-1 0x0011fc30, mugen-2 0x0011fa98, eigou-1 0x0011fc30, eigou-2 0x0011fc30; cluster C00549
// Releases a node of common/cgman.cpp (nothing for null): unlinks it (+0 next, +4 previous, both cleared), releases what
// it holds by its type at +8, and returns it to the node pool. Type 0: the up to three words at +0x28 go to the entry pool
// with the release function C00566; type 1: the word at +0x28 is freed by the module's allocator (line 0x8c7); type 2: the
// word goes to the entry pool with C00563 and the allocator; type 4: every node of the array at +0x2c (count at +0x14 of
// the block at +0x28, compared unsigned) is released by this function, the array is freed (line 0x8e1), the block's
// reference count is decremented and a block with count 0 freed (line 0x8e5). Descriptive name. self (a0) is only passed
// on to the recursion. Frame 0x30: s0..s4 at +0..+0x20, ra at +0x28.
void Common_ReleaseCgNode_C00549(gptr<void> self, gptr<void> node)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kReleaseType0 = 0x00120a98u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kReleaseType0 = 0x00120b18u;
#else
    constexpr uint32_t kReleaseType0 = 0x00120cb0u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    {
        constexpr unsigned kRegisters[6] = {16u, 17u, 18u, 19u, 20u, 31u};
        for (uint32_t i = 0; i < 6u; ++i)
            w114::save(frame, 8u * i, kRegisters[i]);
    }
    if (node.addr == 0u)
        return;
    const uint32_t next = field<uint32_t>(node, 0x0);
    const uint32_t previous = field<uint32_t>(node, 0x4);
    at<uint32_t>(previous) = next;
    const uint32_t nextAgain = field<uint32_t>(node, 0x0);
    const uint32_t previousAgain = field<uint32_t>(node, 0x4);
    field<uint32_t>(gptr<void>(nextAgain), 0x4) = previousAgain;
    field<uint32_t>(node, 0x0) = 0u;
    field<uint32_t>(node, 0x4) = 0u;
    const int32_t type = field<int32_t>(node, 0x8);

    // the module's allocator: {context, ?, free function at +8}
    const auto release = [](uint32_t allocator, uint32_t block, uint32_t line) {
        const uint32_t function = field<uint32_t>(gptr<void>(allocator), 0x8);
        const uint32_t context = field<uint32_t>(gptr<void>(allocator), 0x0);
        ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(function, sign173(context), sign173(block),
                                                                  sign173(kData_Str_CgManFile_t173), line);
    };
    const auto pool = [] { return gptr<void>(kData_Obj_NodePool_t173); };

    if (type == 0)
    {
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t held = field<uint32_t>(node, 0x28u + 4u * i);
            if (held != 0u)
                (void)Common_PoolPushNode_C00038(pool(), kReleaseType0, held, 0u, 2u);
        }
    }
    else if (type == 1)
    {
        const uint32_t held = field<uint32_t>(node, 0x28);
        if (held != 0u)
            release(at<uint32_t>(kData_Word_CgAllocator_t173), held, 0x8c7u);
    }
    else if (type == 2)
    {
        const uint32_t held = field<uint32_t>(node, 0x28);
        if (held != 0u)
            (void)Common_PoolPushNode_C00038(pool(), kAddr_Common_FreeViaRecord_C00563, held,
                                             at<uint32_t>(kData_Word_CgAllocator_t173), 2u);
    }
    else if (type == 4)
    {
        const uint32_t count = field<uint32_t>(gptr<void>(field<uint32_t>(node, 0x28)), 0x14);
        uint32_t array = field<uint32_t>(node, 0x2c);
        if (count != 0u)
        {
            uint32_t i = 0u;
            do
            {
                const uint32_t child = at<uint32_t>(array + (i << 2));
                ++i;
                if (child != 0u)
                {
                    Common_ReleaseCgNode_C00549(self, gptr<void>(child));
                    array = field<uint32_t>(node, 0x2c);
                }
            } while (i < count);
        }
        release(at<uint32_t>(kData_Word_CgAllocator_t173), array, 0x8e1u);
        const uint32_t block = field<uint32_t>(node, 0x28);
        at<uint32_t>(block) = at<uint32_t>(block) - 1u;
        const uint32_t owner = field<uint32_t>(node, 0x28);
        if (at<uint32_t>(owner) == 0u)
            release(at<uint32_t>(kData_Word_CgAllocator_t173), owner, 0x8e5u);
    }
    AxlFixedMemPool_Free(gptr<void>(kData_Pool_CgNodes_t173), node);
}
GA2_END_DISC_NS
