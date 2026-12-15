#include "ga2gen.h"

#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
uint64_t o1word(uint32_t x)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));
}
uint64_t o1reg(unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
}
uint32_t o1lo(unsigned r)
{
    return static_cast<uint32_t>(o1reg(r));
}
void o1set(unsigned r, uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], value);
}
uint32_t o1load(uint32_t address)
{
    return ::ga2::load<uint32_t>(address);
}
void o1store(uint32_t address, uint32_t value)
{
    ::ga2::store<uint32_t>(address, value);
}

uint64_t o1beginCall(uint32_t entry, uint32_t site, uint32_t target, uint32_t ret)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    o1set(31u, o1word(entry + ret));
    ctx->branch_pc = entry + site;
    ctx->pc = target;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    return epoch;
}
bool o1resume(uint64_t epoch)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    if (!ctx)
        return false;
    if (runtime && runtime->eeScheduler().fiberEpoch() != epoch && !runtime->eeScheduler().fiberVirtualPass(ctx))
    {
        runtime->eeScheduler().fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
    return true;
}
void o1return(uint32_t entry, uint32_t jrOffset, uint32_t frameSize, unsigned s0Offset, unsigned s1Offset,
              unsigned s2Offset, bool hasS2, unsigned raOffset)
{
    const uint32_t frame = o1lo(29u);
    if (s0Offset != 0xffffffffu)
        o1set(16u, ::ga2::load<uint64_t>(frame + s0Offset));
    if (s1Offset != 0xffffffffu)
        o1set(17u, ::ga2::load<uint64_t>(frame + s1Offset));
    if (hasS2)
        o1set(18u, ::ga2::load<uint64_t>(frame + s2Offset));
    o1set(31u, ::ga2::load<uint64_t>(frame + raOffset));
    const uint32_t target = o1lo(31u);
    o1set(29u, o1word(frame + frameSize));
    auto *ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = entry + jrOffset;
    ctx->in_delay_slot = false;
    ctx->pc = target;
}
void o1tailRelease(uint32_t entry, uint32_t jumpOffset, gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = entry + jumpOffset;
    ctx->pc = kAddr_C00060;
    ctx->in_delay_slot = false;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    (void)C00060(self);
    // A tail callee that resumes after a nested checkpoint returns through the
    // recompiled caller's virtual dispatcher pass before its continuation ends.
    (void)o1resume(epoch);
}
uint32_t o1defaultHeap()
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    return heaps[GA2_DISC];
}
}

// orig zettai 0x127418, mugen-1 0x127608, mugen-2 0x127498, eigou-1 0x127750, eigou-2 0x127608; cluster C00676
// Releases animation state, then optionally tail-dispatches the default heap release.
void C00676(gptr<void> self, uint64_t flags)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C00676;
    if (!ctx || ctx->pc != entry)
    {
        Common_ReleaseAnimationBuffer_C00678(self);
        if (flags & 1u)
            (void)C00060(self);
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x20u;
    o1set(29u, o1word(frame));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    o1set(16u, o1reg(5u));
    ::ga2::store<uint64_t>(frame + 8u, o1reg(17u));
    o1set(17u, o1reg(4u));
    ::ga2::store<uint64_t>(frame + 0x10u, o1reg(31u));

    // ANDI is the JAL delay instruction; S0 retains only bit zero for the later branch.
    o1set(16u, o1reg(16u) & 1u);
    const uint64_t epoch = o1beginCall(entry, 0x18u, kAddr_Common_ReleaseAnimationBuffer_C00678, 0x20u);
    ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return;
    Common_ReleaseAnimationBuffer_C00678(gptr<void>(o1lo(4u)));
    if (!o1resume(epoch))
        return;
    ctx = ::ga2::g_env.ctx;

    const bool release = o1reg(16u) != 0u;
    o1set(4u, o1reg(17u)); // BEQZ delay slot executes on both paths.
    if (release)
    {
        o1return(entry, 0x34u, 0x20u, 0u, 8u, 0u, false, 0x10u);
        o1tailRelease(entry, 0x34u, gptr<void>(o1lo(4u)));
        return;
    }
    o1return(entry, 0x4cu, 0x20u, 0u, 8u, 0u, false, 0x10u);
}

