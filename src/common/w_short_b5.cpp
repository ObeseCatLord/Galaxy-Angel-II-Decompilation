// Short common and Axl leaves whose supplied listings contain no calls or waits.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t lowReg(const R5900Context *ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[index]));
    }

    void setReg(R5900Context *ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[index], value);
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void returnAt(uint32_t entry, uint32_t jrOffset)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = static_cast<uint32_t>(lowReg(ctx, 31u));
            ctx->in_delay_slot = false;
        }
    }

    void returnWithPriorBranch(uint32_t entry, uint32_t branchOffset)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            // JR has no in-function delay instruction; preserve the prior branch PC.
            ctx->branch_pc = entry + branchOffset;
            ctx->pc = static_cast<uint32_t>(lowReg(ctx, 31u));
            ctx->in_delay_slot = false;
        }
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCacheControlBase = 0x004e90e8u;
    constexpr uint32_t kDisplayVtable = 0x002d3ec0u;
    constexpr uint32_t kAxlModeBase = 0x007f8d20u;
    constexpr uint32_t kAxlMatrixBase = 0x007f9640u;
    constexpr uint32_t kAxlRecordBase = 0x007f8e40u;
    constexpr uint32_t kAxlFloatBase = 0x007fbaf0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCacheControlBase = 0x00506c68u;
    constexpr uint32_t kDisplayVtable = 0x002f04c0u;
    constexpr uint32_t kAxlModeBase = 0x00516860u;
    constexpr uint32_t kAxlMatrixBase = 0x00517180u;
    constexpr uint32_t kAxlRecordBase = 0x00516980u;
    constexpr uint32_t kAxlFloatBase = 0x00519630u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCacheControlBase = 0x004ead68u;
    constexpr uint32_t kDisplayVtable = 0x002d59c0u;
    constexpr uint32_t kAxlModeBase = 0x007fa9a0u;
    constexpr uint32_t kAxlMatrixBase = 0x007fb2c0u;
    constexpr uint32_t kAxlRecordBase = 0x007faac0u;
    constexpr uint32_t kAxlFloatBase = 0x007fd770u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCacheControlBase = 0x005154e8u;
    constexpr uint32_t kDisplayVtable = 0x002fe5c0u;
    constexpr uint32_t kAxlModeBase = 0x005250e0u;
    constexpr uint32_t kAxlMatrixBase = 0x00525a00u;
    constexpr uint32_t kAxlRecordBase = 0x00525200u;
#else
    constexpr uint32_t kCacheControlBase = 0x005080e8u;
    constexpr uint32_t kDisplayVtable = 0x002f1580u;
    constexpr uint32_t kAxlModeBase = 0x00517ce0u;
    constexpr uint32_t kAxlMatrixBase = 0x00518600u;
    constexpr uint32_t kAxlRecordBase = 0x00517e00u;
    constexpr uint32_t kAxlFloatBase = 0x0051aab0u;
#endif
} // namespace

// orig zettai 0x0010d0d8, mugen-1 0x0010d140, mugen-2 0x0010d158, eigou-1 0x0010d140, eigou-2 0x0010d140; cluster C00207
// Clears the three consecutive words at the disc-specific cache-control global.
void Unknown_C00207()
{
    ::ga2::store<uint32_t>(kCacheControlBase + 8u, 0u);
    ::ga2::store<uint32_t>(kCacheControlBase, 0u);
    ::ga2::store<uint32_t>(kCacheControlBase + 4u, 0u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00207)
        setReg(ctx, 2u, signWord(kCacheControlBase));
    returnAt(kAddr_Unknown_C00207, 0x10u);
}

