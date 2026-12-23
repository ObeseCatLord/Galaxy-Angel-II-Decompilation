// t215: the CG manager's node factory by template type (C00585) and its type 4 node, a model with child nodes (C00542).
// The two call each other. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t215.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx215c(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void saveFloat215c(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned fpr)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[fpr]));
    }

    // cvt.s.w of the word at `from`, times `factor`, stored at `to`
    void scaled215c(uint32_t to, uint32_t from, float factor)
    {
        const float value = static_cast<float>(load<int32_t>(from));
        store<float>(to, value * factor);
    }
}

// orig zettai 0x00121878, mugen-1 0x00121a90, mugen-2 0x001218f8, eigou-1 0x00121a90, eigou-2 0x00121a90; cluster C00585
// Creates the node of a template by its type word (+8): 0 record references, 1 record, 2 list node, 4 model with
// children; anything else, and a null template (whole register), give 0. Frame 0x10: ra +0, popped before the tail call.
gptr<void> Common_NewCgNode_C00585(gptr<void> head, uint64_t source, uint64_t flag)
{
    uint32_t type = 0u;
    const gptr<void> src(static_cast<uint32_t>(source));
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        if (source == 0u)
            return gptr<void>(0u);
        type = load<uint32_t>(src.addr + 8u);
    }
    if (type == 0u)
        return Common_NewSortedRecordRefs_C00543(head, src, flag);
    if (type == 1u)
        return Common_NewSortedRecord_C00544(head, src, flag);
    if (type == 2u)
        return Common_CreateListNode_C00545(head, gptr<const void>(src.addr), static_cast<int64_t>(flag));
    if (type == 4u)
        return Common_NewCgModelNode_C00542(head, src, flag);
    return gptr<void>(0u);
}

// orig zettai 0x0011ebd8, mugen-1 0x0011edf0, mugen-2 0x0011ec58, eigou-1 0x0011edf0, eigou-2 0x0011edf0; cluster C00542
// Takes a node from the CG pool, copies the 0x80 byte template into it, makes one child node per part of the model
// (template +0x2c lists the child templates, the count is at (+0x28)+0x14), sets each child's parent, attaches the
// children to their bone's node (bone table of 0x40 byte entries at (+0x28)+0x38) and links the node into the list at
// `head` sorted by the word +0xc. With `flag` (the whole register) the node is started (Cg_Start mode 1, duration 0).
// A child that cannot be made releases the made ones and returns 0. Frame 0x60: s0..s7 +0, fp +0x40, ra +0x48, f20
// +0x50, f21 +0x58.
gptr<void> Common_NewCgModelNode_C00542(gptr<void> head, gptr<void> src, uint64_t flag)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kAllocator = 0x002b6688u, kFile = 0x002da290u, kName = 0x002da2c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kAllocator = 0x002d2b88u, kFile = 0x002f6aa0u, kName = 0x002f6ad8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAllocator = 0x002b8188u, kFile = 0x002dbe10u, kName = 0x002dbe48u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAllocator = 0x002e0c08u, kFile = 0x00304d20u, kName = 0x00304d58u;
#else
    constexpr uint32_t kAllocator = 0x002d3c08u, kFile = 0x002f7ba0u, kName = 0x002f7bd8u;
