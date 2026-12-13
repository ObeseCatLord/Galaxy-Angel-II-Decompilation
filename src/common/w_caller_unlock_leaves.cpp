// Small object, animation and list helpers whose stock callers depend on their guest register effects.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    R5900Context *guestEntry(uint32_t pc)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == pc ? ctx : nullptr;
    }

    uint64_t signWord(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    void setLow(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void guestReturn(R5900Context &ctx, uint32_t branchPc)
    {
        ctx.branch_pc = branchPc;
        ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
        ctx.in_delay_slot = false;
    }
}

// orig zettai 0x0011ac70, mugen-1 0x0011ae88, mugen-2 0x0011acf0, eigou-1 0x0011ae88, eigou-2 0x0011ae88; cluster C00499
// Clears the pointed-to state unless it is 2. The branch-likely annuls the store on equality.
void Common_ClearNonTwoState_C00499(gptr<void> slot)
{
    const uint32_t object = load<uint32_t>(slot.addr);
    const uint32_t state = load<uint32_t>(object + 0xcu);
    if (state != 2u)
        store<uint32_t>(object + 0xcu, 0u);
    if (auto *ctx = guestEntry(kAddr_Common_ClearNonTwoState_C00499))
    {
        setLow(*ctx, 4, signWord(object));
        setLow(*ctx, 3, 2u);
        setLow(*ctx, 2, signWord(state));
        // The branch-likely annuls its delay slot when the state is 2, and the final JR has a NOP.
        guestReturn(*ctx, state == 2u ? ctx->branch_pc : kAddr_Common_ClearNonTwoState_C00499 + 0xcu);
    }
}

// orig zettai 0x0012f3f0, mugen-1 0x0012fc68, mugen-2 0x0012fab0, eigou-1 0x0012fdc8, eigou-2 0x0012fc68; cluster C00827
// Returns one for a null child or type 5 with bit 8 clear, and zero for the other child states.
uint32_t Common_CheckOptionalTypeFive_C00827(gptr<void> slot)
{
    const uint32_t object = load<uint32_t>(slot.addr);
    uint32_t result = 1u;
    if (object != 0u)
        result = load<uint32_t>(object + 8u) == 5u && (load<uint32_t>(object) & 0x100u) == 0u;
    if (auto *ctx = guestEntry(kAddr_Common_CheckOptionalTypeFive_C00827))
    {
        setLow(*ctx, 4, signWord(object));
        setLow(*ctx, 2, result);
        if (object != 0u)
            setLow(*ctx, 3, result);
        guestReturn(*ctx, kAddr_Common_CheckOptionalTypeFive_C00827 + (object == 0u ? 0x38u : 0x30u));
    }
    return result;
}

// orig zettai 0x00157d88, mugen-1 0x0015e148, mugen-2 0x00159820, eigou-1 0x001601a8, eigou-2 0x0015eb78; cluster C01497
// Returns the selected word in the array at +0x54, or -1 for a negative index.
int32_t Game_GetSelectedWord54_C01497(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndex = 0xa4u;
#else
    constexpr uint32_t kIndex = 0x194u;
#endif
    const int32_t index = load<int32_t>(self.addr + kIndex);
    const uint32_t displacement = static_cast<uint32_t>(index) << 2;
    const uint32_t selected = self.addr + displacement;
    const int32_t result = index < 0 ? -1 : load<int32_t>(selected + 0x54u);
    if (auto *ctx = guestEntry(kAddr_Game_GetSelectedWord54_C01497))
    {
        setLow(*ctx, 2, static_cast<uint64_t>(static_cast<int64_t>(result)));
        setLow(*ctx, 3, index < 0 ? static_cast<uint64_t>(static_cast<int64_t>(index)) : signWord(selected));
        setLow(*ctx, 5, signWord(displacement));
        guestReturn(*ctx, kAddr_Game_GetSelectedWord54_C01497 + 8u);
    }
    return result;
}

// orig zettai 0x001741b0, mugen-1 0x0017ed10, mugen-2 0x00175c50, eigou-1 0x00182ba0, eigou-2 0x0017f830; cluster C01969
// Stores a0 or a1, depending on the disc, to the absolute word in the JR delay slot.
void Game_StoreGlobalWord_C01969(uint32_t a0, uint32_t a1)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kLui = 0x002d0000u, kWord = 0x002ccfccu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kLui = 0x002f0000u, kWord = 0x002e9554u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLui = 0x002d0000u, kWord = 0x002ceaecu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLui = 0x002f0000u, kWord = 0x002f7604u;
#else
    constexpr uint32_t kLui = 0x002f0000u, kWord = 0x002ea604u;
#endif
    constexpr bool kUseA1 = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
    store<uint32_t>(kWord, kUseA1 ? a1 : a0);
    if (auto *ctx = guestEntry(kAddr_Game_StoreGlobalWord_C01969))
    {
        setLow(*ctx, 2, signWord(kLui));
        guestReturn(*ctx, kAddr_Game_StoreGlobalWord_C01969 + 4u);
    }
}

