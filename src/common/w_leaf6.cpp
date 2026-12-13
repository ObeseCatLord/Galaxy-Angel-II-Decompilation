#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/leaf_branch.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    void setLeafReg(uint32_t entry, unsigned reg, uint64_t value)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
            ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kC04360Source = 0x207edd40u;
    constexpr uint32_t kC04360Target = 0x002cdc0cu;
    constexpr uint32_t kC04590Base = 0x007f8d20u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kC04360Source = 0x2050b880u;
    constexpr uint32_t kC04360Target = 0x002ea20cu;
    constexpr uint32_t kC04590Base = 0x00516860u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kC04360Source = 0x207ef9c0u;
    constexpr uint32_t kC04360Target = 0x002cf70cu;
    constexpr uint32_t kC04590Base = 0x007fa9a0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC04360Source = 0x2051a100u;
    constexpr uint32_t kC04360Target = 0x002f830cu;
    constexpr uint32_t kC04590Base = 0x005250e0u;
#else // EIGOU_2
    constexpr uint32_t kC04360Source = 0x2050cd00u;
    constexpr uint32_t kC04360Target = 0x002eb2ccu;
    constexpr uint32_t kC04590Base = 0x00517ce0u;
#endif

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC05046Address = 0x002fa17cu;
#endif
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kC06518Address = 0x002e9f84u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC06518Address = 0x002f8074u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kC06518Address = 0x002eb034u;
#endif
} // namespace

// orig zettai 0x2152f0, mugen-1 0x22eb20, mugen-2 0x216da0, eigou-1 0x23b820, eigou-2 0x22fb90; cluster C04360
// Loads the per-disc source word and writes it to the per-disc destination in the JR delay slot.
void Unknown_CopyGlobalWord_C04360()
{
    constexpr uint32_t entry = kAddr_Unknown_CopyGlobalWord_C04360;
    // Translate the uncached guest source to physical RAM for the load, but retain its virtual address in v0.
    const int32_t value = ::ga2::load<int32_t>(::ga2::ramOffset(kC04360Source));
    ::ga2::store<uint32_t>(kC04360Target, static_cast<uint32_t>(value));
    setLeafReg(entry, 2u, kC04360Source);
    setLeafReg(entry, 4u, 0x20000000u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint64_t luiA1 = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t luiA1 = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t luiA1 = 0x002d0000u;
#else
    constexpr uint64_t luiA1 = 0x00300000u;
#endif
    setLeafReg(entry, 5u, luiA1);
    setLeafReg(entry, 3u, static_cast<uint64_t>(static_cast<int64_t>(value)));
    recordLeafBranch(entry, 0x18u);
}

// orig zettai 0x21bcc0, mugen-1 0x2357c8, mugen-2 0x21d770, eigou-1 0x2424c8, eigou-2 0x236838; cluster C04474
// Returns the unsigned nonzero test of the full-width XOR.
uint32_t Unknown_NonzeroXor_C04474(uint64_t a0, uint64_t a1)
{
    const uint32_t result = (a0 ^ a1) != 0u ? 1u : 0u;
    recordLeafBranch(kAddr_Unknown_NonzeroXor_C04474, 0x4u);
    return result;
}

// orig zettai 0x21be40, mugen-1 0x235828, mugen-2 0x21d8f0, eigou-1 0x242528, eigou-2 0x236898; cluster C04476
// Returns two only when the full-width XOR of a1 and a2 is zero.
uint32_t Unknown_EqualXor_C04476(uint64_t unused, uint64_t a1, uint64_t a2)
{
    const uint64_t xorValue = a1 ^ a2;
    setLeafReg(kAddr_Unknown_EqualXor_C04476, 5u, xorValue);
    const uint32_t result = xorValue == 0u ? 2u : 0u;
    recordLeafBranch(kAddr_Unknown_EqualXor_C04476, 0x8u);
    (void)unused;
    return result;
}

// orig zettai 0x221898, mugen-1 0x23b2f0, mugen-2 0x223348, eigou-1 0x247ff0, eigou-2 0x23c360; cluster C04534
// Loads the word at a1+4 and returns it unless it equals wrapping a0+0x10, in which case it returns zero.
int32_t Unknown_XorWordOffset_C04534(int32_t a0, gptr<void> a1)
{
    const int32_t loaded = ::ga2::load<int32_t>(a1.addr + 4u);
    const uint32_t adjusted = static_cast<uint32_t>(a0) + 0x10u;
    const uint32_t xorValue = static_cast<uint32_t>(loaded) ^ adjusted;
    setLeafReg(kAddr_Unknown_XorWordOffset_C04534, 4u,
               static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(xorValue))));
    recordLeafBranch(kAddr_Unknown_XorWordOffset_C04534, 0xcu);
    return xorValue == 0u ? 0 : loaded;
}

