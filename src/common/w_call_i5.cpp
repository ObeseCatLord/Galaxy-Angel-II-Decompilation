#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void Common_ClearNonTwoState_C00499(::ga2::gptr<void> slot);
uint32_t Common_GetTableWord(::ga2::gptr<uint32_t> self, int32_t idx);
void Common_SetStreamWord10(::ga2::gptr<uint32_t> self, uint32_t value);
int32_t Common_GetIndexedByte2(::ga2::gptr<void> self, uint32_t index);
#if GA2_DISC_IS(EIGOU_1)
int32_t Common_GetIndexedByte2B(::ga2::gptr<void> self, uint32_t index);
#endif

namespace
{
    uint64_t reg(unsigned n) { return uint64_t(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t lo(unsigned n) { return uint32_t(reg(n)); }
    uint64_t sx(uint32_t x) { return uint64_t(int64_t(int32_t(x))); }
    void set(unsigned n, uint64_t x) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], x); }
    void set32(unsigned n, uint32_t x) { set(n, sx(x)); }
    uint32_t add32(uint32_t a, uint32_t b) { return a + b; }

    struct Frame { uint32_t entry, sp, base; uint64_t ra, s0; };
    Frame begin(uint32_t entry, bool saveS0)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = lo(29), base = sp - 0x10u;
        const uint64_t ra = reg(31), s0 = reg(16);
        ctx->pc = entry;
        set32(29, base);
        if (saveS0) ::ga2::store<uint64_t>(base, s0);
        ::ga2::store<uint64_t>(base + (saveS0 ? 8u : 0u), ra);
        return {entry, sp, base, ra, s0};
    }
    void finish(const Frame &f, bool saveS0, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set(31, ::ga2::load<uint64_t>(f.base + (saveS0 ? 8u : 0u)));
        if (saveS0) set(16, ::ga2::load<uint64_t>(f.base));
        set32(29, f.sp);
        ctx->branch_pc = f.entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = lo(31);
    }
    template<class Fn>
    void call(const Frame &f, uint32_t siteOffset, uint32_t target, int delayReg, uint32_t delayValue, Fn &&fn)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set32(31, f.entry + siteOffset + 8u);
        if (delayReg >= 0) set32(unsigned(delayReg), delayValue);
        ctx->branch_pc = f.entry + siteOffset;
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
        ctx->pc = f.entry + siteOffset + 8u;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
            !runtime->eeScheduler().fiberVirtualPass(ctx))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    bool direct(uint32_t pc) { return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == pc; }

    int32_t getIndexedByte(::ga2::gptr<void> self)
    {
#if GA2_DISC_IS(EIGOU_1)
        return Common_GetIndexedByte2B(self, 0u);
#else
        return Common_GetIndexedByte2(self, 0u);
#endif
    }
    void publishIndexedByteEffects(uint32_t target, int32_t result, uint32_t returnPc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t object = ::ga2::load<uint32_t>(lo(4));
        const uint32_t block = ::ga2::load<uint32_t>(object + 8u);
        set32(2, object);
        set32(3, add32(block, lo(5)));
        set32(2, static_cast<uint32_t>(result)); // lb at +2 in JR delay slot
        ctx->branch_pc = target + 0xcu;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }
    uint32_t rootGame() { return ::ga2::load<uint32_t>(kData_GamePtr_2cca6c); }
}

// orig mugen-1 0x001c0148, eigou-1 0x001c73a0, eigou-2 0x001c0ce0; cluster C02835
// Calls the common clear-state leaf with the incoming slot, then returns through the wrapper frame.
void Game_ClearSlotNonTwoState_C02835()
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const Frame f = begin(kAddr_Game_ClearSlotNonTwoState_C02835, false);
    const uint32_t slot = lo(4);
    call(f, 8u, kAddr_Common_ClearNonTwoState_C00499, -1, 0u, [&] {
        Common_ClearNonTwoState_C00499(::ga2::gptr<void>(slot));
    });
    finish(f, false, 0x14u);
#endif
}

