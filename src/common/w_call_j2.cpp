#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t r64(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t r32(unsigned n) { return static_cast<uint32_t>(r64(n)); }
    uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void set64(unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], static_cast<int64_t>(v)); }
    void set32(unsigned n, uint32_t v) { set64(n, sx(v)); }

    void transferIfInterrupted(uint64_t epoch)
    {
        auto *runtime = ::ga2::g_env.runtime;
        if (!runtime) return;
        auto &s = runtime->eeScheduler();
        auto *ctx = ::ga2::g_env.ctx;
        if (s.fiberEpoch() != epoch && !s.fiberVirtualPass(ctx))
        {
            s.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void charge8()
    {
        auto *runtime = ::ga2::g_env.runtime;
        if (!runtime) return;
        const uint64_t epoch = runtime->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
        transferIfInterrupted(epoch);
    }

    void returnFrame(uint32_t entry, uint32_t branchOffset, uint32_t frame,
                     uint32_t stackOffset, uint32_t raOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint64_t ra = ::ga2::load<uint64_t>(frame + raOffset);
        set64(31u, ra);
        set32(29u, frame + stackOffset);
        ctx->branch_pc = entry + branchOffset;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ra);
    }

    void callAxlGetter(uint32_t entry, uint32_t callee, uint32_t callOffset, uint32_t object, unsigned member)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t site = entry + callOffset;
        set32(4u, object);                 // JAL delay slot: daddu a0,s0,zero
        set32(31u, site + 8u);
        ctx->branch_pc = site;
        ctx->in_delay_slot = false;
        ctx->pc = callee;
        charge8();
        ctx = ::ga2::g_env.ctx;
        const uint32_t value = member == 0x0cu ? Axl_GetWord_0C(gptr<void>(r32(4u)))
                                                : Axl_GetWord_08(gptr<void>(r32(4u)));
        set32(2u, value);                  // callee's lw v0 in JR delay slot
        ctx->branch_pc = callee;           // getter JR is at callee, load executes in its delay slot
        ctx->in_delay_slot = false;
        ctx->pc = entry + callOffset + 8u;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kC03430Global = GA2_DISC_IS(ZETTAI) ? 0x2cda08u : 0x2cf528u;
    constexpr uint32_t kGetter0c = GA2_DISC_IS(ZETTAI) ? 0x2372a8u : 0x238d58u;
    constexpr uint32_t kGetter08 = GA2_DISC_IS(ZETTAI) ? 0x2372b0u : 0x238d60u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kC03430Global = 0x2ea038u, kGetter0c = 0x250d08u, kGetter08 = 0x250d10u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC03430Global = 0x2f8138u, kGetter0c = 0x25da08u, kGetter08 = 0x25da10u;
#else
    constexpr uint32_t kC03430Global = 0x2eb0e8u, kGetter0c = 0x251d78u, kGetter08 = 0x251d80u;
#endif

    constexpr uint32_t kC03447Callee =
#if GA2_DISC_IS(ZETTAI)
        0x1d1fc0u;
#elif GA2_DISC_IS(MUGEN_1)
        0x1ea1f8u;
#elif GA2_DISC_IS(MUGEN_2)
        0x1d3a60u;
#elif GA2_DISC_IS(EIGOU_1)
        0x1f41e8u;
#else
        0x1eadd8u;
#endif

    constexpr uint32_t kC03449Callee =
#if GA2_DISC_IS(ZETTAI)
        0x1d1e48u;
#elif GA2_DISC_IS(MUGEN_1)
        0x1e9f08u;
#elif GA2_DISC_IS(MUGEN_2)
        0x1d38e8u;
#elif GA2_DISC_IS(EIGOU_1)
        0x1f3ec0u;
#else
        0x1eaae8u;
#endif

    constexpr uint32_t kC00614 =
#if GA2_DISC_IS(ZETTAI)
        0x122660u;
#elif GA2_DISC_IS(MUGEN_2)
        0x1226e0u;
#else
        0x122878u;
#endif
}

