#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void Game_ClearWordArray_C02355(uint64_t unused, ::ga2::gptr<void> output, int64_t count);
uint32_t Cg_TestVisible(::ga2::gptr<void> mgr, ::ga2::gptr<void> obj);

namespace
{
    uint64_t reg(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t low(unsigned n) { return static_cast<uint32_t>(reg(n)); }
    uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void set(unsigned n, uint64_t x) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], x); }
    void set32(unsigned n, uint32_t x) { set(n, sx(x)); }

    struct Frame { uint32_t entry, sp, frame; uint64_t ra; };
    Frame begin(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = low(29);
        const uint64_t ra = reg(31);
        const uint32_t frame = sp - 0x10u;
        ctx->pc = entry;
        set32(29, frame);
        ::ga2::store<uint64_t>(frame, ra);
        return {entry, sp, frame, ra};
    }
    void finish(const Frame &f, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set(31, ::ga2::load<uint64_t>(f.frame));
        set32(29, f.sp);
        ctx->branch_pc = f.entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = low(31);
    }

    template<class Call>
    void jal(const Frame &f, uint32_t callOffset, uint32_t target, Call &&call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != f.entry)
        {
            call();
            return;
        }
        set32(31, f.entry + callOffset + 8u);
        ctx->pc = target;
        ctx->branch_pc = f.entry + callOffset;
        ctx->in_delay_slot = false;
        PS2Runtime *runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        call();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = f.entry + callOffset + 8u;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
            !runtime->eeScheduler().fiberVirtualPass(ctx))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    bool direct(uint32_t entry) { return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry; }

    uint32_t callVisibleTail(const Frame &f, uint32_t target, uint32_t mgr, uint32_t obj,
                             uint32_t tailJump)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set32(4, mgr);
        set32(5, obj);
        set(31, ::ga2::load<uint64_t>(f.frame));
        set32(29, f.sp); // The wrapper's J delay slot restores SP.
        ctx->branch_pc = f.entry + tailJump;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        const uint32_t result = Cg_TestVisible(::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj));
        if (obj == 0u)
        {
            set(2, 0u); // target BEQ delay slot
        }
        else
        {
            set32(2, result);
            set32(3, 0x20000000u);
        }
        ctx->branch_pc = target;
        ctx->in_delay_slot = false;
        ctx->pc = low(31);
        return result;
    }
}

// orig mugen-1 0x00192978, eigou-1 0x00198000, eigou-2 0x001934d8; cluster C02223
// Dispatches the word-array clear for selector 10 (0x14 on Eigou-1): `count` words at `output`, which pass through to C02355.
void Game_ClearProjectedItemsForState_C02223(::ga2::gptr<void> self, ::ga2::gptr<void> output, int64_t count)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selector = 0x14u, child = 0x790u;
#else
    constexpr uint32_t selector = 0x0au, child = 0x6b0u;
#endif
    if (!direct(kAddr_Game_ClearProjectedItemsForState_C02223))
    {
        if (::ga2::field<uint32_t>(self, 0x16cu) == selector)
            Game_ClearWordArray_C02355(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr + child))),
                                       output, count);
        return;
    }
    const Frame f = begin(kAddr_Game_ClearProjectedItemsForState_C02223);
    const uint32_t state = ::ga2::field<uint32_t>(self, 0x16cu) ^ selector;
    set32(2, state);
    set32(4, self.addr + child);
    if (state == 0u)
    {
        const uint64_t unused = reg(4);
        const auto liveOutput = ::ga2::gptr<void>(low(5));
        const int64_t liveCount = static_cast<int64_t>(reg(6));
        jal(f, 0x18u, kAddr_Game_ClearWordArray_C02355, [&] {
            Game_ClearWordArray_C02355(unused, liveOutput, liveCount);
        });
    }
    finish(f, 0x24u);
#else
    (void)self, (void)output, (void)count;
#endif
}

// orig zettai 0x001e4830, mugen-1 0x001fce50, mugen-2 0x001e62d8, eigou-1 0x00207688, eigou-2 0x001fda30; cluster C03671
// Tail-jumps to Cg_TestVisible with the two words at self+0x48 and self+0x4c.
uint32_t Game_TestVisibleOfMembers_C03671(::ga2::gptr<void> self)
{
    if (!direct(kAddr_Game_TestVisibleOfMembers_C03671))
        return Cg_TestVisible(::ga2::gptr<void>(::ga2::field<uint32_t>(self, 0x48u)),
                              ::ga2::gptr<void>(::ga2::field<uint32_t>(self, 0x4cu)));
    const Frame f = begin(kAddr_Game_TestVisibleOfMembers_C03671);
    const uint32_t mgr = ::ga2::field<uint32_t>(self, 0x48u);
    const uint32_t obj = ::ga2::field<uint32_t>(self, 0x4cu);
    set32(5, obj);
    set32(31, static_cast<uint32_t>(f.ra));
    return callVisibleTail(f, kAddr_Cg_TestVisible, mgr, obj, 0x14u);
}

// orig mugen-1 0x00177598, eigou-1 0x0017b260, eigou-2 0x001780b8; cluster C01891
// Loads the manager through the disc's global pointer and tail-jumps to Cg_TestVisible.
uint32_t Game_TestVisibleOfRecord_C01891(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if (!direct(kAddr_Game_TestVisibleOfRecord_C01891))
        return Cg_TestVisible({}, ::ga2::gptr<void>(::ga2::field<uint32_t>(self, 0x160u)));
    const Frame f = begin(kAddr_Game_TestVisibleOfRecord_C01891);
    auto *ctx = ::ga2::g_env.ctx;
    set32(2, 0x002f0000u);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t globalAddress = 0x002e8fbcu, managerOffset = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t globalAddress = 0x002f7070u, managerOffset = 0x500u;
#else
    constexpr uint32_t globalAddress = 0x002ea06cu, managerOffset = 0x460u;
#endif
    const uint32_t root = ::ga2::load<uint32_t>(globalAddress);
    set32(3, root);
    const uint32_t obj = ::ga2::field<uint32_t>(self, 0x160u);
    set32(5, obj);
    const uint32_t mgr = ::ga2::load<uint32_t>(root + managerOffset);
    set32(4, mgr);
    (void)ctx;
    return callVisibleTail(f, kAddr_Cg_TestVisible, mgr, obj, 0x1cu);
#else
    (void)self;
    return 0u;
#endif
}

GA2_END_DISC_NS
