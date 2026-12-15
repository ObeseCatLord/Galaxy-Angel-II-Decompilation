#include "ga2gen.h"

#include "ga2/field.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
void Game_C05083(gptr<void> self, uint64_t amount);
void SceFsSemInit_C05890();
int32_t CreateSema(uint64_t descriptor);
int32_t WaitSema(uint64_t id);
void Game_ApplySceneWord_C01447(gptr<void> self, gptr<void> other, int64_t mode);
uint32_t Sjis_IsLeadByte(uint32_t c);
gptr<void> Common_ListNodeAt(gptr<void> list, uint32_t index);

namespace
{
uint64_t qReg(const R5900Context &ctx, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
}
uint32_t qLow(const R5900Context &ctx, unsigned r)
{
    return static_cast<uint32_t>(qReg(ctx, r));
}
uint64_t qSx(uint32_t v)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}
void qSet(R5900Context &ctx, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(ctx.r[r], static_cast<int64_t>(v));
}
void qSet32(R5900Context &ctx, unsigned r, uint32_t v)
{
    qSet(ctx, r, qSx(v));
}
void qReturn(R5900Context *ctx, uint32_t entry, uint32_t jrOffset, uint64_t ra)
{
    ctx->branch_pc = entry + jrOffset;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ra);
}
void qResumeAfterCall(uint32_t returnPc, uint64_t epoch, PS2Runtime *runtime)
{
    auto *ctx = ::ga2::g_env.ctx;
    ctx->pc = returnPc;
    ctx->in_delay_slot = false;
    if (runtime && runtime->eeScheduler().fiberEpoch() != epoch && !runtime->eeScheduler().fiberVirtualPass(ctx))
    {
        runtime->eeScheduler().fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}
uint64_t qJal(uint32_t entry, uint32_t off, uint32_t target)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    qSet32(*ctx, 31u, entry + off + 8u);
    ctx->branch_pc = entry + off;
    ctx->in_delay_slot = false;
    ctx->pc = target;
    ::ga2::abi::spin(8u);
    return epoch;
}
void qListCheckpoint(uint32_t pc, uint32_t branch)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    ctx->pc = pc;
    ctx->branch_pc = branch;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(32u);
    ctx = ::ga2::g_env.ctx;
    if (runtime && runtime->eeScheduler().fiberEpoch() != epoch && !runtime->eeScheduler().fiberVirtualPass(ctx))
    {
        runtime->eeScheduler().fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}
