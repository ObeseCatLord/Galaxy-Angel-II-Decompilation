#include "ga2gen.h"
#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kAddressC01335 = 0x002d4a08u;
    constexpr uint32_t kAddressC06657 = 0x002d6730u;
    constexpr uint32_t kAddressC06660 = 0x002d6710u;
    constexpr uint32_t kAddressC06672 = 0x002d6768u;
    constexpr uint32_t kAddressC01548 = 0x00008b54u;
    constexpr uint32_t kAddressC01549 = 0x00008b58u;
    constexpr uint32_t kAddressC01550 = 0x00008b5cu;
    constexpr uint32_t kAddressC01551 = 0x00008b50u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kAddressC01335 = 0x002f1058u;
    constexpr uint32_t kAddressC06657 = 0x002f2f48u;
    constexpr uint32_t kAddressC06660 = 0x002f2f28u;
    constexpr uint32_t kAddressC06672 = 0x002f2f80u;
    constexpr uint32_t kAddressC01548 = 0x00009db0u;
    constexpr uint32_t kAddressC01549 = 0x00009db4u;
    constexpr uint32_t kAddressC01550 = 0x00009db8u;
    constexpr uint32_t kAddressC01551 = 0x00009dacu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAddressC01335 = 0x002d6508u;
    constexpr uint32_t kAddressC06657 = 0x002d8278u;
    constexpr uint32_t kAddressC06660 = 0x002d8258u;
    constexpr uint32_t kAddressC06672 = 0x002d82b0u;
    constexpr uint32_t kAddressC01548 = 0x00008b60u;
    constexpr uint32_t kAddressC01549 = 0x00008b58u;
    constexpr uint32_t kAddressC01550 = 0x00008b5cu;
    constexpr uint32_t kAddressC01551 = 0x00008b64u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAddressC01335 = 0x002ff1e8u;
    constexpr uint32_t kAddressC06657 = 0x00301188u;
    constexpr uint32_t kAddressC06660 = 0x00301168u;
    constexpr uint32_t kAddressC06672 = 0x003011c0u;
    constexpr uint32_t kAddressC01548 = 0x0000aec0u;
    constexpr uint32_t kAddressC01549 = 0x0000aec4u;
    constexpr uint32_t kAddressC01550 = 0x0000aec8u;
    constexpr uint32_t kAddressC01551 = 0x0000aeccu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kAddressC01335 = 0x002f2118u;
    constexpr uint32_t kAddressC06657 = 0x002f4008u;
    constexpr uint32_t kAddressC06660 = 0x002f3fe8u;
    constexpr uint32_t kAddressC06672 = 0x002f4040u;
    constexpr uint32_t kAddressC01548 = 0x00009db0u;
    constexpr uint32_t kAddressC01549 = 0x00009db4u;
    constexpr uint32_t kAddressC01550 = 0x00009db8u;
    constexpr uint32_t kAddressC01551 = 0x00009dbcu;
#endif

    void writeV1(uint32_t word)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[3], static_cast<int32_t>(word));
    }

    int32_t setStateFlag(uint32_t bit, uint32_t branchPc)
    {
        constexpr uint32_t flags = kData_AxlBss + 0x1d90u;
        writeV1(kData_AxlBss);
        const uint32_t word = ::ga2::load<uint32_t>(flags) | bit;
        ::ga2::store<uint32_t>(flags, word);
        ::ga2::g_env.ctx->branch_pc = branchPc;
        return static_cast<int32_t>(word);
    }

    void storeAddress(::ga2::gptr<void> self, uint32_t offset, uint32_t address, uint32_t branchPc)
    {
        writeV1(address);
        ::ga2::store<uint32_t>(self.addr + offset, address);
        ::ga2::g_env.ctx->branch_pc = branchPc;
    }

    ::ga2::gptr<void> getModelField(::ga2::gptr<void> self, uint32_t offset, uint32_t branchPc)
    {
        const uint32_t model = ::ga2::load<uint32_t>(self.addr + 0x14u);
        writeV1(model);
        const uint32_t fields = ::ga2::load<uint32_t>(model + 8u);
        ::ga2::g_env.ctx->branch_pc = branchPc;
        return ::ga2::gptr<void>(fields + offset);
    }
}

// orig zettai 0x00230c20, mugen-1 0x0024a680, mugen-2 0x002326d0, eigou-1 0x00257380, eigou-2 0x0024b6f0; cluster C04754
// Set the flag bit and preserve the return word and v1 left by the original.
int32_t Axl_SetStateFlag20()
{
    return setStateFlag(0x00000020u, kAddr_Axl_SetStateFlag20 + 0x10u);
}

// orig zettai 0x00230c38, mugen-1 0x0024a698, mugen-2 0x002326e8, eigou-1 0x00257398, eigou-2 0x0024b708; cluster C04755
// Set the flag bit and preserve the return word and v1 left by the original.
int32_t Axl_SetStateFlag40()
{
    return setStateFlag(0x00000040u, kAddr_Axl_SetStateFlag40 + 0x10u);
}

// orig zettai 0x00230c50, mugen-1 0x0024a6b0, mugen-2 0x00232700, eigou-1 0x002573b0, eigou-2 0x0024b720; cluster C04756
// Set the flag bit and preserve the return word and v1 left by the original.
int32_t Axl_SetStateFlag80()
{
    return setStateFlag(0x00000080u, kAddr_Axl_SetStateFlag80 + 0x10u);
}

// orig zettai 0x00230c68, mugen-1 0x0024a6c8, mugen-2 0x00232718, eigou-1 0x002573c8, eigou-2 0x0024b738; cluster C04757
// Set the flag bit and preserve the return word and v1 left by the original.
int32_t Axl_SetStateFlag100()
{
    return setStateFlag(0x00000100u, kAddr_Axl_SetStateFlag100 + 0x10u);
}