// orig zettai 0x224740, mugen-1 0x23e198, mugen-2 0x2261f0, eigou-1 0x24ae98, eigou-2 0x23f208; cluster C04590
// Tests the signed global word loaded from the per-disc address.
uint32_t Unknown_GlobalWordPositive_C04590()
{
    const int32_t value = ::ga2::load<int32_t>(kC04590Base + 0x3cu);
    setLeafReg(kAddr_Unknown_GlobalWordPositive_C04590, 3u, kC04590Base);
    recordLeafBranch(kAddr_Unknown_GlobalWordPositive_C04590, 0xcu);
    return value > 0 ? 1u : 0u;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x26b2f8; cluster C05046
// Stores the argument word through the observed LUI-relative global address.
void Unknown_StoreGlobalWord_C05046(uint32_t value)
{
    ::ga2::store<uint32_t>(kC05046Address, value);
    setLeafReg(kAddr_Unknown_StoreGlobalWord_C05046, 2u, 0x00300000u);
    recordLeafBranch(kAddr_Unknown_StoreGlobalWord_C05046, 0x4u);
}
#endif

// orig zettai 0x263228, mugen-1 0x27ee30, mugen-2 0x264cd8, eigou-1 0x28bbb0, eigou-2 0x27fea0; cluster C05579
// Compares the two full-width incoming slots used by __user_type_info::vfn_4; the listing leaves their XOR in a3.
uint32_t UserTypeInfo_vfn_4_C05579(uint64_t, uint64_t, uint64_t, uint64_t a3, uint64_t t0)
{
    const uint64_t difference = a3 ^ t0;
    setLeafReg(kAddr_UserTypeInfo_vfn_4_C05579, 7u, difference);
    setLeafReg(kAddr_UserTypeInfo_vfn_4_C05579, 3u, 1u);
    recordLeafBranch(kAddr_UserTypeInfo_vfn_4_C05579, 0xcu);
    return difference != 0u ? 1u : 6u;
}

// orig zettai 0x27e478, mugen-1 0x299fd8, mugen-2 0x27ff38, eigou-1 0x2a6d58, eigou-2 0x29b058; cluster C06093
// Returns the signed word loaded in the JR delay slot.
int32_t Unknown_LoadWord_C06093(gptr<const int32_t> source)
{
    recordLeafBranch(kAddr_Unknown_LoadWord_C06093, 0x0u);
    return ::ga2::load<int32_t>(source.addr);
}

// orig zettai 0x280540, mugen-1 0x29c0a0, mugen-2 0x282000, eigou-1 0x2a8e20, eigou-2 0x29d120; cluster C06126
// Clears the word addressed by a0 in the JR delay slot.
void Unknown_ClearWord_C06126(gptr<void> destination)
{
    ::ga2::store<uint32_t>(destination.addr, 0u);
    recordLeafBranch(kAddr_Unknown_ClearWord_C06126, 0x0u);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x2aff80; cluster C06312
// Stores a1 at self+0x268 in the JR delay slot.
void Unknown_StoreWord268_C06312(gptr<void> self, uint32_t value)
{
    ::ga2::store<uint32_t>(self.addr + 0x268u, value);
    recordLeafBranch(kAddr_Unknown_StoreWord268_C06312, 0x0u);
}

// orig eigou-1 0x2aff90; cluster C06313
// Stores a1 at self+0x270 in the JR delay slot.
void Unknown_StoreWord270_C06313(gptr<void> self, uint32_t value)
{
    ::ga2::store<uint32_t>(self.addr + 0x270u, value);
    recordLeafBranch(kAddr_Unknown_StoreWord270_C06313, 0x0u);
}

// orig eigou-1 0x2b9618; cluster C06456
// Returns the signed word loaded from self+0xba0 in the JR delay slot.
int32_t Unknown_LoadWordBA0_C06456(gptr<const void> self)
{
    recordLeafBranch(kAddr_Unknown_LoadWordBA0_C06456, 0x0u);
    return ::ga2::load<int32_t>(self.addr + 0xba0u);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x2acd90, eigou-1 0x2badd8, eigou-2 0x2ade10; cluster C06518
// Stores a0 at the per-disc LUI-relative global word.
void Unknown_StoreGlobalWord_C06518(uint32_t value)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t address = 0x002e9f84u;
    constexpr uint64_t lui = 0x002f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t address = 0x002f8074u;
    constexpr uint64_t lui = 0x00300000u;
#else
    constexpr uint32_t address = 0x002eb034u;
    constexpr uint64_t lui = 0x002f0000u;
#endif
    ::ga2::store<uint32_t>(address, value);
    setLeafReg(kAddr_Unknown_StoreGlobalWord_C06518, 2u, lui);
    recordLeafBranch(kAddr_Unknown_StoreGlobalWord_C06518, 0x4u);
}
#endif

// orig zettai 0x2982d8, mugen-1 0x2b4790, mugen-2 0x299de8, eigou-1 0x2c2800, eigou-2 0x2b5810; cluster C06652
// Returns the single-precision word loaded into f0 in the JR delay slot.
float Unknown_LoadFloat70_C06652(gptr<const void> self)
{
    recordLeafBranch(kAddr_Unknown_LoadFloat70_C06652, 0x0u);
    return ::ga2::load<float>(self.addr + 0x70u);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x28e900, mugen-2 0x290410; cluster C07280
// Adds 0xa90 with the original signed 32-bit ADDIU result.
int32_t Unknown_AddA90_C07280(int32_t value)
{
    const int32_t result = static_cast<int32_t>(static_cast<uint32_t>(value) + 0xa90u);
    recordLeafBranch(kAddr_Unknown_AddA90_C07280, 0x0u);
    return result;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x28f098, mugen-1 0x2ab5f8, mugen-2 0x290ba8, eigou-2 0x2ac678; cluster C07282
// Returns the single-precision word loaded into f0 from the per-disc object offset.
float Unknown_LoadFloat_C07282(gptr<const void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset = 0xaacu;
#else
    constexpr uint32_t offset = 0x9bcu;
#endif
    recordLeafBranch(kAddr_Unknown_LoadFloat_C07282, 0x0u);
    return ::ga2::load<float>(self.addr + offset);
}
#endif

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x29c100; cluster C07337
// Returns the original signed 32-bit address addition.
int32_t Unknown_Add2C_C07337(int32_t value)
{
    const int32_t result = static_cast<int32_t>(static_cast<uint32_t>(value) + 0x2cu);
    recordLeafBranch(kAddr_Unknown_Add2C_C07337, 0x0u);
    return result;
}
#endif

GA2_END_DISC_NS
