#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::field;
using ::ga2::gptr;

uint64_t o2r(unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
}
uint32_t o2w(uint32_t x)
{
    return static_cast<uint32_t>(x);
}
uint64_t o2sx(uint32_t x)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));
}
void o2set(unsigned n, uint64_t x)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], static_cast<int64_t>(x));
}
void o2set32(unsigned n, uint32_t x)
{
    o2set(n, o2sx(x));
}

uint64_t o2dispatch(uint32_t site, uint32_t target, uint32_t continuation)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    o2set32(31u, continuation);
    ctx->branch_pc = site;
    ctx->in_delay_slot = false;
    ctx->pc = target;
    ::ga2::abi::spin(8u);
    return epoch;
}
void o2resume(uint64_t epoch, uint32_t continuation)
{
    auto *ctx = ::ga2::g_env.ctx;
    ctx->pc = continuation;
    ctx->in_delay_slot = false;
    if (auto *runtime = ::ga2::g_env.runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
}
void o2tail(uint32_t site, uint32_t target)
{
    auto *ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = site;
    ctx->in_delay_slot = false;
    ctx->pc = target;
}
void o2return(uint32_t entry, uint32_t jrOffset, uint32_t frame, uint32_t frameSize, uint32_t raOffset,
              bool saveS0 = false, bool saveS1 = false)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (saveS0)
        o2set(16u, ::ga2::load<uint64_t>(frame));
    if (saveS1)
        o2set(17u, ::ga2::load<uint64_t>(frame + 8u));
    const uint64_t ra = ::ga2::load<uint64_t>(frame + raOffset);
    o2set(31u, ra);
    o2set32(29u, frame + frameSize);
    ctx->branch_pc = entry + jrOffset;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ra);
}

uint32_t o2addr(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
{
#if GA2_DISC_IS(ZETTAI)
    return z;
#elif GA2_DISC_IS(MUGEN_1)
    return m1;
#elif GA2_DISC_IS(MUGEN_2)
    return m2;
#elif GA2_DISC_IS(EIGOU_1)
    return e1;
#else
    return e2;
#endif
}
}

// orig zettai 0x001ce5f8, mugen-1 0x001e6100, mugen-2 0x001d0098, eigou-1 0x001f0040, eigou-2 0x001e6ce0; cluster
// C03268 Clears the three resource-cache words, then tail-jumps to the pair initializer.
void Game_ClearResCacheAndInitPair_C03268(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ClearResCacheAndInitPair_C03268)
    {
        field<uint32_t>(self, 0x1c0cu) = 0u;
        field<uint32_t>(self, 0x1c00u) = 0u;
        field<uint32_t>(self, 0x1c08u) = 0u;
        Game_InitResCachePair_C03270(self);
        return;
    }
    const uint32_t entry = kAddr_Game_ClearResCacheAndInitPair_C03268;
    const uint32_t frame = static_cast<uint32_t>(o2r(29u)) - 0x10u;
    const uint64_t incomingSelf = o2r(4u);
    o2set32(29u, frame);
    o2set(2u, incomingSelf);
    ::ga2::store<uint64_t>(frame, o2r(31u));
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(2u)) + 0x1c0cu, 0u);
    const uint64_t ra = ::ga2::load<uint64_t>(frame);
    o2set(31u, ra);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(2u)) + 0x1c00u, 0u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(2u)) + 0x1c08u, 0u);
    o2set32(29u, frame + 0x10u); // J delay slot; this is a tail transfer, so it adds no call charge.
    o2tail(entry + 0x1cu, kAddr_Game_InitResCachePair_C03270);
    Game_InitResCachePair_C03270(gptr<void>(static_cast<uint32_t>(o2r(4u))));
    // C03270's stock `daddu v0,a0,zero` preserves the whole 64-bit argument.
    // Its current shared helper writes the address through a 32-bit setter, so
    // restore this architectural result after the synchronous tail callee.
    o2set(2u, incomingSelf);
}