// orig eigou-1 0x001c9330; cluster C02937
// Stores the signed indexed byte at the game object's +0xa40 word and returns 64-bit zero.
uint64_t Game_StoreIndexedByteAtGameA40_C02937(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    if (!direct(kAddr_Game_StoreIndexedByteAtGameA40_C02937))
    {
        const int32_t value = getIndexedByte(self);
        ::ga2::store<uint32_t>(rootGame() + 0xa40u, static_cast<uint32_t>(value));
        return 0u;
    }
    const Frame f = begin(kAddr_Game_StoreIndexedByteAtGameA40_C02937, false);
    const uint32_t selfAddr = lo(4);
    call(f, 8u, kAddr_Common_GetIndexedByte2B, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2B(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2B, value, lo(31));
    });
    set32(3, 0x002f0000u); // LUI v1,0x2f
    const uint32_t root = ::ga2::load<uint32_t>(0x002f7070u);
    set32(4, root); // lw a0,0x7070(v1)
    ::ga2::store<uint32_t>(root + 0xa40u, lo(2));
    set(2, 0u);
    (void)selfAddr;
    finish(f, false, 0x24u);
#else
    (void)self;
    return 0u;
#endif
    return 0u;
}

// orig mugen-1 0x001c1cb0, eigou-1 0x001c8f30, eigou-2 0x001c2848; cluster C02928
// Sets stream word +0x10 to zero when the game state is five; returns that predicate.
uint32_t Game_ClearStreamWord10AtStateFive_C02928(::ga2::gptr<uint32_t> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t entry = kAddr_Game_ClearStreamWord10AtStateFive_C02928;
    if (!direct(entry))
    {
        const uint32_t game = rootGame();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t off = 0x4f0u;
#else
        constexpr uint32_t off = 0x450u;
#endif
        if (::ga2::load<uint32_t>(game + off) == 5u) Common_SetStreamWord10(self, 0u);
        return ::ga2::load<uint32_t>(game + off) == 5u ? 1u : 0u;
    }
    const Frame f = begin(entry, false);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stateOff = 0x4f0u;
#else
    constexpr uint32_t stateOff = 0x450u;
#endif
    set32(5, 0x002f0000u); // LUI a1,0x2f
    set32(6, 5u);          // ADDIU a2,zero,5
    const uint32_t game = rootGame();
    set32(2, game);
    const uint32_t state = ::ga2::load<uint32_t>(game + stateOff);
    set32(3, state);
    if (state == 5u)
    {
        const uint32_t streamHandle = lo(4);
        call(f, 0x20u, kAddr_Common_SetStreamWord10, 5, 0u, [&] {
            const uint32_t handle = lo(4);
            Common_SetStreamWord10(::ga2::gptr<uint32_t>(handle), 0u);
            const uint32_t stream = ::ga2::load<uint32_t>(handle);
            set32(2, stream); // lw v0,0(a0)
            ::ga2::g_env.ctx->branch_pc = kAddr_Common_SetStreamWord10 + 4u;
        });
        (void)streamHandle;
        set(2, 1u); // ADDIU v0,zero,1
    }
    else
        set(2, 0u); // branch-likely delay slot, taken path
    finish(f, false, 0x30u);
    return state == 5u ? 1u : 0u;
#else
    (void)self;
    return 0u;
#endif
}

