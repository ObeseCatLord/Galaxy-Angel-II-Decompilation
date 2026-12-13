// Small common/game-state leaves translated from the t32 instruction dossiers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::store;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0021aae8, mugen-1 0x00234318, mugen-2 0x0021c598, eigou-1 0x00241018, eigou-2 0x00235388; cluster C04452
// If +0x9c is 2, tail-dispatches the +0x94 object to Common_GetWord8 (C04319); otherwise returns zero.
uint32_t Common_GetStateWord8_C04452(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Common_GetStateWord8_C04452;
    uint32_t frame = 0;
    if (direct)
    {
        frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 16u;
        ::ga2::abi::setScalarReg(ctx->r[29], static_cast<int32_t>(frame));
        ::ga2::abi::setScalarReg(ctx->r[3], 2u);
        store<uint64_t>(frame, _mm_cvtsi128_si64(ctx->r[31]));
    }
    const bool ready = field<uint32_t>(self, 0x9c) == 2u;
    if (direct)
    {
        ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame));
        ::ga2::abi::setScalarReg(ctx->r[29], static_cast<int32_t>(frame + 16u));
        ctx->branch_pc = ready ? kAddr_Common_GetWord8 : kAddr_Common_GetStateWord8_C04452 + 0x2cu;
        ctx->in_delay_slot = false;
    }
    if (!ready)
        return 0;
    const uint32_t child = field<uint32_t>(self, 0x94);
    if (direct)
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<int32_t>(child));
    return Common_GetWord8(gptr<void>(child));
}

// orig zettai 0x0021ae90, mugen-1 0x002346c0, mugen-2 0x0021c940, eigou-1 0x002413c0, eigou-2 0x00235730; cluster C04458
// Signed-negative indices fail; otherwise the unsigned index is checked against the word count at +0x40.
gptr<void> Common_GetIndexedPtrBounded_C04458(gptr<void> self, int64_t index)
{
    const bool hit = index >= 0 && static_cast<uint64_t>(index) <
                     static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(self, 0x40)));
    if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Common_GetIndexedPtrBounded_C04458)
    {
        ctx->branch_pc = kAddr_Common_GetIndexedPtrBounded_C04458 + (hit ? 0x20u : 0x18u);
        ctx->in_delay_slot = false;
    }
    return gptr<void>(hit ? field<uint32_t>(self, 0x3c) + static_cast<uint32_t>(index) : 0u);
}

// orig zettai 0x002216c0, mugen-1 0x0023b118, mugen-2 0x00223170, eigou-1 0x00247e18, eigou-2 0x0023c188; cluster C04526
// Initializes the record fields shown in the stock listing and self-links the embedded word at +0x10.
gptr<void> Common_InitLinkedRecord_C04526(gptr<void> self, uint32_t a1, uint32_t a2)
{
    const uint32_t address = self.addr;
    const uint32_t sentinel = address + 0x10u;

    // The listing first materializes v0=2 and v1=0x20, then stores in this order.
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx != nullptr && ctx->pc == kAddr_Common_InitLinkedRecord_C04526;
    if (guestEntry)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], 2u);
        ::ga2::abi::setScalarReg(ctx->r[3], 0x20u);
    }

    field<uint32_t>(self, 0x2cu) = a2;
    field<uint32_t>(self, 0x34u) = a1;
    field<uint16_t>(self, 0x08u) = 2u;
    field<uint32_t>(self, 0x0cu) = 0x20u;
    field<uint32_t>(self, 0x28u) = a1;
    field<uint32_t>(self, 0x30u) = a1;
    field<uint32_t>(self, 0x38u) = 0u;
    field<uint32_t>(self, 0x20u) = address;
    field<uint32_t>(self, 0x3cu) = 0u;
    field<uint32_t>(self, 0x40u) = 0u;
    field<uint16_t>(self, 0x0au) = 0u;

    if (guestEntry)
        ::ga2::abi::setScalarReg(
            ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sentinel))));
    field<uint32_t>(gptr<void>(sentinel), 0u) = sentinel;
    field<uint32_t>(self, 0x14u) = sentinel;
    field<uint32_t>(self, 0x18u) = 0u;
    // The final SW at +0x48 is the JR delay slot.
    field<uint32_t>(self, 0x1cu) = address;

    if (guestEntry)
    {
        ctx->branch_pc = kAddr_Common_InitLinkedRecord_C04526 + 0x44u;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return gptr<void>(sentinel);
}