// orig zettai 0x10d278, mugen-1 0x10d2e0, mugen-2 0x10d2f8, eigou-1 0x10d2e0, eigou-2 0x10d2e0; cluster C00212
// Walks the cache-file list and releases each payload through its secondary heap.
void C00212()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t slot = 0x004e90e8u, metadata = 0x002d93b0u, metadataLui = 0x002e0000u, initialLui = 0x004f0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot = 0x00506c68u, metadata = 0x002f5bc0u, metadataLui = 0x002f0000u, initialLui = 0x00500000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t slot = 0x004ead68u, metadata = 0x002daf30u, metadataLui = 0x002e0000u, initialLui = 0x004f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot = 0x005154e8u, metadata = 0x00303e40u, metadataLui = 0x00300000u, initialLui = 0x00510000u;
#else
    constexpr uint32_t slot = 0x005080e8u, metadata = 0x002f6cc0u, metadataLui = 0x002f0000u, initialLui = 0x00510000u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C00212;
    if (!ctx || ctx->pc != entry)
    {
        const uint32_t heap = o1load(slot);
        if (heap)
        {
            uint32_t node = o1load(slot + 4u);
            while (node)
            {
                const uint32_t next = o1load(node + 0x88u);
                (void)C00024(gptr<void>(heap), gptr<void>(node), metadata, 0x18cu);
                node = next;
            }
        }
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x20u;
    o1set(29u, o1word(frame));
    o1set(2u, o1word(initialLui)); // LUI V0 precedes saving and constructing S1.
    ::ga2::store<uint64_t>(frame + 8u, o1reg(17u));
    o1set(17u, o1word(slot));
    o1set(4u, o1word(o1load(slot)));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    ::ga2::store<uint64_t>(frame + 0x10u, o1reg(18u));
    ::ga2::store<uint64_t>(frame + 0x18u, o1reg(31u)); // BEQZ delay slot.
    if (o1reg(4u) != 0u)
    {
        o1set(5u, o1word(o1load(slot + 4u)));
        o1set(18u, o1word(metadataLui)); // LUI S2 is the second BEQZ delay instruction.
        if (o1reg(5u) != 0u)
        {
            for (;;)
            {
                o1set(16u, o1word(o1load(o1lo(5u) + 0x88u)));
                o1set(6u, o1word(metadata));
                o1set(7u, 0x18cu);
                const uint64_t epoch = o1beginCall(entry, 0x38u, kAddr_C00024, 0x40u);
                ctx = ::ga2::g_env.ctx;
                if (!ctx)
                    return;
                (void)C00024(gptr<void>(o1lo(4u)), gptr<void>(o1lo(5u)), o1reg(6u), o1reg(7u));
                if (!o1resume(epoch))
                    return;

                o1set(5u, o1reg(16u));
                ctx = ::ga2::g_env.ctx;
                ctx->branch_pc = entry + 0x44u; // BNEL S0,zero; the delay load is annulled on exit.
                if (o1reg(5u) == 0u)
                    break;
                o1set(4u, o1word(o1load(o1lo(17u))));
                ctx->pc = entry + 0x30u;
                ctx->in_delay_slot = false;
                auto *runtime = ::ga2::g_env.runtime;
                const uint64_t backedgeEpoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
                if (!ctx)
                    return;
                if (runtime && runtime->eeScheduler().fiberEpoch() != backedgeEpoch &&
                    !runtime->eeScheduler().fiberVirtualPass(ctx))
                {
                    runtime->eeScheduler().fiberRearmResumeThrow();
                    throw EeDispatcherTransfer{};
                }
            }
        }
    }
    o1return(entry, 0x5cu, 0x20u, 0u, 8u, 0x10u, true, 0x18u);
}

