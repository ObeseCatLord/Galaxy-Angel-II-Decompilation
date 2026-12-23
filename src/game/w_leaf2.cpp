// Small literal leaves from the milestone-2 assignment slice.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <utility>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    int64_t sign32(uint32_t value)
    {
        return static_cast<int64_t>(static_cast<int32_t>(value));
    }

    void setLow(unsigned reg, int64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }

    void returnState(uint32_t entry, uint32_t branchOffset,
                     std::initializer_list<std::pair<unsigned, int64_t>> regs)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            for (const auto &reg : regs)
                setLow(reg.first, reg.second);
            ctx->branch_pc = entry + branchOffset;
            ctx->in_delay_slot = false;
        }
    }

    void returnBranch(uint32_t entry, uint32_t branchOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + branchOffset;
            ctx->in_delay_slot = false;
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kGlobalModel =
#if GA2_DISC_IS(EIGOU_1)
        0x002f7070u;
#elif GA2_DISC_IS(EIGOU_2)
        0x002ea06cu;
#else
        0x002e8fbcu;
#endif
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobalObject = 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobalObject = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kGlobalObject = 0x002ea06cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobalObject = 0x002ce58cu;
#else
    constexpr uint32_t kGlobalObject = 0x002f7070u;
#endif
}

// orig zettai 0x00147598, mugen-1 0x0014a3d8, mugen-2 0x00147e40, eigou-1 0x0014b708, eigou-2 0x0014afa0; cluster C01209
// Stores f12..f15, in order, at the four consecutive float words.
void Game_StoreFloatTuple_C01209(gptr<void> self, float f12, float f13, float f14, float f15)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 0x6cu;
#else
    constexpr uint32_t kBase = 0x7cu;
#endif
    field<float>(self, kBase + 0x0u) = f12;
    field<float>(self, kBase + 0x4u) = f13;
    field<float>(self, kBase + 0x8u) = f14;
    field<float>(self, kBase + 0xcu) = f15;
    returnBranch(kAddr_Game_StoreFloatTuple_C01209, 0x0cu);
}

// orig zettai 0x0014d728, mugen-1 0x00150c50, mugen-2 0x0014df90, eigou-1 0x001524c0, eigou-2 0x00151868; cluster C01297
// Loads the indexed word using the signed LW index and 32-bit address arithmetic.
int32_t Game_GetIndexedWord_C01297(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndexOff = 0x174u, kValueOff = 0xe0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndexOff = 0x1acu, kValueOff = 0x100u;
#else
    constexpr uint32_t kIndexOff = 0x19cu, kValueOff = 0xf0u;
#endif
    const uint32_t index = static_cast<uint32_t>(field<int32_t>(self, kIndexOff));
    const uint32_t indexedBase = self.addr + (index << 2);
    const uint32_t address = indexedBase + kValueOff;
    const int32_t result = at<int32_t>(address);
    returnState(kAddr_Game_GetIndexedWord_C01297, 0x0cu,
                {{2u, result}, {3u, sign32(indexedBase)}});
    return result;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00159eb0; cluster C01388
// Stores a0 and a1 into the two absolute words used by this leaf.
void Game_StoreWords_C01388(uint32_t a0, uint32_t a1)
{
    at<uint32_t>(0x002e74d4u) = a0;
    at<uint32_t>(0x002e74d8u) = a1;
    returnState(kAddr_Game_StoreWords_C01388, 0x0cu,
                {{2u, 0x002e0000}, {3u, 0x002e0000}});
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0017c260, eigou-1 0x00180070, eigou-2 0x0017cd80; cluster C01947
// Copies the selected model float into the destination word.
void Game_CopyGlobalFloat_C01947(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSourceOff = 0x658u, kDestOff = 0x2b8u;
#else
    constexpr uint32_t kSourceOff = 0x5acu, kDestOff = 0x2a8u;
#endif
    const uint32_t object = field<uint32_t>(gptr<void>(kGlobalModel), 0u);
    const uint32_t bits = field<uint32_t>(gptr<void>(object), kSourceOff);
    field<uint32_t>(self, kDestOff) = bits;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_CopyGlobalFloat_C01947)
    {
        setLow(2u, 0x002f0000);
        setLow(3u, sign32(object));
        std::memcpy(&ctx->f[0], &bits, sizeof(bits));
        ctx->branch_pc = kAddr_Game_CopyGlobalFloat_C01947 + 0x0cu;
        ctx->in_delay_slot = false;
    }
}

// orig mugen-1 0x001814e8, eigou-1 0x001853c8, eigou-2 0x00182008; cluster C01998
// Copies the two loaded float words to their neighboring destination fields.
void Game_CopyFloatPair_C01998(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSource0 = 0xd58u, kSource1 = 0xd6cu, kDest0 = 0xd54u, kDest1 = 0xd68u;
#else
    constexpr uint32_t kSource0 = 0xc58u, kSource1 = 0xc6cu, kDest0 = 0xc54u, kDest1 = 0xc68u;
#endif
    const uint32_t f0 = field<uint32_t>(self, kSource0);
    const uint32_t f1 = field<uint32_t>(self, kSource1);
    field<uint32_t>(self, kDest0) = f0;
    field<uint32_t>(self, kDest1) = f1;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_CopyFloatPair_C01998)
    {
        std::memcpy(&ctx->f[0], &f0, sizeof(f0));
        std::memcpy(&ctx->f[1], &f1, sizeof(f1));
        ctx->branch_pc = kAddr_Game_CopyFloatPair_C01998 + 0x0cu;
        ctx->in_delay_slot = false;
    }
}

