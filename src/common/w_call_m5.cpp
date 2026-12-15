#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

uint32_t Game_SetMaterialName_C04057(::ga2::gptr<void>, uint32_t, uint32_t, uint64_t);
void C06598(::ga2::gptr<void>, ::ga2::gptr<void>);
void Game_C03528(::ga2::gptr<void>);
uint32_t Game_GetWord18(::ga2::gptr<void>);
::ga2::gptr<void> Common_ListNodeAt(::ga2::gptr<void>, uint32_t);

namespace
{
    uint64_t reg(unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
    }
    uint32_t low(unsigned n) { return static_cast<uint32_t>(reg(n)); }
    uint64_t sx(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void put(unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], v); }
    void put32(unsigned n, uint32_t v) { put(n, sx(v)); }
    bool direct(uint32_t entry) { return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry; }

    struct Frame { uint32_t entry, size, raOffset; };
    Frame begin(uint32_t entry, uint32_t size, uint32_t raOffset = 0xffffffffu)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = low(29);
        const uint32_t next = sp - size;
        ctx->pc = entry;
        put32(29, next);
        if (raOffset == 0xffffffffu) raOffset = size == 0x20u ? 0x10u : 0u;
        return {entry, size, raOffset};
    }

    template<class F>
    bool jal(uint32_t entry, uint32_t offset, uint32_t target, F &&invoke)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t link = entry + offset + 8u;
        put32(31, link);
        ctx->branch_pc = entry + offset;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        auto *rt = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (rt)
        {
            epoch = rt->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        invoke();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = link;
        const bool crossedEpoch = rt && rt->eeScheduler().fiberEpoch() != epoch;
        if (crossedEpoch && !rt->eeScheduler().fiberVirtualPass(ctx))
        {
            rt->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        return crossedEpoch;
    }

    void resumeSplitBlock(uint32_t pc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx) return;
        ctx->pc = pc;
        ctx->in_delay_slot = false;
        auto *rt = ::ga2::g_env.runtime;
        if (!rt) return;
        auto &scheduler = rt->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u); // dispatcher entry at a distinct generated block
        ctx = ::ga2::g_env.ctx;
        if (ctx && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void finish(const Frame &f, uint32_t jrOffset, uint32_t savedS0 = 0xffffffffu,
                uint32_t savedS1 = 0xffffffffu)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = low(29);
        put(31, ::ga2::load<uint64_t>(sp + f.raOffset));
        if (savedS0 != 0xffffffffu) put(16, ::ga2::load<uint64_t>(sp + savedS0));
        if (savedS1 != 0xffffffffu) put(17, ::ga2::load<uint64_t>(sp + savedS1));
        put32(29, sp + f.size);
        ctx->branch_pc = f.entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = low(31);
    }

    constexpr uint32_t kMaterialGlobal =
#if GA2_DISC_IS(ZETTAI)
        0x002cdb80u;
#elif GA2_DISC_IS(MUGEN_1)
        0x002ea1b0u;
#elif GA2_DISC_IS(MUGEN_2)
        0x002cf6a0u;
#elif GA2_DISC_IS(EIGOU_1)
        0x002f82b0u;
#else
        0x002eb260u;
#endif

    void setMaterialNameDirect(uint32_t target, uint32_t object, uint32_t first,
                               uint32_t second, uint64_t source)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t callerSp = low(29u);
        const uint32_t frame = callerSp - 0x10u;
        put32(29u, frame);
        ::ga2::store<uint64_t>(frame, reg(16u));
        ::ga2::store<uint64_t>(frame + 8u, reg(31u));
        put(16u, sx(object));
        put32(4u, object + 0x5cu); // addiu a0,s0,0x5c
        put32(5u, first);
        put32(6u, second);
        put(5u, reg(7u)); // daddu a1,a3,zero
        (void)Game_SetMaterialName_C04057(::ga2::gptr<void>(object), first, second, source);
        put32(6u, 0x3fu); // beqz a3 delay slot: addiu a2,zero,0x3f
        put(4u, sx(object + 0x5cu));
        put(5u, reg(7u));
        put(16u, ::ga2::load<uint64_t>(frame));
        put32(2u, 1u);
        put(31u, ::ga2::load<uint64_t>(frame + 8u));
        put32(29u, callerSp);
        ctx->branch_pc = target + 0x48u; // C04057 JR $ra with ADDIU sp delay slot
        ctx->in_delay_slot = false;
        ctx->pc = low(31u);
    }
}

