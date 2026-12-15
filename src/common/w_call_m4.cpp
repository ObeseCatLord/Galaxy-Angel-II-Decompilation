#include "ga2gen.h"

#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void Game_SetFourWordsOne_C01747(::ga2::gptr<void> self);
void Game_SetFourWordsOne_C01751(::ga2::gptr<void> self);
void Game_InitWordBlock_C01743(::ga2::gptr<void> self);
void Game_ClearMapAttributeRecords_C01744(::ga2::gptr<void> self);
void Game_ClearMapAttributeTail_C01748(::ga2::gptr<void> self);
void ShortC1_C01752(::ga2::gptr<void> self);
void ShortC1_C01505(::ga2::gptr<void> self);
void ShortC1_C01506(::ga2::gptr<void> self);
void Common_SetDeviceFlagWord(int32_t idx, uint32_t value);
uint32_t Game_GetWord1F0(::ga2::gptr<void> self);
int32_t Game_GetWord_C01540(::ga2::gptr<void> self);

namespace
{
    using ::ga2::gptr;

    uint64_t reg(const R5900Context &ctx, unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
    }
    uint32_t word(const R5900Context &ctx, unsigned n)
    {
        return static_cast<uint32_t>(reg(ctx, n));
    }
    uint64_t sx(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void set(R5900Context &ctx, unsigned n, uint64_t v)
    {
        ::ga2::abi::setScalarReg(ctx.r[n], static_cast<int64_t>(v));
    }
    void set32(R5900Context &ctx, unsigned n, uint32_t v) { set(ctx, n, sx(v)); }

    struct Frame
    {
        uint32_t entry;
        uint32_t sp;
        uint64_t ra;
        uint64_t s0;
    };
    Frame begin(R5900Context &ctx, uint32_t entry)
    {
        const uint32_t oldSp = word(ctx, 29u);
        const Frame f{entry, oldSp - 0x10u, reg(ctx, 31u), reg(ctx, 16u)};
        ctx.pc = entry;
        set32(ctx, 29u, f.sp);
        ::ga2::store<uint64_t>(f.sp, f.s0);
        ::ga2::store<uint64_t>(f.sp + 8u, f.ra);
        return f;
    }
    void finish(R5900Context &ctx, const Frame &f, uint32_t jrOffset)
    {
        const uint64_t s0 = ::ga2::load<uint64_t>(f.sp);
        const uint64_t ra = ::ga2::load<uint64_t>(f.sp + 8u);
        set(ctx, 16u, s0);
        set(ctx, 31u, ra);
        set32(ctx, 29u, f.sp + 0x10u);
        ctx.branch_pc = f.entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = static_cast<uint32_t>(ra);
    }

    template<class Fn>
    void call(const Frame &f, uint32_t jalOffset, uint32_t target,
              uint32_t arg0, Fn &&fn, int32_t arg1 = -1)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t jal = f.entry + jalOffset;
        const uint32_t continuation = jal + 8u;
        set32(*ctx, 4u, arg0); // The wrapper's lw a0 in the JAL delay slot.
        if (arg1 >= 0) set32(*ctx, 5u, static_cast<uint32_t>(arg1));
        set32(*ctx, 31u, continuation);
        ctx->branch_pc = jal;
        ctx->in_delay_slot = false;
        ctx->pc = target;

        PS2Runtime *runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        fn();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = continuation;
        ctx->in_delay_slot = false;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
            !runtime->eeScheduler().fiberVirtualPass(ctx))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDeviceFlagLui = 0x002b0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kDeviceFlagLui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDeviceFlagLui = 0x002c0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDeviceFlagLui = 0x002e0000u;
#else
    constexpr uint32_t kDeviceFlagLui = 0x002d0000u;
#endif