// orig zettai 0x001d7c10, mugen-1 0x001f0248, mugen-2 0x001d96b8, eigou-1 0x001fa3d8, eigou-2 0x001f0e28; cluster C03430
// Reads the two Axl words from the per-disc linked global object.
void Game_ReadAxlWords_C03430()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ReadAxlWords_C03430)
    {
        (void)Axl_GetWord_0C(gptr<void>(kC03430Global));
        (void)Axl_GetWord_08(gptr<void>(kC03430Global));
        return;
    }
    const uint32_t entry = kAddr_Game_ReadAxlWords_C03430;
    const uint32_t sp = r32(29u) - 0x10u;
    const uint64_t oldRa = r64(31u), oldS0 = r64(16u);
    set32(29u, sp);
    ::ga2::store<uint64_t>(sp, oldS0);
    ::ga2::store<uint64_t>(sp + 8u, oldRa);
    const uint32_t object = kC03430Global;
    set32(16u, object);
    set64(31u, entry + 0x2cu);
    callAxlGetter(entry, kGetter0c, 0x14u, object, 0x0cu);
    callAxlGetter(entry, kGetter08, 0x1cu, object, 0x08u);
    ctx = ::ga2::g_env.ctx;
    set64(16u, ::ga2::load<uint64_t>(sp));
    returnFrame(entry, 0x2cu, sp, 0x10u, 8u);
}

// orig zettai 0x001d7f58, mugen-1 0x001f0570, mugen-2 0x001d9a00, eigou-1 0x001fa768, eigou-2 0x001f1150; cluster C03447
// Calls the disc's indexed-record writer on the linked child and caller-supplied index/output registers.
void Game_WriteChildPair_C03447(gptr<void> self, uint64_t index, gptr<void> outA, gptr<void> outB)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_WriteChildPair_C03447)
    {
        const uint32_t child = field<uint32_t>(self, 0x10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        C07193(gptr<void>(child), index, gptr<uint32_t>(outA.addr), gptr<uint32_t>(outB.addr));
#else
        if (index >= 4u)
        {
            ::ga2::store<uint32_t>(outA.addr, 0u);
            ::ga2::store<uint32_t>(outB.addr, 0u);
        }
        else
            ShortB3_C03324(gptr<void>(child), index, outA, outB);
#endif
        return;
    }
    const uint32_t entry = kAddr_Game_WriteChildPair_C03447;
    const uint32_t sp = r32(29u) - 0x10u;
    set32(29u, sp);
    ::ga2::store<uint64_t>(sp, r64(31u));
    const uint32_t child = field<uint32_t>(self, 0x10u);
    const uint32_t site = entry + 8u;
    set32(4u, child);
    set32(31u, site + 8u);
    ctx->branch_pc = site;
    ctx->in_delay_slot = false;
    ctx->pc = kC03447Callee;
    charge8();
    ctx = ::ga2::g_env.ctx;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C07193(gptr<void>(r32(4u)), r64(5u), gptr<uint32_t>(r32(6u)), gptr<uint32_t>(r32(7u)));
#else
    const uint64_t fullIndex = r64(5u);
    const uint32_t table = r32(4u);
    const uint32_t scaled = r32(5u) << 3u;
    ShortB3_C03324(gptr<void>(r32(4u)), r64(5u), gptr<void>(r32(6u)), gptr<void>(r32(7u)));
    if (fullIndex >= 4u)
    {
        ::ga2::store<uint32_t>(r32(6u), 0u);
        ::ga2::store<uint32_t>(r32(7u), 0u);
        set32(2u, scaled);
        set32(3u, table + scaled);
        set32(4u, table + scaled);
        set64(5u, 0u);
        ctx->branch_pc = kC03447Callee + 0x18u;
    }
#endif
    ctx = ::ga2::g_env.ctx;
    returnFrame(entry, 0x14u, sp, 0x10u, 0u);
}