// orig zettai 0x00230c80, mugen-1 0x0024a6e0, mugen-2 0x00232730, eigou-1 0x002573e0, eigou-2 0x0024b750; cluster C04758
// Set the flag bit and preserve the return word and v1 left by the original.
int32_t Axl_SetStateFlag200()
{
    return setStateFlag(0x00000200u, kAddr_Axl_SetStateFlag200 + 0x10u);
}

// orig zettai 0x0014fb60, mugen-1 0x00153550, mugen-2 0x001503c8, eigou-1 0x001550a8, eigou-2 0x00154168; cluster C01335
// Write the static address to the object in the return delay slot.
void Common_StoreStaticAddress_C01335(::ga2::gptr<void> self)
{
    storeAddress(self, 0x00000004u, kAddressC01335, kAddr_Common_StoreStaticAddress_C01335 + 8u);
}

// orig zettai 0x00298430, mugen-1 0x002b48e8, mugen-2 0x00299f40, eigou-1 0x002c2958, eigou-2 0x002b5968; cluster C06657
// Write the static address to the object in the return delay slot.
void Common_StoreStaticAddress_C06657(::ga2::gptr<void> self)
{
    storeAddress(self, 0x00000000u, kAddressC06657, kAddr_Common_StoreStaticAddress_C06657 + 8u);
}

// orig zettai 0x002984c8, mugen-1 0x002b4980, mugen-2 0x00299fd8, eigou-1 0x002c29f0, eigou-2 0x002b5a00; cluster C06660
// Write the static address to the object in the return delay slot.
void Common_StoreStaticAddress_C06660(::ga2::gptr<void> self)
{
    storeAddress(self, 0x00000000u, kAddressC06660, kAddr_Common_StoreStaticAddress_C06660 + 8u);
}

// orig zettai 0x00298918, mugen-1 0x002b4dd0, mugen-2 0x0029a428, eigou-1 0x002c2e40, eigou-2 0x002b5e50; cluster C06672
// Write the static address to the object in the return delay slot.
void Common_StoreStaticAddress_C06672(::ga2::gptr<void> self)
{
    storeAddress(self, 0x00000000u, kAddressC06672, kAddr_Common_StoreStaticAddress_C06672 + 8u);
}

// orig zettai 0x00159448, mugen-1 0x0015f8b0, mugen-2 0x0015af00, eigou-1 0x00161918, eigou-2 0x001602d0; cluster C01548
// Read the signed word at the object-relative offset assembled by LUI and LW.
int32_t Game_ReadObjectWord_C01548(::ga2::gptr<void> self)
{
    return ::ga2::load<int32_t>(self.addr + kAddressC01548);
}

// orig zettai 0x00159460, mugen-1 0x0015f8c8, mugen-2 0x0015aed0, eigou-1 0x00161930, eigou-2 0x001602e8; cluster C01549
// Read the signed word at the object-relative offset assembled by LUI and LW.
int32_t Game_ReadObjectWord_C01549(::ga2::gptr<void> self)
{
    return ::ga2::load<int32_t>(self.addr + kAddressC01549);
}

// orig zettai 0x00159478, mugen-1 0x0015f8e0, mugen-2 0x0015aee8, eigou-1 0x00161948, eigou-2 0x00160300; cluster C01550
// Read the signed word at the object-relative offset assembled by LUI and LW.
int32_t Game_ReadObjectWord_C01550(::ga2::gptr<void> self)
{
    return ::ga2::load<int32_t>(self.addr + kAddressC01550);
}

// orig zettai 0x00159430, mugen-1 0x0015f898, mugen-2 0x0015af18, eigou-1 0x00161960, eigou-2 0x00160318; cluster C01551
// Read the signed word at the object-relative offset assembled by LUI and LW.
int32_t Game_ReadObjectWord_C01551(::ga2::gptr<void> self)
{
    return ::ga2::load<int32_t>(self.addr + kAddressC01551);
}

// orig zettai 0x0028f6a8, mugen-1 0x002abbd8, mugen-2 0x002911b8, eigou-1 0x002b9c20, eigou-2 0x002acc58; cluster C06472
// Follow the CEnemyUnitModel member pointers and apply the return delay-slot offset.
::ga2::gptr<void> Game_GetEnemyUnitModelField_C06472(::ga2::gptr<void> self)
{
    return getModelField(self, 0x00000070u, kAddr_Game_GetEnemyUnitModelField_C06472 + 8u);
}

// orig zettai 0x0028f6b8, mugen-1 0x002abbe8, mugen-2 0x002911c8, eigou-1 0x002b9c30, eigou-2 0x002acc68; cluster C06473
// Follow the CEnemyUnitModel member pointers and apply the return delay-slot offset.
::ga2::gptr<void> Game_GetEnemyUnitModelField_C06473(::ga2::gptr<void> self)
{
    return getModelField(self, 0x00000080u, kAddr_Game_GetEnemyUnitModelField_C06473 + 8u);
}

// orig zettai 0x0028f6e8, mugen-1 0x002abc18, mugen-2 0x002911f8, eigou-1 0x002b9c60, eigou-2 0x002acc98; cluster C06476
// Follow the CEnemyUnitModel member pointers and apply the return delay-slot offset.
::ga2::gptr<void> Game_GetEnemyUnitModelField_C06476(::ga2::gptr<void> self)
{
    return getModelField(self, 0x000000d8u, kAddr_Game_GetEnemyUnitModelField_C06476 + 8u);
}

GA2_END_DISC_NS