// orig zettai 0x001edf88, mugen-1 0x00206f50, mugen-2 0x001efa40, eigou-1 0x00213190, eigou-2 0x00207bb8; cluster C03801
// For mode 2, composes the two words at t0 and installs material selector 3; otherwise returns 4.
uint32_t Game_C03801(uint32_t unused0, uint32_t unused1, uint32_t unused2,
                     uint64_t mode, ::ga2::gptr<uint32_t> words)
{
    if (!direct(kAddr_Game_C03801))
    {
        if (mode != 2u) return 4u;
        const uint32_t packed = (::ga2::load<uint32_t>(words.addr) << 16u) |
                                ::ga2::load<uint32_t>(words.addr + 4u);
        Game_SetMaterialName_C04057(::ga2::gptr<void>(::ga2::load<uint32_t>(kMaterialGlobal)),
                                            3u, packed, 0u);
        return 3u;
    }
    const uint32_t entry = kAddr_Game_C03801;
    const Frame f = begin(entry, 0x10u);
    ::ga2::store<uint64_t>(low(29), reg(31));
    put32(3, 2u);
    put32(2, 4u); // bne delay slot is executed on both paths.
    if (reg(7) != reg(3))
    {
        finish(f, 0x40u);
        return 4u;
    }
    put32(6, ::ga2::load<uint32_t>(words.addr));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(2, 0x002d0000u);
#elif GA2_DISC_IS(EIGOU_1)
    put32(2, 0x00300000u);
#else
    put32(2, 0x002f0000u);
#endif
    put32(3, ::ga2::load<uint32_t>(words.addr + 4u));
    put32(5, 3u);
    put32(6, low(6) << 16u);
    put32(4, ::ga2::load<uint32_t>(kMaterialGlobal));
    put(6, reg(6) | reg(3));
    put32(7, 0u); // JAL delay slot.
    const uint32_t material = low(4);
    jal(entry, 0x30u, kAddr_Game_SetMaterialName_C04057, [&] {
        setMaterialNameDirect(kAddr_Game_SetMaterialName_C04057, material, low(5), low(6), reg(7));
    });
    put32(2, 3u);
    finish(f, 0x40u);
    (void)unused0; (void)unused1; (void)unused2;
    return 3u;
}

// orig zettai 0x001eecb8, mugen-1 0x00207ce8, mugen-2 0x001f0770, eigou-2 0x00208a28; cluster C07226
// For a zero event word installs selector 7, or selector 9 for positive Eigou-2 mode; always returns 3.
#if !GA2_DISC_IS(EIGOU_1)
uint32_t Game_C07226(uint64_t unused0, uint64_t unused1, uint64_t eventWord, int64_t mode)
{
    if (!direct(kAddr_Game_C07226))
    {
        if (eventWord == 0u)
        {
            const uint32_t selector = GA2_DISC_IS(EIGOU_2) && mode > 0 ? 9u : 7u;
            Game_SetMaterialName_C04057(::ga2::gptr<void>(::ga2::load<uint32_t>(kMaterialGlobal)),
                                                selector, 0u, 0u);
        }
        return 3u;
    }
    const uint32_t entry = kAddr_Game_C07226;
    const Frame f = begin(entry, 0x10u);
    const uint32_t sp = low(29);
    ::ga2::store<uint64_t>(sp, reg(31));
    if (reg(6) != 0u)
    {
        finish(f, GA2_DISC_IS(EIGOU_2) ? 0x48u : 0x28u);
        put32(2, 3u);
        return 3u;
    }
    uint32_t selector = 7u;
    uint32_t callOffset = 0x18u;
#if GA2_DISC_IS(EIGOU_2)
    callOffset = 0x38u;
    put32(2, 0x002f0000u); // BLEZ delay-slot LUI.
    if (static_cast<int64_t>(reg(7)) > 0)
    {
        selector = 9u;
        callOffset = 0x1cu;
    }
#else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(2, 0x002d0000u);
#else
    put32(2, 0x002f0000u);
#endif
#endif
    put32(5, selector);
    put32(4, ::ga2::load<uint32_t>(kMaterialGlobal));
    put32(7, 0u);
    const uint32_t material = low(4);
    const bool crossedEpoch = jal(entry, callOffset, kAddr_Game_SetMaterialName_C04057, [&] {
        setMaterialNameDirect(kAddr_Game_SetMaterialName_C04057, material, selector, 0u, 0u);
    });
#if GA2_DISC_IS(EIGOU_2)
    // The selector-7 JAL returns at +0x40, a separate generated dispatch
    // block. Its 8-cycle entry charge is needed only when an event epoch
    // interrupted the nested call; the uninterrupted path stays in the
    // current compiled execution and has no additional scheduler charge.
    if (callOffset == 0x38u && crossedEpoch) resumeSplitBlock(entry + 0x40u);
    if (callOffset == 0x1cu) put(31, ::ga2::load<uint64_t>(sp)); // branch delay restores saved ra.
#else
    (void)crossedEpoch;
#endif
    put32(2, 3u);
    finish(f, GA2_DISC_IS(EIGOU_2) ? 0x48u : 0x28u);
    (void)unused0; (void)unused1;
    return 3u;
}
#endif