// orig zettai 0x00189348, mugen-1 0x00196978, mugen-2 0x0018ade8, eigou-1 0x0019c028, eigou-2 0x001974d8; cluster C02281
// Writes the value at +0x90, sets +0x98 to one, and clears +0x94 in the return delay slot.
void Game_SetFloat90Start_C02281(gptr<void> self, float t)
{
    store<uint32_t>(self.addr + 0x90u, std::bit_cast<uint32_t>(t));
    store<uint32_t>(self.addr + 0x98u, 1u);
    store<uint32_t>(self.addr + 0x94u, 0u);
    if (auto *ctx = guestEntry(kAddr_Game_SetFloat90Start_C02281))
    {
        setLow(*ctx, 4, signWord(self.addr + 0x60u));
        setLow(*ctx, 2, 1u);
        guestReturn(*ctx, kAddr_Game_SetFloat90Start_C02281 + 0x10u);
    }
}

// orig zettai 0x00189360, mugen-1 0x00196990, mugen-2 0x0018ae00, eigou-1 0x0019c040, eigou-2 0x001974f0; cluster C02282
// Writes the value at +0x90 and +0x94 and clears +0x98.
void Game_SetFloat90And94_C02282(gptr<void> self, float t)
{
    const uint32_t bits = std::bit_cast<uint32_t>(t);
    store<uint32_t>(self.addr + 0x90u, bits);
    store<uint32_t>(self.addr + 0x98u, 0u);
    store<uint32_t>(self.addr + 0x94u, bits);
    if (auto *ctx = guestEntry(kAddr_Game_SetFloat90And94_C02282))
    {
        setLow(*ctx, 4, signWord(self.addr + 0x60u));
        guestReturn(*ctx, kAddr_Game_SetFloat90And94_C02282 + 0xcu);
    }
}

// orig zettai 0x001d1f88, mugen-1 0x001ea110, mugen-2 0x001d3a28, eigou-1 0x001f40c8, eigou-2 0x001eacf0; cluster C03319
// Sets or clears bit 2 of the first word using the full a1 register.
void Game_SetObjectWordBit2_C03319(gptr<void> self, uint64_t enabled)
{
    const uint32_t word = load<uint32_t>(self.addr);
    const uint32_t result = enabled != 0u ? word | 4u : word & ~4u;
    store<uint32_t>(self.addr, result);
    if (auto *ctx = guestEntry(kAddr_Game_SetObjectWordBit2_C03319))
    {
        setLow(*ctx, 2, signWord(result));
        if (enabled == 0u)
            setLow(*ctx, 3, signWord(0xfffffffbu));
        guestReturn(*ctx, kAddr_Game_SetObjectWordBit2_C03319 + (enabled != 0u ? 0xcu : 0x20u));
    }
}

