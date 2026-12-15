// Evidence-based wrappers for the J4 caller group.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t r64(const R5900Context &c, unsigned n)
    { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
    uint32_t r32(const R5900Context &c, unsigned n)
    { return static_cast<uint32_t>(r64(c, n)); }
    uint64_t sx(uint32_t v)
    { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void set64(R5900Context &c, unsigned n, uint64_t v)
    { ::ga2::abi::setScalarReg(c.r[n], static_cast<int64_t>(v)); }
    void set32(R5900Context &c, unsigned n, uint32_t v) { set64(c, n, sx(v)); }

    void frame(R5900Context &c, bool saveS0)
    {
        const uint32_t sp = r32(c, 29u) - 0x10u;
        set32(c, 29u, sp);
        ::ga2::store<uint64_t>(sp + (saveS0 ? 8u : 0u), r64(c, 31u));
        if (saveS0) ::ga2::store<uint64_t>(sp, r64(c, 16u));
    }
    void parentReturn(R5900Context &c, uint32_t entry, uint32_t jrOffset, bool saveS0)
    {
        const uint32_t sp = r32(c, 29u);
        if (saveS0) set64(c, 16u, ::ga2::load<uint64_t>(sp));
        const uint64_t ra = ::ga2::load<uint64_t>(sp + (saveS0 ? 8u : 0u));
        set64(c, 31u, ra);
        set32(c, 29u, sp + 0x10u);
        c.branch_pc = entry + jrOffset;
        c.in_delay_slot = false;
        c.pc = static_cast<uint32_t>(ra);
    }
    struct Checkpoint { PS2Runtime *runtime{}; uint64_t epoch{}; uint32_t continuation{}; };
    Checkpoint enterCall(R5900Context &c, uint32_t jal, uint32_t continuation, uint32_t target)
    {
        set32(c, 31u, continuation);
        c.branch_pc = jal;
        c.in_delay_slot = false;
        c.pc = target;
        Checkpoint q{::ga2::g_env.runtime, 0u, continuation};
        if (q.runtime)
        {
            q.epoch = q.runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        return q;
    }
    void resumeCall(const Checkpoint &q)
    {
        auto *c = ::ga2::g_env.ctx;
        if (!c) return;
        c->pc = q.continuation;
        c->in_delay_slot = false;
        if (q.runtime)
        {
            auto &s = q.runtime->eeScheduler();
            if (s.fiberEpoch() != q.epoch && !s.fiberVirtualPass(c))
            {
                s.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t flagGlobal =
#if GA2_DISC_IS(ZETTAI)
        0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
        0x002e8fbcu;
#elif GA2_DISC_IS(MUGEN_2)
        0x002ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
        0x002f7070u;
#else
        0x002ea06cu;
#endif
    constexpr uint32_t flagWordOffset =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0xa8u;
#else
        0x198u;
#endif
    // C01498 called with a1=0 takes the clear branch on every disc.  Its stock
    // path is lw v0; beqz delay-load; addiu v1,-3; and v0,v0,v1; jr/store.
    R5900Context *callClearFlag(R5900Context *c, const Checkpoint &q)
    {
        c = ::ga2::g_env.ctx;
        if (!c) return nullptr;
        const uint32_t liveObject = r32(*c, 4u);
        Game_SetFlagBit1(::ga2::gptr<void>(liveObject), 0);
        c = ::ga2::g_env.ctx;
        if (!c) return nullptr;
        uint32_t flags = ::ga2::load<uint32_t>(liveObject + flagWordOffset);
        flags &= 0xfffffffdu;
        ::ga2::store<uint32_t>(liveObject + flagWordOffset, flags);
        set32(*c, 2u, flags);
        set32(*c, 3u, 0xfffffffdu);
        c->branch_pc = kAddr_Game_SetFlagBit1 + 0x20u;
        c->in_delay_slot = false;
        c->pc = q.continuation;
        resumeCall(q);
        return ::ga2::g_env.ctx;
    }
#endif

    constexpr uint32_t secondRoot =
#if GA2_DISC_IS(ZETTAI)
        0x002b6640u;
#elif GA2_DISC_IS(MUGEN_1)
        0x002d2b40u;
#elif GA2_DISC_IS(MUGEN_2)
        0x002b8140u;
#elif GA2_DISC_IS(EIGOU_1)
        0x002e0bc0u;
#else
        0x002d3bc0u;
#endif
    constexpr uint32_t sceneChildOffset =
#if GA2_DISC_IS(EIGOU_1)
        0x5e0u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0x530u;
#else
        0x540u;
#endif
    constexpr uint32_t secondRootHigh =
#if GA2_DISC_IS(ZETTAI)
        0x002b0000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        0x002d0000u;
#elif GA2_DISC_IS(MUGEN_2)
        0x002c0000u;
#else
        0x002e0000u;
#endif
    constexpr uint32_t flagRootHigh =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0x002d0000u;
#else
        0x002f0000u;
#endif
}

namespace
{
    uint32_t testFlag4Guest(R5900Context &c)
    {
        const uint32_t callee = kAddr_Cg_TestFlag4;
        const uint32_t object = r32(c, 5u);
        if (!object)
        {
            set32(c, 2u, 0u); // the null path returns through JR +0x18; its delay slot clears v0
            c.branch_pc = callee + 0x18u;
        }
        else if (::ga2::load<uint32_t>(object + 8u) != 4u)
        {
            // lw v0,8(a1); xori v0,4; the non-taken likely branch reaches JR +0x18,
            // whose delay slot clears v0. v1 is untouched on this path.
            set32(c, 2u, 0u);
            c.branch_pc = callee + 0x18u;
        }
        else
        {
            // The direct leaf tests bit 2 of flags at +0x10. Its v1 register
            // is untouched; sltu in the JR delay slot produces the result.
            const uint32_t flags = ::ga2::load<uint32_t>(object + 0x10u);
            set32(c, 2u, (flags & 4u) != 0u ? 1u : 0u);
            c.branch_pc = callee + 0x24u;
        }
        c.in_delay_slot = false;
        return r32(c, 2u);
    }
}

// orig zettai 0x00147188, mugen-1 0x00149fc0, mugen-2 0x00147a30, eigou-1 0x0014b468, eigou-2 0x0014ab88; cluster C01201
// Tests the selected gallery object's stock 0x00000004 flag mask unless the guard word is nonzero.
uint32_t Game_C01201(::ga2::gptr<void> self)
{
    auto *c = ::ga2::g_env.ctx;
    if (!c || c->pc != kAddr_Game_C01201)
    {
        const uint32_t guardOffset =
#if GA2_DISC_IS(EIGOU_1)
            0x120u;
#else
            0x10cu;
#endif
        const uint32_t guard = ::ga2::load<uint32_t>(self.addr + guardOffset);
        if (::ga2::load<uint32_t>(guard) != 0u) return 0u;
        const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x14u);
        if (!object) return 0u;
        if (::ga2::load<uint32_t>(object + 8u) != 4u) return 0u;
        return (::ga2::load<uint32_t>(object + 0x10u) & 4u) != 0u ? 1u : 0u;
    }

    const uint32_t entry = kAddr_Game_C01201;
    const uint32_t guardOffset =
#if GA2_DISC_IS(EIGOU_1)
        0x120u;
#else
        0x10cu;
#endif
    const uint32_t sp = r32(*c, 29u) - 0x10u;
    set32(*c, 29u, sp);
    ::ga2::store<uint64_t>(sp, r64(*c, 31u));

    const uint32_t guardPtr = ::ga2::load<uint32_t>(r32(*c, 4u) + guardOffset);
    set32(*c, 2u, guardPtr); // lw v0,guardOffset(a0)
    const uint32_t guard = ::ga2::load<uint32_t>(r32(*c, 2u));
    set32(*c, 3u, guard); // lw v1,0(v0)
    if (guard != 0u)
    {
        set32(*c, 2u, 0u); // bnel delay slot; call and result normalization are skipped
    }
    else
    {
        const uint32_t object = ::ga2::load<uint32_t>(r32(*c, 4u) + 0x14u);
        set32(*c, 5u, object);
        set32(*c, 31u, entry + 0x24u);
        const uint32_t manager = ::ga2::load<uint32_t>(r32(*c, 4u) + 4u);
        set32(*c, 4u, manager); // JAL delay slot
        c->branch_pc = entry + 0x1cu;
        c->in_delay_slot = false;
        c->pc = kAddr_Cg_TestFlag4;

        auto *const runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0u;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        c = ::ga2::g_env.ctx;
        if (!c) return 0u;

        // Re-read the live callee argument after the call edge. The local
        // helper models the direct leaf: it changes v0 and branch_pc, not v1.
        testFlag4Guest(*c);
        c->pc = entry + 0x24u;

        if (runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(c))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }

        // bnez v0 with addiu v0,1 in its delay slot, then the false-path clear.
        const bool result = r64(*c, 2u) != 0u;
        set32(*c, 2u, result ? 1u : 0u);
    }

    const uint32_t liveSp = r32(*c, 29u);
    const uint64_t ra = ::ga2::load<uint64_t>(liveSp);
    set64(*c, 31u, ra);
    set32(*c, 29u, liveSp + 0x10u);
    c->branch_pc = entry + 0x34u;
    c->in_delay_slot = false;
    c->pc = static_cast<uint32_t>(ra);
    return r32(*c, 2u);
}

// orig zettai 0x001a4b48, mugen-1 0x001b2520, mugen-2 0x001a65e8, eigou-1 0x001b7fd8, eigou-2 0x001b30b8; cluster C02628
// Clears the selected scene flag, then initializes the shared C02638 globals.
void Game_C02628()
{
    auto *c = ::ga2::g_env.ctx;
    if (!c || c->pc != kAddr_Game_C02628)
    {
        const uint32_t manager = ::ga2::load<uint32_t>(flagGlobal);
        const uint32_t child = ::ga2::load<uint32_t>(manager + sceneChildOffset);
        Game_SetFlagBit1(::ga2::gptr<void>(child), 0);
        const uint32_t table = ::ga2::load<uint32_t>(secondRoot);
        const uint32_t item = ::ga2::load<uint32_t>(table + 0xcu);
        (void)::ga2::load<uint32_t>(item + 4u);
        Game_C02638();
        return;
    }
    const uint32_t entry = kAddr_Game_C02628;
    frame(*c, false);
    set32(*c, 3u, flagRootHigh); // disc-specific LUI for the first global load
    set32(*c, 5u, 0u);          // daddu a1,zero,zero
    set32(*c, 2u, ::ga2::load<uint32_t>(flagGlobal));
    const uint32_t child = ::ga2::load<uint32_t>(r32(*c, 2u) + sceneChildOffset);
    set32(*c, 4u, child);       // JAL delay-slot lw a0
    const auto q1 = enterCall(*c, entry + 0x14u, entry + 0x1cu, kAddr_Game_SetFlagBit1);
    c = ::ga2::g_env.ctx;
    c = callClearFlag(c, q1);
    if (!c) return;
    c = ::ga2::g_env.ctx;
    set32(*c, 2u, secondRootHigh);
    set32(*c, 3u, ::ga2::load<uint32_t>(secondRoot));
    const uint32_t selected = ::ga2::load<uint32_t>(r32(*c, 3u) + 0xcu);
    set32(*c, 5u, selected);
    set32(*c, 4u, ::ga2::load<uint32_t>(selected + 4u)); // second JAL delay slot
    const auto q2 = enterCall(*c, entry + 0x28u, entry + 0x30u, kAddr_Game_C02638);
    c = ::ga2::g_env.ctx;
    Game_C02638();
    c = ::ga2::g_env.ctx;
    resumeCall(q2);
    c = ::ga2::g_env.ctx;
    parentReturn(*c, entry, 0x34u, false);
}

// orig zettai 0x001a71f0, mugen-1 0x001b4b28, mugen-2 0x001a8c90, eigou-1 0x001ba5e0, eigou-2 0x001b56c0; cluster C02662
// Clears bit 1 on the selected child and initializes the caller object's two state words.
void Game_C02662(::ga2::gptr<void> self)
{
    auto *c = ::ga2::g_env.ctx;
    if (!c || c->pc != kAddr_Game_C02662)
    {
        const uint32_t child = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(flagGlobal) + sceneChildOffset);
        Game_SetFlagBit1(::ga2::gptr<void>(child), 0);
        ::ga2::field<uint32_t>(self, 0xcu) = 1u;
        ::ga2::field<uint32_t>(self, 8u) = 0u;
        return;
    }
    const uint32_t entry = kAddr_Game_C02662;
    frame(*c, true);
    set32(*c, 2u, flagRootHigh);
    set64(*c, 16u, r64(*c, 4u));
    set32(*c, 5u, 0u);
    set32(*c, 3u, ::ga2::load<uint32_t>(flagGlobal));
    const uint32_t child = ::ga2::load<uint32_t>(r32(*c, 3u) + sceneChildOffset);
    set32(*c, 4u, child);
    const auto q = enterCall(*c, entry + 0x1cu, entry + 0x24u, kAddr_Game_SetFlagBit1);
    c = ::ga2::g_env.ctx;
    c = callClearFlag(c, q);
    if (!c) return;
    const uint32_t object = r32(*c, 16u);
    set32(*c, 2u, 1u);
    ::ga2::store<uint32_t>(object + 0xcu, 1u);
    ::ga2::store<uint32_t>(object + 8u, 0u);
    parentReturn(*c, entry, 0x38u, true);
}

namespace
{
    void runLinkedFlagList(::ga2::gptr<void> self, uint32_t value)
    {
        auto *c = ::ga2::g_env.ctx;
        if (!c || (c->pc != kAddr_Game_C02540 && c->pc != kAddr_Game_C02541))
        {
            uint32_t node = ::ga2::load<uint32_t>(self.addr + 0x10u);
            while (node)
            {
                Game_SetWord_C02553(::ga2::gptr<void>(node), value);
                node = ::ga2::load<uint32_t>(node);
            }
            return;
        }
        const uint32_t entry = c->pc;
        frame(*c, true);
        const uint32_t initial = ::ga2::load<uint32_t>(r32(*c, 4u) + 0x10u);
        set32(*c, 16u, initial); // lw s0,0x10(a0)
        if (!initial)
        {
            set64(*c, 16u, ::ga2::load<uint64_t>(r32(*c, 29u)));
            parentReturn(*c, entry, 0x3cu, true);
            return;
        }
        set64(*c, 4u, sx(initial));
        constexpr uint32_t jalOffset = 0x20u;
        constexpr uint32_t continuationOffset = 0x28u;
        constexpr uint32_t backedgeOffset = 0x2cu;
        constexpr uint32_t calleeJrOffset = 0u;
        for (;;)
        {
            c = ::ga2::g_env.ctx;
            set32(*c, 5u, value); // JAL delay slot
            const auto q = enterCall(*c, entry + jalOffset, entry + continuationOffset, kAddr_Game_SetWord_C02553);
            c = ::ga2::g_env.ctx;
            if (!c) return;
            const uint32_t node = r32(*c, 16u);
            Game_SetWord_C02553(::ga2::gptr<void>(r32(*c, 4u)), r32(*c, 5u));
            c = ::ga2::g_env.ctx;
            c->branch_pc = kAddr_Game_SetWord_C02553 + calleeJrOffset;
            c->in_delay_slot = false;
            c->pc = q.continuation;
            resumeCall(q);
            c = ::ga2::g_env.ctx;
            const uint32_t next = ::ga2::load<uint32_t>(node);
            set32(*c, 16u, next);
            set64(*c, 4u, sx(next)); // BNEZ delay slot, also executed when not taken
            c->branch_pc = entry + backedgeOffset;
            c->in_delay_slot = false;
            if (!next) break;
            c->pc = entry + jalOffset;
            if (auto *runtime = ::ga2::g_env.runtime; runtime && runtime->eeCheckpointDue())
            {
                if (!runtime->eeScheduler().fiberVirtualPass(c))
                {
                    runtime->eeScheduler().fiberRearmResumeThrow();
                    throw EeDispatcherTransfer{};
                }
            }
        }
        c = ::ga2::g_env.ctx;
        parentReturn(*c, entry, 0x3cu, true);
    }
}

// orig zettai 0x0019f608, mugen-1 0x001ad358, mugen-2 0x001a10a8, eigou-1 0x001b2dd8, eigou-2 0x001adee0; cluster C02540
// Stores one through +0x98 in each node of the linked list at self+0x10.
void Game_C02540(::ga2::gptr<void> self) { runLinkedFlagList(self, 1u); }

// orig zettai 0x0019f650, mugen-1 0x001ad3a0, mugen-2 0x001a10f0, eigou-1 0x001b2e20, eigou-2 0x001adf28; cluster C02541
// Stores zero through +0x98 in each node of the linked list at self+0x10.
void Game_C02541(::ga2::gptr<void> self) { runLinkedFlagList(self, 0u); }

// orig zettai 0x001f2cf8, mugen-1 0x0020c120, mugen-2 0x001f47b0, eigou-1 0x00218748, eigou-2 0x0020ce80; cluster C03895
// Advances the indexed record counter and stores the live FPU vector through C03896 while the old index is below two.
uint32_t Game_C03895(::ga2::gptr<void> self)
{
    auto *c = ::ga2::g_env.ctx;
    if (!c || c->pc != kAddr_Game_C03895)
    {
        const uint32_t index = ::ga2::load<int32_t>(self.addr + 0x18u);
        if (static_cast<int32_t>(index) >= 2) return 0u;
        ::ga2::store<uint32_t>(self.addr + 0x18u, index + 1u);
        ShortB3_C03896(c ? c->f[12] : 0.0f, c ? c->f[13] : 0.0f,
                       c ? c->f[14] : 0.0f, c ? c->f[15] : 0.0f, self, index);
        return 1u;
    }
    const uint32_t entry = kAddr_Game_C03895;
    frame(*c, false);
    set64(*c, 3u, r64(*c, 4u));
    const uint32_t index = ::ga2::load<uint32_t>(r32(*c, 3u) + 0x18u);
    set32(*c, 2u, index);
    set32(*c, 6u, index + 1u);
    set32(*c, 5u, index);
    const bool belowTwo = static_cast<int32_t>(index) < 2;
    set32(*c, 2u, belowTwo ? 1u : 0u);
    if (!belowTwo)
    {
        // The BEQL delay slot clears v0 only on its taken path; the JAL is annulled.
        set32(*c, 2u, 0u);
        parentReturn(*c, entry, 0x34u, false);
        return 0u;
    }
    ::ga2::store<uint32_t>(r32(*c, 3u) + 0x18u, r32(*c, 6u)); // JAL delay slot
    const auto q = enterCall(*c, entry + 0x24u, entry + 0x2cu, kAddr_ShortB3_C03896);
    c = ::ga2::g_env.ctx;
    ShortB3_C03896(c->f[12], c->f[13], c->f[14], c->f[15],
                   ::ga2::gptr<void>(r32(*c, 4u)), r32(*c, 5u));
    c = ::ga2::g_env.ctx;
    resumeCall(q);
    c = ::ga2::g_env.ctx;
    set32(*c, 2u, 1u); // caller addiu v0,zero,1
    parentReturn(*c, entry, 0x34u, false);
    return 1u;
}

GA2_END_DISC_NS
