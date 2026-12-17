// Small routines of the game proper (wave t62): the tail-call wrapper of the crossing test with the grid resolver (C01699), the
// record pair test of an entry (C01367), the blend float of a slot (C01680, mugen-1 / eigou-1 / eigou-2), the CG start / hide of the
// BGM player (COmakeBgmPlayer::vfn_7, not eigou-1) and the wrapping step of the TV effect (AdvMode::CTvEffect::vfn_4). Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t62.h"
#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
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

    // The wrapper ends with J + ADDIU sp,sp,0x10 (the frame saves and reloads RA). Save/reload RA and apply the delay slot
    // before entering the direct native target; this is a jump, so it has no JAL dispatch checkpoint or new return address.
    // Same as the helper of the C01700 wrapper (w_call_e1.cpp).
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
}

// orig zettai 0x00165428, mugen-1 0x0016f6d0, mugen-2 0x00166ec8, eigou-1 0x00173398, eigou-2 0x001701f0; cluster C01699
// Tail-jumps to Game_ResolveTransitionIfNoCrossing_C01770 with the object pointer loaded from self + 0x510 (+0x520 on mugen-1 and
// eigou-2, +0x5c0 on eigou-1) and the three remaining pointer arguments forwarded; returns its result.
uint32_t Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void> self, gptr<float> out, gptr<float> pointA, gptr<float> pointB)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t childOffset = 0x510u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t childOffset = 0x520u;
#else
    constexpr uint32_t childOffset = 0x5C0u;
#endif
    const uint32_t child = tailChild(kAddr_Game_CallResolveTransitionIfNoCrossing_C01699,
                                     kAddr_Game_ResolveTransitionIfNoCrossing_C01770, self, childOffset);
    return Game_ResolveTransitionIfNoCrossing_C01770(gptr<void>(child), out, pointA, pointB);
}

// orig zettai 0x001538a8, mugen-1 0x00157820, mugen-2 0x00154198, eigou-1 0x001597d0, eigou-2 0x00158690; cluster C01367
// Compares an index pair with the 0x124 byte records of an entry. state = Game_RemapEntryState(self, entry); with state 2, q =
// n >> 2 (rounded toward zero for a negative n: the whole register n < 0 decides, then the low word + 3 is shifted) and r = n - 4 q:
// 1 when q == 0 and r + 1 == 1, else the halfwords +4 and +6 of the record n of the table the entry (0x30 bytes at self) points
// to (word +0xa8c, +0xbc8 mugen-1, +0xbcc eigou-2, +0xe34 eigou-1; records from +0x5c3c, +0x5c7c on eigou-1) are q + 1 and r + 1.
// Any other state gives 0. n is a whole 64-bit register.
uint32_t Game_TestEntryRecordPair_C01367(gptr<void> self, int32_t entry, int64_t n)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kPointer = 0xBC8u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kPointer = 0xBCCu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPointer = 0xE34u;
#else
    constexpr uint32_t kPointer = 0xA8Cu;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecords = 0x5C7Cu;
#else
    constexpr uint32_t kRecords = 0x5C3Cu;
#endif
    const uint32_t state = Game_RemapEntryState(self, entry);
    const uint32_t nLow = static_cast<uint32_t>(n);
    const uint32_t plus3 = nLow + 3u;                          // addiu a2,s2,3
    const int64_t v1 = n < 0 ? static_cast<int64_t>(static_cast<int32_t>(plus3)) : n; // slti / movn
    const int32_t q = static_cast<int32_t>(static_cast<uint32_t>(v1)) >> 2;             // sra
    const uint32_t entryAddress = self.addr + (((static_cast<uint32_t>(entry) << 1) + static_cast<uint32_t>(entry)) << 4);
    const int32_t r = static_cast<int32_t>(nLow - (static_cast<uint32_t>(q) << 2));
    if (state != 2u)
        return 0u;
    const int32_t wantA = static_cast<int32_t>(static_cast<uint32_t>(r) + 1u);
    const int32_t wantQ = static_cast<int32_t>(static_cast<uint32_t>(q) + 1u);
    const uint32_t table = field<uint32_t>(gptr<void>(entryAddress), kPointer);
    if (q == 0 && wantA == wantQ)
        return 1u;
    const uint32_t record = table + nLow * 0x124u + kRecords;
    if (static_cast<int32_t>(field<int16_t>(gptr<void>(record), 4)) != wantQ)
        return 0u;
    return static_cast<int32_t>(field<int16_t>(gptr<void>(record), 6)) == wantA ? 1u : 0u;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x0016f138, eigou-1 0x00172198, eigou-2 0x0016fc58; cluster C01680
