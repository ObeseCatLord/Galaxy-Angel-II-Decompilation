// Wave t64, game: small routines: the byte size of a thumbnail block (C04169), the arming of a timed list entry (C04172), the
// commit of a pending node (C01191), the count of the post-effect entries that are not skipped (eigou-1, C01801), the read of an
// integer keyed map member of the game object that inserts a zero entry for a missing key (C01658) and the construction of a
// model-holding object with an identity matrix (zettai and mugen-2, C06946). Names are descriptive (no symbols); every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu0 = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::gptr;
    using vu0::Vec;
    using vu0::XYZW;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // The identity matrix as the listing builds it in vf4 .. vf7 (vf4 = vf0 - vf0, w += vf0.w, three vmr32 rotations: rows
    // (0,0,0,1) (0,0,1,0) (0,1,0,0) (1,0,0,0)), stored with the last row at base and the first at base + 0x30; the registers keep
    // the rows.
    void storeIdentityMatrix(uint32_t base)
    {
        const Vec vf0 = vu0::reg(0);
        Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
        vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
        const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
        const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
        const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::sqc2(base + 0x30u, vf4);
        vu0::sqc2(base + 0x20u, vf5);
        vu0::sqc2(base + 0x10u, vf6);
        vu0::sqc2(base, vf7);
    }
#endif
}

// orig zettai 0x00203f88, mugen-1 0x0021d6b8, mugen-2 0x00205a30, eigou-1 0x0022a370, eigou-2 0x0021e728; cluster C04169
// descriptive name (the sibling of Game_BuildThumbnailBlock_C04164, string game/adv/thumbnail.cpp): the byte size of the image
// block that function builds for a second image of the pixel format `format` (a whole register: the formats 0x13, 0x1b, 0x14,
// 0x2c and 0x24 add the 0x30 byte header and a 0x400 or 0x40 byte second image, every other format the 0x1c byte header): the header
// ((header + 0xf) & 0x70) plus Axl_ImageBytes(format, width, height) (a1 and a2 pass through untouched) plus the second image.
int32_t Game_ThumbnailBlockBytes_C04169(int64_t format, int32_t width, int32_t height)
{
    uint32_t header = 0x1Cu;
    if (format == 0x13 || format == 0x1B || format == 0x14 || format == 0x2C || format == 0x24)
        header = 0x30u;
    const int32_t image = Axl_ImageBytes(static_cast<uint32_t>(format), width, height);
    uint32_t second = 0u;
    if (format == 0x13 || format == 0x1B)
        second = 0x400u;
    else if (format == 0x14 || format == 0x2C || format == 0x24)
        second = 0x40u;
    return static_cast<int32_t>(((header + 0xFu) & 0x70u) + static_cast<uint32_t>(image) + second);
}

// orig zettai 0x002041a0, mugen-1 0x0021d8d0, mugen-2 0x00205c48, eigou-1 0x0022a588, eigou-2 0x0021e940; cluster C04172
// descriptive name: arms the entry self when limit (a whole register) is at most 0x4f30 and its word +0x48 is zero: the node
// (word +0x50) is reinserted into the sorted list (word +0x4c) with the key through Common_ReinsertSortedNodeIfAny, made visible
// (Cg_SetVisible, flag 1), the words +0x58, +0x5c, +0x60 and +0x64 take word58, the low word of limit, word60 and word64 and +0x48
// becomes 1. Returns 1 when armed, else 0.
uint32_t Game_ArmListEntry_C04172(gptr<void> self, uint32_t key, uint32_t word58, uint64_t limit, uint32_t word60, uint32_t word64)
{
    if (limit > 0x4F30u)
        return 0u;
    if (field<uint32_t>(self, 0x48) != 0u)
        return 0u;
    (void)Common_ReinsertSortedNodeIfAny(gptr<void>(field<uint32_t>(self, 0x4C)), gptr<void>(field<uint32_t>(self, 0x50)), key, 0u);
    (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x4C)), gptr<void>(field<uint32_t>(self, 0x50)), 1);
    field<uint32_t>(self, 0x58) = word58;
    field<uint32_t>(self, 0x5C) = static_cast<uint32_t>(limit);
    field<uint32_t>(self, 0x48) = 1u;
    field<uint32_t>(self, 0x60) = word60;
    field<uint32_t>(self, 0x64) = word64;
    return 1u;
}

// orig zettai 0x00146c08, mugen-1 0x00149a40, mugen-2 0x001474d0, eigou-1 0x0014afb8, eigou-2 0x0014a608; cluster C01191
// descriptive name: commits the pending node word +0x44 of the object self. State word +0: 1 with a non-zero pending node (nothing
// happens when it is zero), or 2. Then the word +0x50 is cleared, the state becomes 3, the node held at +0x48 is released
// (Common_ReleasePoolNode_C00195, when non-zero; the pending word is read again after it) and replaced by the pending node, the
// floats +0x54 and +0x58 are copied to +0x5c and +0x60 and the pending word is cleared. Any other state does nothing.
void Game_CommitPendingNode_C01191(gptr<void> self)
{
    const int32_t state = field<int32_t>(self, 0);
    uint32_t pending;
    if (state == 1)
    {
        pending = field<uint32_t>(self, 0x44);
        if (pending == 0u)
            return;
        const uint32_t held = field<uint32_t>(self, 0x48);
        field<uint32_t>(self, 0x50) = 0u;
        field<uint32_t>(self, 0) = 3u;
        if (held != 0u)
        {
            Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(held))));
            pending = field<uint32_t>(self, 0x44);
        }
    }
    else if (state == 2)
    {
        const uint32_t held = field<uint32_t>(self, 0x48);
        field<uint32_t>(self, 0x50) = 0u;
        field<uint32_t>(self, 0) = 3u;
        if (held != 0u)
            Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(held))));
        pending = field<uint32_t>(self, 0x44);
    }
    else
        return;
    const uint32_t f54 = field<uint32_t>(self, 0x54);
    const uint32_t f58 = field<uint32_t>(self, 0x58);
    field<uint32_t>(self, 0x48) = pending;
    field<uint32_t>(self, 0x60) = f58;
    field<uint32_t>(self, 0x5C) = f54;
    field<uint32_t>(self, 0x44) = 0u;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00176858; cluster C01801
