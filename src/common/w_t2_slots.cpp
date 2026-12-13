// Slot and record helpers of the common library (wave t2): four 0x48 byte slots in an object (activation by id, for all
// slots, and the activation test), a record table lookup and a ramp parameter setter with a float blend. Names are
// descriptive; members are named by offset only. Eigou-1's slot structure is eight bytes larger than the other discs'
// at the front (base 0xd0, flags +0, id +8, float +0xc against base 0xa0, flags +8, id +0x10, float +0x14).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlotBase = 0xd0u;
    constexpr uint32_t kSlotFlags = 0x0u;
    constexpr uint32_t kSlotId = 0x8u;
    constexpr uint32_t kSlotFloat = 0xcu;
#else
    constexpr uint32_t kSlotBase = 0xa0u;
    constexpr uint32_t kSlotFlags = 0x8u;
    constexpr uint32_t kSlotId = 0x10u;
    constexpr uint32_t kSlotFloat = 0x14u;
#endif
    constexpr uint32_t kSlotStride = 0x48u;
    constexpr uint32_t kEighth = 0x3e000000u; // 0.125f (lui at, 0x3e00)
}

// orig zettai 0x00126fd8, mugen-1 0x001271a0, mugen-2 0x00127058, eigou-1 0x001272e0, eigou-2 0x001271a0; cluster C00666
// Activates the slot named by an id: id 0, a slot number (the low byte of the id) of 4 or more, or an id the slot does
// not hold change nothing. A slot with flag bit 0 set and bit 1 clear gets bit 1 set and its float member 0.125f.
void Common_ActivateSlot(gptr<void> self, int32_t id)
{
    if (id == 0)
        return;
    const uint32_t n = static_cast<uint32_t>(id) & 0xffu;
    if (!(n < 4u))
        return;
    const gptr<void> slot(self.addr + n * kSlotStride + kSlotBase);
    if (field<int32_t>(slot, kSlotId) != id)
        return;
    const uint32_t flags = field<uint32_t>(slot, kSlotFlags);
    if ((flags & 1u) == 0)
        return;
    if ((flags & 2u) != 0)
        return;
    field<uint32_t>(slot, kSlotFlags) = flags | 2u;
    field<uint32_t>(slot, kSlotFloat) = kEighth;
}

// orig zettai 0x00127038, mugen-1 0x00127200, mugen-2 0x001270b8, eigou-1 0x00127340, eigou-2 0x00127200; cluster C00667
// Activates all four slots: each slot with flag bit 0 set and bit 1 clear gets its float member 0.125f stored first and
// then bit 1 set (the order differs from Common_ActivateSlot).
void Common_ActivateAllSlots(gptr<void> self)
{
    uint32_t slot = self.addr + kSlotBase;
    for (int32_t n = 3; n >= 0; --n)
    {
        const uint32_t flags = field<uint32_t>(gptr<void>(slot), kSlotFlags);
        if ((flags & 1u) != 0 && (flags & 2u) == 0)
        {
            field<uint32_t>(gptr<void>(slot), kSlotFloat) = kEighth;
            field<uint32_t>(gptr<void>(slot), kSlotFlags) = flags | 2u;
        }
        slot += kSlotStride;
    }
}

// orig zettai 0x00127080, mugen-1 0x00127248, mugen-2 0x00127100, eigou-1 0x00127388, eigou-2 0x00127248; cluster C00668
// 1 when the slot named by the id (as Common_ActivateSlot finds it) holds that id and has flag bit 0 set, else 0 (id 0,
// slot number of 4 or more and an id mismatch give 0).
uint32_t Common_IsSlotFlagSet(gptr<void> self, int64_t id)
{
    const uint32_t n = static_cast<uint32_t>(id) & 0xffu;
    const uint32_t inRange = n < 4u;
    int64_t v1 = n;
    uint32_t result = 0;
    uint32_t branchOffset = 0x08u; // beqz a1 with a sltiu in the delay slot
    if (id != 0 && inRange)
    {
        const gptr<void> slot(self.addr + n * kSlotStride + kSlotBase);
        v1 = field<int32_t>(slot, kSlotId);
        branchOffset = 0x30u; // bnel mismatch sets branch_pc through its active delay slot
        if (v1 == id)
        {
            result = field<uint32_t>(slot, kSlotFlags) & 1u;
            branchOffset = 0x40u; // jr ra with a sltu in the delay slot
        }
    }
    // Native callers that seed a guest JAL can observe the complete return state.
    R5900Context *const ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_IsSlotFlagSet)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], result);
        ::ga2::abi::setScalarReg(ctx->r[3], static_cast<uint64_t>(v1));
        ::ga2::abi::setScalarReg(ctx->r[6], inRange);
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->branch_pc = kAddr_Common_IsSlotFlagSet + branchOffset;
        ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x00127578, mugen-1 0x00127768, mugen-2 0x001275f8, eigou-1 0x001278b0, eigou-2 0x00127768; cluster C00679
// A record table: base pointer at +4, a limit word at +8, the record size at +0xc and (not on zettai) the record count at
// +0. The index is replaced by 0 when it is not below the count (signed compare; zettai does not clamp). The record
// starts at base + size * index; its byte at +0x10 is compared (signed, as a 0..255 value) with the limit: when the limit
// is below it the result is base + the word at +0x14 of the record, otherwise the address of the byte at +0x10.
gptr<void> Common_GetRecordTarget(gptr<void> self, int32_t index)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx && ctx->pc == kAddr_Common_GetRecordTarget;
    const int64_t guestIndex = guestEntry ? _mm_cvtsi128_si64(ctx->r[5]) : static_cast<int64_t>(index);