// orig eigou-1 0x001c9288; cluster C02935
// ORs Common_GetTableWord(reader,0) into target+0xe0 and returns 64-bit zero.
uint64_t Game_OrTableWordAtE0_C02935(::ga2::gptr<uint32_t> reader, ::ga2::gptr<void> target)
{
#if GA2_DISC_IS(EIGOU_1)
    if (!direct(kAddr_Game_OrTableWordAtE0_C02935))
    {
        const uint32_t v = Common_GetTableWord(reader, 0);
        ::ga2::field<uint32_t>(target, 0xe0u) |= v;
        return 0u;
    }
    const Frame f = begin(kAddr_Game_OrTableWordAtE0_C02935, true);
    set(16, reg(5));
    set32(16, lo(16) + 0xe0u);
    const uint32_t readSelf = lo(4);
    call(f, 0x14u, kAddr_Common_GetTableWord, 5, 0u, [&] {
        const uint32_t value = Common_GetTableWord(::ga2::gptr<uint32_t>(lo(4)), 0);
        const uint32_t tableObj = ::ga2::load<uint32_t>(lo(4));
        const uint32_t table = ::ga2::load<uint32_t>(tableObj + 8u);
        set32(2, tableObj); set32(5, 0u); set32(3, table); set32(5, table);
        set32(2, value);
        ::ga2::g_env.ctx->branch_pc = kAddr_Common_GetTableWord + 0x10u;
    });
    const uint32_t address = lo(16);
    const uint32_t old = ::ga2::load<uint32_t>(address);
    const uint32_t merged = old | lo(2);
    ::ga2::store<uint32_t>(address, merged);
    set32(3, merged); set(2, 0u);
    finish(f, true, 0x34u);
    (void)readSelf;
#else
    (void)reader; (void)target;
    return 0u;
#endif
    return 0u;
}

// orig zettai 0x001be510, mugen-1 0x001c16e0, mugen-2 0x001bffb0, eigou-1 0x001c8958, eigou-2 0x001c2278; cluster C02908
// Clears target+0x70+4*Common_GetIndexedByte2(self,0), preserving the getter's delay-slot result effects.
uint64_t Game_ClearIndexedByteSlot_C02908(::ga2::gptr<void> self, ::ga2::gptr<void> target)
{
    const uint32_t entry = kAddr_Game_ClearIndexedByteSlot_C02908;
    if (!direct(entry))
    {
        const int32_t index = getIndexedByte(self);
        ::ga2::store<uint32_t>(target.addr + 0x70u + static_cast<uint32_t>(index) * 4u, 0u);
        return 0u;
    }
    const Frame f = begin(entry, true);
    set(16, reg(5));
    const uint32_t selfAddr = lo(4), targetAddr = lo(16);
#if GA2_DISC_IS(EIGOU_1)
    call(f, 0x10u, kAddr_Common_GetIndexedByte2B, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2B(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2B, value, lo(31));
    });
#else
    call(f, 0x10u, kAddr_Common_GetIndexedByte2, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2, value, lo(31));
    });
#endif
    const uint32_t scaled = static_cast<uint32_t>(lo(2)) << 2u;
    set32(3, scaled); set(2, 0u);
    const uint32_t slot = add32(lo(3), targetAddr);
    set32(3, slot);
    set(16, ::ga2::load<uint64_t>(f.base));
    set(31, ::ga2::load<uint64_t>(f.base + 8u));
    ::ga2::store<uint32_t>(slot + 0x70u, 0u);
    set32(29, f.sp); ::ga2::g_env.ctx->branch_pc = entry + 0x30u;
    ::ga2::g_env.ctx->in_delay_slot = false; ::ga2::g_env.ctx->pc = lo(31);
    (void)selfAddr;
    return 0u;
}

// orig zettai 0x001bd628, mugen-1 0x001c0948, mugen-2 0x001bf0c8, eigou-1 0x001c7ba0, eigou-2 0x001c14e0; cluster C02862
// Stores the disc-specific zero/nonzero predicate of the indexed byte in the game object's flag word.
uint64_t Game_StoreIndexedBytePredicate_C02862(::ga2::gptr<void> self)
{
    const uint32_t entry = kAddr_Game_StoreIndexedBytePredicate_C02862;
    if (!direct(entry))
    {
        const int32_t value = getIndexedByte(self);
        const uint32_t game = rootGame();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t off = 0x5f0u;
        const uint32_t flag = value != 0 ? 1u : 0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t off = 0x764u;
        const uint32_t flag = value == 0 ? 1u : 0u;
#else
        constexpr uint32_t off = 0x6a0u;
        const uint32_t flag = value != 0 ? 1u : 0u;
#endif
        ::ga2::store<uint32_t>(game + off, flag);
        return 0u;
    }
    const Frame f = begin(entry, true);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t globalLui = 0x002d0000u;
    constexpr uint32_t globalAddr = kData_GamePtr_2cca6c;
    constexpr uint32_t offset = 0x5f0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t globalLui = 0x002f0000u;
    constexpr uint32_t globalAddr = kData_GamePtr_2cca6c;
    constexpr uint32_t offset = 0x764u;
#else
    constexpr uint32_t globalLui = 0x002f0000u;
    constexpr uint32_t globalAddr = kData_GamePtr_2cca6c;
    constexpr uint32_t offset = 0x6a0u;
#endif
    set32(2, globalLui);
    set32(16, ::ga2::load<uint32_t>(globalAddr));
    const uint32_t selfAddr = lo(4);
#if GA2_DISC_IS(EIGOU_1)
    call(f, 0x14u, kAddr_Common_GetIndexedByte2B, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2B(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2B, value, lo(31));
    });