gptr<void> qListNodeAtGuest(uint32_t entry)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint64_t ra = qReg(*ctx, 31u);
    const uint32_t list = qLow(*ctx, 4u);
    const uint64_t indexWide = qReg(*ctx, 5u);
    const uint32_t index = qLow(*ctx, 5u);
    const uint32_t count = ::ga2::load<uint32_t>(list + 0x18u);
    qSet32(*ctx, 3u, count);
    qSet32(*ctx, 2u, indexWide < qSx(count) ? 1u : 0u);
    if (qReg(*ctx, 2u) == 0u)
    {
        qSet32(*ctx, 2u, 0u);
        qReturn(ctx, entry, 8u, ra);
        return gptr<void>(0u);
    }
    const uint32_t sentinel = list + 0x10u;
    qSet32(*ctx, 2u, count >> 1u);
    qSet32(*ctx, 2u, qReg(*ctx, 2u) < qReg(*ctx, 5u) ? 1u : 0u);
    qSet32(*ctx, 6u, sentinel);
    const bool front = qReg(*ctx, 2u) == 0u;
    if (front)
    {
        qSet32(*ctx, 4u, ::ga2::load<uint32_t>(sentinel));
        qSet32(*ctx, 3u, 0u);
        if (qLow(*ctx, 4u) == sentinel)
        {
            qSet32(*ctx, 2u, 0u);
            qReturn(ctx, entry, 0x24u, ra);
            return gptr<void>(0u);
        }
        for (;;)
        {
            qSet(*ctx, 2u, qReg(*ctx, 4u));
            if (qReg(*ctx, 3u) == qReg(*ctx, 5u))
            {
                const uint32_t selected = qLow(*ctx, 2u);
                qReturn(ctx, entry, 0x30u, ra);
                return gptr<void>(selected);
            }
            qSet32(*ctx, 4u, ::ga2::load<uint32_t>(qLow(*ctx, 4u)));
            const bool again = qLow(*ctx, 4u) != sentinel;
            qSet32(*ctx, 3u, qLow(*ctx, 3u) + 1u);
            if (!again)
            {
                qSet32(*ctx, 2u, 0u);
                qReturn(ctx, entry, 0x54u, ra);
                return gptr<void>(0u);
            }
            qListCheckpoint(entry + 0x30u, entry + 0x4cu);
            ctx = ::ga2::g_env.ctx;
        }
    }
    qSet32(*ctx, 4u, ::ga2::load<uint32_t>(list + 0x14u));
    qSet32(*ctx, 2u, count - qLow(*ctx, 5u));
    qSet32(*ctx, 5u, qLow(*ctx, 2u) - 1u);
    qSet32(*ctx, 3u, 0u);
    if (qLow(*ctx, 4u) == sentinel)
    {
        qSet32(*ctx, 2u, 0u);
        qReturn(ctx, entry, 0x6cu, ra);
        return gptr<void>(0u);
    }
    for (;;)
    {
        qSet(*ctx, 2u, qReg(*ctx, 4u));
        if (qReg(*ctx, 3u) == qReg(*ctx, 5u))
        {
            const uint32_t selected = qLow(*ctx, 2u);
            qReturn(ctx, entry, 0x78u, ra);
            return gptr<void>(selected);
        }
        qSet32(*ctx, 4u, ::ga2::load<uint32_t>(qLow(*ctx, 4u) + 4u));
        const bool again = qLow(*ctx, 4u) != sentinel;
        qSet32(*ctx, 3u, qLow(*ctx, 3u) + 1u);
        if (!again)
        {
            qSet32(*ctx, 2u, 0u);
            qReturn(ctx, entry, 0x94u, ra);
            return gptr<void>(0u);
        }
        qListCheckpoint(entry + 0x78u, entry + 0x94u);
        ctx = ::ga2::g_env.ctx;
    }
}
} // namespace

// orig zettai 0x246d90, mugen-1 0x260990, mugen-2 0x248840, eigou-1 0x26d6d0,
// eigou-2 0x261a00; cluster C05099 Restores the leaf frame and tail-jumps to
// the semaphore-protected counter update.
void Game_C05099(gptr<void> self, uint64_t amount)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C05099)
    {
        Game_C05083(self, amount);
        return;
    }
    const uint32_t entry = kAddr_Game_C05099;
    const uint32_t frame = qLow(*ctx, 29u) - 0x10u;
    const uint64_t ra = qReg(*ctx, 31u);
    qSet32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, ra);
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    qSet32(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x0cu;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Game_C05083;
    Game_C05083(gptr<void>(qLow(*ctx, 4u)), qReg(*ctx, 5u));
}

