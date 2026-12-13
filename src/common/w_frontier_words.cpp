#include "ga2gen.h"
#include "ga2/leaf_branch.h"

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTypeInfoLui = 0x002d0000u, kTypeInfoVtable = 0x002d66b0u;
    constexpr uint32_t kGlobalWordLui = 0x002d0000u, kGlobalWord = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTypeInfoLui = 0x002f0000u, kTypeInfoVtable = 0x002f2ec8u;
    constexpr uint32_t kGlobalWordLui = 0x002f0000u, kGlobalWord = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTypeInfoLui = 0x002e0000u, kTypeInfoVtable = 0x002d81f8u;
    constexpr uint32_t kGlobalWordLui = 0x002d0000u, kGlobalWord = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTypeInfoLui = 0x00300000u, kTypeInfoVtable = 0x00301108u;
    constexpr uint32_t kGlobalWordLui = 0x00300000u, kGlobalWord = 0x002fc7a0u;
#else
    constexpr uint32_t kTypeInfoLui = 0x002f0000u, kTypeInfoVtable = 0x002f3f88u;
    constexpr uint32_t kGlobalWordLui = 0x002f0000u, kGlobalWord = 0x002ef760u;
#endif
}

// orig zettai 0x00262f30, mugen-1 0x0027eb38, mugen-2 0x002649e0, eigou-1 0x0028b8b8, eigou-2 0x0027fba8; cluster C05573
// RTTI __si_type_info constructor. A zero receiver returns the LUI value left by the branch delay slot.
int32_t Abi_SiTypeInfoInitialize(uint64_t self, uint32_t a1, uint32_t a2)
{
    recordLeafBranch(kAddr_Abi_SiTypeInfoInitialize, 0x0u);
    if (self == 0)
        return static_cast<int32_t>(kTypeInfoLui);

    const uint32_t address = static_cast<uint32_t>(self);
    ::ga2::store<uint32_t>(address + 8u, a2);
    ::ga2::store<uint32_t>(address, a1);
    ::ga2::store<uint32_t>(address + 4u, kTypeInfoVtable);
    return static_cast<int32_t>(kTypeInfoVtable);
}

// orig zettai 0x0027d6d0, mugen-1 0x00299230, mugen-2 0x0027f190, eigou-1 0x002a5fb0, eigou-2 0x0029a2b0; cluster C06062
// Loads the signed word in the JR delay slot and leaves its LUI base in v1.
int32_t Common_ReadGlobalWord_C06062()
{
    recordLeafBranch(kAddr_Common_ReadGlobalWord_C06062, 0x4u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[3], kGlobalWordLui);
    return ::ga2::load<int32_t>(kGlobalWord);
}

GA2_END_DISC_NS