// orig zettai 0x001f0c08, mugen-1 0x0020a030, mugen-2 0x001f26c0, eigou-1 0x00216658, eigou-2 0x0020ad90; cluster C03884
// Releases the left child when present, then detaches the node from its parent list.
void Game_C03884(::ga2::gptr<void> self)
{
    if (!direct(kAddr_Game_C03884))
    {
        const uint32_t parent = ::ga2::field<uint32_t>(self, 4u);
        if (::ga2::field<uint32_t>(self, 8u) != 0u)
        {
            C06598(self, ::ga2::gptr<void>(::ga2::field<uint32_t>(::ga2::gptr<void>(parent), 4u)));
            ::ga2::field<uint32_t>(self, 8u) = 0u;
            ::ga2::field<uint32_t>(::ga2::gptr<void>(parent), 8u) = parent;
            ::ga2::field<uint32_t>(::ga2::gptr<void>(parent), 4u) = 0u;
            ::ga2::field<uint32_t>(::ga2::gptr<void>(parent), 0xcu) = parent;
        }
        return;
    }
    const uint32_t entry = kAddr_Game_C03884;
    const Frame f = begin(entry, 0x10u, 8u);
    const uint32_t sp = low(29);
    ::ga2::store<uint64_t>(sp, reg(16)); ::ga2::store<uint64_t>(sp + 8u, reg(31));
    put(16, reg(4));
    put32(2, ::ga2::load<uint32_t>(low(16) + 8u));
    if (low(2) != 0u)
    {
        const uint32_t parent = ::ga2::load<uint32_t>(low(16) + 4u);
        put32(2, parent);
        put32(5, ::ga2::load<uint32_t>(low(2) + 4u)); // JAL delay slot.
        const uint32_t heap = low(16), node = low(5);
        const bool crossedEpoch = jal(entry, 0x20u, kAddr_C06598, [&] {
            C06598(::ga2::gptr<void>(heap), ::ga2::gptr<void>(node));
        });
        // All discs register the split epilogue at C06598 + 0x5c.
        // A resumed JAL already charged its dispatcher pass.
        if (!crossedEpoch)
        {
            resumeSplitBlock(kAddr_C06598 + 0x5cu);
            if (auto *resumed = ::ga2::g_env.ctx) resumed->pc = entry + 0x28u;
        }
        const uint32_t liveParent = ::ga2::load<uint32_t>(low(16) + 4u);
        put32(2, liveParent);
        ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)), 8u) = 0u;
        ::ga2::field<uint32_t>(::ga2::gptr<void>(liveParent), 8u) = liveParent;
        put32(3, liveParent);
        ::ga2::field<uint32_t>(::ga2::gptr<void>(low(3)), 4u) = 0u;
        put32(2, ::ga2::load<uint32_t>(low(16) + 4u));
        ::ga2::field<uint32_t>(::ga2::gptr<void>(low(2)), 0xcu) = low(2);
    }
    finish(f, 0x4cu, 0u);
}

// orig zettai 0x001da640, mugen-1 0x001f2ce0, mugen-2 0x001dc0e8, eigou-1 0x001fd018, eigou-2 0x001f38c0; cluster C03512
// Returns one while an active particle advances; nonpositive time releases the payload and clears the active word.
uint32_t Game_C03512(::ga2::gptr<void> self, float dt)
{
    if (!direct(kAddr_Game_C03512))
    {
        if (::ga2::field<uint32_t>(self, 0x20u) == 0u) return 0u;
        if (!(dt <= 0.0f))
        {
            ::ga2::field<uint32_t>(self, 0x24u) = 0u;
            ::ga2::field<float>(self, 0x28u) = dt;
            return 1u;
        }
        Game_C03528(::ga2::gptr<void>(::ga2::field<uint32_t>(self, 0x20u)));
        ::ga2::field<uint32_t>(self, 0x20u) = 0u;
        return 0u;
    }
    const uint32_t entry = kAddr_Game_C03512;
    const Frame f = begin(entry, 0x10u, 8u);
    const uint32_t sp = low(29);
    ::ga2::store<uint64_t>(sp, reg(16)); ::ga2::store<uint64_t>(sp + 8u, reg(31));
    put(16, reg(4));
    put32(4, ::ga2::load<uint32_t>(low(16) + 0x20u));
    if (low(4) == 0u)
    {
        put32(2, 0u); // BEQZ delay slot.
        finish(f, 0x50u, 0u);
        return 0u;
    }
    ::ga2::g_env.ctx->f[0] = 0.0f;
    const bool nonPositive = dt <= 0.0f; // C.LE.S $f12,$f0 is false for NaN.
    if (nonPositive) ::ga2::g_env.ctx->fcr31 |= (1u << 23);
    else ::ga2::g_env.ctx->fcr31 &= ~(1u << 23);
    put32(2, 1u); // BC1T delay slot runs for both outcomes.
    if (nonPositive)
    {
        const uint32_t payload = low(4);
        jal(entry, 0x38u, kAddr_Game_C03528, [&] {
            Game_C03528(::ga2::gptr<void>(payload));
        });
        ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)), 0x20u) = 0u;
        put32(2, 0u);
        finish(f, 0x50u, 0u);
        return 0u;
    }
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16)), 0x24u) = 0u;
    ::ga2::field<float>(::ga2::gptr<void>(low(16)), 0x28u) = dt;
    put32(2, 1u);
    finish(f, 0x50u, 0u);
    return 1u;
}

