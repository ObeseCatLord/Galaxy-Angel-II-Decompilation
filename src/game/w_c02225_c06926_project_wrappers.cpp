// Object-point wrappers that dispatch through C02356 when their state gate matches.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if defined(GA2D_C02356_STOCK_PROOF)
void ga2dC02356ProofNote(uint32_t target);
#endif
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t signExtended(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    inline void setS32(unsigned reg, uint32_t value)
    {
        const __m128i old = ::ga2::gpr128(reg);
        const __m128i low = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(value)));
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(low, _mm_unpackhi_epi64(old, old)));
    }

    inline uint64_t guest64(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
    }

    inline void set64(unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001929d8, eigou-1 0x00198060, eigou-2 0x00193538; cluster C02225
// Calls C02356 only when the state word is 10 (0x14 on eigou-1); otherwise returns the XOR result.
uint64_t Game_ProjectEmbeddedObjectPoint(gptr<void> self, gptr<void> screenOut, gptr<void> pointOut, gptr<void> table, uint32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entryPc = ctx->pc;
    const uint32_t entrySp = static_cast<uint32_t>(guest64(29));
    const uint32_t frame = entrySp - 0x10u;
    const uint64_t entryRa = guest64(31);
    set64(29, frame);
    ::ga2::store<uint64_t>(frame, entryRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kState = 0x14;
    constexpr uint32_t kSubobject = 0x790u;
#else
    constexpr int32_t kState = 0x0A;
    constexpr uint32_t kSubobject = 0x6B0u;
#endif
    const int32_t state = field<int32_t>(self, 0x16Cu) ^ kState;
    setS32(4, self.addr + kSubobject); // branch delay-slot ADDIU a0,a0,subobject
    if (state != 0)
    {
        ctx->branch_pc = entryPc + 0x24u;
        set64(31, ::ga2::load<uint64_t>(frame));
        set64(29, entrySp);
        return signExtended(static_cast<uint32_t>(state));
    }
    ctx->branch_pc = entryPc + 0x18u;
    ::ga2::abi::setScalarReg(ctx->r[31], entryPc + 0x20u);
    ctx->pc = kAddr_Game_ProjectObjectPoint;
    ctx->in_delay_slot = false;
    set64(4, self.addr + kSubobject);
    ::ga2::abi::spin(8u);
    const uint32_t result = Game_ProjectObjectPoint(signExtended(self.addr + kSubobject), screenOut, pointOut, table, index).addr;
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entryPc + 0x20u;
    ctx->in_delay_slot = false;
    ctx->branch_pc = entryPc + 0x24u;
    set64(31, ::ga2::load<uint64_t>(frame));
    set64(29, entrySp);
    return signExtended(result);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00185ce0, mugen-2 0x00187780; cluster C06926
// Calls C02356 when C06846 maps the state at +0x168 to 10; otherwise returns that mapped state XOR 10.
uint64_t Game_ProjectRangedObjectPoint(gptr<void> self, gptr<void> screenOut, gptr<void> pointOut, gptr<void> table, uint32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entryPc = ctx->pc;
    const uint32_t entrySp = static_cast<uint32_t>(guest64(29));
    const uint32_t frame = entrySp - 0x30u;
    const uint64_t entryS0 = guest64(16), entryS1 = guest64(17), entryS2 = guest64(18);
    const uint64_t entryS3 = guest64(19), entryS4 = guest64(20), entryRa = guest64(31);
    set64(29, frame);
    ::ga2::store<uint64_t>(frame + 0x00u, entryS0);
    set64(16, guest64(4));
    ::ga2::store<uint64_t>(frame + 0x08u, entryS1);
    set64(17, guest64(5));
    ::ga2::store<uint64_t>(frame + 0x10u, entryS2);
    set64(18, guest64(6));
    ::ga2::store<uint64_t>(frame + 0x18u, entryS3);
    set64(19, guest64(7));
    ::ga2::store<uint64_t>(frame + 0x20u, entryS4);
    ::ga2::store<uint64_t>(frame + 0x28u, entryRa);
    ctx->branch_pc = entryPc + 0x2cu;
    ::ga2::abi::setScalarReg(ctx->r[31], entryPc + 0x34u);
    set64(20, guest64(8)); // JAL delay slot: daddu s4,t0,zero
    ctx->pc = kAddr_Game_RangeBaseOfWord168;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    const int32_t range = Game_RangeBaseOfWord168(self);
#if defined(GA2D_C02356_STOCK_PROOF)
    ga2dC02356ProofNote(0xC06846u);
#endif
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entryPc + 0x34u;
    ctx->in_delay_slot = false;
    const int32_t state = range ^ 0x0A;
    // Residual $v1 from C06846's final branch: 0 for invalid, -1 for input 0,
    // 50 for the exact-50 arm, and 1 for the other recognized ranges.
    const int32_t rangeV1 = range == 0 ? -1 : range == 50 ? 50 : range == -1 ? 0 : 1;
    set64(3, static_cast<uint64_t>(static_cast<int64_t>(rangeV1)));
    set64(2, static_cast<uint64_t>(static_cast<int64_t>(state)));
    set64(8, guest64(20)); // bnez delay slot: daddu t0,s4,zero; s4 currently holds entry t0
    setS32(4, self.addr + 0x650u);
    if (state != 0)
    {
        ctx->branch_pc = entryPc + 0x70u;
        set64(16, ::ga2::load<uint64_t>(frame + 0x00u));
        set64(17, ::ga2::load<uint64_t>(frame + 0x08u));
        set64(18, ::ga2::load<uint64_t>(frame + 0x10u));
        set64(19, ::ga2::load<uint64_t>(frame + 0x18u));
        set64(20, ::ga2::load<uint64_t>(frame + 0x20u));
        set64(31, ::ga2::load<uint64_t>(frame + 0x28u));
        set64(29, entrySp);
        return signExtended(static_cast<uint32_t>(state));
    }
    ctx->branch_pc = entryPc + 0x50u;
    ::ga2::abi::setScalarReg(ctx->r[31], entryPc + 0x58u);
    ctx->pc = kAddr_Game_ProjectObjectPoint;
    ctx->in_delay_slot = false;
    set64(4, self.addr + 0x650u);
    set64(5, guest64(17)); // stock moves live s1-s4 into a1-a3/t0
    set64(6, guest64(18));
    set64(7, guest64(19));
    set64(8, guest64(20));
    ::ga2::abi::spin(8u);
    const uint32_t result = Game_ProjectObjectPoint(signExtended(self.addr + 0x650u), screenOut, pointOut, table, index).addr;
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entryPc + 0x58u;
    ctx->in_delay_slot = false;
    ctx->branch_pc = entryPc + 0x70u;
    set64(16, ::ga2::load<uint64_t>(frame + 0x00u));
    set64(17, ::ga2::load<uint64_t>(frame + 0x08u));
    set64(18, ::ga2::load<uint64_t>(frame + 0x10u));
    set64(19, ::ga2::load<uint64_t>(frame + 0x18u));
    set64(20, ::ga2::load<uint64_t>(frame + 0x20u));
    set64(31, ::ga2::load<uint64_t>(frame + 0x28u));
    set64(29, entrySp);
    return signExtended(result);
}
#endif

GA2_END_DISC_NS
