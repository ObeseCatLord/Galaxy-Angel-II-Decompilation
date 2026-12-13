#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace
{
    // Word addresses named by the five read-only jump tables, in selector order.
    constexpr std::array<uint32_t, 15> kOffsets{
        0x004u, 0x000u, 0x008u, 0x110u, 0x118u, 0x114u, 0x11cu, 0x120u,
        0x124u, 0x128u, 0x12cu, 0x130u, 0x134u, 0x138u, 0x13cu,
    };
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kWordBase = 0x007f8df0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kWordBase = 0x00516930u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kWordBase = 0x007faa70u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWordBase = 0x005251b0u;
#else
    constexpr uint32_t kWordBase = 0x00517db0u;
#endif
}

// orig zettai 0x00225d48, mugen-1 0x0023f7a0, mugen-2 0x002277f8, eigou-1 0x0024c4a0, eigou-2 0x00240810; cluster C04624
// SLTIU checks the whole selector. Each table target loads a global word into v1, stores it, and returns one.
int32_t Axl_CopySelectedWord_C04624(uint64_t selector, ::ga2::gptr<void> out)
{
    recordLeafBranch(kAddr_Axl_CopySelectedWord_C04624, selector < kOffsets.size() ? 0x120u : 0x118u);
    if (selector >= kOffsets.size())
        return 0;

    const int32_t word = ::ga2::load<int32_t>(kWordBase + kOffsets[selector]);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[3], static_cast<uint64_t>(static_cast<int64_t>(word)));
    ::ga2::store<uint32_t>(out.addr, static_cast<uint32_t>(word));
    return 1;
}

GA2_END_DISC_NS
