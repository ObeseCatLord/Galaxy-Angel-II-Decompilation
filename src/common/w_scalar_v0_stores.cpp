// Scalar store-order leaf functions collected from the exact raw instruction bodies.
#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

}

// orig zettai 0x221710, mugen-1 0x23b168, mugen-2 0x2231c0, eigou-1 0x247e68, eigou-2 0x23c1d8; cluster C04527
// Stores a2 first, then a1 in the JR delay slot.
void Unknown_StoreTwoWords_C04527(gptr<void> self, uint32_t a1, uint32_t a2)
{
    recordLeafBranch(kAddr_Unknown_StoreTwoWords_C04527, 0x4u);
    store<uint32_t>(self.addr + 0x40u, a2);
    store<uint32_t>(self.addr + 0x3cu, a1);
}

GA2_END_DISC_NS