// orig zettai 0x001174f8, mugen-1 0x001175d0, mugen-2 0x00117578, eigou-1 0x001175d0, eigou-2 0x001175d0; cluster C00412
// Initializes the listed nine words, including the per-disc CDisplaylistObj vtable address.
void Unknown_C00412(::ga2::gptr<void> self)
{
    const uint32_t object = self.addr;
    ::ga2::store<uint32_t>(object, 1u);
    const uint32_t v1 = object + 4u;
    ::ga2::store<uint32_t>(v1 + 4u, 0u);
    ::ga2::store<uint32_t>(v1, 0u);
    ::ga2::store<uint32_t>(object + 0x0cu, 0u);
    ::ga2::store<uint32_t>(object + 0x1cu, kDisplayVtable);
    ::ga2::store<uint32_t>(object + 0x20u, 0u);
    ::ga2::store<uint32_t>(object + 0x10u, 0u);
    ::ga2::store<uint32_t>(object + 0x14u, 0u);
    ::ga2::store<uint32_t>(object + 0x18u, 0u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00412)
    {
        setReg(ctx, 2u, signWord(kDisplayVtable));
        setReg(ctx, 3u, signWord(v1));
    }
    returnAt(kAddr_Unknown_C00412, 0x30u);
}

// orig eigou-1 0x0011aef0; cluster C00503
// Loads the indexed word from the pointed-to record array; the index multiplication is 32-bit SLL.
#if GA2_DISC_IS(EIGOU_1)
uint32_t Unknown_C00503(::ga2::gptr<void> self, int32_t index)
{
    const uint32_t first = ::ga2::load<uint32_t>(self.addr);
    const uint32_t entries = ::ga2::load<uint32_t>(first + 8u);
    const uint32_t offset = static_cast<uint32_t>(index) << 2;
    const uint32_t selected = static_cast<uint32_t>(offset + entries);
    const uint32_t result = ::ga2::load<uint32_t>(selected + 4u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00503)
    {
        setReg(ctx, 2u, signWord(result));
        setReg(ctx, 3u, signWord(entries));
        setReg(ctx, 5u, signWord(selected));
    }
    returnAt(kAddr_Unknown_C00503, 0x10u);
    return result;
}
#endif

// orig zettai 0x00121ec0, mugen-1 0x001220d8, mugen-2 0x00121f40, eigou-1 0x001220d8, eigou-2 0x001220d8; cluster C00592
// For kind 4, sets or clears bit 0x1000 in state+0x10 and returns one; other paths return zero.
uint32_t Unknown_C00592(uint64_t unusedA0, uint64_t state, uint64_t enabled)
{
    (void)unusedA0;
    uint32_t result = 0u;
    uint32_t clearMask = 0u;
    uint32_t clearPath = 0u;
    if (state != 0u && ::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 8u) == 4u)
    {
        const uint32_t flags = ::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 0x10u);
        if (enabled != 0u)
            ::ga2::store<uint32_t>(static_cast<uint32_t>(state) + 0x10u, flags | 0x1000u);
        else
        {
            clearMask = 0xffffefffu;
            clearPath = 1u;
            ::ga2::store<uint32_t>(static_cast<uint32_t>(state) + 0x10u, flags & clearMask);
        }
        result = 1u;
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00592)
    {
        setReg(ctx, 2u, result);
        if (clearPath != 0u)
            setReg(ctx, 3u, signWord(clearMask));
    }
    returnAt(kAddr_Unknown_C00592, result != 0u ? 0x3cu : 0x18u);
    return result;
}

// orig zettai 0x00121f08, mugen-1 0x00122120, mugen-2 0x00121f88, eigou-1 0x00122120, eigou-2 0x00122120; cluster C00593
// Tests bit 0x1000 only for a non-null kind-4 state object.
uint32_t Unknown_C00593(uint64_t unusedA0, uint64_t state)
{
    (void)unusedA0;
    uint32_t result = 0u;
    uint32_t kindMatches = 0u;
    if (state != 0u && ::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 8u) == 4u)
    {
        kindMatches = 1u;
        result = static_cast<uint32_t>((::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 0x10u) & 0x1000u) != 0u);
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00593)
        setReg(ctx, 2u, result);
    returnAt(kAddr_Unknown_C00593, kindMatches != 0u ? 0x24u : 0x18u);
    return result;
}