// orig zettai 0x274248, mugen-1 0x28fe48, mugen-2 0x275d08, eigou-1 0x29cbc8,
// eigou-2 0x290ec8; cluster C05891 Initializes the filesystem wait semaphore,
// waits on it, and returns zero.
void SceFsWaitS_C05891()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_SceFsWaitS_C05891)
    {
        SceFsSemInit_C05890();
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t semGlobal = 0x002d25c4u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t semGlobal = 0x002eebc4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t semGlobal = 0x002d40c4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t semGlobal = 0x002fccc4u;
#else
        constexpr uint32_t semGlobal = 0x002efc84u;
#endif
        (void)WaitSema(::ga2::load<uint32_t>(semGlobal));
        return;
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t seg = 0x002d0000u, semGlobal = 0x002d25c4u, waitTarget = 0x0026f760u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t seg = 0x002f0000u, semGlobal = 0x002eebc4u, waitTarget = 0x0028b360u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t seg = 0x002d0000u, semGlobal = 0x002d40c4u, waitTarget = 0x00271220u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t seg = 0x00300000u, semGlobal = 0x002fccc4u, waitTarget = 0x002980e0u;
#else
    constexpr uint32_t seg = 0x002f0000u, semGlobal = 0x002efc84u, waitTarget = 0x0028c3e0u;
#endif
    const uint32_t entry = kAddr_SceFsWaitS_C05891;
    const uint32_t frame = qLow(*ctx, 29u) - 0x10u;
    const uint64_t savedRa = qReg(*ctx, 31u);
    qSet32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, savedRa);
    uint64_t epoch = qJal(entry, 8u, kAddr_SceFsSemInit_C05890);
    SceFsSemInit_C05890();
    qResumeAfterCall(entry + 0x10u, epoch, ::ga2::g_env.runtime);
    ctx = ::ga2::g_env.ctx;
    qSet32(*ctx, 2u, seg);
    const uint32_t sem = ::ga2::load<uint32_t>(semGlobal);
    qSet32(*ctx, 4u, sem); // lw a0 in the second JAL delay slot
    epoch = qJal(entry, 0x14u, waitTarget);
    (void)WaitSema(qReg(*::ga2::g_env.ctx, 4u));
    qResumeAfterCall(entry + 0x1cu, epoch, ::ga2::g_env.runtime);
    ctx = ::ga2::g_env.ctx;
    qSet32(*ctx, 2u, 0u);
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    qSet32(*ctx, 29u, frame + 0x10u);
    qReturn(ctx, entry, 0x24u, qReg(*ctx, 31u));
}

