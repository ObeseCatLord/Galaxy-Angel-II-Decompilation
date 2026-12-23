// t224: creation of 32 x 4 task objects in random groups with random group masks, then a sweep and a queueing pass over
// all groups (C00095). The name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00105ef8, mugen-1 0x00105f58, mugen-2 0x00105f80, eigou-1 0x00105f58, eigou-2 0x00105f58; cluster C00095
// 32 rounds: a random 4 bit mask and a random group (0..3); for each of 4 tasks (0x48 bytes, C00086 in that group) the
// key mask on the stack gains the task's bit when the random mask has it, and C00094 files the task under the key mask.
// Then the trees are walked, the rows 0..0x100 swept (C06082) and, unless the sweep's second word was cleared, the rows
// 0..1 queued, the pending list drained and both passes repeated. Returns the second word of the last sweep argument, or
// 0. Frame 0x90: s0..s7 +0x40 .. +0x78, ra +0x80; the key mask at +0, sweep arguments at +0x10 and +0x30.
uint32_t Common_SpawnRandomTasks_C00095(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 0x40u + 8u * i, 16u + i);
    w114::save(frame, 0x80u, w114::kRa);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 4u, 0u);
    for (uint32_t i = 4u; i < 8u; ++i)
        w114::save(frame, 0x40u + 8u * i, 16u + i);

    for (int32_t round = 0; round < 0x20; ++round)
    {
        const int32_t mask = static_cast<int32_t>(Common_RandomNext31()) % 16;
        const int32_t second = static_cast<int32_t>(Common_RandomNext31());
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 4u, 0u);
        const int32_t group = second % 4;
        for (uint32_t index = 0u; index < 4u; ++index)
        {
            if (((mask >> (index & 31u)) & 1) != 0)
            {
                const uint32_t word = sp + ((index >> 5u) << 2u);
                store<uint32_t>(word, load<uint32_t>(word) | (1u << (index & 31u)));
            }
            const uint32_t task = C00059(0x48u).addr;
            (void)Common_ConstructTaskBase_C00086(gptr<void>(task), static_cast<uint32_t>(group), 0u);
            Common_UpdateKeyedObjectGroups_C00094(gptr<void>(task), gptr<const uint32_t>(sp));
        }
    }

    const uint32_t trees = self.addr + 0x143cu;
    Common_WalkTreesOfVector16_C00141(gptr<void>(trees));
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x10u, self.addr);
    Common_SweepLinkRows_C06082(self, gptr<void>(sp + 0x10u), 0, 0x100);
    if (load<uint32_t>(sp + 0x14u) == 0u)
        return 0u;
    Common_QueueNodeListsInRange_C06101(self, sp + 0x20u, 0, 1);
    Common_DrainPendingList_C00085(self);
    Common_WalkTreesOfVector16_C00141(gptr<void>(trees));
    store<uint32_t>(sp + 0x34u, 1u);
    store<uint32_t>(sp + 0x30u, self.addr);
    Common_SweepLinkRows_C06082(self, gptr<void>(sp + 0x30u), 0, 0x100);
    return load<uint32_t>(sp + 0x34u);
}
GA2_END_DISC_NS
