// Wave t107, common: three small routines over guest records (name lookup in a node ring, a record fill, a recursive flag walk).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x0012a080, mugen-1 0x0012a8f8, mugen-2 0x0012a740, eigou-1 0x0012aa58, eigou-2 0x0012a8f8; cluster C00731
// descriptive name: the nodes form a ring whose head sentinel sits at self + 0x78 (the first node is the word there, the next
// node is the word at +0 of a node); the record of a node starts 0x88 bytes before it and holds a name string at +0. Returns the
// first record whose name is equal (Libc_strcmp == 0) to `name`, or 0 (a 64 bit zero) when the ring is walked without a match.
gptr<void> Common_FindRecordByName_C00731(gptr<void> self, gptr<const char> name)
{
    const uint32_t sentinel = self.addr + 0x78u;
    uint32_t node = at<uint32_t>(sentinel);
    while (node != sentinel)
    {
        const uint32_t record = node - 0x88u;
        if (Libc_strcmp(gptr<const char>(record), name) == 0)
            return gptr<void>(record);
        node = at<uint32_t>(node);
    }
    return gptr<void>(0u);
}

// orig zettai 0x00291c70, mugen-1 0x002ae120, mugen-2 0x00293780, eigou-1 0x002bc168, eigou-2 0x002af1a0; cluster C06538
// descriptive name: fills the 0x2C byte records from `first` up to (not including) `last` with one source record (the source
// pointer never advances): word at +0, then the 16 bit length at +0x24 of the source (read before the copy) plus one bytes of
// the string at +4, then the 16 bit length word is read again and stored at +0x24 of the destination record. first and last are
// whole registers (beq / bne on them); after the first record the cursor is the sign-extended low word plus 0x2C (ADDIU).
// Nothing is returned (v0 is left over).
void Common_FillRecordRange_C06538(uint64_t first, uint64_t last, gptr<const void> src)
{
    uint64_t cursor = first;
    if (cursor == last)
        return;
    const uint32_t source = src.addr;
    do
    {
        const uint32_t record = static_cast<uint32_t>(cursor);
        const uint32_t word = at<uint32_t>(source);
        const uint32_t length = at<uint16_t>(source + 4u + 0x20u);
        const uint32_t dst = record + 4u;
        at<uint32_t>(record) = word;
        cursor = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(record + 0x2Cu)));
        (void)Libc_memcpy(gptr<void>(dst), gptr<const void>(source + 4u), length + 1u);
        const uint16_t again = at<uint16_t>(source + 4u + 0x20u);
        at<uint16_t>(dst + 0x20u) = again;
    } while (cursor != last);
}

// orig zettai 0x0027e908, mugen-1 0x0029a468, mugen-2 0x002803c8, eigou-1 0x002a71e8, eigou-2 0x0029b4e8; cluster C06106
// descriptive name (sibling of Common_ApplyFlagToLinkChains_C06105): post-order walk of a tree of objects: for every child of
// `node` (the first child C06094, the next sibling C06093) the walk recurses with the same first two arguments, then the word
// at *flagPtr (read after the children) is applied to `node` with C06091. The first argument is only passed through.
void Common_ApplyFlagToTree_C06106(uint64_t unused, gptr<const int32_t> flagPtr, gptr<void> node)
{
    uint32_t child = static_cast<uint32_t>(Unknown_GetWord_C06094(node));
    while (child != 0u)
    {
        Common_ApplyFlagToTree_C06106(unused, flagPtr, gptr<void>(child));
        child = static_cast<uint32_t>(Unknown_LoadWord_C06093(gptr<const int32_t>(child)));
    }
    const int32_t flag = at<int32_t>(flagPtr.addr);
    Common_C06091(node, static_cast<int64_t>(flag));
}
GA2_END_DISC_NS
