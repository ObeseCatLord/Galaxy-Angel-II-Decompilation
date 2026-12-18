// Condition tree routines of the game proper (wave t70): the destructor C04104 of the object that owns a vector of 0xdc /
// 0xe8 / 0xec byte records with tree nodes in them, and the parser C04109 of the '&' / '|' chain of token nodes (C04108) that
// builds those trees. Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t70.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // lw into a 64-bit register: the sign-extended word (the node argument of C04114 is a whole register)
    inline uint64_t sext(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

    // lw v0, 0(node); addiu v0, v0, -2; sltiu v0, v0, 2: the kind word is 2 or 3 (an operator node with two children).
    inline bool isOperatorNode(uint32_t node)
    {
        return static_cast<uint32_t>(field<uint32_t>(gptr<void>(node), 0) - 2u) < 2u;
    }

    // The two children of an operator node go back through Game_ReleaseTreeNode_C04114, then the node itself through C00060.
    inline void releaseChildren(gptr<void> self, uint32_t node)
    {
        Game_ReleaseTreeNode_C04114(self, sext(field<uint32_t>(gptr<void>(node), 4)));
        Game_ReleaseTreeNode_C04114(self, sext(field<uint32_t>(gptr<void>(node), 8)));
    }
}

// orig zettai 0x00200800, mugen-1 0x00219f20, mugen-2 0x002022a8, eigou-1 0x00226b20, eigou-2 0x0021af90; cluster C04104
// descriptive name: destructor of the object that holds the vector of records (begin word +0x5c, end word +0x60 on zettai /
// mugen-2; +0x60 and +0x64 elsewhere; the records are 0xdc bytes on zettai / mugen-2, 0xe8 on mugen-1 / eigou-2 and 0xec on
// eigou-1). Pass one: for every record the tree nodes in its words +0x50, +0x80 and +0xd8 (+0x5c, +0x8c, +0xe4 mugen-1 /
// eigou-2; +0x5c, +0x8c, +0xb8, +0xe8 eigou-1) are released with C04114 when they are not 0. Pass two: C06529(.., 2), the stock
// string destructor, runs on the members +0xac, +0x84 and +0x54 of every record (+0xb8, +0x90, +0x60; +0xbc, +0x90, +0x60
// on eigou-1). The record buffer goes back to the default heap (C00024 with the file string and line 0x86) when it is not 0, then
// C06529(self + 0x30 (+0x34), 2) runs; bit 0 of flags: C00060(self), whose result is returned, otherwise 0.
uint64_t Game_DestroyRecordVectorObject_C04104(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kVector = 0x58u, kSize = 0xDCu, kOwn = 0x30u;
    constexpr uint32_t kTrees[] = {0x50u, 0x80u, 0xD8u};
    constexpr uint32_t kStrings[] = {0xACu, 0x84u, 0x54u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0x5Cu, kSize = 0xECu, kOwn = 0x34u;
    constexpr uint32_t kTrees[] = {0x5Cu, 0x8Cu, 0xB8u, 0xE8u};
    constexpr uint32_t kStrings[] = {0xBCu, 0x90u, 0x60u};
#else // mugen-1, eigou-2
    constexpr uint32_t kVector = 0x5Cu, kSize = 0xE8u, kOwn = 0x34u;
    constexpr uint32_t kTrees[] = {0x5Cu, 0x8Cu, 0xE4u};
    constexpr uint32_t kStrings[] = {0xB8u, 0x90u, 0x60u};
#endif
    const gptr<void> vector(self.addr + kVector);
    {
        uint32_t cursor = field<uint32_t>(vector, 4);
        const uint32_t end = field<uint32_t>(vector, 8);
        if (cursor != end)
        {
            do
            {
                for (const uint32_t offset : kTrees)
                {
                    const uint32_t node = field<uint32_t>(gptr<void>(cursor), offset);
                    if (node != 0u)
                        Game_ReleaseTreeNode_C04114(self, sext(node));
                }
                cursor += kSize;
            } while (cursor != end);
        }
    }
    uint32_t cursor = field<uint32_t>(vector, 4);
    const uint32_t end = field<uint32_t>(vector, 8);
    if (cursor != end)
    {
        do
        {
            for (const uint32_t offset : kStrings)
                C06529(gptr<void>(cursor + offset), 2u);
            cursor += kSize;
        } while (cursor != end);
    }
    const uint32_t buffer = field<uint32_t>(vector, 4);
    if (buffer != 0u)
        (void)C00024(gptr<void>(kData_Heap_C04104), gptr<void>(buffer), kData_Str_File_C04104, 0x86u);
    C06529(gptr<void>(self.addr + kOwn), 2u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00201598, mugen-1 0x0021acb8, mugen-2 0x00203040, eigou-1 0x00227920, eigou-2 0x0021bd28; cluster C04109
// descriptive name: parses text (null or empty gives 0) as a chain of token nodes (Game_ParseTokenNode_C04108, the cursor
// starts at 0) joined by '&' (an operator node of kind 2) or '|' (kind 3): C00059(0x10) gives the node, +0 the kind, +4 the
// tree so far, +8 0, and the next token node becomes the right child (+8) of that node. A NUL after a token returns the tree.
// Any other character, a failed token or a failed allocation stops the scan: the half built tree is released
// (C04114 on both children of an operator node, then C00060) and 0 is returned; a failed '&' allocation releases the tree
// and the word at address 8 (the original reads and writes through the null node) first, a failed '|' one does not. The new
// node's kind, left and right words are written before it is tested for null (the stores reach addresses 0, 4 and 8).
gptr<void> Game_ParseConditionChain_C04109(gptr<void> self, gptr<char> text)
{
    if (text.addr == 0u)
        return gptr<void>(0u);
    if (at<int8_t>(text.addr) == 0)
        return gptr<void>(0u);
    uint32_t root = 0u; // s1
    ::ga2::GuestFrame frame(8u);   // +0 the cursor, +4 the node of the token
    const gptr<void> sp(frame.addr());
    field<uint32_t>(sp, 0) = 0u;
    for (;;)
    {
        const int32_t parsed = Game_ParseTokenNode_C04108(self.addr, text, frame.ptr<int32_t>(0u), frame.ptr<uint32_t>(4u));
        const uint32_t token = field<uint32_t>(sp, 4);
        if (parsed == 0)
            break;
        uint32_t tree;
        if (root != 0u)
        {
            if (isOperatorNode(root))
            {
                field<uint32_t>(gptr<void>(root), 8) = token;
                tree = root;
            }
            else
            {
                tree = 0u;
            }
        }
        else
        {
            tree = token;
        }
        if (tree == 0u)
        {
            const uint32_t node = field<uint32_t>(sp, 4);
            if (node != 0u)
            {
                if (isOperatorNode(node))
                    releaseChildren(self, node);
                (void)C00060(gptr<void>(node));
            }
            break;
        }
        root = tree;
        const int32_t cursor = field<int32_t>(sp, 0);
        const int8_t c = at<int8_t>(text.addr + static_cast<uint32_t>(cursor));
        uint32_t kind;
        if (c == 0x26) // '&'
        {
            kind = 2u;
        }
        else if (c < 0x27)
        {
            if (c == 0)
                return gptr<void>(root);
            break;
        }
        else if (c == 0x7C) // '|'
        {
            kind = 3u;
        }
        else
        {
            break;
        }
        const gptr<void> node = C00059(0x10u);
        field<uint32_t>(node, 0) = kind;
        field<uint32_t>(node, 4) = root;
        field<uint32_t>(node, 8) = 0u;
        if (node.addr == 0u)
        {
            if (kind == 3u)
                break;
            Game_ReleaseTreeNode_C04114(self, sext(root));
            Game_ReleaseTreeNode_C04114(self, sext(field<uint32_t>(node, 8)));
            (void)C00060(gptr<void>(0u));
            break;
        }
        root = node.addr;
        field<int32_t>(sp, 0) = field<int32_t>(sp, 0) + 1;
    }
    if (root != 0u)
    {
        if (isOperatorNode(root))
            releaseChildren(self, root);
        (void)C00060(gptr<void>(root));
    }
    return gptr<void>(0u);
}
GA2_END_DISC_NS
