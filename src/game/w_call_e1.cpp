// Tail-call wrappers whose callees are already native on the supported discs.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setReg(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    // The wrappers all finish with J + ADDIU sp,sp,0x10.  Save/reload RA and
    // apply the delay slot before entering the direct native target; this is a
    // jump, so it has no JAL dispatch checkpoint or new return address.
    uint32_t tailChild(uint32_t entry, uint32_t target, gptr<void> self, uint32_t offset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            const uint32_t sp = static_cast<uint32_t>(reg64(ctx, 29u));
            const uint64_t ra = reg64(ctx, 31u);
            const uint32_t frameSp = sp - 0x10u;
            setReg(ctx, 29u, sign32(frameSp));
            ::ga2::store<uint64_t>(frameSp, ra);
            const uint32_t child = field<uint32_t>(self, offset);
            setReg(ctx, 4u, sign32(child)); // lw a0,offset(a0)
            setReg(ctx, 31u, ::ga2::load<uint64_t>(frameSp)); // ld ra,0(sp)
            setReg(ctx, 29u, sign32(frameSp + 0x10u)); // J delay slot
            // The J is at +0x10; the stack restore is its delay instruction.
            ctx->branch_pc = entry + 0x10u;
            ctx->in_delay_slot = false;
            ctx->pc = target;
            return child;
        }
        return field<uint32_t>(self, offset);
    }

    void finishSimpleTarget(R5900Context *ctx, uint32_t target, uint32_t branchOffset, uint32_t result)
    {
        if (!ctx)
            return;
        setReg(ctx, 2u, sign32(result));
        ctx->branch_pc = target + branchOffset;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(reg64(ctx, 31u));
    }
}

// orig zettai 0x00153cc8, mugen-1 0x00157c48, mugen-2 0x001545c0, eigou-1 0x00159bf8, eigou-2 0x00158ab8; cluster C01377
// Tail-jumps through the selected record and mirrors C01538/C00601's caller-visible register effects.
uint32_t Game_CallSelectedRecordVisibility_C01377(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t childOffset = 0x1b0u, indexOffset = 0x254u, tableOffset = 0x158u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t childOffset = 0x1e8u, indexOffset = 0x1f4u, tableOffset = 0x128u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t childOffset = 0x1e4u, indexOffset = 0x1f4u, tableOffset = 0x128u;
#else
    constexpr uint32_t childOffset = 0x148u, indexOffset = 0x1f0u, tableOffset = 0x124u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Game_CallSelectedRecordVisibility_C01377;
    const uint32_t child = tailChild(kAddr_Game_CallSelectedRecordVisibility_C01377,
                                     kAddr_Game_TestVisibleOfSelectedRecord, self, childOffset);
    const uint32_t result = Game_TestVisibleOfSelectedRecord(gptr<void>(child));
    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t entrySp = static_cast<uint32_t>(reg64(ctx, 29u));
        const uint64_t ra = reg64(ctx, 31u);
        const uint32_t frameSp = entrySp - 0x10u;
        setReg(ctx, 29u, sign32(frameSp));
        ::ga2::store<uint64_t>(frameSp, ra);
        const uint64_t liveSelf = reg64(ctx, 4u);
        setReg(ctx, 6u, liveSelf); // C01538: daddu a2,a0,zero
        const uint32_t index = field<uint32_t>(gptr<void>(child), indexOffset);
        const uint32_t indexAddress = child + (index << 2u);
        const uint32_t record = field<uint32_t>(gptr<void>(indexAddress), tableOffset);
        const uint32_t register3 = indexAddress;
        const uint32_t manager = record == 0u ? 0u : field<uint32_t>(gptr<void>(child), 0x48u);

        setReg(ctx, 31u, ::ga2::load<uint64_t>(frameSp)); // C01538 epilogue restores RA.
        setReg(ctx, 29u, sign32(entrySp));
        setReg(ctx, 3u, sign32(record == 0u ? register3 : 0x20000000u));
        // The empty path leaves the loaded null record in a0; the nonempty
        // path replaces a0 with self+0x48 before tail-jumping.
        setReg(ctx, 4u, sign32(record == 0u ? 0u : manager));
        setReg(ctx, 5u, sign32(record));
        setReg(ctx, 6u, liveSelf);
        setReg(ctx, 2u, sign32(result));
        // Empty slots return through C01538's JR at +0x3c. For a nonempty
        // record, C00601 executes its entry BEQ (taken or not), which replaces
        // the caller J's branch_pc; its later JR has no delay slot.
        ctx->branch_pc = record == 0u ? kAddr_Game_TestVisibleOfSelectedRecord + 0x3cu
                                      : kAddr_Cg_TestVisible;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(reg64(ctx, 31u));
    }
    return result;
}

// orig zettai 0x001fc4e8, mugen-1 0x00215a98, mugen-2 0x001fdf90, eigou-1 0x00222410, eigou-2 0x002167f8; cluster C04022
// Tail-jumps to Game_GetWord18 with the pointer loaded from self+4.
uint32_t Game_CallWord18_C04022(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Game_CallWord18_C04022;
    const uint32_t child = tailChild(kAddr_Game_CallWord18_C04022, kAddr_Game_GetWord18, self, 4u);
    const uint32_t result = Game_GetWord18(gptr<void>(child));
    if (direct)
        finishSimpleTarget(::ga2::g_env.ctx, kAddr_Game_GetWord18, 0u, result);
    return result;
}