// orig zettai 0x273b60, mugen-1 0x28f760, mugen-2 0x275620, eigou-1 0x29c4e0,
// eigou-2 0x2907e0; cluster C05884 Creates the two filesystem stdio semaphores
// only when the first global is -1.
void SceFsIobSemaMK_C05884()
{
    auto *ctx = ::ga2::g_env.ctx;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t segment = 0x002d0000u, global1 = 0x002d25c8u, global2 = 0x002d25ccu, label1 = 0x004e5a80u,
                       label2 = 0x004e5a90u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t segment = 0x002f0000u, global1 = 0x002eebc8u, global2 = 0x002eebccu, label1 = 0x00503650u,
                       label2 = 0x00503660u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t segment = 0x002d0000u, global1 = 0x002d40c8u, global2 = 0x002d40ccu, label1 = 0x004e7720u,
                       label2 = 0x004e7730u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t segment = 0x00300000u, global1 = 0x002fccc8u, global2 = 0x002fccccu, label1 = 0x00511ec0u,
                       label2 = 0x00511ed0u;
#else
    constexpr uint32_t segment = 0x002f0000u, global1 = 0x002efc88u, global2 = 0x002efc8cu, label1 = 0x00504ae0u,
                       label2 = 0x00504af0u;
#endif
    if (!ctx || ctx->pc != kAddr_SceFsIobSemaMK_C05884)
    {
        if (!ctx)
            return;
        qSet32(*ctx, 3u, 0xffffffffu);
        const uint32_t current = ::ga2::load<uint32_t>(global1);
        qSet32(*ctx, 2u, current);
        if (current != 0xffffffffu)
            return;
        // Typed callers still need the two real descriptors. Use the unused guest
        // stack area the original frame would occupy, without changing SP/PC.
        const uint32_t descriptor = qLow(*ctx, 29u) - 0x40u;
        ::ga2::store<uint32_t>(descriptor + 4u, 1u);
        ::ga2::store<uint32_t>(descriptor + 8u, 1u);
        ::ga2::store<uint32_t>(descriptor + 0x14u, label1);
        qSet32(*ctx, 2u, label1);
        qSet32(*ctx, 3u, 1u);
        qSet32(*ctx, 4u, descriptor);
        const int32_t id1 = CreateSema(descriptor);
        qSet32(*::ga2::g_env.ctx, 2u, static_cast<uint32_t>(id1));
        ::ga2::store<uint32_t>(global1, static_cast<uint32_t>(id1));
        qSet32(*::ga2::g_env.ctx, 2u, label2);
        qSet32(*::ga2::g_env.ctx, 3u, label2);
        ::ga2::store<uint32_t>(descriptor + 0x14u, label2);
        qSet32(*::ga2::g_env.ctx, 4u, descriptor);
        const int32_t id2 = CreateSema(descriptor);
        qSet32(*::ga2::g_env.ctx, 2u, static_cast<uint32_t>(id2));
        qSet32(*::ga2::g_env.ctx, 3u, segment);
        ::ga2::store<uint32_t>(global2, static_cast<uint32_t>(id2));
        return;
    }
    const uint32_t entry = kAddr_SceFsIobSemaMK_C05884, frame = qLow(*ctx, 29u) - 0x40u;
    const uint64_t s0 = qReg(*ctx, 16u), ra = qReg(*ctx, 31u);
    qSet32(*ctx, 29u, frame);
    qSet32(*ctx, 3u, 0xffffffffu);
    ::ga2::store<uint64_t>(frame + 0x20u, s0);
    qSet32(*ctx, 16u, segment);
    ::ga2::store<uint64_t>(frame + 0x30u, ra);
    const uint32_t current = ::ga2::load<uint32_t>(global1);
    qSet32(*ctx, 2u, current);
    ctx->branch_pc = entry + 0x18u;
    if (current == 0xffffffffu)
    {
        ::ga2::store<uint32_t>(frame + 4u, 1u);
        ::ga2::store<uint32_t>(frame + 8u, 1u);
        ::ga2::store<uint32_t>(frame + 0x14u, label1);
        qSet32(*ctx, 2u, label1);
        qSet32(*ctx, 3u, 1u);
        qSet32(*ctx, 4u, frame);
        uint64_t epoch = qJal(entry, 0x38u, kAddr_CreateSema);
        const int32_t id1 = CreateSema(qReg(*::ga2::g_env.ctx, 4u));
        qResumeAfterCall(entry + 0x40u, epoch, ::ga2::g_env.runtime);
        ctx = ::ga2::g_env.ctx;
        qSet32(*ctx, 2u, static_cast<uint32_t>(id1));
        ::ga2::store<uint32_t>(global1, static_cast<uint32_t>(id1));
        qSet32(*ctx, 2u, label2);
        qSet32(*ctx, 3u, label2);
        ::ga2::store<uint32_t>(frame + 0x14u, label2);
        qSet32(*ctx, 4u, frame);
        epoch = qJal(entry, 0x50u, kAddr_CreateSema);
        const int32_t id2 = CreateSema(qReg(*::ga2::g_env.ctx, 4u));
        qResumeAfterCall(entry + 0x58u, epoch, ::ga2::g_env.runtime);
        ctx = ::ga2::g_env.ctx;
        qSet32(*ctx, 2u, static_cast<uint32_t>(id2));
        qSet32(*ctx, 3u, segment);
        ::ga2::store<uint32_t>(global2, static_cast<uint32_t>(id2));
    }
    ctx = ::ga2::g_env.ctx;
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x30u));
    qSet(*ctx, 16u, ::ga2::load<uint64_t>(frame + 0x20u));
    qSet32(*ctx, 29u, frame + 0x40u);
    qReturn(ctx, entry, 0x68u, qReg(*ctx, 31u));
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x15b318, mugen-2 0x157ba8, eigou-1 0x15d310, eigou-2 0x15bd48;
// cluster C01446 Permutes the three arguments and calls C01447 with the
// original delay-slot order.
void Game_ApplySceneWordWrapper_C01446(gptr<void> arg0, uint64_t arg1, gptr<void> arg2)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ApplySceneWordWrapper_C01446)
    {
        Game_ApplySceneWord_C01447(arg2, arg0, static_cast<int64_t>(arg1));
        return;
    }
    const uint32_t entry = kAddr_Game_ApplySceneWordWrapper_C01446, frame = qLow(*ctx, 29u) - 0x10u;
    const uint64_t ra = qReg(*ctx, 31u), self = qReg(*ctx, 4u), mode = qReg(*ctx, 5u), other = qReg(*ctx, 6u);
    qSet(*ctx, 2u, self);
    qSet(*ctx, 4u, other);
    qSet(*ctx, 5u, self); // daddu a1,v0,zero in the JAL delay slot.
    qSet32(*ctx, 29u, frame);
    qSet(*ctx, 6u, mode);
    ::ga2::store<uint64_t>(frame, ra);
    qSet32(*ctx, 31u, entry + 0x1cu);
    ctx->branch_pc = entry + 0x14u;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Game_ApplySceneWord_C01447;
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    ::ga2::abi::spin(8u);
    Game_ApplySceneWord_C01447(gptr<void>(qLow(*::ga2::g_env.ctx, 4u)), gptr<void>(qLow(*::ga2::g_env.ctx, 5u)),
                               static_cast<int64_t>(qReg(*::ga2::g_env.ctx, 6u)));
    qResumeAfterCall(entry + 0x1cu, epoch, runtime);
    ctx = ::ga2::g_env.ctx;
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    qSet32(*ctx, 29u, frame + 0x10u);
    qReturn(ctx, entry, 0x20u, qReg(*ctx, 31u));
}
#endif

