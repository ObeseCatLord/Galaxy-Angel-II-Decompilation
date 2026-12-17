// Wave t56, game: the insert-or-assign of a signed int keyed map member of the game object (C01657). Names are descriptive (no
// symbols); the map offset differs between the discs and is taken from each listing.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001630e8, mugen-1 0x0016d1b8, mugen-2 0x00164b88, eigou-1 0x0016ffd0, eigou-2 0x0016dcd8; cluster C01657
// descriptive name: the red-black tree of the unit section map at self + 0x420 (+0x428 on mugen-1 and eigou-2, +0x4c8 on eigou-1;
// keys are signed ints at node +0x10, values at +0x14) as a map assignment: the first node whose key is not below `key`
// (Game_IntMapLowerBound_C06362) is the end node or has a larger key, the node (key, 0) is inserted there with the hint
// (Game_UnitSectionNameMapInsertHint_C06327) and its iterator replaces the lower bound; the node's word +0x14 becomes value.
// The locals live in a 0x90 byte guest frame as in the original (+0 key, +0x10 iterator, +0x20 end node, +0x30 insert result,
// +0x40 / +0x60 hint iterator, +0x50 pair {key, 0}).
void Game_IntMapSetValue_C01657(gptr<void> self, int32_t key, uint32_t value)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTree = 0x4C8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kTree = 0x428;
#else
    constexpr uint32_t kTree = 0x420;
#endif
    ::ga2::GuestFrame frame(0x90u);
    const gptr<void> sp(frame.addr());
    const gptr<void> tree(self.addr + kTree);
    field<int32_t>(sp, 0) = key;
    (void)Game_IntMapLowerBound_C06362(gptr<void>(frame.addr() + 0x10u), tree, gptr<const int32_t>(frame.addr()));
    const uint32_t header = field<uint32_t>(tree, 4);
    field<uint32_t>(sp, 0x20) = header;
    const uint32_t found = field<uint32_t>(sp, 0x10);
    bool insert = true;
    if (found != header)
        insert = key < field<int32_t>(gptr<void>(found), 0x10);
    if (insert)
    {
        const int32_t pairKey = field<int32_t>(sp, 0);
        const uint32_t hint = field<uint32_t>(sp, 0x10);
        field<uint32_t>(sp, 0x40) = hint;
        field<int32_t>(sp, 0x50) = pairKey;
        field<uint32_t>(sp, 0x60) = hint;
        field<uint32_t>(sp, 0x54) = 0u;
        (void)Game_UnitSectionNameMapInsertHint_C06327(frame.addr() + 0x30u, tree, gptr<void>(frame.addr() + 0x60u),
                                                       gptr<const void>(frame.addr() + 0x50u));
        field<uint32_t>(sp, 0x10) = field<uint32_t>(sp, 0x30);
    }
    field<uint32_t>(gptr<void>(field<uint32_t>(sp, 0x10)), 0x14) = value;
}
GA2_END_DISC_NS
