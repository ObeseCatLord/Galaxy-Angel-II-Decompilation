// SDK function of wave t84: sceSifRemoveRpcQueue (C05880). The name is the SDK symbol database match of the dossier.
// Per-disc data address comes from data_addr_wave_t84.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00273870, mugen-1 0x0028f470, mugen-2 0x00275330, eigou-1 0x0029c1f0, eigou-2 0x002904f0; cluster C05880
// sceSifRemoveRpcQueue(queue) (SDK symbol match), with interrupts disabled: unlinks `queue` from the chain headed at the word
// +0x28 of the object at zettai 0x832400 (next pointer at +0x14). When the head is the queue the head takes the queue's
// next word; otherwise the first element whose next is the queue takes it. Returns the element that was changed (the queue
// itself when it was the head, 0 when the chain does not contain it). The queue is compared as a whole register with the
// sign-extended words of the chain.
int32_t sceSifRemoveRpcQueue(uint64_t queue)
{
    (void)DIntr();
    const uint32_t base = kData_RpcQueueHead_832400;
    const uint32_t queueAddr = static_cast<uint32_t>(queue);
    uint64_t cur = sx(load<uint32_t>(base + 0x28u)); // s0
    if (cur == queue)
    {
        const uint32_t next = load<uint32_t>(static_cast<uint32_t>(cur) + 0x14u);
        store<uint32_t>(base + 0x28u, next);
    }
    else if (cur != 0u)
    {
        uint64_t link = sx(load<uint32_t>(static_cast<uint32_t>(cur) + 0x14u)); // v1
        if (link == queue)
        {
            store<uint32_t>(static_cast<uint32_t>(cur) + 0x14u, load<uint32_t>(queueAddr + 0x14u));
        }
        else
        {
            for (;;)
            {
                cur = link;
                if (cur == 0u)
                    break;
                link = sx(load<uint32_t>(static_cast<uint32_t>(cur) + 0x14u));
                if (link == queue)
                {
                    store<uint32_t>(static_cast<uint32_t>(cur) + 0x14u, load<uint32_t>(queueAddr + 0x14u));
                    break;
                }
            }
        }
    }
    (void)EIntr();
    return static_cast<int32_t>(cur);
}

GA2_END_DISC_NS