// orig zettai 0x00223720, mugen-1 0x0023d178, mugen-2 0x002251d0, eigou-1 0x00249e78, eigou-2 0x0023e1e8; cluster C04566
// Follows *self to a word, sets bit 7, clears bits 10 and 11, and stores the masked word.
// Requires runtime/ga2_abi.h. The raw LW/AND/SW sequence changes a1, v1 and v0; JR $ra leaves branch_pc unchanged.
void Common_SetIndirectFlag_C04566(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != kAddr_Common_SetIndirectFlag_C04566)
        ctx = nullptr;
    const uint32_t entry = ctx ? ctx->pc : 0u;
    const auto put = [ctx](unsigned reg, uint64_t value) {
        if (ctx) ::ga2::abi::setScalarReg(ctx->r[reg], value);
    };
    const auto signWord = [](uint32_t value) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };

    // lw a1,0(a0): the pointer is sign-extended in its GPR, but addresses use its low word.
    // The system timer path passes a memory-mapped word through this pointer.
    const uint32_t target = ::ga2::load<uint32_t>(self.addr);
    put(5, signWord(target));
    if (ctx) ctx->pc = entry + 4u;

    // addiu v1,zero,-0xc01; lw v0,0(a1).
    constexpr uint32_t mask32 = 0xfffff3ffu;
    const uint64_t mask64 = signWord(mask32);
    put(3, mask64);
    if (ctx) ctx->pc = entry + 8u;
    const uint32_t oldWord = ::ga2::load<uint32_t>(target);
    const uint64_t oldV0 = signWord(oldWord);
    put(2, oldV0);
    if (ctx) ctx->pc = entry + 0x0cu;

    // ori v0,v0,0x80; and v0,v0,v1. Both operations are 64-bit GPR operations.
    const uint64_t withBit7 = oldV0 | 0x80u;
    put(2, withBit7);
    if (ctx) ctx->pc = entry + 0x10u;
    const uint64_t result = withBit7 & mask64;
    put(2, result);
    if (ctx) ctx->pc = entry + 0x14u;

    // sw v0,0(a1); only the low word is stored.
    ::ga2::store<uint32_t>(target, static_cast<uint32_t>(result));
    if (ctx)
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
}

// orig zettai 0x00223988, mugen-1 0x0023d3e0, mugen-2 0x00225438, eigou-1 0x0024a0e0, eigou-2 0x0023e450; cluster C04571
// Selects the raw mode word and IEEE single constant from the whole-register selector/enabled values.
void Common_SetGlobalFloats_C04571(uint64_t selector, uint64_t enabled)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Common_SetGlobalFloats_C04571;
    const uint32_t base = (kData_Word_2ceef0 + 0x8000u) & 0xffff0000u;
    const uint32_t modeWord = selector == 0u ? 0x3d09u : 0x3d76u;
    uint32_t floatBits;
    if (selector == 0u)
        floatBits = enabled == 0u ? 0x42470a3du : 0x42480000u;
    else
        floatBits = enabled == 0u ? 0x426f47aeu : 0x426fc28fu;

    if (ctx && ctx->pc == entry)
    {
        // The entry's BEQZ delay slot always executes LUI v1. The second
        // argument branch's delay slot stores the selected v0 word.
        ::ga2::abi::setScalarReg(ctx->r[3], base);
        ::ga2::abi::setScalarReg(ctx->r[2], modeWord);
    }
    ::ga2::at<uint32_t>(kData_Word_2ceeec) = modeWord;

    if (ctx && ctx->pc == entry)
    {
        // The four paths load these exact bits through LUI/ORI and MTC1.
        ::ga2::abi::setScalarReg(ctx->r[1], floatBits);
        ctx->f[0] = std::bit_cast<float>(floatBits);
        // Each path reaches the final LUI v0 before JR; JR's SWC1 delay
        // stores f0 to the second named data word.
        ::ga2::abi::setScalarReg(ctx->r[2], base);
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->branch_pc = entry + 0x70u;
        ctx->in_delay_slot = false;
    }
    ::ga2::at<uint32_t>(kData_Word_2ceef0) = floatBits;
}

