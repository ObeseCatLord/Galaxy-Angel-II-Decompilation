#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }

    uint32_t reg32(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[r]));
    }

    uint64_t sx32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void set64(R5900Context &ctx, unsigned r, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[r], value);
    }

    void set32(R5900Context &ctx, unsigned r, uint32_t value)
    {
        set64(ctx, r, sx32(value));
    }

    template<class Invoke>
    void directCall(bool active, uint32_t entry, uint32_t callOffset, uint32_t resumeOffset,
                    uint32_t target, Invoke &&invoke)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        if (!ctx || !active)
        {
            invoke();
            return;
        }

        uint64_t epoch = 0;
        if (runtime)
            epoch = runtime->eeScheduler().fiberEpoch();
        ctx->pc = target;
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        if (runtime)
            ::ga2::abi::spin(8u);

        ctx = ::ga2::g_env.ctx;
        invoke();
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        ctx->pc = entry + resumeOffset;
        if (runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
    }

    void nestedLoopCheckpoint(R5900Context *&ctx, uint32_t pc, uint32_t branch)
    {
        auto *runtime = ::ga2::g_env.runtime;
        ctx->pc = pc;
        ctx->branch_pc = branch;
        ctx->in_delay_slot = false;
        if (!runtime)
            return;
        auto &scheduler = runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    // Local copy of w_call_g2.cpp's tested direct C00554 state adapter. Keep its
    // branch offsets tied to generated52, and adapt only the scheduler-null case.
    int32_t callCgSetVisibleFromContext(uint32_t callee)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t manager = reg32(*ctx, 4u);
        const uint32_t object = reg32(*ctx, 5u);
        const int32_t flag = static_cast<int32_t>(reg32(*ctx, 6u));
        const uint32_t kind = object ? ::ga2::field<uint32_t>(::ga2::gptr<void>(object), 8u) : 0u;
        const uint32_t returnPc = reg32(*ctx, 31u);
        uint32_t result = 0u;
        if (object && kind == 4u)
        {
            const auto obj = ::ga2::gptr<void>(object);
            uint32_t flags = ::ga2::field<uint32_t>(obj, 0x10u);
            flags = flag == 0 ? flags & 0xdfffffffu : flags | 0x20000000u;
            flags = flag == 0 ? flags & 0xfffffff8u : flags | 0x800u;
            ::ga2::field<uint32_t>(obj, 0x10u) = flags;
            const uint32_t desc = ::ga2::field<uint32_t>(obj, 0x28u);
            const uint32_t count = ::ga2::field<uint32_t>(::ga2::gptr<void>(desc), 0x14u);
            uint32_t parts = ::ga2::field<uint32_t>(obj, 0x2cu);
            set32(*ctx, 7u, count);
            set32(*ctx, 6u, 0u);
            if (count)
            {
                set32(*ctx, 8u, flag == 0 ? 0xdfffffffu : 0x20000000u);
                set32(*ctx, 3u, parts);
            }
            else
                set32(*ctx, 3u, flag == 0 ? 0xfffffff8u : 4u);
            for (uint32_t i = 0; i < count; ++i)
            {
                parts = ::ga2::field<uint32_t>(obj, 0x2cu);
                const uint32_t part = ::ga2::load<uint32_t>(parts + i * 4u);
                set32(*ctx, 2u, parts + i * 4u);
                set32(*ctx, 6u, i + 1u);
                set32(*ctx, 3u, part);
                set32(*ctx, 4u, i + 1u < count ? 1u : 0u);
                ctx->branch_pc = callee + (flag == 0 ? 0xe0u : 0x90u);
                if (part)
                {
                    uint32_t partFlags = ::ga2::field<uint32_t>(::ga2::gptr<void>(part), 0x10u);
                    partFlags = flag == 0 ? partFlags & 0xdfffffffu : partFlags | 0x20000000u;
                    ::ga2::field<uint32_t>(::ga2::gptr<void>(part), 0x10u) = partFlags;
                    set32(*ctx, 2u, partFlags);
                }
                if (i + 1u < count)
                {
                    set32(*ctx, 3u, ::ga2::field<uint32_t>(obj, 0x2cu));
                    nestedLoopCheckpoint(ctx, callee + (flag == 0 ? 0xd0u : 0x80u),
                                         callee + (flag == 0 ? 0xf4u : 0xa4u));
                }
            }
            set32(*ctx, 2u, 1u);
            ctx->branch_pc = count == 0u ? callee + (flag == 0 ? 0xb8u : 0x70u)
                                         : callee + (flag == 0 ? 0xe0u : 0xacu);
            result = 1u;
        }
        else
            result = Cg_SetVisible(::ga2::gptr<void>(manager), ::ga2::gptr<void>(object), flag);

        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, result);
        if (!object)
            ctx->branch_pc = callee;
        else if (kind != 4u)
        {
            set32(*ctx, 3u, kind);
            ctx->branch_pc = callee + 0x3cu;
        }
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
        return static_cast<int32_t>(result);
    }

    int32_t dispatchCgSetVisible(uint32_t caller, uint32_t callOffset, uint32_t resumeOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set32(*ctx, 31u, caller + resumeOffset);
        ctx->pc = kAddr_Cg_SetVisible;
        ctx->branch_pc = caller + callOffset;
        ctx->in_delay_slot = false;
        int32_t result = 0;
        directCall(true, caller, callOffset, resumeOffset, kAddr_Cg_SetVisible,
                   [&] { result = callCgSetVisibleFromContext(kAddr_Cg_SetVisible); });
        return result;
    }

    uint32_t holderOffset()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
        return 0xc6cu;