#endif
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    saveFloat215c(frame, 0x58u, 21u);
    saveFloat215c(frame, 0x50u, 20u);

    const uint32_t s5 = src.addr, h = head.addr;
    const uint32_t node = AxlFixedMemPool_Alloc(gptr<void>(kData_FixedPool_2b6690)).addr;
    if (node == 0u)
        return gptr<void>(0u);
    for (uint32_t at = 0u; at != 0x80u; at += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i != 4u; ++i)
            words[i] = load<uint64_t>(s5 + at + 8u * i);
        for (uint32_t i = 0u; i != 4u; ++i)
            store<uint64_t>(node + at + 8u * i, words[i]);
    }
    store<uint32_t>(node, 0u);
    store<uint32_t>(node + 4u, 0u);
    const uint32_t state = flag != 0u ? 0x60000000u : 0x40000000u;
    store<uint32_t>(node + 0x10u, (load<uint32_t>(node + 0x10u) & 0xf0u) | state);
    store<uint32_t>(node + 0x14u, 0u);

    uint32_t buffer = 0u; // s6
    {
        const uint32_t model = load<uint32_t>(node + 0x28u);
        const uint32_t holder = load<uint32_t>(kAllocator);
        const uint32_t parts = load<uint32_t>(model + 0x14u);
        const uint32_t heap = load<uint32_t>(holder);
        const uint32_t function = load<uint32_t>(holder + 4u);
        buffer = ::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
            function, heap, parts << 2u, 0x10u, kName, kFile, 0x70bu);
        store<uint32_t>(node + 0x30u, 0u);
        store<uint32_t>(node + 0x34u, 0u);
        store<uint32_t>(node + 0x2cu, buffer);
    }
    store<uint64_t>(node + 0x38u, load<uint64_t>(s5 + 0x38u));
    {
        const uint32_t model = load<uint32_t>(node + 0x28u);
        store<uint32_t>(model, load<uint32_t>(model) + 1u);
    }
    const uint32_t count = load<uint32_t>(load<uint32_t>(node + 0x28u) + 0x14u);
    uint32_t made = 0u;
    if (count != 0u)
    {
        const float hundredth = ::ga2::floatFromBits(0x3c23d70au);
        const float radians = ::ga2::floatFromBits(0x3c8efa34u);
        do
        {
            const uint32_t offset = made << 2u;
            const uint32_t childSource = load<uint32_t>(load<uint32_t>(s5 + 0x2cu) + offset);
            if (childSource == 0u)
                store<uint32_t>(load<uint32_t>(node + 0x2cu) + offset, 0u);
            else
            {
                const uint32_t child = Common_NewCgNode_C00585(head, sx215c(childSource), flag).addr;
                if (child == 0u)
                {
                    if (buffer != 0u)
                    {
                        for (uint32_t i = 0u; i < made; ++i)
                            Common_ReleaseCgNode_C00549(head, gptr<void>(load<uint32_t>(buffer + 4u * i)));
                        const uint32_t holder = load<uint32_t>(kAllocator);
                        const uint32_t function = load<uint32_t>(holder + 8u);
                        const uint32_t heap = load<uint32_t>(holder);
                        ::ga2::call<void(uint32_t, uint32_t, uint32_t, uint32_t)>(function, heap, buffer, kFile, 0x756u);
                    }
                    AxlFixedMemPool_Free(gptr<void>(kData_FixedPool_2b6690), gptr<void>(node));
                    return gptr<void>(0u);
                }
                const uint32_t bits = load<uint32_t>(child + 0x10u);
                const uint32_t params = load<uint32_t>(child + 0x68u);
                store<uint32_t>(child + 0x6cu, node);
                store<uint32_t>(child + 0x10u, bits | 0x10000000u);
                const uint32_t p = params + 8u;
                const uint32_t colour = load<uint32_t>(p + 4u);
                const uint32_t blue = load<uint8_t>(p + 6u);
                store<uint32_t>(child + 0x38u, (blue << 16u) | ((colour >> 24u) << 24u) | (colour & 0xffffu));
                scaled215c(child + 0x60u, p + 0x14u, hundredth);
                scaled215c(child + 0x64u, p + 0x18u, hundredth);
                scaled215c(child + 0x54u, p + 0xcu, radians);
                scaled215c(child + 0x58u, p + 0x8u, radians);
                scaled215c(child + 0x5cu, p + 0x10u, radians);
                store<float>(child + 0x3cu, static_cast<float>(load<int32_t>(p + 0x20u)));
                store<float>(child + 0x40u, static_cast<float>(load<int32_t>(p + 0x24u)));
                store<uint32_t>(load<uint32_t>(node + 0x2cu) + offset, child);
            }
            ++made;
        } while (made < count);
    }

    {
        const uint32_t model = load<uint32_t>(node + 0x28u);
        if (count != 0u)
        {
            uint32_t entry = model + 0x38u;
            uint32_t table = load<uint32_t>(node + 0x2cu);
            uint32_t index = 0u;
            for (;;)
            {
                const int32_t bone = load<int32_t>(entry);
                const uint32_t child = load<uint32_t>(table + (index << 2u));
                entry += 0x40u;
                ++index;
                if (bone >= 0 && bone < static_cast<int32_t>(count))
                    store<uint32_t>(child + 0x14u, load<uint32_t>(table + (static_cast<uint32_t>(bone) << 2u)));
                if (!(index < count))
                    break;
                table = load<uint32_t>(node + 0x2cu);
            }
        }
    }

    uint32_t at = load<uint32_t>(h);
    const uint32_t key = load<uint32_t>(node + 0xcu);
    if (h == at)
    {
        store<uint32_t>(node, h);
        store<uint32_t>(node + 4u, h);
        store<uint32_t>(load<uint32_t>(h) + 4u, node);
        store<uint32_t>(h, node);
    }
    else
    {
        for (;;)
        {
            if (h == at)
            {
                const uint32_t last = load<uint32_t>(h + 4u);
                store<uint32_t>(node, h);
                store<uint32_t>(node + 4u, last);
                store<uint32_t>(load<uint32_t>(h + 4u), node);
                store<uint32_t>(h + 4u, node);
                break;
            }
            if (key < load<uint32_t>(at + 0xcu))
            {
                const uint32_t before = load<uint32_t>(at + 4u);
                store<uint32_t>(node, at);
                store<uint32_t>(node + 4u, before);
                store<uint32_t>(load<uint32_t>(at + 4u), node);
                store<uint32_t>(at + 4u, node);
                break;
            }
            at = load<uint32_t>(at);
        }
    }
    if (flag != 0u)
        (void)Cg_Start(0.0f, head, gptr<void>(node), 1);
    return gptr<void>(node);
}
GA2_END_DISC_NS
