// Wave t97, common area: the child walk C00045 (a sibling of the tree walk C00046), the tagged pool node release C00567 (the twin of
// C00195), the release of the BGM table singleton C00690, the camera matrix with the world up vector C00768 and three vtable slots of
// the space sound source control classes (C00871, C00876). Names are descriptive except the vtable slots (RTTI class names with the
// slot of db/vtables.tsv). Every number that differs between the discs is taken from that disc's instruction listing; the dossier
// listings of C00871 / C00876 stop at the first entry chunk, the code behind the first branch target was read from the recompiled
// source of each disc.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t97.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00103008, mugen-1 0x00103068, mugen-2 0x00103090, eigou-1 0x00103068, eigou-2 0x00103068; cluster C00045
// descriptive name: walks the child list of self (first child at +4, next sibling at +8 of each child) and visits every child with
// Common_VisitTree_C00046(child, 1). The next link is read after the visit returned.
void Common_VisitTreeChildren_C00045(gptr<void> self)
{
    uint32_t child = field<uint32_t>(self, 4);
    while (child != 0u)
    {
        Common_VisitTree_C00046(gptr<void>(child), 1);
        child = field<uint32_t>(gptr<void>(child), 8);
    }
}

// orig zettai 0x00120ab8, mugen-1 0x00120cd0, mugen-2 0x00120b38, eigou-1 0x00120cd0, eigou-2 0x00120cd0; cluster C00567
// descriptive name: the twin of Common_ReleasePoolNode_C00195 with another tag. Unless the whole register `node` is zero, the node
// goes back to the node pool (Common_PoolPushNode_C00038 on the pool object; tag = the address 0x20 before this function, the
// address of C00566; mode 2); the node argument is the low word of the register. v0 is whatever the callee leaves (void).
void Common_ReleasePoolNodeTagged_C00567(uint64_t node)
{
    if (node != 0u)
        (void)Common_PoolPushNode_C00038(gptr<void>(kData_Obj_NodePool_C00038), kAddr_Common_ReleasePoolNodeTagged_C00567 - 0x20u,
                                         static_cast<uint32_t>(node), 0u, 2u);
}

// orig zettai 0x001281f0, mugen-1 0x00128708, mugen-2 0x00128598, eigou-1 0x00128868, eigou-2 0x00128708; cluster C00690
// descriptive name: when the pointer of the BGM table object in the global word is not 0, the object is destroyed with
// Common_DeleteBgmTable_C00692(object, 3) (flags 3: deleted too) and the word is cleared afterwards (the sibling of C01870).
void Common_ReleaseBgmTableSingleton_C00690()
{
    const uint32_t table = at<uint32_t>(kData_BgmTablePtr_2b68f0_t97);
    if (table == 0u)
        return;
    Common_DeleteBgmTable_C00692(gptr<void>(table), 3u);
    at<uint32_t>(kData_BgmTablePtr_2b68f0_t97) = 0u;
}

// orig zettai 0x0012c520, mugen-1 0x0012cd98, mugen-2 0x0012cbe0, eigou-1 0x0012cef8, eigou-2 0x0012cd98; cluster C00768
// descriptive name: sceVu0CameraMatrix(out, p, zd, yd) with the up vector yd = (0, 1, 0, 0) built in a stack frame (stored in the
// order +0xc, +4, +0, +8 of the listing). The frame is dead stack below the entry sp. v0 is not set (void).
void Common_CameraMatrixYUp_C00768(gptr<float> out, gptr<float> p, gptr<float> zd)
{
    ::ga2::GuestFrame frame(0x20u);
    const gptr<float> yd = frame.ptr<float>(0x00);
    const float zero = ::ga2::floatFromBits(0u);
    const float one = ::ga2::floatFromBits(0x3F800000u);
    field<float>(yd, 0xC) = zero;
    field<float>(yd, 0x4) = one;
    field<float>(yd, 0x0) = zero;
    field<float>(yd, 0x8) = zero;
    sceVu0CameraMatrix(out, p, zd, yd);
}

// orig zettai 0x001318f8, mugen-1 0x00132278, mugen-2 0x00131fb8, eigou-1 0x001323d8, eigou-2 0x00132278; cluster C00871
// CSpaceSoundSourceControlKeep1::vfn_7 (RTTI class, db/vtables.tsv slot 7): stores the four floats f12 .. f15 at +0x70 .. +0x7c, then
// sets (a1 != 0, the whole register) or clears bit 0 of the word +0x14. Except on zettai and mugen-2 the fifth float f16 goes to +0x80
// last (the delay slot of the return); those two discs have no such store, so `e` is unused there. v0 is the old +0x14 word with the
// bit changed (not meaningful, void).
void CSpaceSoundSourceControlKeep1_vfn_7(gptr<void> self, uint64_t flag, float a, float b, float c, float d, float e)
{
    field<float>(self, 0x70) = a;
    field<float>(self, 0x74) = b;
    field<float>(self, 0x78) = c;
    field<float>(self, 0x7C) = d;
    const uint32_t word = field<uint32_t>(self, 0x14);
    field<uint32_t>(self, 0x14) = flag != 0u ? (word | 1u) : (word & 0xFFFFFFFEu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)e;
#else
    field<float>(self, 0x80) = e;
#endif
}

// orig zettai 0x00131a48, mugen-1 0x001323c0, mugen-2 0x00132108, eigou-1 0x00132520, eigou-2 0x001323c0; cluster C00876
// CSpaceSoundSourceControlKeep2::vfn_2 (RTTI class, db/vtables.tsv slot 2): the address of a sub-object of self, null propagating
// (a base class pointer conversion): base = self + 0x60 when the whole register `which` is zero, else self + 0x90 (0xa0 on mugen-1,
// eigou-1 and eigou-2); the result is 0 when the 32 bit sum base is 0, else base + 0x20 (0x30 on those three discs).
int32_t CSpaceSoundSourceControlKeep2_vfn_2(gptr<void> self, uint64_t which)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOther = 0x90u, kAdjust = 0x20u;
#else
    constexpr uint32_t kOther = 0xA0u, kAdjust = 0x30u;
#endif
    const uint32_t base = self.addr + (which != 0u ? kOther : 0x60u);
    if (base == 0u)
        return 0;
    return static_cast<int32_t>(base + kAdjust);
}
GA2_END_DISC_NS