// orig zettai 0x001d7fe8, mugen-1 0x001f0600, mugen-2 0x001d9a90, eigou-1 0x001fa7f8, eigou-2 0x001f11e0; cluster C03449
// Resets caller fields and clears bit 0 on its linked child through C03313.
void Game_ResetLinkedEffect_C03449(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ResetLinkedEffect_C03449)
    {
        const uint32_t child = field<uint32_t>(self, 0x10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        field<uint32_t>(self, 0x5cu) = 0xffffffffu;
        field<uint32_t>(self, 0x60u) = 0u;
        field<uint32_t>(self, 0x64u) = 0u;
#else
#if GA2_DISC_IS(EIGOU_1)
        field<uint32_t>(self, 0x60u) = 0xffffffffu;
        field<uint32_t>(self, 0x64u) = 0u;
        field<uint32_t>(self, 0x68u) = 0u;
#else
        field<uint32_t>(self, 0x5cu) = 0xffffffffu;
        field<uint32_t>(self, 0x60u) = 0u;
        field<uint32_t>(self, 0x64u) = 0u;
#endif
#endif
        if (child)
        {
            if ((field<uint32_t>(gptr<void>(child), 0u) & 1u) != 0u)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                field<uint32_t>(gptr<void>(child), 0xa0u) = 0u;
#else
                field<uint32_t>(gptr<void>(child), 0xacu) = 0u;
#endif
                field<uint32_t>(gptr<void>(child), 0u) &= ~1u;
            }
        }
        return;
    }
    const uint32_t entry = kAddr_Game_ResetLinkedEffect_C03449;
    const uint32_t sp = r32(29u) - 0x10u;
    const uint64_t ra = r64(31u);
    set32(29u, sp);
    ::ga2::store<uint64_t>(sp, ra);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    set32(2u, 0xffffffffu);
    set64(5u, 0u);
    field<uint32_t>(self, 0x5cu) = 0xffffffffu;
    field<uint32_t>(self, 0x60u) = 0u;
    field<uint32_t>(self, 0x64u) = 0u;
    const uint32_t child = field<uint32_t>(self, 0x10u);
    constexpr uint32_t callOffset = 0x1cu;
    constexpr uint32_t jrOffset = 0x28u;
#else
    set32(2u, self.addr);
    set32(3u, 0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
    field<uint32_t>(self, 0x60u) = 0xffffffffu;
    const uint32_t child = field<uint32_t>(self, 0x10u);
    field<uint32_t>(self, 0x64u) = 0u;
    set32(4u, child);
    set32(5u, child);
    field<uint32_t>(self, 0x68u) = 0u;
    constexpr uint32_t callOffset = 0x28u;
    constexpr uint32_t jrOffset = 0x34u;
#elif GA2_DISC_IS(MUGEN_1)
    field<uint32_t>(self, 0x5cu) = 0xffffffffu;
    const uint32_t child = field<uint32_t>(self, 0x10u);
    field<uint32_t>(self, 0x60u) = 0u;
    set32(4u, child);
    set32(5u, child);
    field<uint32_t>(self, 0x64u) = 0u;
    constexpr uint32_t callOffset = 0x28u;
    constexpr uint32_t jrOffset = 0x34u;
#else
    field<uint32_t>(self, 0x5cu) = 0xffffffffu;
    const uint32_t child = field<uint32_t>(self, 0x10u);
    field<uint32_t>(self, 0x60u) = 0u;
    set32(4u, child);
    set32(5u, child);
    field<uint32_t>(self, 0x64u) = 0u;
    constexpr uint32_t callOffset = 0x28u;
    constexpr uint32_t jrOffset = 0x34u;
#endif
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    {
#else
    if (child)
    {
#endif
        const uint32_t site = entry + callOffset;
        set32(4u, child);
        set64(5u, 0u);                    // JAL delay slot
        set32(31u, site + 8u);
        ctx->branch_pc = site;
        ctx->in_delay_slot = false;
        ctx->pc = kC03449Callee;
        charge8();
        ctx = ::ga2::g_env.ctx;
        const uint64_t calleeEpoch = ::ga2::g_env.runtime
            ? ::ga2::g_env.runtime->eeScheduler().fiberEpoch() : 0u;
        Game_SetBit0ClearWordA0(gptr<void>(r32(4u)), static_cast<int64_t>(r64(5u)));
        ctx = ::ga2::g_env.ctx;
        transferIfInterrupted(calleeEpoch);
    }
    returnFrame(entry, jrOffset, sp, 0x10u, 0u);
}

// orig zettai 0x001d80b8, mugen-1 0x001f0640, mugen-2 0x001d9b60, eigou-1 0x001fa838, eigou-2 0x001f1220; cluster C03450
// Tail-transfers to Cg_GetWord0C with the two words at self+4 and self+0x18.
void Game_GetLinkedWord0C_C03450(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_GetLinkedWord0C_C03450)
    {
        const uint32_t mgr = field<uint32_t>(self, 4u);
        const uint32_t obj = field<uint32_t>(self, 0x18u);
        (void)Cg_GetWord0C(gptr<void>(mgr), gptr<void>(obj));
        return;
    }
    const uint32_t entry = kAddr_Game_GetLinkedWord0C_C03450;
    const uint32_t sp = r32(29u) - 0x10u;
    set32(29u, sp);
    ::ga2::store<uint64_t>(sp, r64(31u));
    const uint32_t obj = field<uint32_t>(self, 0x18u);
    const uint32_t mgr = field<uint32_t>(self, 4u);
    set32(5u, obj);
    set64(31u, ::ga2::load<uint64_t>(sp));
    set32(4u, mgr);
    const uint32_t ra = r32(31u);
    set32(29u, sp + 0x10u);               // direct J delay slot
    ctx->branch_pc = entry + 0x14u;
    ctx->pc = kC00614;
    ctx->in_delay_slot = false;
    const uint32_t result = Cg_GetWord0C(gptr<void>(r32(4u)), gptr<void>(r32(5u)));
    ctx = ::ga2::g_env.ctx;
    set32(2u, result);
    ctx->pc = ra;
    ctx->branch_pc = kC00614;
    ctx->in_delay_slot = false;
}