// orig zettai 0x001fc8b8, mugen-1 0x00215e68, mugen-2 0x001fe360, eigou-1 0x002227e0, eigou-2 0x00216bc8; cluster C04032
// Selects the last list node and writes the supplied byte only when that node's type word is two.
void Game_C04032(::ga2::gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t byteOffset = 0x57u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t byteOffset = 0x73u;
#else
    constexpr uint32_t byteOffset = 0x63u;
#endif
    if (!direct(kAddr_Game_C04032))
    {
        const uint32_t list = ::ga2::field<uint32_t>(self, 4u);
        const uint32_t count = Game_GetWord18(::ga2::gptr<void>(list));
        if (count == 0u) return;
        const uint32_t node = Common_ListNodeAt(::ga2::gptr<void>(list), count - 1u).addr;
        if (::ga2::load<uint16_t>(node + 0xau) == 2u)
            ::ga2::store<uint8_t>(node + byteOffset, static_cast<uint8_t>(value));
        return;
    }
    const uint32_t entry = kAddr_Game_C04032;
    const Frame f = begin(entry, 0x20u, 0x10u);
    const uint32_t sp = low(29);
    ::ga2::store<uint64_t>(sp, reg(16)); ::ga2::store<uint64_t>(sp + 8u, reg(17));
    ::ga2::store<uint64_t>(sp + 0x10u, reg(31));
    put(16, reg(4)); put(17, reg(5));
    const uint32_t list = ::ga2::load<uint32_t>(low(16) + 4u);
    put32(4, list);
    jal(entry, 0x18u, kAddr_Game_GetWord18, [&] {
        const uint32_t count = Game_GetWord18(::ga2::gptr<void>(low(4)));
        put32(2, count);
    });
    const uint32_t count = low(2);
    put32(5, count - 1u); // BEQZ delay slot computes count-1 even on the empty path.
    if (count != 0u)
    {
        put32(4, list); // second JAL delay slot.
        const uint32_t index = low(5);
        jal(entry, 0x28u, kAddr_Common_ListNodeAt, [&] {
            const uint32_t node = Common_ListNodeAt(::ga2::gptr<void>(low(4)), index).addr;
            const uint32_t countLive = ::ga2::load<uint32_t>(list + 0x18u);
            const bool backward = (countLive >> 1u) < index;
            const uint32_t adjusted = backward ? (countLive - index) - 1u : index;
            const uint32_t sentinel = list + 0x10u;
            put32(6, sentinel);
            if (backward)
            {
                put32(4, ::ga2::load<uint32_t>(sentinel + 4u));
                put32(3, 0u);
            }
            else
            {
                uint32_t previous = ::ga2::load<uint32_t>(sentinel);
                for (uint32_t step = 0; step < index; ++step)
                {
                    const uint32_t next = ::ga2::load<uint32_t>(previous);
                    put32(4, next);
                    put32(2, previous);
                    put32(3, step + 1u);
                    auto *ctx = ::ga2::g_env.ctx;
                    ctx->branch_pc = kAddr_Common_ListNodeAt + 0x4cu;
                    ctx->in_delay_slot = false;
                    ctx->pc = kAddr_Common_ListNodeAt + 0x30u;
                    if (::ga2::g_env.runtime) ::ga2::abi::spin(32u);
                    previous = next;
                }
            }
            put32(2, node);
            put32(4, node);
            put32(5, adjusted);
        });
        put32(3, 2u);
        put(4, reg(2));
        put32(2, ::ga2::load<uint16_t>(low(4) + 0xau));
        if (low(2) == 2u)
            ::ga2::store<uint8_t>(low(4) + byteOffset, static_cast<uint8_t>(low(17)));
    }
    finish(f, 0x50u, 0u, 8u);
}

GA2_END_DISC_NS
