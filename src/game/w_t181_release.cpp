// t181: release functions of the game's scene and adventure objects: CG nodes (C00549), pool nodes (C00195) and heap
// blocks held in fixed members are given back, mostly clearing the member. Descriptive names (no symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext181r(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
    inline void releasePool181(uint32_t slot) { Common_ReleasePoolNode_C00195(sext181r(at<uint32_t>(slot))); }
    // self(+4) releases the CG node held in the word at self +member
    inline void releaseCg181(gptr<void> self, uint32_t member)
    {
        const uint32_t owner = field<uint32_t>(self, 0x4);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(field<uint32_t>(self, member)));
    }
}

// orig zettai 0x0013ea28, mugen-1 0x00140960, mugen-2 0x0013f5d8, eigou-1 0x00140570, eigou-2 0x00141790; cluster C01062
// The two pool nodes at +0x34/+0x38 go back (cleared), then the CG node at +0x24 (owner +0x20). Frame 0x20.
void Game_ReleaseSceneNodes_C01062(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + 0x34u + 4u * i;
        if (at<uint32_t>(slot) != 0u)
        {
            releasePool181(slot);
            at<uint32_t>(slot) = 0u;
        }
    }
    const uint32_t node = field<uint32_t>(self, 0x24);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(node));
        field<uint32_t>(self, 0x24) = 0u;
    }
}

#if GA2_DISC_IS(EIGOU_1) // the only disc that has these two
// orig eigou-1 0x0014aa40; cluster C01180
// The CG node at +0x14, then eight rows: the pool nodes at +0x3c/+0x40 (stride 8) and, when set, at +0x7c (stride 4).
// Nothing is cleared. Frame 0x20.
void Game_ReleaseBgmPlayer_C01180(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    releaseCg181(self, 0x14u);
    for (uint32_t i = 0; i < 8u; ++i)
    {
        releasePool181(self.addr + 0x3cu + 8u * i);
        releasePool181(self.addr + 0x40u + 8u * i);
        const uint32_t third = field<uint32_t>(self, 0x7cu + 4u * i);
        if (third != 0u)
            Common_ReleasePoolNode_C00195(sext181r(third));
    }
}

// orig eigou-1 0x0014b560; cluster C01204
// The heap block at +0x58 (cleared when set), the CG nodes at +0x14, +0x18 and +0x1c (cleared) and the word +0x5c
// cleared. Frame 0x20.
void Game_ReleaseSoundTest_C01204(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t block = field<uint32_t>(self, 0x58);
    if (block != 0u)
    {
        (void)C00062(gptr<void>(block));
        field<uint32_t>(self, 0x58) = 0u;
    }
    for (uint32_t member = 0x14u; member <= 0x1cu; member += 4u)
    {
        releaseCg181(self, member);
        field<uint32_t>(self, member) = 0u;
    }
    field<uint32_t>(self, 0x5c) = 0u;
}
#endif

// orig zettai 0x0014d440, mugen-1 0x001509d0, mugen-2 0x0014dca8, eigou-1 0x00152240, eigou-2 0x001515e8; cluster C01293
// The two CG nodes at +4 and +8 (owner +0) are released and cleared. Frame 0x20.
void Game_ReleaseNodePair_C01293(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + 4u + 4u * i;
        const uint32_t node = at<uint32_t>(slot);
        if (node != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x0)), gptr<void>(node));
            at<uint32_t>(slot) = 0u;
        }
    }
}

// orig zettai 0x001da398, mugen-1 0x001f2a38, mugen-2 0x001dbe40, eigou-1 0x001fcd70, eigou-2 0x001f3618; cluster C03505
// Releases the CG node at +0x24 when set (owner: word +0x48 of the object at +0), clears +0x1c and +4, sets +0x20 to -1.
// Frame 0x10.
void Game_ResetMatEffect_C03505(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t node = field<uint32_t>(self, 0x24);
    if (node != 0u)
    {
        const uint32_t owner = field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x0)), 0x48);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
        field<uint32_t>(self, 0x24) = 0u;
    }
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0x20) = 0xffffffffu;
}

// orig zettai 0x001e4700, mugen-1 0x001fcd20, mugen-2 0x001e61a8, eigou-1 0x00207558, eigou-2 0x001fd900; cluster C03669
// Releases the CG node at +0x4c (owner +0x48) when set and clears the word. Frame 0x10.
void Game_ReleaseInfoWinNode_C03669(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t node = field<uint32_t>(self, 0x4c);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(node));
        field<uint32_t>(self, 0x4c) = 0u;
    }
}