// orig mugen-1 0x00181500, eigou-1 0x001853e0, eigou-2 0x00182020; cluster C01999
// Copies the adjacent source float words into the same two destination fields.
void Game_CopyFloatPair_C01999(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSource0 = 0xd5cu, kSource1 = 0xd70u, kDest0 = 0xd54u, kDest1 = 0xd68u;
#else
    constexpr uint32_t kSource0 = 0xc5cu, kSource1 = 0xc70u, kDest0 = 0xc54u, kDest1 = 0xc68u;
#endif
    const uint32_t f0 = field<uint32_t>(self, kSource0);
    const uint32_t f1 = field<uint32_t>(self, kSource1);
    field<uint32_t>(self, kDest0) = f0;
    field<uint32_t>(self, kDest1) = f1;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_CopyFloatPair_C01999)
    {
        std::memcpy(&ctx->f[0], &f0, sizeof(f0));
        std::memcpy(&ctx->f[1], &f1, sizeof(f1));
        ctx->branch_pc = kAddr_Game_CopyFloatPair_C01999 + 0x0cu;
        ctx->in_delay_slot = false;
    }
}
#endif

// orig zettai 0x001abed8, mugen-1 0x001ba1b0, mugen-2 0x001ad978, eigou-1 0x001bfc18, eigou-2 0x001bad48; cluster C02714
// Returns one only when the loaded global word is exactly one.
uint32_t Game_IsGlobalWordOne_C02714()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobal = 0x007eb7acu;
    constexpr uint32_t kLui = 0x007f0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobal = 0x0050925cu;
    constexpr uint32_t kLui = 0x00510000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobal = 0x007ed43cu;
    constexpr uint32_t kLui = 0x007f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGlobal = 0x00517ae4u;
    constexpr uint32_t kLui = 0x00510000u;
#else
    constexpr uint32_t kGlobal = 0x0050a6dcu;
    constexpr uint32_t kLui = 0x00510000u;
#endif
    const uint32_t word = at<uint32_t>(kGlobal);
    const uint32_t result = ((word ^ 1u) < 1u) ? 1u : 0u;
    returnState(kAddr_Game_IsGlobalWordOne_C02714, 0x0cu,
                {{2u, static_cast<int64_t>(result)}, {3u, sign32(kLui)}});
    return result;
}

// orig zettai 0x001be210, mugen-1 0x001c13c0, mugen-2 0x001bfcb0, eigou-1 0x001c8638, eigou-2 0x001c1f58; cluster C02893
// Clears the disc-specific field of the object selected by the global pointer.
uint64_t Game_ClearGlobalObjectWord_C02893()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffset = 0x6f4u, kLui = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0xd84u, kLui = 0x002f0000u;
#else
    constexpr uint32_t kOffset = 0xb98u, kLui = 0x002f0000u;
#endif
    const uint32_t object = field<uint32_t>(gptr<void>(kGlobalObject), 0u);
    field<uint32_t>(gptr<void>(object), kOffset) = 0u;
    returnState(kAddr_Game_ClearGlobalObjectWord_C02893, 0x0cu,
                {{2u, 0}, {3u, sign32(object)}, {4u, sign32(kLui)}});
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c1900, eigou-1 0x001c8b78, eigou-2 0x001c2498; cluster C02919
// Clears the disc-specific object field selected by the same global pointer.
uint64_t Game_ClearGlobalObjectWord_C02919()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0xba4u, kLui = 0x002f0000u;
#else
    constexpr uint32_t kOffset = 0xa98u, kLui = 0x002f0000u;