// self holds a blend float at +0x6a4 (+0x768 on eigou-1) and other is a slot. When the float is 1.0 it is returned. Otherwise when
// the holder's mode word +0x450 (+0x4f0) is not 2 or 5 the float is set to 1.0 and returned. Otherwise by the word +0x16c of
// other: 1 returns 1.0 when the word +0x168 of other equals the holder word +0x554 (+0x5fc), else the float (as read at the start);
// 0xa (0x14 on eigou-1) returns 1.0 when Game_GetSlotResult(other) is non-zero, else the float read again; any other value returns
// the float as read at the start.
float Game_BlendOfSlotKind_C01680(gptr<void> self, gptr<void> other)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlend = 0x768, kMode = 0x4F0, kIdx = 0x5FC;
    constexpr int32_t kKind = 0x14;
#else
    constexpr uint32_t kBlend = 0x6A4, kMode = 0x450, kIdx = 0x554;
    constexpr int32_t kKind = 0xA;
#endif
    const float one = floatFromBits(0x3F800000u);
    const float blend = field<float>(self, kBlend);
    if (blend == one)
        return field<float>(self, kBlend);
    const gptr<void> holder(at<uint32_t>(kData_Holder_t62));
    const int32_t mode = field<int32_t>(holder, kMode);
    if (mode != 2 && mode != 5)
    {
        field<float>(self, kBlend) = one;
        return one;
    }
    const int32_t kind = field<int32_t>(other, 0x16C);
    if (kind == 1)
    {
        if (field<int32_t>(other, 0x168) == field<int32_t>(holder, kIdx))
            return one;
        return blend;
    }
    if (kind == kKind)
    {
        if (Game_GetSlotResult(other) == 0u)
            return field<float>(self, kBlend);
        return one;
    }
    return blend;
}
#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001436e8, mugen-1 0x00145b80, mugen-2 0x00144000, eigou-2 0x001466a8; cluster C06742
// With the word +0xc set, the Cg objects +0x14 and +0x18 are started in mode 1 (Cg_Start(0.0f, +4, object, 1)), else in mode 2;
// then Cg_SetVisible(+4, the object +0x1c, 0) and Game_ReplaceFourReferences_C06754(self), whose result is the result of this
// function (v0 is left as it returns it).
uint32_t COmakeBgmPlayer_vfn_7(gptr<void> self)
{
    const int32_t mode = field<int32_t>(self, 0xC) != 0 ? 1 : 2;
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x14)), mode);
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x18)), mode);
    (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x1C)), 0);
    return Game_ReplaceFourReferences_C06754(self);
}
#endif

// orig zettai 0x001dc1b8, mugen-1 0x001f4858, mugen-2 0x001ddc60, eigou-1 0x001feb90, eigou-2 0x001f5438; cluster C03537
// dt is the first float argument (f12). The float +0x20 of self gains the float +0x28 times dt. The word +0xc of the Axl state
// member (Axl_GetStateMember, called first) is the limit, an unsigned word turned into a float (words with bit 31 as the listing
// does: (w & 1) | (w >> 1), cvt.s.w, doubled); while the limit is not above the float +0x20 it is subtracted from it (stored each
// time). Returns 1. A zero limit never ends, as in the original.
uint32_t AdvMode_CTvEffect_vfn_4(gptr<void> self, float dt)
{
    const gptr<void> state = Axl_GetStateMember();
    {
        const float step = field<float>(self, 0x28) * dt;
        const float value = field<float>(self, 0x20);
        field<float>(self, 0x20) = value + step;
    }
    const uint32_t word = field<uint32_t>(state, 0xC);
    auto limit = [&]() {
        if (static_cast<int32_t>(word) < 0)
        {
            const uint32_t halved = (word & 1u) | (word >> 1);
            const float f = static_cast<float>(static_cast<int32_t>(halved));
            return f + f;
        }
        return static_cast<float>(static_cast<int32_t>(word));
    };
    float f2 = field<float>(self, 0x20);
    while (limit() <= f2)
    {
        field<float>(self, 0x20) = f2 - limit();
        f2 = field<float>(self, 0x20);
    }
    return 1u;
}
GA2_END_DISC_NS