#else
        return 0xb00u;
#endif
    }

    uint32_t managerOffset()
    {
#if GA2_DISC_IS(EIGOU_1)
        return 0x500u;
#else
        return 0x460u;
#endif
    }

    uint32_t recordOffset()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0x828u;
#elif GA2_DISC_IS(EIGOU_1)
        return 0xeccu;
#else
        return 0xce0u;
#endif
    }

    uint32_t c01893InContext()
    {
        constexpr uint32_t entry = kAddr_Game_HideSavedCgEntry_C01893;
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t self = reg32(*ctx, 4u);
        const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
        const uint64_t savedS0 = reg64(*ctx, 16u);
        const uint64_t savedRa = reg64(*ctx, 31u);
        set32(*ctx, 29u, frame);
        ::ga2::store<uint64_t>(frame, savedS0);
        set64(*ctx, 16u, sx32(self));
        ::ga2::store<uint64_t>(frame + 8u, savedRa);
        const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
        int32_t result = 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        set32(*ctx, 2u, kData_GameObjectPtr_C02874_2cca6c & 0xffff0000u);
        set32(*ctx, 4u, root);
        directCall(true, entry, 0x18u, 0x20u, kAddr_Game_GetWord458, [&] {
            ctx = ::ga2::g_env.ctx;
            set32(*ctx, 2u, Game_GetWord458(::ga2::gptr<void>(reg32(*ctx, 4u))));
        });
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 5u, ::ga2::load<uint32_t>(self + 0x160u));
        set32(*ctx, 4u, reg32(*ctx, 2u));
        set32(*ctx, 6u, 0u);
        result = dispatchCgSetVisible(entry, 0x28u, 0x30u);
        ctx = ::ga2::g_env.ctx;
        ::ga2::store<uint32_t>(self + 0x168u, 0u);
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
        set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
        set32(*ctx, 29u, frame + 0x10u);
        ctx->branch_pc = entry + 0x3cu;
#else
        set32(*ctx, 2u, kData_GameObjectPtr_C02874_2cca6c & 0xffff0000u);
        set32(*ctx, 6u, 0u);
        set32(*ctx, 3u, root);
        set32(*ctx, 5u, ::ga2::load<uint32_t>(self + 0x160u));
        set32(*ctx, 4u, ::ga2::load<uint32_t>(root + managerOffset()));
        result = dispatchCgSetVisible(entry, 0x20u, 0x28u);
        ctx = ::ga2::g_env.ctx;
        ::ga2::store<uint32_t>(self + 0x168u, 0u);
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
        set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
        set32(*ctx, 29u, frame + 0x10u);
        ctx->branch_pc = entry + 0x34u;
#endif
        ctx->pc = static_cast<uint32_t>(reg64(*ctx, 31u));
        ctx->in_delay_slot = false;
        return static_cast<uint32_t>(result);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kC06837Address = kAddr_Game_C06837;
#endif

}