// orig zettai 0x001ce678, mugen-1 0x001e6180, mugen-2 0x001d0118, eigou-1 0x001f00c0, eigou-2 0x001e6d60; cluster C03270
// Stores the two float constants and clears the adjacent state words through C03274.
void Game_InitResCachePair_C03270(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_InitResCachePair_C03270)
    {
        field<float>(self, 0x1c10u) = ::ga2::floatFromBits(0x3e4ccccc);
        field<float>(self, 0x1c18u) = ::ga2::floatFromBits(0x3d872b02);
        Game_ClearWords1C08And1C0C(self);
        return;
    }
    const uint32_t entry = kAddr_Game_InitResCachePair_C03270;
    const uint32_t sp = r32(29u) - 0x10u;
    const uint64_t ra = r64(31u);
    set32(1u, 0x3d872b02u);
    ctx->f[0] = ::ga2::floatFromBits(0x3e4ccccc);
    set32(29u, sp);
    set32(1u, 0x3d872b02u);
    ctx->f[1] = ::ga2::floatFromBits(0x3d872b02);
    set32(2u, self.addr);
    ::ga2::store<uint64_t>(sp, ra);
    field<uint32_t>(self, 0x1c10u) = 0x3e4ccccc;
    const uint32_t site = entry + 0x28u;
    field<uint32_t>(self, 0x1c18u) = 0x3d872b02; // JAL delay slot store
    set32(31u, site + 8u);
    ctx->branch_pc = site;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Game_ClearWords1C08And1C0C;
    charge8();
    ctx = ::ga2::g_env.ctx;
    const uint64_t calleeEpoch = ::ga2::g_env.runtime
        ? ::ga2::g_env.runtime->eeScheduler().fiberEpoch() : 0u;
    Game_ClearWords1C08And1C0C(gptr<void>(r32(4u)));
    ctx = ::ga2::g_env.ctx;
    set32(31u, site + 8u);
    ctx->pc = site + 8u;
    ctx->branch_pc = kAddr_Game_ClearWords1C08And1C0C + 4u;
    ctx->in_delay_slot = false;
    transferIfInterrupted(calleeEpoch);
    returnFrame(entry, 0x34u, sp, 0x10u, 0u);
}
GA2_END_DISC_NS