// orig zettai 0x001fc538, mugen-1 0x00215ae8, mugen-2 0x001fdfe0, eigou-1 0x00222460, eigou-2 0x00216848; cluster C04025
// Tail-jumps to Common_ListNextOrNull, forwarding the slot pointer unchanged.
gptr<void> Common_CallListNextOrNull_C04025(gptr<void> self, gptr<gptr<void>> slot)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Common_CallListNextOrNull_C04025;
    const uint32_t child = tailChild(kAddr_Common_CallListNextOrNull_C04025, kAddr_Common_ListNextOrNull, self, 4u);
    const gptr<void> result = Common_ListNextOrNull(gptr<void>(child), slot);
    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t loaded = ::ga2::load<uint32_t>(slot.addr);
        const uint64_t slotLane = sign32(loaded);
        const uint64_t listEnd = sign32(child + 0x10u);
        const uint64_t xorLane = slotLane ^ listEnd;
        setReg(ctx, 4u, xorLane); // C04533 leaves the XOR in a0.
        finishSimpleTarget(ctx, kAddr_Common_ListNextOrNull, 0x0cu, result.addr);
    }
    return result;
}

// orig zettai 0x001fc550, mugen-1 0x00215b00, mugen-2 0x001fdff8, eigou-1 0x00222478, eigou-2 0x00216860; cluster C04026
// Tail-jumps to Unknown_XorWordOffset_C04534 with self+4 and the second argument.
int32_t Unknown_CallXorWordOffset_C04026(gptr<void> self, gptr<void> arg1)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Unknown_CallXorWordOffset_C04026;
    const uint32_t child = tailChild(kAddr_Unknown_CallXorWordOffset_C04026, kAddr_Unknown_XorWordOffset_C04534, self, 4u);
    const int32_t result = Unknown_XorWordOffset_C04534(static_cast<int32_t>(child), arg1);
    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        const uint64_t loaded = sign32(::ga2::load<uint32_t>(arg1.addr + 4u));
        const uint64_t adjusted = sign32(child + 0x10u);
        setReg(ctx, 4u, loaded ^ adjusted); // C04534's full-width XOR result in a0.
        finishSimpleTarget(ctx, kAddr_Unknown_XorWordOffset_C04534, 0x0cu,
                           static_cast<uint32_t>(result));
    }
    return result;
}

// orig zettai 0x001da730, mugen-1 0x001f2dd0, mugen-2 0x001dc1d8, eigou-1 0x001fd108, eigou-2 0x001f39b0; cluster C03514
// Tail-jumps to C03527 with the particle-effect pointer at self+0x20.
uint32_t AdvMode_CParticleEffect_vfn_5_C03514(gptr<void> self)
{
    const uint32_t child = tailChild(kAddr_AdvMode_CParticleEffect_vfn_5_C03514, kAddr_C03527, self, 0x20u);
    return C03527(gptr<void>(child));
}

// orig zettai 0x0028b458, mugen-1 0x002a76e8, mugen-2 0x0028cf68, eigou-1 0x002b5598, eigou-2 0x002a8768; cluster C06385
// Tail-jumps to Common_C00406 with the pointer loaded from self+4.
int32_t CLODModel_vfn_6_C06385(gptr<void> self)
{
    const uint32_t child = tailChild(kAddr_CLODModel_vfn_6_C06385, kAddr_Common_C00406, self, 4u);
    return Common_C00406(gptr<void>(child));
}

// orig zettai 0x0028b470, mugen-1 0x002a7700, mugen-2 0x0028cf80, eigou-1 0x002b55b0, eigou-2 0x002a8780; cluster C06386
// Tail-jumps to Common_IsWord100One_C00407 with the pointer loaded from self+4.
uint32_t CLODModel_vfn_7_C06386(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_CLODModel_vfn_7_C06386;
    const uint32_t child = tailChild(kAddr_CLODModel_vfn_7_C06386, kAddr_Common_IsWord100One_C00407, self, 4u);
    const uint32_t result = Common_IsWord100One_C00407(gptr<void>(child));
    if (direct)
        finishSimpleTarget(::ga2::g_env.ctx, kAddr_Common_IsWord100One_C00407, 8u, result);
    return result;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001d7f40, mugen-2 0x001d99e8; cluster C07205
// Tail-jumps to Game_GetBit1OfWord0 with the pointer loaded from self+0x10.
uint32_t Game_CallGetBit1OfWord0_C07205(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Game_CallGetBit1OfWord0_C07205;
    const uint32_t child = tailChild(kAddr_Game_CallGetBit1OfWord0_C07205, kAddr_Game_GetBit1OfWord0, self, 0x10u);
    const uint32_t result = Game_GetBit1OfWord0(gptr<void>(child));
    if (direct)
        finishSimpleTarget(::ga2::g_env.ctx, kAddr_Game_GetBit1OfWord0, 8u, result);
    return result;
}
#endif

// orig zettai 0x00165c18, mugen-1 0x00170218, mugen-2 0x001676b8, eigou-1 0x00173ee8, eigou-2 0x00170d38; cluster C01700
// Tail-jumps to the self-timed grid resolver, forwarding its three remaining pointer arguments.
uint32_t Game_CallResolveGridTransition_C01700(gptr<void> self, gptr<float> out, gptr<float> pointA, gptr<float> pointB)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t childOffset = 0x510u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t childOffset = 0x520u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t childOffset = 0x5c0u;
#endif
    const uint32_t child = tailChild(kAddr_Game_CallResolveGridTransition_C01700,
                                     kAddr_Game_ResolveGridTransition_C01767, self, childOffset);
    return Game_ResolveGridTransition_C01767(gptr<void>(child), out, pointA, pointB);
}

GA2_END_DISC_NS
