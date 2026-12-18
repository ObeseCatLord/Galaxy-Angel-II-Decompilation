// Wave t103, common: moving the node of an RA handle between two lists (C00092). Names are descriptive (no symbols); every number
// that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00105c18, mugen-1 0x00105c78, mugen-2 0x00105ca0, eigou-1 0x00105c78, eigou-2 0x00105c78; cluster C00092
// descriptive name: the RA handle table (kData_Word_2b64c0_t103) is created when missing (C00059(0x144c), C00077). The slot of the
// handle (HandleTable_Get; a1 is only stored and reloaded as a word) gives a node (link words next +0, prev +4, owner list +0xc).
// 0 when there is no slot or its node word is 0; 1 when the node already belongs to `list`. Otherwise the node is unlinked from
// its owner list (header: first +0x10, last +0x14, count +0x18) when it has one, the owner is set to `list` and the node becomes
// the new first element of that list (count + 1); returns 1. Same store order as the listing.
uint32_t Common_MoveHandleNodeToList_C00092(gptr<void> list, uint32_t handle)
{
    uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
    if (table == 0u)
    {
        const gptr<void> block = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(block);
        table = block.addr;
        at<uint32_t>(kData_Word_2b64c0_t103) = table;
    }
    const gptr<void> slot = HandleTable_Get(gptr<void>(table), handle);
    uint32_t nodeAddr = 0u;
    if (slot.addr != 0u)
        nodeAddr = field<uint32_t>(slot, 0);
    if (nodeAddr == 0u)
        return 0u;
    const gptr<void> node(nodeAddr);
    const uint32_t owner = field<uint32_t>(node, 0xC);
    if (owner == list.addr)
        return 1u;
    if (owner != 0u)
    {
        field<uint32_t>(node, 0xC) = 0u;
        const uint32_t prev = field<uint32_t>(node, 4);
        if (prev == 0u)
            field<uint32_t>(gptr<void>(owner), 0x10) = field<uint32_t>(node, 0);
        else
            field<uint32_t>(gptr<void>(prev), 0) = field<uint32_t>(node, 0);
        const uint32_t next = field<uint32_t>(node, 0);
        if (next == 0u)
            field<uint32_t>(gptr<void>(owner), 0x14) = field<uint32_t>(node, 4);
        else
            field<uint32_t>(gptr<void>(next), 4) = field<uint32_t>(node, 4);
        field<uint32_t>(node, 0) = 0u;
        field<uint32_t>(node, 4) = 0u;
        field<uint32_t>(gptr<void>(owner), 0x18) = field<uint32_t>(gptr<void>(owner), 0x18) - 1u;
    }
    field<uint32_t>(node, 0xC) = list.addr;
    const uint32_t first = field<uint32_t>(list, 0x10);
    if (first == 0u)
    {
        field<uint32_t>(list, 0x14) = nodeAddr;
        field<uint32_t>(list, 0x10) = nodeAddr;
        field<uint32_t>(node, 4) = 0u;
        field<uint32_t>(node, 0) = 0u;
    }
    else
    {
        field<uint32_t>(node, 0) = first;
        field<uint32_t>(node, 4) = 0u;
        field<uint32_t>(gptr<void>(field<uint32_t>(list, 0x10)), 4) = nodeAddr;
        field<uint32_t>(list, 0x10) = nodeAddr;
    }
    field<uint32_t>(list, 0x18) = field<uint32_t>(list, 0x18) + 1u;
    return 1u;
}
GA2_END_DISC_NS
