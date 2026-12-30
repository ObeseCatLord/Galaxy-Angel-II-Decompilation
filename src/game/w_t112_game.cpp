// Wave t112, game: six small routines that call through a function pointer or a vtable slot (jalr): C01824, C01502, C02177,
// C03489, C01225 and C03964. No symbols, so the names are descriptive. Every indirect call is ga2::call<Signature>(address,
// args...): the signature is the claim of this file (the listing passes a0.. as written in the comments and the result stays
// in v0). The original of each builds a stack frame around the jalr and saves ra and the s-registers it uses at the offsets the
// listing shows; the callee runs below that frame, so every native lowers sp the same way (GuestFrame) and stores the same words.
// Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::store;

    // The whole 64-bit register of the call being served (the value the original saves with sd).
    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }

    // `addu a0, object, a0` after `lh a0, 0(table)`: the object pointer adjusted by the signed halfword at the table's start.
    uint32_t adjusted(uint32_t object, uint32_t table)
    {
        return object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
    }
}

// orig zettai 0x00169b68, mugen-1 0x00174598, mugen-2 0x0016b608, eigou-1 0x00178258, eigou-2 0x001750b8; cluster C01824
// Descriptive name: calls the callback at +0x144 of the object (when it is not 0) with the object in a0. The listing stores the
// word at +0x148 at the base of its 0x20-byte frame (sw v0, 0($sp) in the jalr's delay slot: the callee's stack slot 0; it is
// not passed in a register) and ra at +0x10. v0 is the callback's result; without a callback it is the whole register a0
// (daddu v0, a0, zero), which is why `self` is a 64-bit value.
// a1..t3 are not touched by the listing, so they reach the callback as the caller set them (C01814 loads all of them): the
// callback takes eight register arguments plus the +0x148 word in its stack slot 0 (corrected 2026-12-18, t116's C01814).
uint64_t Game_CallCallbackAt144_C01824(uint64_t self, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1,
                                       uint64_t t2, uint64_t t3)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    const gptr<void> object(static_cast<uint32_t>(self));
    const uint32_t callback = field<uint32_t>(object, 0x144u);
    if (callback == 0u)
        return self;
    const uint32_t word = field<uint32_t>(object, 0x148u);
    store<uint32_t>(frame.addr(), word);
    // The scene display handler has eight register arguments and no C++ result.
    // Calling it as a nine-argument value function would read an unrelated host
    // register. The guest wrapper forwards the v0 left by the handler instead.
    constexpr uint32_t displayEntry[]{0x164c90u, 0x16ef40u, 0x166730u, 0x171fa0u, 0x16fa60u};
    if (callback == displayEntry[GA2_DISC])
    {
        ::ga2::call<void(uint64_t, int64_t, uint64_t, int32_t, uint64_t, uint32_t, uint64_t, uint64_t)>(
            callback, self, static_cast<int64_t>(a1), a2, static_cast<int32_t>(a3), t0, static_cast<uint32_t>(t1), t2, t3);
        return reg(2u);
    }
    // the ninth argument is the callee's stack slot 0, where the original leaves the word
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint32_t)>(
        callback, self, a1, a2, a3, t0, t1, t2, t3, word);
}

// orig zettai 0x00157e50, mugen-1 0x0015e210, mugen-2 0x001598e8, eigou-1 0x00160270, eigou-2 0x0015ec40; cluster C01502
// Descriptive name: calls the callback of the object (zettai and mugen-2: +0xb0, the argument word at +0xb4; mugen-1, eigou-1 and
// eigou-2: +0x1a0 and +0x1a4) with (object, a1 unchanged, the argument word); nothing when the callback is 0. Frame 0x10 with ra at its
// base. v0 is the callback's result, a0 (the whole register) without one.
uint64_t Game_CallCallbackWithWordArg_C01502(uint64_t self, uint64_t a1)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kCallback = 0xb0u, kArgument = 0xb4u;
#else
    constexpr uint32_t kCallback = 0x1a0u, kArgument = 0x1a4u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(31u));
    const gptr<void> object(static_cast<uint32_t>(self));
    const uint32_t callback = field<uint32_t>(object, kCallback);
    if (callback == 0u)
        return self;
    const int32_t argument = field<int32_t>(object, kArgument);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, int32_t)>(callback, self, a1, argument);
}