// orig zettai 0x001be170, mugen-1 0x001c1320, mugen-2 0x001bfc10, eigou-1 0x001c8598, eigou-2 0x001c1eb8; cluster C02890
// Stores C01892's result at the nested record and marks the game object's +0x184 word.
uint32_t Game_C02890()
{
    constexpr uint32_t entry = kAddr_Game_C02890;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t objectOffset = 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t objectOffset = 0xc6cu;
#else
    constexpr uint32_t objectOffset = 0xb00u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const uint32_t frame = direct ? reg32(*ctx, 29u) - 0x10u : 0u;
    const uint64_t savedS0 = direct ? reg64(*ctx, 16u) : 0u;
    const uint64_t savedRa = direct ? reg64(*ctx, 31u) : 0u;
    const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    const uint32_t record = ::ga2::load<uint32_t>(root + recordOffset());

    if (direct)
    {
        set32(*ctx, 29u, frame);
        ::ga2::store<uint64_t>(frame, savedS0);
        const uint32_t globalAddress = kData_GameObjectPtr_C02874_2cca6c;
        set32(*ctx, 16u, globalAddress);
        ::ga2::store<uint64_t>(frame + 8u, savedRa);
        set32(*ctx, 2u, root);
        set32(*ctx, 31u, entry + 0x20u);
        set32(*ctx, 4u, record); // lw a0,0x828(v0), the JAL delay instruction
        ctx->branch_pc = entry + 0x18u;
        ctx->pc = kAddr_Game_StoreReturnValue_C01892;
        ctx->in_delay_slot = false;
    }

    int32_t result = 1;
    directCall(direct, entry, 0x18u, 0x20u, kAddr_Game_StoreReturnValue_C01892, [&] {
        auto *live = ::ga2::g_env.ctx;
        if (live && direct)
            set32(*live, 4u, record); // C02890's JAL delay-slot load is the callee argument.
        result = Game_StoreReturnValue_C01892(::ga2::gptr<void>(record));
        if (live && direct)
        {
            ::ga2::store<uint32_t>(record + 0x168u, static_cast<uint32_t>(result));
            set32(*live, 2u, static_cast<uint32_t>(result));
        }
    });

    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t liveRoot = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
        set32(*ctx, 4u, liveRoot);
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
        set32(*ctx, 5u, 1u);
        const uint32_t object = ::ga2::load<uint32_t>(liveRoot + objectOffset);
        set32(*ctx, 3u, object);
        set64(*ctx, 2u, 0u);
        set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
        ::ga2::store<uint32_t>(object + 0x184u, 1u);
        const uint32_t returnPc = reg32(*ctx, 31u);
        set32(*ctx, 29u, frame + 0x10u); // jr delay slot
        ctx->branch_pc = entry + 0x3cu;
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
    }
    else
    {
        const uint32_t object = ::ga2::load<uint32_t>(root + objectOffset);
        ::ga2::store<uint32_t>(object + 0x184u, 1u);
    }
    return 0u;
}

// orig zettai 0x001be1b8, mugen-1 0x001c1368, mugen-2 0x001bfc58, eigou-1 0x001c85e0, eigou-2 0x001c1f00; cluster C02891
// Calls C01893 for the saved record, then clears the model collision cache word.
uint32_t Game_C02891()
{
    constexpr uint32_t entry = kAddr_Game_C02891;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    const uint32_t record = ::ga2::load<uint32_t>(root + recordOffset());
    if (!direct)
    {
        (void)Game_HideSavedCgEntry_C01893(::ga2::gptr<void>(record));
        const uint32_t holder = ::ga2::load<uint32_t>(root + holderOffset());
        ::ga2::store<uint32_t>(holder + 0x184u, 0u);
        return 0u;
    }

    const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
    const uint64_t savedS0 = reg64(*ctx, 16u);
    const uint64_t savedRa = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, savedS0);
    set32(*ctx, 16u, kData_GameObjectPtr_C02874_2cca6c);
    ::ga2::store<uint64_t>(frame + 8u, savedRa);
    set32(*ctx, 2u, root);
    set32(*ctx, 31u, entry + 0x20u);
    set32(*ctx, 4u, record); // JAL delay load from root+0x828
    directCall(true, entry, 0x18u, 0x20u, kAddr_Game_HideSavedCgEntry_C01893,
               [&] {
                   ctx = ::ga2::g_env.ctx;
                   set32(*ctx, 4u, record); // C02891's JAL delay-slot load.
                   (void)c01893InContext();
               });

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveRoot = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    set32(*ctx, 4u, liveRoot);
    set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
    set64(*ctx, 2u, 0u);
    const uint32_t holder = ::ga2::load<uint32_t>(liveRoot + holderOffset());
    set32(*ctx, 3u, holder);
    set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    ::ga2::store<uint32_t>(holder + 0x184u, 0u);
    const uint32_t returnPc = reg32(*ctx, 31u);
    set32(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x38u;
    ctx->pc = returnPc;
    ctx->in_delay_slot = false;
    return 0u;
}

