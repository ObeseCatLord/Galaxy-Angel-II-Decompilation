// Wave t103, common: the in-order walk of a tree whose nodes hold RA handles (C00129). Names are descriptive (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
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

    // The lazy creation of the RA handle table object (word kData_Word_2b64c0_t103), as in src/game/w_t103_handle.cpp.
    gptr<void> ensureRaHandleTable3()
    {
        uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t103) = table;
        }
        return gptr<void>(table);
    }
}

// orig zettai 0x00106d88, mugen-1 0x00106de8, mugen-2 0x00106e10, eigou-1 0x00106de8, eigou-2 0x00106de8; cluster C00129
// descriptive name: the red-black tree whose header the word +4 of self points at (nodes: parent +4, left +8, right +0xc, key
// word +0x10; the header's left link +8 is the first node, the walk ends at the header) is walked in order. For every node
// HandleTable_GetValue(table, key) runs on the RA handle table (created on first use, checked again on every node; the result
// is not used). The successor step is the listing's inline std::_Rb_tree_increment: the leftmost node of the right subtree, or
// the first ancestor that is not reached from its right child (kept when the node's right link is that ancestor itself).
// After a descent into a right subtree the original keeps going without comparing against the header (its compare register
// holds 0 there, the node is never 0).
void Common_WalkTreeHandleValues_C00129(gptr<void> self)
{
    const uint32_t header = field<uint32_t>(self, 4);
    uint32_t node = field<uint32_t>(gptr<void>(header), 8);
    if (node == header)
        return;
    for (;;)
    {
        const gptr<void> table = ensureRaHandleTable3();
        HandleTable_GetValue(table, field<uint32_t>(gptr<void>(node), 0x10));
        bool more;
        uint32_t right = field<uint32_t>(gptr<void>(node), 0xC);
        if (right == 0u)
        {
            uint32_t x = node;
            uint32_t y = field<uint32_t>(gptr<void>(x), 4);
            while (x == field<uint32_t>(gptr<void>(y), 0xC))
            {
                x = y;
                y = field<uint32_t>(gptr<void>(x), 4);
            }
            if (field<uint32_t>(gptr<void>(x), 0xC) != y)
                x = y;
            node = x;
            more = node != header;
        }
        else
        {
            node = right;
            if (field<uint32_t>(gptr<void>(node), 8) == 0u)
            {
                more = node != header;
            }
            else
            {
                do
                {
                    node = field<uint32_t>(gptr<void>(node), 8);
                } while (field<uint32_t>(gptr<void>(node), 8) != 0u);
                more = node != 0u; // the compare register is the zero left link
            }
        }
        if (!more)
            break;
    }
}
GA2_END_DISC_NS