// orig zettai 0x001d7f90, mugen-1 0x001f05a8, mugen-2 0x001d9a38, eigou-1 0x001fa7a0, eigou-2 0x001f1188; cluster
// C03448 Negative keys tail-transfer to C03449; nonnegative keys store the record target.
void Game_SetLinkedEffect_C03448(gptr<void> self, int64_t key, uint32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_SetLinkedEffect_C03448)
    {
        if (key < 0)
            Game_ResetLinkedEffect_C03449(self);
        else
        {
#if GA2_DISC_IS(EIGOU_1)
            field<int32_t>(self, 0x60u) = static_cast<int32_t>(key);
            field<uint32_t>(self, 0x64u) = index;
            field<uint32_t>(self, 0x6cu) = 0u;
#else
            field<int32_t>(self, 0x5cu) = static_cast<int32_t>(key);
            field<uint32_t>(self, 0x60u) = index;
            field<uint32_t>(self, 0x68u) = 0u;
#endif
            const uint32_t target = Common_GetRecordTarget(gptr<void>(::ga2::load<uint32_t>(kData_RecordMgr_2b68ec)),
                                                           static_cast<int32_t>(key))
                                        .addr;
#if GA2_DISC_IS(EIGOU_1)
            field<uint32_t>(self, 0x68u) = target;
#else
            field<uint32_t>(self, 0x64u) = target;
#endif
        }
        return;
    }
    const uint32_t entry = kAddr_Game_SetLinkedEffect_C03448;
    const uint32_t frame = static_cast<uint32_t>(o2r(29u)) - 0x10u;
    o2set32(29u, frame);
    o2set(2u, o2r(5u)); // daddu v0,a1,zero: keep the complete signed branch operand.
    ::ga2::store<uint64_t>(frame, o2r(16u));
    o2set(16u, o2r(4u));
    const uint64_t ra = o2r(31u);
    ::ga2::store<uint64_t>(frame + 8u, ra);
    if (static_cast<int64_t>(o2r(2u)) < 0)
    {
        o2set(16u, ::ga2::load<uint64_t>(frame));
        o2set(31u, ::ga2::load<uint64_t>(frame + 8u));
        o2set32(29u, frame + 0x10u);
        o2tail(entry + 0x20u, kAddr_Game_ResetLinkedEffect_C03449);
        Game_ResetLinkedEffect_C03449(gptr<void>(static_cast<uint32_t>(o2r(4u))));
        return;
    }

    const uint32_t targetOffset =
#if GA2_DISC_IS(EIGOU_1)
        0x60u;
#else
        0x5cu;
#endif
    const uint32_t valueOffset =
#if GA2_DISC_IS(EIGOU_1)
        0x64u;
#else
        0x60u;
#endif
    const uint32_t zeroOffset =
#if GA2_DISC_IS(EIGOU_1)
        0x6cu;
#else
        0x68u;
#endif
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(16u)) + targetOffset, static_cast<uint32_t>(o2r(2u)));
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(16u)) + valueOffset, static_cast<uint32_t>(o2r(6u)));
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(16u)) + zeroOffset, 0u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callOffset = 0x38u;
    constexpr uint32_t continuationOffset = 0x40u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callOffset = 0x38u;
    constexpr uint32_t continuationOffset = 0x40u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callOffset = 0x38u;
    constexpr uint32_t continuationOffset = 0x40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callOffset = 0x38u;
    constexpr uint32_t continuationOffset = 0x40u;
#else
    constexpr uint32_t callOffset = 0x38u;
    constexpr uint32_t continuationOffset = 0x40u;
#endif
    const uint32_t managerAddress =
#if GA2_DISC_IS(ZETTAI)
        0x002b68ecu;
#elif GA2_DISC_IS(MUGEN_1)
        0x002d2decu;
#elif GA2_DISC_IS(MUGEN_2)
        0x002b83ecu;
#elif GA2_DISC_IS(EIGOU_1)
        0x002e0e6cu;
#else
        0x002d3e6cu;
#endif
    const uint32_t luiValue =
#if GA2_DISC_IS(ZETTAI)
        0x002b0000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        0x002d0000u;
#elif GA2_DISC_IS(MUGEN_2)
        0x002c0000u;
#else
        0x002e0000u;
#endif
    o2set32(2u, luiValue);                              // LUI v0 immediately before the delay-slot global load.
    o2set32(4u, ::ga2::load<uint32_t>(managerAddress)); // JAL delay load from the disc-specific global word.
    const uint32_t site = entry + callOffset;
    const uint64_t epoch = o2dispatch(site, kAddr_Common_GetRecordTarget, entry + continuationOffset);
    (void)Common_GetRecordTarget(gptr<void>(static_cast<uint32_t>(o2r(4u))), static_cast<int32_t>(o2r(5u)));
    o2resume(epoch, entry + continuationOffset);
    ctx = ::ga2::g_env.ctx;
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(16u)) + 0x68u, static_cast<uint32_t>(o2r(2u)));
#else
    ::ga2::store<uint32_t>(static_cast<uint32_t>(o2r(16u)) + 0x64u, static_cast<uint32_t>(o2r(2u)));
#endif
    o2return(entry, 0x4cu, frame, 0x10u, 8u, true);
}