// orig zettai 0x00121fa8, mugen-1 0x001221c0, mugen-2 0x00122028, eigou-1 0x001221c0, eigou-2 0x001221c0; cluster C00595
// Clears bit 0x100 from a non-null kind-4 state object and returns one; otherwise returns zero.
uint32_t Unknown_C00595(uint64_t unusedA0, uint64_t state)
{
    (void)unusedA0;
    uint32_t result = 0u;
    uint32_t flags = 0u;
    uint32_t kindMatches = 0u;
    if (state != 0u && ::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 8u) == 4u)
    {
        kindMatches = 1u;
        flags = ::ga2::load<uint32_t>(static_cast<uint32_t>(state) + 0x10u) & 0xfffffeffu;
        ::ga2::store<uint32_t>(static_cast<uint32_t>(state) + 0x10u, flags);
        result = 1u;
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C00595)
    {
        setReg(ctx, 2u, result);
        if (kindMatches != 0u)
        {
            setReg(ctx, 4u, static_cast<uint64_t>(static_cast<int64_t>(-0x101)));
            setReg(ctx, 3u, signWord(flags));
        }
    }
    returnAt(kAddr_Unknown_C00595, kindMatches != 0u ? 0x2cu : 0x18u);
    return result;
}

// orig zettai 0x00225030, mugen-1 0x0023ea88, mugen-2 0x00226ae0, eigou-1 0x0024b788, eigou-2 0x0023faf8; cluster C04607
// Returns the previous bit 2 of the Axl state word and sets or clears that bit according to the full-width argument.
uint32_t Unknown_C04607(uint64_t enabled)
{
    const uint32_t oldWord = ::ga2::load<uint32_t>(kAxlModeBase);
    const uint32_t oldBit = oldWord & 4u;
    const uint32_t newWord = enabled != 0u ? oldWord | 4u : oldWord & 0xfffffffbu;
    ::ga2::store<uint32_t>(kAxlModeBase, newWord);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04607)
    {
        setReg(ctx, 2u, oldBit);
        setReg(ctx, 3u, signWord(newWord));
        setReg(ctx, 5u, signWord(oldWord));
        setReg(ctx, 6u, signWord(kAxlModeBase));
    }
    returnAt(kAddr_Unknown_C04607, enabled != 0u ? 0x18u : 0x28u);
    return oldBit;
}

// orig zettai 0x00226a70, mugen-1 0x002404c8, mugen-2 0x00228520, eigou-1 0x0024d1c8, eigou-2 0x00241538; cluster C04634
// Copies the first doubleword of one of two 80-byte records; invalid unsigned indices leave out untouched.
uint32_t Unknown_C04634(uint64_t index, ::ga2::gptr<void> out)
{
    const uint32_t shifted2 = static_cast<uint32_t>(index) << 2;
    const uint32_t times5 = static_cast<uint32_t>(shifted2 + static_cast<uint32_t>(index));
    const uint32_t offset = times5 << 4;
    const uint32_t valid = static_cast<uint32_t>(index < 2u);
    uint32_t result = 0u;
    uint32_t source = 0u;
    uint64_t copied = 0u;
    if (valid != 0u)
    {
        source = static_cast<uint32_t>(kAxlRecordBase + offset);
        result = 1u;
        copied = ::ga2::load<uint64_t>(source);
        ::ga2::store<uint64_t>(out.addr, copied);
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04634)
    {
        setReg(ctx, 2u, result);
        setReg(ctx, 3u, valid != 0u ? copied : signWord(offset));
        setReg(ctx, 5u, valid);
        setReg(ctx, 6u, static_cast<uint64_t>(out.addr));
        if (valid != 0u)
            setReg(ctx, 4u, signWord(source));
    }
    returnWithPriorBranch(kAddr_Unknown_C04634, 0x14u);
    return result;
}

// orig zettai 0x00228870, mugen-1 0x002422c8, mugen-2 0x0022a320, eigou-1 0x0024efc8, eigou-2 0x00243338; cluster C04654
// Selects the state-indexed word from the Axl matrix table.
uint32_t Unknown_C04654()
{
    const uint32_t table = kAxlMatrixBase + 0x50u;
    const uint32_t flags = ::ga2::load<uint32_t>(table);
    const uint32_t index = (flags & 0x10u) != 0u ? 1u : ::ga2::load<uint32_t>(kAxlMatrixBase + 0x88u);
    const uint32_t slot = static_cast<uint32_t>(table + (index << 2));
    const uint32_t result = ::ga2::load<uint32_t>(slot + 0x20u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04654)
    {
        setReg(ctx, 2u, signWord(result));
        setReg(ctx, 3u, signWord(slot));
        setReg(ctx, 4u, signWord(kAxlMatrixBase));
        setReg(ctx, 5u, signWord(table));
    }
    returnAt(kAddr_Unknown_C04654, 0x28u);
    return result;
}