// orig zettai 0x00203720, mugen-1 0x0021ce50, mugen-2 0x002051c8, eigou-1 0x00229b08, eigou-2 0x0021dec0; cluster C04157
// The ten pool nodes at +0x8c (those set), then the CG nodes at +0x4c and +0x50 (owner +0x48). Nothing is cleared.
// Frame 0x30.
void Game_ReleaseRmbPhase_C04157(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 10u; ++i)
    {
        const uint32_t node = field<uint32_t>(self, 0x8cu + 4u * i);
        if (node != 0u)
            Common_ReleasePoolNode_C00195(sext181r(node));
    }
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t node = field<uint32_t>(self, 0x4cu + 4u * i);
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(node));
    }
}

// orig zettai 0x001da230, mugen-1 0x001f28d0, mugen-2 0x001dbcd8, eigou-1 0x001fcc08, eigou-2 0x001f34b0; cluster C03501
// game/adv/adveffect.cpp: releases the CG node of every record (stride 0xc from +0x14, count +8, reread after each
// release) through `cg`, then gives the object itself back to the default heap (line 0x31). Returns C00024's result.
uint64_t Game_ReleaseAdvEffect_C03501(gptr<void> self, gptr<void> cg)
{
    ::ga2::GuestFrame frame(0x30u);
    int32_t count = field<int32_t>(self, 0x8);
    if (count > 0)
    {
        uint32_t slot = self.addr + 0x14u;
        int32_t i = 0;
        do
        {
            const uint32_t node = at<uint32_t>(slot);
            slot += 0xcu;
            if (node != 0u)
            {
                Common_ReleaseCgNode_C00549(cg, gptr<void>(node));
                count = field<int32_t>(self, 0x8);
            }
            ++i;
        } while (i < count);
    }
    return C00024(gptr<void>(kData_Heap_t181), self, kData_Str_File_C03501, 0x31u);
}

// orig zettai 0x001d3588, mugen-1 0x001eb7b8, mugen-2 0x001d5028, eigou-1 0x001f57a8, eigou-2 0x001ec398; cluster C03349
// game/adv/bgmodel.cpp: releases the CG node at +0x68 (owner +0x64; +0x64 is cleared either way). With a model at +0x58:
// when bit 0 of +0x50 is set it is taken out of the tree of the holder (C00431), the bit cleared and the buffer at +0x5c
// (when set) freed (line 0x113); otherwise the model's virtual destructor (vtable +8, slot +8/+0xc) runs with argument 3.
// Then the animation at +0x60 is destroyed (when set) and +0x60, +0x58 and +0x5c are cleared. Frame 0x10.
void Game_ReleaseBgModel_C03349(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x68);
    if (node != 0u)
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x64)), gptr<void>(node));
    const uint32_t model = field<uint32_t>(self, 0x58);
    field<uint32_t>(self, 0x64) = 0u;
    if (model != 0u)
    {
        if ((field<uint32_t>(self, 0x50) & 1u) != 0u)
        {
            const uint32_t holder = at<uint32_t>(kData_Ptr_Holder_C03349);
            const uint32_t tree = field<uint32_t>(gptr<void>(holder), 0x4);
            Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(tree), sext181r(model));
            const uint32_t flags = field<uint32_t>(self, 0x50);
            const uint32_t buffer = field<uint32_t>(self, 0x5c);
            field<uint32_t>(self, 0x50) = flags & 0xfffffffeu;
            if (buffer != 0u)
                (void)C00024(gptr<void>(kData_Heap_t181), gptr<void>(buffer), kData_Str_File_C03349, 0x113u);
        }
        else
        {
            const uint32_t table = field<uint32_t>(gptr<void>(model), 0x8) + 8u;
            const int16_t adjust = at<int16_t>(table);
            const uint32_t function = at<uint32_t>(table + 4u);
            ::ga2::call<void(uint64_t, uint64_t)>(function,
                                                  sext181r(model + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3u);
        }
    }
    const uint32_t anim = field<uint32_t>(self, 0x60);
    if (anim != 0u)
        (void)AxlAnimDestroy(sext181r(anim));
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x58) = 0u;
    field<uint32_t>(self, 0x5c) = 0u;
}
GA2_END_DISC_NS
