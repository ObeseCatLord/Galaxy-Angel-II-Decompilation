#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t m2reg(unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
    }
    uint64_t m2sx(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void m2put(unsigned r, uint64_t v)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->r[r] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(v)), _mm_srli_si128(ctx->r[r], 8));
    }
    void m2put32(unsigned r, uint32_t v) { m2put(r, m2sx(v)); }

    struct M2Call { PS2Runtime *runtime{}; uint64_t epoch{}; uint32_t continuation{}; };

    M2Call m2dispatch(uint32_t site, uint32_t target, uint32_t continuation)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
        m2put32(31u, continuation);
        ctx->branch_pc = site;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        ::ga2::abi::spin(8u);
        return {runtime, epoch, continuation};
    }

    void m2resume(const M2Call &call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = call.continuation;
        ctx->in_delay_slot = false;
        if (call.runtime)
        {
            auto &scheduler = call.runtime->eeScheduler();
            if (scheduler.fiberEpoch() != call.epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
    }

    void m2return(uint32_t entry, uint32_t jrOffset, uint32_t frame, uint32_t frameSize,
                  uint32_t raOffset, bool saveS0 = false, bool saveS1 = false)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (saveS0) m2put(16u, ::ga2::load<uint64_t>(frame));
        if (saveS1) m2put(17u, ::ga2::load<uint64_t>(frame + 8u));
        const uint64_t ra = ::ga2::load<uint64_t>(frame + raOffset);
        m2put(31u, ra);
        m2put32(29u, frame + frameSize);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ra);
    }

    constexpr uint32_t kC01244Slot =
#if GA2_DISC_IS(ZETTAI)
        0x002bcf00u;
#elif GA2_DISC_IS(MUGEN_1)
        0x002d9400u;
#elif GA2_DISC_IS(MUGEN_2)
        0x002bea00u;
#elif GA2_DISC_IS(EIGOU_1)
        0x002e7480u;
#else
        0x002da4a8u;
#endif

    constexpr uint32_t kC03271 =
#if GA2_DISC_IS(ZETTAI)
        0x001ce6b8u;
#elif GA2_DISC_IS(MUGEN_1)
        0x001e61c0u;
#elif GA2_DISC_IS(MUGEN_2)
        0x001d0158u;
#elif GA2_DISC_IS(EIGOU_1)
        0x001f0100u;
#else
        0x001e6da0u;
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kC01565 =
#if GA2_DISC_IS(MUGEN_1)
        0x00160180u;
#elif GA2_DISC_IS(EIGOU_1)
        0x00162238u;
#else
        0x00160bb8u;
#endif
#endif
}

// orig zettai 0x00148930, mugen-1 0x0014b7c8, mugen-2 0x00149198, eigou-1 0x0014cb10, eigou-2 0x0014c350; cluster C01244
// Releases the stored path-table reference at the per-disc static slot.
void Game_ReleaseScenePathIndex_C01244()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ReleaseScenePathIndex_C01244)
    {
        Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(kC01244Slot));
        return;
    }
    const uint32_t entry = kAddr_Game_ReleaseScenePathIndex_C01244;
    const uint32_t frame = static_cast<uint32_t>(m2reg(29u)) - 0x10u;
    m2put32(29u, frame);
    ::ga2::store<uint64_t>(frame, m2reg(31u));
    const uint32_t site = entry + 0x0cu;
    m2put32(4u, kC01244Slot); // Final LUI/ADDIU value in the JAL delay slot.
    const auto call = m2dispatch(site, kAddr_Common_ReleaseStoredIndex_C00229, entry + 0x14u);
    Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(static_cast<uint32_t>(m2reg(4u))));
    m2resume(call);
    m2return(entry, 0x18u, frame, 0x10u, 0u);
}