// orig zettai 0x002288a0, mugen-1 0x002422f8, mugen-2 0x0022a350, eigou-1 0x0024eff8, eigou-2 0x00243368; cluster C04655
// Selects the first or second Axl matrix-table word according to its flag and count.
uint32_t Unknown_C04655()
{
    const uint32_t table = kAxlMatrixBase + 0x50u;
    const uint32_t flags = ::ga2::load<uint32_t>(table);
    uint32_t index = 0u;
    if ((flags & 0x10u) == 0u)
        index = ::ga2::load<uint32_t>(kAxlMatrixBase + 0x88u) == 0u ? 1u : 0u;
    const uint32_t slot = static_cast<uint32_t>(table + (index << 2));
    const uint32_t result = ::ga2::load<uint32_t>(slot + 0x20u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04655)
    {
        setReg(ctx, 2u, signWord(result));
        setReg(ctx, 3u, signWord(slot));
        setReg(ctx, 4u, signWord(kAxlMatrixBase));
        setReg(ctx, 5u, signWord(table));
    }
    returnAt(kAddr_Unknown_C04655, 0x2cu);
    return result;
}

// orig zettai 0x0023a040, mugen-1 0x00253ac0, mugen-2 0x0023baf0, eigou-1 0x002607c0, eigou-2 0x00254b30; cluster C04866
// Copies the word at child+8 into self+8 only when both pointer words are nonzero.
uint32_t Unknown_C04866(::ga2::gptr<void> self)
{
    const uint32_t first = ::ga2::load<uint32_t>(self.addr + 0x0cu);
    const uint32_t child = first != 0u ? ::ga2::load<uint32_t>(self.addr + 0x1cu) : 0u;
    uint32_t result = 0u;
    uint32_t copied = 0u;
    if (first != 0u && child != 0u)
    {
        copied = ::ga2::load<uint32_t>(child + 8u);
        ::ga2::store<uint32_t>(self.addr + 8u, copied);
        result = 1u;
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04866)
    {
        setReg(ctx, 2u, result);
        if (result != 0u)
            setReg(ctx, 3u, signWord(copied));
    }
    returnAt(kAddr_Unknown_C04866, result != 0u ? 0x20u : 0x28u);
    return result;
}

// orig zettai 0x0023c910, mugen-1 0x00256390, mugen-2 0x0023e3c0, eigou-1 0x00263090, eigou-2 0x00257400; cluster C04901
// Loads a halfword at self + the signed word displacement at self+4.
uint32_t Unknown_C04901(::ga2::gptr<void> self)
{
    const int32_t displacement = ::ga2::load<int32_t>(self.addr + 4u);
    const uint32_t address = static_cast<uint32_t>(self.addr + static_cast<uint32_t>(displacement));
    const uint32_t result = ::ga2::load<uint16_t>(address + 0x20u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C04901)
    {
        setReg(ctx, 2u, result);
        setReg(ctx, 4u, signWord(address));
    }
    returnAt(kAddr_Unknown_C04901, 8u);
    return result;
}

// orig zettai 0x00231848, mugen-1 0x0024b2a8, mugen-2 0x002332f8, eigou-2 0x0024c318; cluster C07250
// Stores f12-f14 to the disc-specific Axl matrix words and clears the following word in the JR delay slot.
#if !GA2_DISC_IS(EIGOU_1)
void Unknown_C07250(float x, float y, float z)
{
    ::ga2::store<float>(kAxlFloatBase + 0x1d40u, x);
    ::ga2::store<float>(kAxlFloatBase + 0x1d44u, y);
    ::ga2::store<float>(kAxlFloatBase + 0x1d48u, z);
    ::ga2::store<uint32_t>(kAxlFloatBase + 0x1d4cu, 0u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_C07250)
        setReg(ctx, 2u, signWord(kAxlFloatBase));
    returnAt(kAddr_Unknown_C07250, 0x14u);
}
#endif

GA2_END_DISC_NS