// orig zettai 0x001da5d8, mugen-1 0x001f2c78, mugen-2 0x001dc080, eigou-1 0x001fcfb0, eigou-2 0x001f3858; cluster
// C03511 Applies the child predicate, or the ordered zero-float test when the child predicate is false.
uint32_t AdvMode_CParticleEffect_vfn_2_C03511(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_AdvMode_CParticleEffect_vfn_2_C03511)
    {
        const uint32_t child = field<uint32_t>(self, 0x20u);
        if (!child)
            return 0u;
        if (C03526(gptr<void>(child)) != 0u)
            return 0u;
        return field<float>(self, 0x28u) == 0.0f ? 1u : 0u;
    }
    const uint32_t entry = kAddr_AdvMode_CParticleEffect_vfn_2_C03511;
    const uint32_t frame = static_cast<uint32_t>(o2r(29u)) - 0x20u;
    o2set32(29u, frame);
    ::ga2::store<uint64_t>(frame, o2r(16u));
    o2set(16u, o2r(4u));
    ::ga2::store<uint64_t>(frame + 8u, o2r(17u));
    ::ga2::store<uint64_t>(frame + 0x10u, o2r(31u));
    const uint32_t child = ::ga2::load<uint32_t>(static_cast<uint32_t>(o2r(16u)) + 0x20u);
    o2set32(2u, child);
    ctx->branch_pc = entry + 0x14u;
    o2set32(4u, child); // beqz delay slot.
    if (child != 0u)
    {
        o2set32(17u, 0u); // JAL delay slot.
        constexpr uint32_t callOffset = 0x20u;
        const uint32_t site = entry + callOffset;
        const uint64_t epoch = o2dispatch(site, kAddr_C03526, site + 8u);
        (void)C03526(gptr<void>(static_cast<uint32_t>(o2r(4u))));
        o2resume(epoch, site + 8u);
        ctx = ::ga2::g_env.ctx;
        const bool childPredicate = o2r(2u) != 0u;
        ctx->branch_pc = entry + 0x28u;
        o2set(2u, o2r(17u)); // bnez delay slot, on either branch outcome.
        if (childPredicate)
        {
            o2set32(2u, 0u);
        }
        else
        {
            ctx->f[1] = ::ga2::load<float>(static_cast<uint32_t>(o2r(16u)) + 0x28u);
            ctx->f[0] = 0.0f;
            const bool equalZero = ctx->f[1] == ctx->f[0];
            ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (equalZero ? 0x00800000u : 0u);
            if (equalZero)
                o2set32(17u, 1u); // BC1TL delay slot executes only when equal.
            o2set(2u, o2r(17u));  // unconditional branch delay slot.
        }
    }
    else
    {
        o2set32(2u, 0u);
    }
    o2return(entry, 0x60u, frame, 0x20u, 0x10u, true, true);
    return static_cast<uint32_t>(o2r(2u));
}

// orig zettai 0x0012c4c0, mugen-1 0x0012cd38, mugen-2 0x0012cb80, eigou-1 0x0012ce98, eigou-2 0x0012cd38; cluster
// C00767 Transposes the matrix in place through sceVu0TransposeMatrix.
void Common_TransposeMatrixInPlace_C00767(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_TransposeMatrixInPlace_C00767)
    {
        sceVu0TransposeMatrix(gptr<float>(self.addr), gptr<float>(self.addr));
        return;
    }
    const uint32_t entry = kAddr_Common_TransposeMatrixInPlace_C00767;
    const uint32_t frame = static_cast<uint32_t>(o2r(29u)) - 0x10u;
    const __m128i row0 = ::ga2::load128(static_cast<uint32_t>(o2r(5u)) + 0x00u);
    const __m128i row1 = ::ga2::load128(static_cast<uint32_t>(o2r(5u)) + 0x10u);
    const __m128i row2 = ::ga2::load128(static_cast<uint32_t>(o2r(5u)) + 0x20u);
    const __m128i row3 = ::ga2::load128(static_cast<uint32_t>(o2r(5u)) + 0x30u);
    const __m128i t4 = _mm_unpacklo_epi32(row0, row1);
    const __m128i t5 = _mm_unpackhi_epi32(row0, row1);
    const __m128i t6 = _mm_unpacklo_epi32(row2, row3);
    const __m128i t7 = _mm_unpackhi_epi32(row2, row3);
    const __m128i t0 = _mm_unpacklo_epi64(t4, t6);
    const __m128i t1 = _mm_unpackhi_epi64(t4, t6);
    const __m128i t2 = _mm_unpacklo_epi64(t5, t7);
    const __m128i t3 = _mm_unpackhi_epi64(t5, t7);
    o2set32(29u, frame);
    ::ga2::store<uint64_t>(frame, o2r(31u));
    o2set(5u, o2r(4u)); // JAL delay slot: daddu a1,a0,zero, preserving the full lane.
    const uint64_t epoch = o2dispatch(entry + 8u, kAddr_sceVu0TransposeMatrix, entry + 0x10u);
    sceVu0TransposeMatrix(gptr<float>(static_cast<uint32_t>(o2r(4u))), gptr<float>(static_cast<uint32_t>(o2r(5u))));
    o2resume(epoch, entry + 0x10u);
    ctx = ::ga2::g_env.ctx;
    ctx->r[8] = t0;
    ctx->r[9] = t1;
    ctx->r[10] = t2;
    ctx->r[11] = t3;
    ctx->r[12] = t4;
    ctx->r[13] = t5;
    ctx->r[14] = t6;
    ctx->r[15] = t7;
    ctx->branch_pc = kAddr_sceVu0TransposeMatrix + 0x3cu; // callee JR, after its final SQ delay slot.
    o2return(entry, 0x14u, frame, 0x10u, 0u);
}

GA2_END_DISC_NS