// orig zettai 0x1129e0, mugen-1 0x112a48, mugen-2 0x112a60, eigou-1 0x112a48, eigou-2 0x112a48; cluster C00293
// Releases the optional record at self+0x14 and clears that slot after the call returns.
void C00293(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t heap = 0x002b6420u, metadata = 0x002d9b78u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t heap = 0x002d2920u, metadata = 0x002f6388u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t heap = 0x002b7f20u, metadata = 0x002db6f8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t heap = 0x002e09a0u, metadata = 0x00304608u;
#else
    constexpr uint32_t heap = 0x002d39a0u, metadata = 0x002f7488u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C00293;
    if (!ctx || ctx->pc != entry)
    {
        const uint32_t payload = o1load(self.addr + 0x14u);
        if (payload)
        {
            (void)C00024(gptr<void>(heap), gptr<void>(payload), metadata, 0xd2u);
            o1store(self.addr + 0x14u, 0u);
        }
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x10u;
    o1set(29u, o1word(frame));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    o1set(16u, o1reg(4u));
    ::ga2::store<uint64_t>(frame + 8u, o1reg(31u));
    o1set(2u, o1word(o1load(o1lo(16u) + 0x14u)));
    o1set(5u, o1reg(2u)); // BEQZ delay slot.
    if (o1reg(2u) != 0u)
    {
        o1set(4u, o1word(heap));
        o1set(6u, o1word(metadata));
        o1set(7u, 0xd2u);
        const uint64_t epoch = o1beginCall(entry, 0x2cu, kAddr_C00024, 0x34u);
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        (void)C00024(gptr<void>(o1lo(4u)), gptr<void>(o1lo(5u)), o1reg(6u), o1reg(7u));
        if (!o1resume(epoch))
            return;
        o1store(o1lo(16u) + 0x14u, 0u); // JAL+8 continuation executes after C00024 returns.
    }
    o1return(entry, 0x40u, 0x10u, 0u, 0xffffffffu, 0u, false, 8u);
}

// orig zettai 0x113e50, mugen-1 0x113f18, mugen-2 0x113ed0, eigou-1 0x113f18, eigou-2 0x113f18; cluster C00345
// Clears the optional record and conditionally tail-dispatches the default heap release.
void C00345(gptr<void> self, uint64_t flags)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C00345;
    if (!ctx || ctx->pc != entry)
    {
        const uint32_t payload = o1load(self.addr + 0x48u);
        if (payload)
        {
            (void)C00062(gptr<void>(payload));
            o1store(self.addr + 0x48u, 0u);
        }
        if (flags & 1u)
            (void)C00060(self);
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x20u;
    o1set(29u, o1word(frame));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    o1set(16u, o1reg(4u));
    ::ga2::store<uint64_t>(frame + 8u, o1reg(17u));
    o1set(17u, o1reg(5u));
    ::ga2::store<uint64_t>(frame + 0x10u, o1reg(31u));
    o1set(2u, o1word(o1load(o1lo(16u) + 0x48u)));
    o1set(4u, o1reg(2u)); // BEQZ delay slot.
    if (o1reg(2u) != 0u)
    {
        const uint64_t epoch = o1beginCall(entry, 0x24u, kAddr_C00062, 0x2cu);
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        (void)C00062(gptr<void>(o1lo(4u)));
        if (!o1resume(epoch))
            return;
        o1store(o1lo(16u) + 0x48u, 0u); // JAL+8 continuation follows the callee.
    }
    o1set(2u, o1reg(17u) & 1u);
    const bool release = o1reg(2u) != 0u;
    o1set(4u, o1reg(16u)); // BEQZ delay slot.
    if (release)
    {
        o1return(entry, 0x48u, 0x20u, 0u, 8u, 0u, false, 0x10u);
        o1tailRelease(entry, 0x48u, gptr<void>(o1lo(4u)));
        return;
    }
    o1return(entry, 0x5cu, 0x20u, 0u, 8u, 0u, false, 0x10u);
}

// orig zettai 0x167c90, mugen-1 0x172678, mugen-2 0x169730, eigou-1 0x176348, eigou-2 0x173198; cluster C01793
// Releases the optional payload at self and conditionally tail-dispatches its owner.
void C01793(gptr<void> self, uint64_t flags)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C01793;
    if (!ctx || ctx->pc != entry)
    {
        const uint32_t payload = o1load(self.addr);
        if (payload)
        {
            (void)C00060(gptr<void>(payload));
            o1store(self.addr, 0u);
        }
        if (flags & 1u)
            (void)C00060(self);
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x20u;
    o1set(29u, o1word(frame));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    o1set(16u, o1reg(4u));
    ::ga2::store<uint64_t>(frame + 8u, o1reg(17u));
    o1set(17u, o1reg(5u));
    ::ga2::store<uint64_t>(frame + 0x10u, o1reg(31u));
    o1set(2u, o1word(o1load(o1lo(16u))));
    o1set(4u, o1reg(2u)); // BEQZ delay slot.
    if (o1reg(2u) != 0u)
    {
        const uint64_t epoch = o1beginCall(entry, 0x24u, kAddr_C00060, 0x2cu);
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        (void)C00060(gptr<void>(o1lo(4u)));
        if (!o1resume(epoch))
            return;
        o1store(o1lo(16u), 0u); // JAL+8 continuation follows the callee.
    }
    o1set(2u, o1reg(17u) & 1u);
    const bool release = o1reg(2u) != 0u;
    o1set(4u, o1reg(16u)); // BEQZ delay slot.
    if (release)
    {
        o1return(entry, 0x48u, 0x20u, 0u, 8u, 0u, false, 0x10u);
        o1tailRelease(entry, 0x48u, gptr<void>(o1lo(4u)));
        return;
    }
    o1return(entry, 0x5cu, 0x20u, 0u, 8u, 0u, false, 0x10u);
}

// orig zettai 0x1d40e0, mugen-1 0x1ec310, mugen-2 0x1d5b80, eigou-1 0x1f6300, eigou-2 0x1ecef0; cluster C03367
// Clears the adventure-effect records, then conditionally tail-dispatches the default heap release.
void C03367(gptr<void> self, uint64_t flags)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C03367;
    if (!ctx || ctx->pc != entry)
    {
        Game_ClearAdveffectRecords_C03368(self);
        if (flags & 1u)
            (void)C00060(self);
        return;
    }

    const uint32_t frame = o1lo(29u) - 0x20u;
    o1set(29u, o1word(frame));
    ::ga2::store<uint64_t>(frame, o1reg(16u));
    o1set(16u, o1reg(5u));
    ::ga2::store<uint64_t>(frame + 8u, o1reg(17u));
    o1set(17u, o1reg(4u));
    ::ga2::store<uint64_t>(frame + 0x10u, o1reg(31u));

    // ANDI is the JAL delay instruction; preserve the full incoming selector in the saved frame.
    o1set(16u, o1reg(16u) & 1u);
    const uint64_t epoch = o1beginCall(entry, 0x18u, kAddr_Game_ClearAdveffectRecords_C03368, 0x20u);
    ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return;
    Game_ClearAdveffectRecords_C03368(gptr<void>(o1lo(4u)));
    if (!o1resume(epoch))
        return;

    const bool release = o1reg(16u) != 0u;
    o1set(4u, o1reg(17u)); // BEQZ delay slot.
    if (release)
    {
        o1return(entry, 0x34u, 0x20u, 0u, 8u, 0u, false, 0x10u);
        o1tailRelease(entry, 0x34u, gptr<void>(o1lo(4u)));
        return;
    }
    o1return(entry, 0x4cu, 0x20u, 0u, 8u, 0u, false, 0x10u);
}

GA2_END_DISC_NS