// orig zettai 0x1e0a78, mugen-1 0x1f90e0, mugen-2 0x1e2520, eigou-1 0x203848,
// eigou-2 0x1f9cc0; cluster C03600 Scans one Shift-JIS line, consuming two
// bytes for lead bytes and stopping at NUL or newline.
int32_t Game_SjisLineLength_C03600(gptr<const char> text)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_SjisLineLength_C03600)
    {
        uint32_t off = 0;
        while (::ga2::load<uint8_t>(text.addr + off) != 0u)
        {
            const uint8_t c = ::ga2::load<uint8_t>(text.addr + off);
            if (Sjis_IsLeadByte(c))
                off += 2u;
            else if (c == 10u)
                break;
            else
                ++off;
        }
        return static_cast<int32_t>(off);
    }
    const uint32_t entry = kAddr_Game_SjisLineLength_C03600, frame = qLow(*ctx, 29u) - 0x20u, start = qLow(*ctx, 4u);
    const uint64_t startWide = qReg(*ctx, 4u);
    const uint64_t ra = qReg(*ctx, 31u), s0 = qReg(*ctx, 16u), s1 = qReg(*ctx, 17u), s2 = qReg(*ctx, 18u);
    qSet32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, s0);
    ::ga2::store<uint64_t>(frame + 8u, s1);
    ::ga2::store<uint64_t>(frame + 0x10u, s2);
    ::ga2::store<uint64_t>(frame + 0x18u, ra);
    qSet(*ctx, 16u, startWide);
    qSet(*ctx, 17u, startWide);
    qSet32(*ctx, 18u, 10u);
    uint32_t cur = start;
    uint8_t ch = 0;
    bool done = false;
    while (!done)
    {
        ch = ::ga2::load<uint8_t>(cur);
        qSet32(*ctx, 3u, static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(ch))));
        qSet32(*ctx, 2u, cur - start);
        if (ch == 0u)
        {
            qSet32(*ctx, 4u, 0u);
            ctx->branch_pc = entry + 0x28u;
            done = true;
            break;
        }
        qSet32(*ctx, 4u, static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(ch))));
        const uint64_t epoch = qJal(entry, 0x30u, kAddr_Sjis_IsLeadByte);
        const uint32_t lead = Sjis_IsLeadByte(qReg(*::ga2::g_env.ctx, 4u));
        ctx = ::ga2::g_env.ctx;
        const uint32_t leadFlag = (static_cast<uint8_t>(ch) >= 0x81u && static_cast<uint8_t>(ch) <= 0x9fu) ? 1u : 0u;
        qSet32(*ctx, 2u, lead);
        qSet32(*ctx, 3u, lead ? 1u : 0u);
        qSet32(*ctx, 4u, leadFlag);
        ctx->branch_pc = kAddr_Sjis_IsLeadByte + 0x28u;
        ctx->in_delay_slot = false;
        ctx->pc = entry + 0x38u;
        qResumeAfterCall(entry + 0x38u, epoch, ::ga2::g_env.runtime);
        ctx = ::ga2::g_env.ctx;
        if (lead)
        {
            cur += 2u;
            qSet32(*ctx, 16u, cur);
            qListCheckpoint(entry + 0x20u, entry + 0x40u);
            ctx = ::ga2::g_env.ctx;
        }
        else
        {
            ch = ::ga2::load<uint8_t>(cur);
            qSet32(*ctx, 3u, static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(ch))));
            if (ch == 10u)
                done = true;
            else
            {
                ++cur;
                qSet32(*ctx, 16u, cur);
                qListCheckpoint(entry + 0x20u, entry + 0x4cu);
                ctx = ::ga2::g_env.ctx;
            }
        }
    }
    ctx = ::ga2::g_env.ctx;
    qSet32(*ctx, 2u, cur - start);
    qSet(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    qSet(*ctx, 17u, ::ga2::load<uint64_t>(frame + 8u));
    qSet(*ctx, 18u, ::ga2::load<uint64_t>(frame + 0x10u));
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x18u));
    qSet32(*ctx, 29u, frame + 0x20u);
    qReturn(ctx, entry, 0x64u, qReg(*ctx, 31u));
    return static_cast<int32_t>(cur - start);
}