// descriptive name. Game_SelectPostEffectEntryRange_C01799(self, selection, &first, &end, &sum, ring) (selection and ring pass
// through as whole registers); when it returns non-zero (a whole register) and first < end (signed), counts the 0x24 byte records
// first .. end - 1 of the table word +0xc of self whose byte +0x20 does not have bit 3 set and does not have both bit 0 and bit
// 2 set. Returns the count (0 when nothing is selected).
int32_t Game_CountUnskippedPostEffectEntries_C01801(gptr<void> self, uint64_t selection, uint64_t ring)
{
    ::ga2::GuestFrame frame(0x30u);
    const gptr<void> sp(frame.addr());
    const int64_t selected = Game_SelectPostEffectEntryRange_C01799(self, selection, gptr<uint32_t>(frame.addr()),
                                                                      gptr<uint32_t>(frame.addr() + 4u), gptr<int32_t>(frame.addr() + 8u), ring);
    int32_t count = 0;
    if (selected == 0)
        return 0;
    const int32_t first = field<int32_t>(sp, 0);
    int32_t remaining = field<int32_t>(sp, 4);
    if (!(first < remaining))
        return 0;
    remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - static_cast<uint32_t>(first));
    uint32_t entry = static_cast<uint32_t>(first) * 0x24u + field<uint32_t>(self, 0xC) + 0x20u;
    do
    {
        const uint8_t flags = field<uint8_t>(gptr<void>(entry), 0);
        entry += 0x24u;
        const bool bit0Clear = ((flags ^ 1u) & 1u) != 0u;
        if ((bit0Clear || (flags & 4u) == 0u) && (flags & 8u) == 0u)
            count = count + 1;
        remaining = remaining - 1;
    } while (remaining != 0);
    return count;
}
#endif

// orig zettai 0x001631a8, mugen-1 0x0016d278, mugen-2 0x00164c48, eigou-1 0x00170090, eigou-2 0x0016dd98; cluster C01658
// descriptive name: the red-black tree of the unit section map at self + 0x420 (+0x428 on mugen-1 and eigou-2, +0x4c8 on eigou-1;
// keys are signed ints at node +0x10, values at +0x14), the read counterpart of Game_IntMapSetValue_C01657: the first node whose
// key is not below `key` (Game_IntMapLowerBound_C06362) is the end node or has a larger key, then the node (key, 0) is inserted
// there with the hint (Game_UnitSectionNameMapInsertHint_C06327) and its iterator replaces the lower bound. Returns the value word
// +0x14 of that node (0 for an inserted one). The locals live in a 0x90 byte guest frame as in the original.
uint32_t Game_IntMapGetValueOrInsert_C01658(gptr<void> self, int32_t key)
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
        insert = field<int32_t>(sp, 0) < field<int32_t>(gptr<void>(found), 0x10);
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
    return field<uint32_t>(gptr<void>(field<uint32_t>(sp, 0x10)), 0x14);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001901c8, mugen-2 0x00191c68; cluster C06946
// descriptive name: constructs the object: CLODModel::CLODModel at +4, Game_ClearWords0And4 at +0xa4 (a1 = 0 is passed on), the
// words +0x24, +0x28, +0x2c, +0x30, +0x88 .. +0x94, +0xb4 .. +0xbc, +0xe4, +0xe8, +0xec, +0xf0, +0x114, +0x118 and +0xc4 are cleared,
// +0x84 is -1, +0x98 and +0xb0 are 1 and the identity matrix is stored at +0x40 (the registers vf4 .. vf7 keep its rows).
void Game_ConstructModelObject_C06946(gptr<void> self)
{
    CLODModel_CLODModel(gptr<void>(self.addr + 0x4u));
    Game_ClearWords0And4(gptr<void>(self.addr + 0xA4u));
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x84) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    field<uint32_t>(self, 0x88) = 0u;
    field<uint32_t>(self, 0x8C) = 0u;
    field<uint32_t>(self, 0x90) = 0u;
    field<uint32_t>(self, 0x94) = 0u;
    field<uint32_t>(self, 0xB4) = 0u;
    field<uint32_t>(self, 0xB8) = 0u;
    field<uint32_t>(self, 0xBC) = 0u;
    field<uint32_t>(self, 0xEC) = 0u;
    field<uint32_t>(self, 0x114) = 0u;
    field<uint32_t>(self, 0xF0) = 0u;
    field<uint32_t>(self, 0x118) = 0u;
    field<uint32_t>(self, 0xC4) = 0u;
    storeIdentityMatrix(self.addr + 0x40u);
    field<uint32_t>(self, 0xE8) = 0u;
    field<uint32_t>(self, 0xB0) = 1u;
    field<uint32_t>(self, 0x98) = 1u;
    field<uint32_t>(self, 0xE4) = 0u;
}
#endif
GA2_END_DISC_NS