// orig zettai 0x0010db88, mugen-1 0x0010dbf0, mugen-2 0x0010dc08, eigou-1 0x0010dbf0, eigou-2 0x0010dbf0; cluster C00226
// Releases the stored index then tail-dispatches the object to C00060 when the low selector bit is set.
void Common_ReleaseIndexAndMaybeFree_C00226(gptr<void> object, uint64_t selector)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_ReleaseIndexAndMaybeFree_C00226)
    {
        Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(object.addr));
        if (selector & 1u) (void)C00060(object);
        return;
    }
    const uint32_t entry = kAddr_Common_ReleaseIndexAndMaybeFree_C00226;
    const uint32_t frame = static_cast<uint32_t>(m2reg(29u)) - 0x20u;
    m2put32(29u, frame);
    ::ga2::store<uint64_t>(frame, m2reg(16u));
    ::ga2::store<uint64_t>(frame + 8u, m2reg(17u));
    ::ga2::store<uint64_t>(frame + 0x10u, m2reg(31u));
    m2put(16u, m2reg(5u));
    m2put(17u, m2reg(4u));
    m2put32(16u, static_cast<uint32_t>(m2reg(16u)) & 1u); // JAL delay slot.
    const auto call = m2dispatch(entry + 0x18u, kAddr_Common_ReleaseStoredIndex_C00229, entry + 0x20u);
    Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(static_cast<uint32_t>(m2reg(4u))));
    m2resume(call);
    ctx = ::ga2::g_env.ctx;
    const bool freeObject = m2reg(16u) != 0u;
    ctx->branch_pc = entry + 0x20u;
    ctx->in_delay_slot = false;
    m2put32(4u, static_cast<uint32_t>(m2reg(17u))); // beqz delay slot.
    if (freeObject)
    {
        const uint64_t s0 = ::ga2::load<uint64_t>(frame);
        const uint64_t s1 = ::ga2::load<uint64_t>(frame + 8u);
        const uint64_t ra = ::ga2::load<uint64_t>(frame + 0x10u);
        m2put(16u, s0);
        m2put(17u, s1);
        m2put(31u, ra);
        m2put32(29u, frame + 0x20u); // J delay slot.
        ctx->branch_pc = entry + 0x34u;
        ctx->pc = kAddr_C00060;
        (void)C00060(gptr<void>(static_cast<uint32_t>(m2reg(4u))));
        return;
    }
    ctx->pc = entry + 0x40u;
    m2return(entry, 0x4cu, frame, 0x20u, 0x10u, true, true);
}

// orig zettai 0x001ce620, mugen-1 0x001e6128, mugen-2 0x001d00c0, eigou-1 0x001f0068, eigou-2 0x001e6d08; cluster C03269
// Calls the empty C03271 leaf and tail-dispatches self to C00060 on the low selector-bit arm.
void Game_ReleaseResCacheIfSelected_C03269(gptr<void> self, uint64_t selector)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ReleaseResCacheIfSelected_C03269)
    {
        Game_EmptyFn3271();
        if (selector & 1u) (void)C00060(self);
        return;
    }
    const uint32_t entry = kAddr_Game_ReleaseResCacheIfSelected_C03269;
    const uint32_t frame = static_cast<uint32_t>(m2reg(29u)) - 0x20u;
    m2put32(29u, frame);
    ::ga2::store<uint64_t>(frame, m2reg(16u));
    ::ga2::store<uint64_t>(frame + 8u, m2reg(17u));
    ::ga2::store<uint64_t>(frame + 0x10u, m2reg(31u));
    m2put(16u, m2reg(5u));
    m2put(17u, m2reg(4u));
    m2put32(16u, static_cast<uint32_t>(m2reg(16u)) & 1u);
    const auto call = m2dispatch(entry + 0x18u, kC03271, entry + 0x20u);
    Game_EmptyFn3271();
    m2resume(call); // C03271 is JR RA with no delay instruction; branch_pc remains this JAL.
    ctx = ::ga2::g_env.ctx;
    const bool freeObject = m2reg(16u) != 0u;
    ctx->branch_pc = entry + 0x20u;
    ctx->in_delay_slot = false;
    m2put32(4u, static_cast<uint32_t>(m2reg(17u)));
    if (freeObject)
    {
        const uint64_t s0 = ::ga2::load<uint64_t>(frame);
        const uint64_t s1 = ::ga2::load<uint64_t>(frame + 8u);
        const uint64_t ra = ::ga2::load<uint64_t>(frame + 0x10u);
        m2put(16u, s0);
        m2put(17u, s1);
        m2put(31u, ra);
        m2put32(29u, frame + 0x20u);
        ctx->branch_pc = entry + 0x34u;
        ctx->pc = kAddr_C00060;
        (void)C00060(gptr<void>(static_cast<uint32_t>(m2reg(4u))));
        return;
    }
    ctx->pc = entry + 0x40u;
    m2return(entry, 0x4cu, frame, 0x20u, 0x10u, true, true);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00160160, eigou-1 0x00162218, eigou-2 0x00160b98; cluster C01564