    void setFlag(const Frame &f, uint32_t jalOffset, uint32_t value)
    {
        call(f, jalOffset, kAddr_Common_SetDeviceFlagWord, 0u, [] {
            auto *ctx = ::ga2::g_env.ctx;
            const uint32_t index = word(*ctx, 4u);
            const uint32_t flag = word(*ctx, 5u);
            // Match C00633's SLL a0,2; LUI at,disc-page; ADDU at,at,a0.
            set32(*ctx, 4u, index << 2);
            set32(*ctx, 1u, kDeviceFlagLui);
            set32(*ctx, 1u, word(*ctx, 1u) + word(*ctx, 4u));
            Common_SetDeviceFlagWord(static_cast<int32_t>(index), flag);
        }, static_cast<int32_t>(value));
    }

    uint32_t gameRoot()
    {
#if GA2_DISC_IS(ZETTAI)
        return ::ga2::load<uint32_t>(0x002cca6cu);
#elif GA2_DISC_IS(MUGEN_1)
        return ::ga2::load<uint32_t>(0x002e8fbcu);
#elif GA2_DISC_IS(MUGEN_2)
        return ::ga2::load<uint32_t>(0x002ce58cu);
#elif GA2_DISC_IS(EIGOU_1)
        return ::ga2::load<uint32_t>(0x002f7070u);
#else
        return ::ga2::load<uint32_t>(0x002ea06cu);
#endif
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kRootAddress = GA2_DISC_IS(ZETTAI) ? 0x002cca6cu : 0x002ce58cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kRootAddress = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRootAddress = 0x002f7070u;
#else
    constexpr uint32_t kRootAddress = 0x002ea06cu;
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kWordBlockEnd = 0x7a0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kWordBlockEnd = 0x7a0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWordBlockEnd = 0xe44u;
#else
    constexpr uint32_t kWordBlockEnd = 0xc58u;
#endif

    void finishWrapper(R5900Context &ctx, const Frame &f, uint32_t jrOffset)
    {
        set32(ctx, 2u, 0u);
        finish(ctx, f, jrOffset);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bddd8, mugen-2 0x001bf878; cluster C07165
// Initializes the two four-word flags and enables device flag word zero.
uint64_t Game_InitModelColorCache_C07165()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_InitModelColorCache_C07165)
    {
        Game_SetFourWordsOne_C01747(gptr<void>(gameRoot()));
        Game_SetFourWordsOne_C01751(gptr<void>(gameRoot()));
        Common_SetDeviceFlagWord(0, 1u);
        return 0u;
    }
    const Frame f = begin(*ctx, kAddr_Game_InitModelColorCache_C07165);
    set32(*ctx, 16u, kRootAddress);
    call(f, 0x14u, kAddr_Game_SetFourWordsOne_C01747, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_SetFourWordsOne_C01747(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x1cu, kAddr_Game_SetFourWordsOne_C01751, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_SetFourWordsOne_C01751(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    setFlag(f, 0x28u, 1u);
    finishWrapper(*::ga2::g_env.ctx, f, 0x3cu);
    return 0u;
}

// orig zettai 0x001bde20, mugen-2 0x001bf8c0; cluster C07166
// Clears the four-word tail and device flag word zero.
uint64_t Game_ClearModelColorCache_C07166()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ClearModelColorCache_C07166)
    {
        Game_ClearMapAttributeTail_C01748(gptr<void>(gameRoot()));
        ShortC1_C01752(gptr<void>(gameRoot()));
        Common_SetDeviceFlagWord(0, 0u);
        return 0u;
    }
    const Frame f = begin(*ctx, kAddr_Game_ClearModelColorCache_C07166);
    set32(*ctx, 16u, kRootAddress);
    call(f, 0x14u, kAddr_Game_ClearMapAttributeTail_C01748, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_ClearMapAttributeTail_C01748(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x1cu, kAddr_ShortC1_C01752, ::ga2::load<uint32_t>(kRootAddress), [&] {
        ShortC1_C01752(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    setFlag(f, 0x28u, 0u);
    finishWrapper(*::ga2::g_env.ctx, f, 0x3cu);
    return 0u;
}

// orig zettai 0x001bd3f0, mugen-2 0x001bee90; cluster C07156
// Clears the map record ranges and disables device flag word zero.
uint64_t Game_ClearModelColorRecords_C07156()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ClearModelColorRecords_C07156)
    {
        Game_ClearMapAttributeRecords_C01744(gptr<void>(gameRoot()));
        Game_ClearMapAttributeTail_C01748(gptr<void>(gameRoot()));
        ShortC1_C01752(gptr<void>(gameRoot()));
        Common_SetDeviceFlagWord(0, 0u);
        return 0u;
    }
    const Frame f = begin(*ctx, kAddr_Game_ClearModelColorRecords_C07156);
    set32(*ctx, 16u, kRootAddress);
    call(f, 0x14u, kAddr_Game_ClearMapAttributeRecords_C01744, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_ClearMapAttributeRecords_C01744(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x1cu, kAddr_Game_ClearMapAttributeTail_C01748, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_ClearMapAttributeTail_C01748(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x24u, kAddr_ShortC1_C01752, ::ga2::load<uint32_t>(kRootAddress), [&] {
        ShortC1_C01752(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    setFlag(f, 0x30u, 0u);
    finishWrapper(*::ga2::g_env.ctx, f, 0x44u);
    return 0u;
}

#endif
// orig zettai 0x001bd3a0, mugen-1 0x001c0670, mugen-2 0x001bee40, eigou-1 0x001c78c8, eigou-2 0x001c1208; cluster C02853
// Initializes the main word ranges, optional secondary block, and device flag word zero.
uint64_t Game_InitModelColorRecords_C02853()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t root = gameRoot();
    if (!ctx || ctx->pc != kAddr_Game_InitModelColorRecords_C02853)
    {
        Game_InitWordBlock_C01743(gptr<void>(root));
        Game_SetFourWordsOne_C01747(gptr<void>(gameRoot()));
        Game_SetFourWordsOne_C01751(gptr<void>(gameRoot()));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t linkOff = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
        ShortC1_C01505(gptr<void>(::ga2::load<uint32_t>(gameRoot() + linkOff)));
#endif
        Common_SetDeviceFlagWord(0, 1u);
        return 0u;
    }
    const Frame f = begin(*ctx, kAddr_Game_InitModelColorRecords_C02853);
    set32(*ctx, 16u, kRootAddress);
    call(f, 0x14u, kAddr_Game_InitWordBlock_C01743, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_InitWordBlock_C01743(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x1cu, kAddr_Game_SetFourWordsOne_C01747, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_SetFourWordsOne_C01747(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x24u, kAddr_Game_SetFourWordsOne_C01751, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_SetFourWordsOne_C01751(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t linkOff = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
    auto *live = ::ga2::g_env.ctx;
    set32(*live, 2u, ::ga2::load<uint32_t>(kRootAddress)); // lw v0,0(s0), before the nested JAL.
    call(f, 0x30u, kAddr_ShortC1_C01505, ::ga2::load<uint32_t>(word(*live, 2u) + linkOff), [&] {
        ShortC1_C01505(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
#endif
    setFlag(f, GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x30u : 0x3cu, 1u);
    finishWrapper(*::ga2::g_env.ctx, f,
                  GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x44u : 0x50u);
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c06c8, eigou-1 0x001c7920, eigou-2 0x001c1260; cluster C02854
// Clears the main ranges, nested block, and four-word tail.
uint64_t Game_ClearModelColorRecords_C02854()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t root = gameRoot();
    if (!ctx || ctx->pc != kAddr_Game_ClearModelColorRecords_C02854)
    {
        Game_ClearMapAttributeRecords_C01744(gptr<void>(gameRoot()));
        const uint32_t linkOff = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
        ShortC1_C01506(gptr<void>(::ga2::load<uint32_t>(gameRoot() + linkOff)));
        Game_ClearMapAttributeTail_C01748(gptr<void>(gameRoot()));
        ShortC1_C01752(gptr<void>(gameRoot()));
        return 0u;
    }
    const Frame f = begin(*ctx, kAddr_Game_ClearModelColorRecords_C02854);
    set32(*ctx, 16u, kRootAddress);
    call(f, 0x14u, kAddr_Game_ClearMapAttributeRecords_C01744, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_ClearMapAttributeRecords_C01744(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    constexpr uint32_t linkOff = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
    auto *live = ::ga2::g_env.ctx;
    set32(*live, 2u, ::ga2::load<uint32_t>(kRootAddress));
    call(f, 0x20u, kAddr_ShortC1_C01506, ::ga2::load<uint32_t>(word(*live, 2u) + linkOff), [&] {
        ShortC1_C01506(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x2cu, kAddr_Game_ClearMapAttributeTail_C01748, ::ga2::load<uint32_t>(kRootAddress), [&] {
        Game_ClearMapAttributeTail_C01748(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    call(f, 0x34u, kAddr_ShortC1_C01752, ::ga2::load<uint32_t>(kRootAddress), [&] {
        ShortC1_C01752(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
    });
    finishWrapper(*::ga2::g_env.ctx, f, 0x44u);
    return 0u;
}

#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0015b340, mugen-2 0x00157bd0, eigou-1 0x0015d338, eigou-2 0x0015bd70; cluster C01447
// Applies mode one from self, or copies the selected word from other when mode is zero.
void Game_ApplySceneWord_C01447(gptr<void> self, gptr<void> other, int64_t mode)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ApplySceneWord_C01447)
    {
        if (mode == 1)
            ::ga2::store<uint32_t>(self.addr + 0x24u, ::ga2::load<uint32_t>(self.addr + 0x1cu));
        else if (mode == 0)
        {
#if GA2_DISC_IS(MUGEN_2)
            const int32_t value = Game_GetWord_C01540(other);
#else
            const uint32_t value = Game_GetWord1F0(other);
#endif
            ::ga2::store<uint32_t>(self.addr + 0x24u, static_cast<uint32_t>(value));
        }
        return;
    }

    const Frame f = begin(*ctx, kAddr_Game_ApplySceneWord_C01447);
    set32(*ctx, 2u, 1u);
    set32(*ctx, 3u, static_cast<int64_t>(mode) < 2 ? 1u : 0u);
    set32(*ctx, 4u, word(*ctx, 5u)); // beq delay slot: a0 = a1 on every mode.
    set32(*ctx, 16u, self.addr);
    const int64_t incomingMode = mode;
    const uint32_t otherAddr = word(*ctx, 5u);
    if (incomingMode == 1)
    {
        // The taken mode-one path loads self+0x1c.
        const uint32_t value = ::ga2::load<uint32_t>(word(*ctx, 16u) + 0x1cu);
        set32(*ctx, 2u, value);
        ::ga2::store<uint32_t>(word(*ctx, 16u) + 0x24u, word(*ctx, 2u));
    }
    else if (incomingMode == 0)
    {
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t getter = kAddr_Game_GetWord_C01540;
#else
        constexpr uint32_t getter = kAddr_Game_GetWord1F0;
#endif
        const uint32_t jal = kAddr_Game_ApplySceneWord_C01447 + 0x30u;
        set32(*ctx, 31u, jal + 8u);
        ctx->branch_pc = jal;
        ctx->in_delay_slot = false;
        ctx->pc = getter;
        PS2Runtime *runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
#if GA2_DISC_IS(MUGEN_2)
        const uint32_t loaded = static_cast<uint32_t>(Game_GetWord_C01540(gptr<void>(word(*::ga2::g_env.ctx, 4u))));
#else
        const uint32_t loaded = Game_GetWord1F0(gptr<void>(word(*::ga2::g_env.ctx, 4u)));
#endif
        auto *live = ::ga2::g_env.ctx;
        set32(*live, 2u, loaded); // The getter's JR delay-slot lw sign-extends v0.
        live->branch_pc = getter;
        live->in_delay_slot = false;
        live->pc = jal + 8u;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
            !runtime->eeScheduler().fiberVirtualPass(live))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        // JAL+8 executes only after the getter returns: b and its sw delay slot.
        live->pc = kAddr_Game_ApplySceneWord_C01447 + 0x38u;
        ::ga2::store<uint32_t>(word(*live, 16u) + 0x24u, word(*live, 2u));
    }
    else
    {
        // The likely branches skip their delay-slot restores on the early exit.
        set32(*ctx, 16u, ::ga2::load<uint64_t>(f.sp));
    }
    finish(*::ga2::g_env.ctx, f, 0x50u);
}

#endif
GA2_END_DISC_NS