#endif
    const uint32_t object = field<uint32_t>(gptr<void>(kGlobalObject), 0u);
    field<uint32_t>(gptr<void>(object), kOffset) = 0u;
    returnState(kAddr_Game_ClearGlobalObjectWord_C02919, 0x0cu,
                {{2u, 0}, {3u, sign32(object)}, {4u, sign32(kLui)}});
    return 0u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001fa758; cluster C03446
// Stores a1 at self + 0x70.
void Game_StoreWord70_C03446(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x70u) = value;
    returnBranch(kAddr_Game_StoreWord70_C03446, 0u);
}
#endif

// orig zettai 0x001ee2d0, mugen-1 0x00207300, mugen-2 0x001efd88, eigou-1 0x00213620, eigou-2 0x00208040; cluster C03810
// Returns the wrapped signed difference of the words at +4.
int32_t Game_SubtractWord4_C03810(gptr<void> left, gptr<void> right)
{
    const int32_t rightWord = field<int32_t>(right, 4u);
    const int32_t leftWord = field<int32_t>(left, 4u);
    const int32_t result = static_cast<int32_t>(static_cast<uint32_t>(rightWord) - static_cast<uint32_t>(leftWord));
    returnState(kAddr_Game_SubtractWord4_C03810, 0x08u,
                {{2u, result}, {3u, rightWord}});
    return result;
}

// orig zettai 0x001f0298, mugen-1 0x002096c0, mugen-2 0x001f1d50, eigou-1 0x00215ce8, eigou-2 0x0020a420; cluster C03860
// Stores a1 at self + 0x78.
void Game_StoreWord78_C03860(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x78u) = value;
    returnBranch(kAddr_Game_StoreWord78_C03860, 0u);
}

// orig zettai 0x001f02d8, mugen-1 0x00209700, mugen-2 0x001f1d90, eigou-1 0x00215d28, eigou-2 0x0020a460; cluster C03862
// Stores a1 at self + 0x88; the stock stack decrement is restored in the JR delay slot.
void Game_StoreWord88_C03862(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x88u) = value;
    returnBranch(kAddr_Game_StoreWord88_C03862, 0x08u);
}

// orig zettai 0x001f08a8, mugen-1 0x00209cd0, mugen-2 0x001f2360, eigou-1 0x002162f8, eigou-2 0x0020aa30; cluster C03878
// Copies the aligned quadword at self + 0x110 to the aligned output address.
void Game_CopyQuadword110_C03878(gptr<void> self, gptr<void> output)
{
    const uint32_t source = (self.addr + 0x110u) & ~0x0fu;
    const uint32_t destination = output.addr & ~0x0fu;
    std::array<uint32_t, 4> words{};
    for (uint32_t i = 0; i < 4u; ++i)
        words[i] = at<uint32_t>(source + i * 4u);
    for (uint32_t i = 0; i < 4u; ++i)
        at<uint32_t>(destination + i * 4u) = words[i];
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_CopyQuadword110_C03878)
    {
        const __m128i value = _mm_set_epi32(static_cast<int32_t>(words[3]), static_cast<int32_t>(words[2]),
                                             static_cast<int32_t>(words[1]), static_cast<int32_t>(words[0]));
        ctx->r[25] = value;
        setLow(4u, sign32(self.addr + 0x110u));
    }
}

// orig zettai 0x00201980, mugen-1 0x0021b068, mugen-2 0x00203428, eigou-1 0x00227d20, eigou-2 0x0021c0d8; cluster C04112
// Returns self + the disc-specific byte offset unless the signed loaded byte is zero.
gptr<void> Game_GetWord30WhenFlag_C04112(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffset = 0x30u;
#else
    constexpr uint32_t kOffset = 0x34u;
#endif
    const uint32_t address = self.addr + kOffset;
    const int32_t value = static_cast<int8_t>(at<uint8_t>(address));
    const gptr<void> result(value == 0 ? 0u : address);
    returnState(kAddr_Game_GetWord30WhenFlag_C04112, 0x08u,
                {{2u, sign32(result.addr)}, {3u, value}});
    return result;
}

GA2_END_DISC_NS