#if !GA2_DISC_IS(ZETTAI)
    const int32_t count = field<int32_t>(self, 0x0);
    // SLT compares the complete signed scalar register; MULT later consumes only its low word.
    const bool clamped = !(guestEntry ? guestIndex < count : index < count);
    if (clamped)
        index = 0;
#endif
    const uint32_t base = field<uint32_t>(self, 0x4);
    const int32_t limit = field<int32_t>(self, 0x8);
    const int32_t size = field<int32_t>(self, 0xc);
    const int64_t product = static_cast<int64_t>(size) * static_cast<int64_t>(index);
    const uint32_t offset = static_cast<uint32_t>(product);
    const uint32_t record = base + offset;
    const uint32_t byte = field<uint8_t>(gptr<void>(record), 0x10);
    const bool redirected = limit < static_cast<int32_t>(byte);
    const gptr<void> target = redirected
                                  ? gptr<void>(base + field<uint32_t>(gptr<void>(record), 0x14))
                                  : gptr<void>(record + 0x10u);

    // A typed native call leaves guest state alone. When the dispatcher enters this body as a guest JAL,
    // reproduce the listing's live temporaries and JR return state for its caller.
    if (guestEntry)
    {
        const auto signedWord = [](uint32_t value) -> uint64_t
        { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
        ctx->lo = signedWord(static_cast<uint32_t>(product));
        ctx->hi = signedWord(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32));
        const uint32_t branchOffset =
#if GA2_DISC_IS(ZETTAI)
            0x30u;
#else
            0x3cu;
#endif
        ::ga2::abi::setScalarReg(ctx->r[2], signedWord(target.addr)); // v0: returned address
#if GA2_DISC_IS(ZETTAI)
        ::ga2::abi::setScalarReg(ctx->r[3], redirected ? 1u : 0u);   // v1: signed comparison
        ::ga2::abi::setScalarReg(ctx->r[4], byte);                   // a0: lbu result
        ::ga2::abi::setScalarReg(ctx->r[5], signedWord(record));     // a1: record address
        ::ga2::abi::setScalarReg(ctx->r[6], signedWord(base));       // a2: table base
#else
        ::ga2::abi::setScalarReg(ctx->r[3], byte);                   // v1: lbu result
        ::ga2::abi::setScalarReg(ctx->r[4], signedWord(record));     // a0: record address
        if (clamped)
            ::ga2::abi::setScalarReg(ctx->r[5], 0u);                 // a1: movz on out-of-range index
        ::ga2::abi::setScalarReg(ctx->r[6], redirected ? 1u : 0u);   // a2: signed comparison
        ::ga2::abi::setScalarReg(ctx->r[7], signedWord(base));       // a3: table base
#endif
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->branch_pc = kAddr_Common_GetRecordTarget + branchOffset;
        ctx->in_delay_slot = false;
    }
    return target;
}

// orig zettai 0x00128d88, mugen-1 0x00129600, mugen-2 0x00129448, eigou-1 0x00129760, eigou-2 0x00129600; cluster C00718
// Sets up a blend: mode 0 does nothing. Otherwise t = f12 (0.5f when it is 0 or less); with `restart` (a3) nonzero the
// float at +0x10 becomes 0.0f; otherwise it is recomputed from r = (+0x10) / (+0xc) (EE division: a zero divisor gives
// the largest float) and the old mode word (+0): old mode 1 uses 1 - r, old mode 2 uses r, any other 0.0f; the new
// mode 1 stores (1 - that) * t and the new mode 2 stores that * t (other modes store 0.0f). The tail stores the mode at
// +0, 1 at +4, a2 at +8 and t at +0xc.
void Common_SetBlend(gptr<void> self, int32_t mode, uint32_t a2, uint32_t restart, float t)
{
    if (mode == 0)
        return;
    float f2 = 0.0f;
    if (t <= f2)
        t = ::ga2::floatFromBits(0x3f000000u); // lui at, 0x3f00 (0.5f)
    if (restart != 0)
    {
        field<float>(self, 0x10) = f2;
    }
    else
    {
        const float f0 = field<float>(self, 0x10);
        const float f1 = field<float>(self, 0xc);
        const int32_t old = field<int32_t>(self, 0x0);
        const float ratio = ::ga2::fdivS(f0, f1);
        if (old == 1)
            f2 = ::ga2::floatFromBits(0x3f800000u) - ratio;
        else if (old == 2)
            f2 = ratio;
        float out = 0.0f;
        if (mode == 1)
        {
            out = ::ga2::floatFromBits(0x3f800000u);
            out = out - f2;
            out = out * t;
        }
        else if (mode == 2)
        {
            out = f2 * t;
        }
        field<float>(self, 0x10) = out;
    }
    field<int32_t>(self, 0x0) = mode;
    field<uint32_t>(self, 0x4) = 1;
    field<uint32_t>(self, 0x8) = a2;
    field<float>(self, 0xc) = t;
}
GA2_END_DISC_NS