#else
    call(f, 0x14u, kAddr_Common_GetIndexedByte2, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2, value, lo(31));
    });
#endif
#if GA2_DISC_IS(EIGOU_1)
    set32(3, lo(2) < 1u ? 1u : 0u); // SLTIU v1,v0,1
#else
    set32(3, lo(2) != 0u ? 1u : 0u); // SLTU v1,zero,v0
#endif
    set(2, 0u);
    set32(16, lo(16) + offset);
    set(31, ::ga2::load<uint64_t>(f.base + 8u));
    ::ga2::store<uint32_t>(lo(16), lo(3));
    set(16, ::ga2::load<uint64_t>(f.base));
    set32(29, f.sp); ::ga2::g_env.ctx->branch_pc = entry + 0x34u;
    ::ga2::g_env.ctx->in_delay_slot = false; ::ga2::g_env.ctx->pc = lo(31);
    (void)selfAddr;
    return 0u;
}

// orig zettai 0x001be4d0, mugen-1 0x001c16a0, mugen-2 0x001bff70, eigou-1 0x001c8918, eigou-2 0x001c2238; cluster C02907
// Stores one at target+0x70+4*Common_GetIndexedByte2(self,0), then returns 64-bit zero.
uint64_t Game_SetIndexedByteSlot_C02907(::ga2::gptr<void> self, ::ga2::gptr<void> target)
{
    const uint32_t entry = kAddr_Game_SetIndexedByteSlot_C02907;
    if (!direct(entry))
    {
        const int32_t index = getIndexedByte(self);
        ::ga2::store<uint32_t>(target.addr + 0x70u + static_cast<uint32_t>(index) * 4u, 1u);
        return 0u;
    }
    const Frame f = begin(entry, true);
    set(16, reg(5));
    const uint32_t targetAddr = lo(16);
#if GA2_DISC_IS(EIGOU_1)
    call(f, 0x10u, kAddr_Common_GetIndexedByte2B, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2B(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2B, value, lo(31));
    });
#else
    call(f, 0x10u, kAddr_Common_GetIndexedByte2, 5, 0u, [&] {
        const int32_t value = Common_GetIndexedByte2(::ga2::gptr<void>(lo(4)), 0u);
        publishIndexedByteEffects(kAddr_Common_GetIndexedByte2, value, lo(31));
    });
#endif
    set32(4, 1u); // ADDIU a0,zero,1
    const uint32_t scaled = static_cast<uint32_t>(lo(2)) << 2u;
    set32(3, scaled); set(2, 0u);
    const uint32_t slot = add32(lo(3), targetAddr);
    set32(3, slot);
    set(16, ::ga2::load<uint64_t>(f.base));
    set(31, ::ga2::load<uint64_t>(f.base + 8u));
    ::ga2::store<uint32_t>(slot + 0x70u, 1u);
    set32(29, f.sp); ::ga2::g_env.ctx->branch_pc = entry + 0x34u;
    ::ga2::g_env.ctx->in_delay_slot = false; ::ga2::g_env.ctx->pc = lo(31);
    return 0u;
}

GA2_END_DISC_NS
