#pragma once
// t238 test support: the reset shared by the t238 test files.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t238.h"
#include "w_t234_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace t238test
{
    using ::ga2::gptr;
    using namespace t234test;

#if !GA2_FAMILY_IS(A)
    // One queueable tree node (handle table slot 1) whose object is notified through stub 0; kTreeSelf is its task.
    inline void seedTree()
    {
        put32(kData_Word_C00090_HandleTable_t131, kTab);
        put32(kTab + 4u, kFirst);
        put32(kTab + 8u, kFirst + 8u);
        put32(kTab + 0x14u, kGens);
        put32(kFirst, kTreeObject);
        put32(kGens, 0x40u);
        put32(kFirst + 4u, kTreeNode);
        put32(kGens + 4u, 0x51u);
        put32(kTreeObject + 8u, kTreeVt);
        put16(kTreeVt + 0x18u, 0x20u);
        put32(kTreeVt + 0x1cu, stubAddress(0));
        put32(kTreeNode + 0x30u, 0x40u << 16);
        put32(kTreeSelf + 0x30u, (0x51u << 16) | 1u);
    }
#endif
}
GA2_END_DISC_NS