// Runs C01565 through its native nested initializer calls.
void Game_InitializeScenePostEffect_C01564(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_InitializeScenePostEffect_C01564)
    {
        Game_C01565(self);
        return;
    }
    const uint32_t entry = kAddr_Game_InitializeScenePostEffect_C01564;
    const uint32_t frame = static_cast<uint32_t>(m2reg(29u)) - 0x10u;
    m2put32(29u, frame);
    ::ga2::store<uint64_t>(frame, m2reg(31u));
    const auto call = m2dispatch(entry + 8u, kC01565, entry + 0x10u);
    Game_C01565(gptr<void>(static_cast<uint32_t>(m2reg(4u))));
    m2resume(call);
    m2return(entry, 0x14u, frame, 0x10u, 0u);
}
#endif

// orig zettai 0x001146f8, mugen-1 0x001147c0, mugen-2 0x00114778, eigou-1 0x001147c0, eigou-2 0x001147c0; cluster C00358
// Allocates count four-byte elements, stores the pointer, and zeroes count bytes as in the stock caller.
void Common_AllocateAndClearModelBytes_C00358(gptr<void> self, uint32_t count)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_AllocateAndClearModelBytes_C00358)
    {
        field<uint32_t>(self, 0x44u) = count;
        const uint32_t bytes = count << 2u;
        const auto block = C00061(m2sx(bytes));
        field<uint32_t>(self, 0x48u) = block.addr;
        (void)Libc_memset(block, 0, count);
        return;
    }
    const uint32_t entry = kAddr_Common_AllocateAndClearModelBytes_C00358;
    const uint32_t frame = static_cast<uint32_t>(m2reg(29u)) - 0x10u;
    m2put32(29u, frame);
    ::ga2::store<uint64_t>(frame, m2reg(16u));
    ::ga2::store<uint64_t>(frame + 8u, m2reg(31u));
    m2put(16u, m2reg(4u));
    m2put(4u, m2reg(5u)); // daddu a0,a1,zero preserves the full incoming scalar lane.
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m2reg(16u))), 0x44u) = static_cast<uint32_t>(m2reg(4u));
    m2put32(31u, entry + 0x1cu);
    m2put32(4u, static_cast<uint32_t>(m2reg(4u)) << 2u); // C00061 JAL delay slot: sll a0,a0,2.
    const auto allocCall = m2dispatch(entry + 0x18u, kAddr_C00061, entry + 0x20u);
    (void)C00061(m2reg(4u));
    m2resume(allocCall);
    ctx = ::ga2::g_env.ctx;
    m2put32(5u, 0u);
    m2put32(6u, ::ga2::load<uint32_t>(static_cast<uint32_t>(m2reg(16u)) + 0x44u));
    m2put(4u, m2reg(2u)); // daddu a0,v0,zero after the allocator's return value is live.
    m2put32(31u, entry + 0x34u);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(m2reg(16u))), 0x48u) = static_cast<uint32_t>(m2reg(2u)); // JAL delay store.
    const auto clearCall = m2dispatch(entry + 0x2cu, kAddr_Libc_memset, entry + 0x34u);
    (void)Libc_memset(gptr<void>(static_cast<uint32_t>(m2reg(4u))), static_cast<int32_t>(m2reg(5u)), static_cast<uint32_t>(m2reg(6u)));
    m2resume(clearCall);
    m2return(entry, 0x3cu, frame, 0x10u, 8u, true);
}

GA2_END_DISC_NS