// orig zettai 0x00279ba0, mugen-1 0x002957a0, mugen-2 0x0027b660, eigou-1 0x002a2520, eigou-2 0x00296820; cluster C05999
// Unlinks an entry, updates the head when needed, and returns the next entry.
gptr<void> Sce_UnlinkNodeAndClearPrev_C05999(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHead = 0x002d3588u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHead = 0x002efb88u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHead = 0x002d5088u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHead = 0x002fdc88u;
#else
    constexpr uint32_t kHead = 0x002f0c48u;
#endif
    const uint32_t prev = load<uint32_t>(self.addr + 4u);
    const uint32_t next = load<uint32_t>(self.addr);
    store<uint32_t>(prev != 0u ? prev : kHead, next);
    if (next != 0u)
    {
        // Reload prev after the first write, because the outgoing link can alias this word.
        const uint32_t currentPrev = load<uint32_t>(self.addr + 4u);
        store<uint32_t>(next + 4u, currentPrev);
    }
    store<uint32_t>(self.addr + 4u, 0u);
    if (auto *ctx = guestEntry(kAddr_Sce_UnlinkNodeAndClearPrev_C05999))
    {
        setLow(*ctx, 2, signWord(next));
        setLow(*ctx, 3, signWord(next));
        guestReturn(*ctx, kAddr_Sce_UnlinkNodeAndClearPrev_C05999 + 0x30u);
    }
    return gptr<void>(next);
}

// orig zettai 0x0017c968, mugen-1 0x00187698, mugen-2 0x0017e408, eigou-1 0x0018b5e0, eigou-2 0x001881b8; cluster C02105
// This entry returns immediately. The next function in the generated fragment has a separate entry PC.
void Game_NoOp_C02105()
{
}

// orig zettai 0x001cbd80, mugen-1 0x001e3888, mugen-2 0x001cd820, eigou-1 0x001ed7c8, eigou-2 0x001e4468; cluster C03226
// Clears +0xc, +4 and +8 in that order while the stock frame is active.
void Game_ClearWordsC4And8_C03226(gptr<void> self)
{
    auto *const ctx = guestEntry(kAddr_Game_ClearWordsC4And8_C03226);
    uint32_t frame = 0;
    if (ctx)
    {
        frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 0x10u;
        setLow(*ctx, 29, signWord(frame));
    }
    store<uint32_t>(self.addr + 0xcu, 0u);
    store<uint32_t>(self.addr + 4u, 0u);
    store<uint32_t>(self.addr + 8u, 0u);
    if (ctx)
    {
        setLow(*ctx, 29, signWord(frame + 0x10u));
        guestReturn(*ctx, kAddr_Game_ClearWordsC4And8_C03226 + 0x10u);
    }
}

// orig zettai 0x001cc6d0, mugen-1 0x001e41d8, mugen-2 0x001ce170, eigou-1 0x001ee118, eigou-2 0x001e4db8; cluster C03252
// Scales the index in 32 bits, forms the element pointer, and reads the word in the return delay slot.
uint32_t Game_GetIndexedWord_C03252(gptr<void> self, int32_t index)
{
    const uint32_t displacement = static_cast<uint32_t>(index) << 2;
    const uint32_t element = self.addr + displacement;
    const uint32_t result = load<uint32_t>(element);
    if (auto *ctx = guestEntry(kAddr_Game_GetIndexedWord_C03252))
    {
        setLow(*ctx, 5, signWord(displacement));
        setLow(*ctx, 4, signWord(element));
        setLow(*ctx, 2, signWord(result));
        guestReturn(*ctx, kAddr_Game_GetIndexedWord_C03252 + 8u);
    }
    return result;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x002410e0, mugen-2 0x00242b90; cluster C07263
// Returns one in the return delay slot.
int32_t Axl_ReturnOne_C07263()
{
    if (auto *ctx = guestEntry(kAddr_Axl_ReturnOne_C07263))
    {
        setLow(*ctx, 2, 1u);
        guestReturn(*ctx, kAddr_Axl_ReturnOne_C07263);
    }
    return 1;
}
#endif

GA2_END_DISC_NS