// orig zettai 0x00181810, mugen-1 0x0018cd88, mugen-2 0x001832b0, eigou-1 0x00192378, eigou-2 0x0018d8a8; cluster C02177
// Descriptive name: the object at +0x624 of self (mugen-1 and eigou-2: +0x684, eigou-1: +0x764) is asked through its second
// vtable (the table word at +0 of the object, + 0x78: signed halfword adjustment, function at +4) for a pointer; the quadword
// at that pointer + 0x10 is copied to `out` (lq / sq: the low four address bits of both are ignored). Frame 0x10: s0 at +0,
// ra at +8.
void Game_CopyQuadFromObjectVfn_C02177(gptr<void> self, gptr<void> out)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kObject = 0x624u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kObject = 0x684u;
#else
    constexpr uint32_t kObject = 0x764u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(31u));
    const uint32_t object = field<uint32_t>(self, kObject);
    const uint32_t table = at<uint32_t>(object) + 0x78u;
    const uint32_t source = ::ga2::call<uint32_t(gptr<void>)>(at<uint32_t>(table + 4u), gptr<void>(adjusted(object, table))) + 0x10u;
    const uint64_t low = ::ga2::load<uint64_t>(source & ~0xfu);
    const uint64_t high = ::ga2::load<uint64_t>((source & ~0xfu) + 8u);
    ::ga2::store<uint64_t>(out.addr & ~0xfu, low);
    ::ga2::store<uint64_t>((out.addr & ~0xfu) + 8u, high);
}

// orig zettai 0x001d99d8, mugen-1 0x001f2078, mugen-2 0x001db480, eigou-1 0x001fc3b0, eigou-2 0x001f2c58; cluster C03489
// Descriptive name: sweeps the sixteen object pointers at +0x4c. For each non-zero one a query is called through the object's
// table (word at +0x18 of the object, + 0x18: halfword adjustment, function at +4) with (object + adjustment, f12 = 0.0f);
// a result of 0 (the whole register) releases the object: the slot is read again and, if still set, the destructor in the table
// (+0x18 table + 8: adjustment, function at +4) is called with (object + adjustment, 3); the slot is cleared. Frame 0x20:
// s0 at +0, s1 at +8, ra at +0x10. v0 is scratch (0 when the loop ends).
void Game_ReleaseFinishedSlots16_C03489(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(17u));
    store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    uint32_t slot = self.addr + 0x4cu; // s0
    for (uint32_t index = 0u; index < 0x10u; ++index, slot += 4u)
    {
        const uint32_t object = at<uint32_t>(slot);
        if (object == 0u)
            continue;
        const uint32_t query = at<uint32_t>(object + 0x18u) + 0x18u;
        const uint64_t result = ::ga2::call<uint64_t(gptr<void>, float)>(at<uint32_t>(query + 4u), gptr<void>(adjusted(object, query)), 0.0f);
        if (result != 0u)
            continue;
        const uint32_t held = at<uint32_t>(slot);
        if (held != 0u)
        {
            const uint32_t destructor = at<uint32_t>(held + 0x18u) + 8u;
            ::ga2::call<void(gptr<void>, int32_t)>(at<uint32_t>(destructor + 4u), gptr<void>(adjusted(held, destructor)), 3);
        }
        at<uint32_t>(slot) = 0u;
    }
}

// orig zettai 0x00147cb0, mugen-1 0x0014aa58, mugen-2 0x00148518, eigou-1 0x0014bd48, eigou-2 0x0014b5e0; cluster C01225
// Descriptive name: forwards to the object in slot `index` of the table at +0x2c of self (eigou-1: +0x30): its second table (word
// at +0x10 of the object, + 0x20: halfword adjustment, function at +4) is called with (object + adjustment, a1 unchanged, the
// fourth argument as third). `index` is compared as the whole register (sltiu) against the slot count: 4 (zettai, mugen-1, mugen-2),
// 6 (eigou-1) or 3 (eigou-2); an index outside it does nothing and returns 0 (the sltiu result), otherwise v0 is the callee's result.
// Frame 0x10 with ra at its base.
uint64_t Game_CallSlotObjectMethod_C01225(gptr<void> self, uint64_t a1, uint64_t index, uint64_t a3)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kSlotCount = 6u;
    constexpr uint32_t kSlots = 0x30u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kSlotCount = 3u;
    constexpr uint32_t kSlots = 0x2cu;
#else
    constexpr uint64_t kSlotCount = 4u;
    constexpr uint32_t kSlots = 0x2cu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(31u));
    if (index >= kSlotCount)
        return 0u;
    const uint32_t object = at<uint32_t>(self.addr + (static_cast<uint32_t>(index) << 2) + kSlots);
    const uint32_t table = at<uint32_t>(object + 0x10u) + 0x20u;
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t)>(at<uint32_t>(table + 4u), gptr<void>(adjusted(object, table)), a1, a3);
}

// orig zettai 0x001f86d0, mugen-1 0x00211c88, mugen-2 0x001fa178, eigou-1 0x0021e320, eigou-2 0x002129e8; cluster C03964
// Descriptive name: sets bit 3 of the flag word at +4 when `on` (the whole register) is not 0, clears it otherwise, then runs the
// flag setter C03941 on the object (the call is the original's jal; v0 is that function's, not returned).
void Game_SetFlag8AndRefresh_C03964(gptr<void> self, uint64_t on)
{
    const uint32_t flags = field<uint32_t>(self, 4u);
    field<uint32_t>(self, 4u) = (on != 0u) ? (flags | 8u) : (flags & 0xfffffff7u);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
}

GA2_END_DISC_NS