// orig zettai 0x001bf380, mugen-1 0x001c2e18, mugen-2 0x001c0e20, eigou-1 0x001ca3b8, eigou-2 0x001c39b0; cluster C02954
// Gets the manager (through C06823 on Zettai/Mugen 2) and calls C00554 for self+0x60.
void Game_C02954(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_C02954;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    if (!direct)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t manager = Game_GetWord458(::ga2::gptr<void>(root));
#else
        const uint32_t manager = ::ga2::load<uint32_t>(root + managerOffset());
#endif
        const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x60u);
        (void)Cg_SetVisible(::ga2::gptr<void>(manager), ::ga2::gptr<void>(object), 0);
        return;
    }

    const uint32_t liveSelf = reg32(*ctx, 4u);
    const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint64_t savedS0 = reg64(*ctx, 16u);
    const uint64_t savedRa = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, savedS0);
    set32(*ctx, 2u, kData_GameObjectPtr_C02874_2cca6c & 0xffff0000u);
    set32(*ctx, 16u, liveSelf + 0x60u);
    set32(*ctx, 4u, root);
    ::ga2::store<uint64_t>(frame + 8u, savedRa);
    set32(*ctx, 5u, ::ga2::load<uint32_t>(liveSelf + 0x60u)); // JAL delay slot
    set32(*ctx, 31u, entry + 0x20u);
    directCall(true, entry, 0x18u, 0x20u, kAddr_Game_GetWord458, [&] {
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, Game_GetWord458(::ga2::gptr<void>(reg32(*ctx, 4u))));
    });
    ctx = ::ga2::g_env.ctx;
    set64(*ctx, 4u, reg64(*ctx, 2u));
    set32(*ctx, 6u, 0u);
    set32(*ctx, 31u, entry + 0x30u);
    (void)dispatchCgSetVisible(entry, 0x28u, 0x30u);
    ctx = ::ga2::g_env.ctx;
    set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
    const uint32_t returnPc = reg32(*ctx, 31u);
    set32(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x38u;
#else
    const uint64_t savedRa = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    set32(*ctx, 2u, kData_GameObjectPtr_C02874_2cca6c & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, savedRa);
    set32(*ctx, 6u, 0u);
    set32(*ctx, 3u, root);
    set32(*ctx, 5u, ::ga2::load<uint32_t>(liveSelf + 0x60u));
    set32(*ctx, 4u, ::ga2::load<uint32_t>(root + managerOffset())); // JAL delay slot
    set32(*ctx, 31u, entry + 0x20u);
    (void)dispatchCgSetVisible(entry, 0x18u, 0x20u);
    ctx = ::ga2::g_env.ctx;
    set64(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    const uint32_t returnPc = reg32(*ctx, 31u);
    set32(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x24u;
#endif
    ctx->pc = returnPc;
    ctx->in_delay_slot = false;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0016cb90, mugen-2 0x0016e630; cluster C06836
// Calls C00554 when the selector matches or the third argument is nonzero.
void Game_C06836(::ga2::gptr<void> self, int64_t selector, int64_t gate)
{
    constexpr uint32_t entry = kAddr_Game_C06836;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    if (!direct)
    {
        if (ctx) set32(*ctx, 2u, 0x002d0000u); // LUI in the branch delay slot
        const uint32_t value = ::ga2::load<uint32_t>(self.addr + 0x16cu);
        if (sx32(value) == static_cast<uint64_t>(selector) || gate != 0)
        {
            const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
            const uint32_t manager = Game_GetWord458(::ga2::gptr<void>(root));
            const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x160u);
            const uint32_t visible = Cg_SetVisible(::ga2::gptr<void>(manager), ::ga2::gptr<void>(object), 0);
            if (ctx) set32(*ctx, 2u, visible);
        }
        return;
    }

    const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
    const uint64_t savedS0 = reg64(*ctx, 16u);
    const uint64_t savedRa = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, savedS0);
    set64(*ctx, 16u, reg64(*ctx, 4u));
    ::ga2::store<uint64_t>(frame + 8u, savedRa);
    const uint32_t value = ::ga2::load<uint32_t>(reg32(*ctx, 16u) + 0x16cu);
    set32(*ctx, 2u, 0x002d0000u); // LUI in the BEQ delay slot
    const bool call = sx32(value) == reg64(*ctx, 5u) || reg64(*ctx, 6u) != 0u;
    if (!call)
    {
        set64(*ctx, 16u, ::ga2::load<uint64_t>(frame)); // taken BEQL delay load
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
        const uint32_t returnPc = reg32(*ctx, 31u);
        set32(*ctx, 29u, frame + 0x10u);
        ctx->branch_pc = entry + 0x44u;
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
        return;
    }

    const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    set32(*ctx, 31u, entry + 0x2cu);
    set32(*ctx, 4u, root); // JAL delay lw from the global slot
    directCall(true, entry, 0x24u, 0x2cu, kAddr_Game_GetWord458, [&] {
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, Game_GetWord458(::ga2::gptr<void>(reg32(*ctx, 4u))));
    });
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 5u, ::ga2::load<uint32_t>(reg32(*ctx, 16u) + 0x160u));
    set64(*ctx, 4u, reg64(*ctx, 2u));
    set32(*ctx, 6u, 0u); // C00554 JAL delay slot
    set32(*ctx, 31u, entry + 0x3cu);
    (void)dispatchCgSetVisible(entry, 0x34u, 0x3cu);
    ctx = ::ga2::g_env.ctx;
    set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
    const uint32_t returnPc = reg32(*ctx, 31u);
    set32(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x44u;
    ctx->pc = returnPc;
    ctx->in_delay_slot = false;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0016cbe0, mugen-2 0x0016e680; cluster C06837
// Gets the manager through C06823, then tail-jumps to C00601 with self+0x160.
uint32_t Game_C06837(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kC06837Address;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const uint32_t root = ::ga2::load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);

    if (direct)
    {
        const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
        ::ga2::store<uint64_t>(frame, reg64(*ctx, 16u));
        ::ga2::store<uint64_t>(frame + 8u, reg64(*ctx, 31u));
        set32(*ctx, 29u, frame);
        set64(*ctx, 16u, reg64(*ctx, 4u));
        set32(*ctx, 2u, 0x002d0000u); // LUI v0,0x2d
        set32(*ctx, 4u, root);        // lw a0,global(v0)
        set32(*ctx, 31u, entry + 0x20u);
        set32(*ctx, 5u, ::ga2::load<uint32_t>(self.addr + 0x160u)); // JAL delay slot
        ctx->branch_pc = entry + 0x18u;
        ctx->pc = kAddr_Game_GetWord458;
        ctx->in_delay_slot = false;
    }

    uint32_t manager = 0u;
    directCall(direct, entry, 0x18u, 0x20u, kAddr_Game_GetWord458, [&] {
        auto *live = ::ga2::g_env.ctx;
        const uint32_t game = live && direct ? reg32(*live, 4u) : root;
        manager = Game_GetWord458(::ga2::gptr<void>(game));
        if (live && direct)
            set32(*live, 2u, manager);
    });

    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t frame = reg32(*ctx, 29u);
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
        set64(*ctx, 4u, reg64(*ctx, 2u)); // daddu a0,v0,zero
        set64(*ctx, 16u, ::ga2::load<uint64_t>(frame));
        set32(*ctx, 29u, frame + 0x10u); // J delay slot restores sp
        ctx->branch_pc = entry + 0x30u;
        ctx->pc = kAddr_Cg_TestVisible;
        ctx->in_delay_slot = false;
    }

    const uint32_t object = direct ? reg32(*::ga2::g_env.ctx, 5u)
                                   : ::ga2::load<uint32_t>(self.addr + 0x160u);
    const uint32_t visible = Cg_TestVisible(::ga2::gptr<void>(manager), ::ga2::gptr<void>(object));
    if (direct)
    {
        ctx = ::ga2::g_env.ctx;
        if (object != 0u)
            set32(*ctx, 3u, 0x20000000u); // C00601's LUI v1; null branch skips it
        set32(*ctx, 2u, visible);
        // C00601's entry BEQ is its last branch on both null and visible paths.
        ctx->branch_pc = kAddr_Cg_TestVisible;
        ctx->in_delay_slot = false;
        ctx->pc = reg32(*ctx, 31u);
    }
    return visible;
}
#endif

GA2_END_DISC_NS
