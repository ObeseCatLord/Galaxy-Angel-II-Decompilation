// Wave t183, common: the CG node pool set-up, a lazily created texture pair, two CG node releases and the IPU state wrappers.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

// orig zettai 0x001213d0, mugen-1 0x001215e8, mugen-2 0x00121450, eigou-1 0x001215e8, eigou-2 0x001215e8; cluster C00575
// Descriptive name: keeps the allocator word and creates the fixed memory pool of CG nodes (0x80 bytes each) from it.
void Common_CreateCgNodePool_C00575(gptr<void> allocator, int32_t count)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 31);
    at<uint32_t>(kData_Word_CgNodeAllocator_t183) = allocator.addr; // delay slot of the call
    Axl_FixedMemPoolCreate(gptr<void>(kData_Pool_CgNodes_t183), allocator, 0x80, count);
}

// orig zettai 0x00112198, mugen-1 0x00112200, mugen-2 0x00112218, eigou-1 0x00112200, eigou-2 0x00112200; cluster C00283
// Descriptive name: unless the first word of the pair is set, creates the two textures from their AGI images.
void Common_CreateTexturePairOnce_C00283()
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 16);
    t115::spill(frame, 8u, 31);
    if (at<uint32_t>(kData_Word_TexPair_t183) != 0u)
        return;
    const gptr<void> first = AxlTexCreateFromAGI(gptr<void>(kData_Image_TexPairA_t183), sx(kData_Name_TexPairA_t183), 0u, 0u);
    at<uint32_t>(kData_Word_TexPair_t183) = first.addr; // delay slot of the second call
    const gptr<void> second = AxlTexCreateFromAGI(gptr<void>(kData_Image_TexPairB_t183), sx(kData_Name_TexPairB_t183), 0u, 0u);
    at<uint32_t>(kData_Word_TexPair_t183 + 4u) = second.addr;
}

// orig zettai 0x001e8200, mugen-1 0x002008e0, mugen-2 0x001e9ca8, eigou-1 0x0020b2d0, eigou-2 0x002014e0; cluster C03735
// Descriptive name: releases the CG node at +4 of its owner (+0), then clears both words.
void Game_ReleaseOwnedCgNode_C03735(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 16);
    t115::spill(frame, 8u, 31);
    const uint32_t owner = at<uint32_t>(self.addr);
    Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(at<uint32_t>(self.addr + 4u)));
    at<uint32_t>(self.addr) = 0u;
    at<uint32_t>(self.addr + 4u) = 0u;
}

// orig zettai 0x001e8468, mugen-1 0x00200b48, mugen-2 0x001e9f10, eigou-1 0x0020b588, eigou-2 0x00201748; cluster C03742
// Descriptive name: C03735 that does nothing (stores included) when the owner word is zero.
void Game_ReleaseOwnedCgNodeIfOwned_C03742(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 16);
    t115::spill(frame, 8u, 31);
    const uint32_t owner = at<uint32_t>(self.addr);
    if (owner == 0u)
        return;
    Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(at<uint32_t>(self.addr + 4u)));
    at<uint32_t>(self.addr) = 0u;
    at<uint32_t>(self.addr + 4u) = 0u;
}

// orig zettai 0x00244f48, mugen-1 0x0025eb48, mugen-2 0x002469f8, eigou-1 0x0026b860, eigou-2 0x0025fbb8; cluster C05053
// Descriptive name: saves the IPU stream object at +0xc0 of the holder when the holder's first word is 1. Returns 1.
int32_t Game_SaveIpuStateIfActive_C05053()
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 31);
    if (at<uint32_t>(kData_Word_IpuObject_t183) == 1u)
        (void)Game_SaveIpuState_C05085(gptr<void>(kData_Word_IpuObject_t183 + 0xc0u));
    return 1;
}

// orig zettai 0x00244f80, mugen-1 0x0025eb80, mugen-2 0x00246a30, eigou-1 0x0026b898, eigou-2 0x0025fbf0; cluster C05054
// Descriptive name: the restoring counterpart of C05053. Returns 1.
int32_t Game_RestoreIpuStateIfActive_C05054()
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0u, 31);
    if (at<uint32_t>(kData_Word_IpuObject_t183) == 1u)
        (void)Game_RestoreIpuState_C05086(gptr<void>(kData_Word_IpuObject_t183 + 0xc0u));
    return 1;
}
GA2_END_DISC_NS