namespace
{
    // The single-word stores use a signed offset directly from LUI.
    constexpr uint32_t layoutUpper = (kData_Obj_2cfa28 + 0x8000u) & 0xffff0000u;
    void layoutReturn(uint32_t entry, uint32_t branch, uint32_t v0, bool wroteV1 = false)
    {
        if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == entry)
        {
            ::ga2::abi::setScalarReg(ctx->r[2], v0);
            if (wroteV1)
                ::ga2::abi::setScalarReg(ctx->r[3], layoutUpper);
            ctx->branch_pc = entry + branch;
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x002446e0, mugen-1 0x0025e2e0, mugen-2 0x00246190, eigou-1 0x0026afe8, eigou-2 0x0025f350; cluster C05032
void Game_SetStaticWord19C_C05032(uint32_t value)
{
    field<uint32_t>(gptr<void>(kData_Obj_2cfa28), 0x19c) = value;
    layoutReturn(kAddr_Game_SetStaticWord19C_C05032, 4u, layoutUpper);
}

// orig zettai 0x00244718, mugen-1 0x0025e318, mugen-2 0x002461c8, eigou-1 0x0026b020, eigou-2 0x0025f388; cluster C05033
void Game_SetStaticPair1C4_C05033(uint32_t first, uint32_t second)
{
    const gptr<void> object(kData_Obj_2cfa28);
    field<uint32_t>(object, 0x1c8) = second;
    field<uint32_t>(object, 0x1c4) = first;
    layoutReturn(kAddr_Game_SetStaticPair1C4_C05033, 0xcu, kData_Obj_2cfa28);
}

// orig zettai 0x00244740, mugen-1 0x0025e340, mugen-2 0x002461f0, eigou-1 0x0026b048, eigou-2 0x0025f3b0; cluster C05034
void Game_SetStaticBounds_C05034(uint64_t lo0, uint64_t hi0, uint64_t lo1, uint64_t hi1)
{
    const gptr<void> object(kData_Obj_2cfa28);
    if (lo1 < lo0)
    {
        field<uint32_t>(object, 0x1d0) = static_cast<uint32_t>(lo1);
        field<uint32_t>(object, 0x1cc) = static_cast<uint32_t>(lo0);
    }
    else
    {
        field<uint32_t>(object, 0x1d0) = static_cast<uint32_t>(lo0);
        field<uint32_t>(object, 0x1cc) = static_cast<uint32_t>(lo1);
    }
    if (hi1 < hi0)
    {
        field<uint32_t>(object, 0x1d8) = static_cast<uint32_t>(hi1);
        field<uint32_t>(object, 0x1d4) = static_cast<uint32_t>(hi0);
    }
    else
    {
        field<uint32_t>(object, 0x1d8) = static_cast<uint32_t>(hi0);
        field<uint32_t>(object, 0x1d4) = static_cast<uint32_t>(hi1);
    }
    layoutReturn(kAddr_Game_SetStaticBounds_C05034, hi1 < hi0 ? 0x3cu : 0x4cu, kData_Obj_2cfa28, true);
}

// orig zettai 0x002448a8, mugen-1 0x0025e4a8, mugen-2 0x00246358, eigou-1 0x0026b1b0, eigou-2 0x0025f518; cluster C05040
void Game_SetStaticPair1A0_C05040(uint32_t first, uint32_t second)
{
    const gptr<void> object(kData_Obj_2cfa28);
    field<uint32_t>(object, 0x1a4) = second;
    field<uint32_t>(object, 0x1a0) = first;
    layoutReturn(kAddr_Game_SetStaticPair1A0_C05040, 0xcu, kData_Obj_2cfa28);
}

// orig zettai 0x002448d8, mugen-1 0x0025e4d8, mugen-2 0x00246388, eigou-1 0x0026b1e0, eigou-2 0x0025f548; cluster C05042
void Game_SetStaticPositive_C05042(int64_t value)
{
    if (value > 0)
        field<uint32_t>(gptr<void>(kData_Obj_2cfa28), GA2_DISC_IS(EIGOU_1) ? 0x64 : 0x60) = static_cast<uint32_t>(value);
    layoutReturn(kAddr_Game_SetStaticPositive_C05042, 0u, layoutUpper);
}

// orig zettai 0x00246c20, mugen-1 0x00260820, mugen-2 0x002486d0, eigou-1 0x0026d560, eigou-2 0x00261890; cluster C05091
void Game_InitProductRecord_C05091(gptr<void> self, int32_t a1, int32_t a2)
{
    const int64_t product = static_cast<int64_t>(a1) * static_cast<int64_t>(a2);
    const uint32_t low = static_cast<uint32_t>(product);
    field<uint32_t>(self, 8u) = 0u;
    field<uint32_t>(self, 4u) = 0u;
    field<uint32_t>(self, 0xcu) = low;

    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_InitProductRecord_C05091)
    {
        const auto signedWord = [](uint32_t value) -> uint64_t
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        const uint32_t high = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
        ::ga2::abi::setScalarReg(ctx->r[5], signedWord(low));
        ctx->lo = signedWord(low);
        ctx->hi = signedWord(high);
        ctx->branch_pc = kAddr_Game_InitProductRecord_C05091 + 0xcu;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
}

// orig zettai 0x00270a00, mugen-1 0x0028c600, mugen-2 0x002724c0, eigou-1 0x00299380, eigou-2 0x0028d680; cluster C05829
// Initializes the per-disc static record in stock store order and returns its base.
gptr<void> Game_InitStaticRecord_C05829(uint32_t value)
{
    const gptr<void> self(kData_Obj_8304c0);
    const uint32_t link = self.addr + 0x10u;

    ::ga2::at<uint32_t>(self.addr) = value;        // sw a0, global base
    ::ga2::field<uint32_t>(self, 0x08u) = link;   // sw a0, 8(v1)
    ::ga2::field<uint32_t>(self, 0x04u) = 0u;     // sw zero, 4(v1)
    ::ga2::field<uint32_t>(self, 0x0cu) = link;   // jr delay-slot store

    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_InitStaticRecord_C05829)
    {
        const auto signedWord = [](uint32_t word) -> uint64_t {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
        };
        // Stock writes these volatile registers; SET_GPR_S32 sign-extends each word.
        ::ga2::abi::setScalarReg(ctx->r[2], signedWord(self.addr));
        ::ga2::abi::setScalarReg(ctx->r[3], signedWord(self.addr));
        ::ga2::abi::setScalarReg(ctx->r[4], signedWord(link));
        ctx->branch_pc = kAddr_Game_InitStaticRecord_C05829 + 0x1cu;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return self;
}

GA2_END_DISC_NS