// orig zettai 0x1fc840, mugen-1 0x215df0, mugen-2 0x1fe2e8, eigou-1 0x222768,
// eigou-2 0x216b50; cluster C04030 Gets a list node by signed index and maps
// its 16-bit state to the stock status code.
uint32_t Game_ListNodeStatus_C04030(gptr<void> self, int64_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_ListNodeStatus_C04030)
    {
        if (index < 0)
            return 3u;
        const uint32_t node =
            Common_ListNodeAt(gptr<void>(::ga2::load<uint32_t>(self.addr + 4u)), static_cast<uint32_t>(index)).addr;
        if (!node)
            return 3u;
        const uint16_t state = ::ga2::load<uint16_t>(node + 0xau);
        return state == 2 ? 1u : (state == 1 ? 0u : (state == 0 ? 3u : (state == 3 ? 2u : 3u)));
    }
    const uint32_t entry = kAddr_Game_ListNodeStatus_C04030, frame = qLow(*ctx, 29u) - 0x10u;
    const uint64_t ra = qReg(*ctx, 31u);
    qSet32(*ctx, 29u, frame);
    qSet32(*ctx, 3u, 0u);
    ::ga2::store<uint64_t>(frame, ra);
    uint32_t result = 3u;
    if (static_cast<int64_t>(qReg(*ctx, 5u)) >= 0)
    {
        const uint32_t list = ::ga2::load<uint32_t>(qLow(*ctx, 4u) + 4u);
        qSet32(*ctx, 4u, list);
        const uint64_t epoch = qJal(entry, 0x10u, kAddr_Common_ListNodeAt);
        const uint32_t node = qListNodeAtGuest(kAddr_Common_ListNodeAt).addr;
        qResumeAfterCall(entry + 0x18u, epoch, ::ga2::g_env.runtime);
        ctx = ::ga2::g_env.ctx;
        qSet(*ctx, 3u, qReg(*ctx, 2u));
        if (node)
        {
            const uint16_t state = ::ga2::load<uint16_t>(node + 0xau);
            qSet32(*ctx, 3u, state);
            qSet32(*ctx, 2u, 2u);
            qSet32(*ctx, 4u, 1u);
            if (state == 2u)
            {
                result = 1u;
                qSet32(*ctx, 2u, 1u);
            }
            else if (state < 3u)
            {
                qSet32(*ctx, 2u, 1u);
                result = state == 1u ? 0u : 3u;
                qSet32(*ctx, 4u, result);
                qSet32(*ctx, 2u, result);
            }
            else
            {
                qSet32(*ctx, 2u, 3u);
                qSet32(*ctx, 4u, 2u);
                if (state == 3u)
                {
                    result = 2u;
                    qSet32(*ctx, 2u, 2u);
                }
                else
                {
                    qSet32(*ctx, 4u, 3u);
                    result = 3u;
                    qSet32(*ctx, 2u, 3u);
                }
            }
        }
    }
    ctx = ::ga2::g_env.ctx;
    qSet32(*ctx, 2u, result);
    qSet(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    qSet32(*ctx, 29u, frame + 0x10u);
    qReturn(ctx, entry, 0x64u, qReg(*ctx, 31u));
    return result;
}
GA2_END_DISC_NS
