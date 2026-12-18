#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/native_entry.h"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, sp = 29u, ra = 31u;

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t address(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    R5900Context *callBoundary(R5900Context &ctx, uint32_t site, uint32_t target, bool hasDelayInstruction = true)
    {
        putWord(ctx, ra, site + 8u);
        ctx.pc = target;
        if (hasDelayInstruction)
            ctx.branch_pc = site;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        return ::ga2::g_env.ctx;
    }

    void finishReturn(R5900Context &ctx, uint32_t site, uint32_t stack)
    {
        putWord(ctx, sp, stack);
        ctx.pc = address(ctx, ra);
        ctx.branch_pc = site;
        ctx.in_delay_slot = false;
    }
}

namespace
{
::ga2::gptr<void> mallocGuestEntry()
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_Malloc;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));
    putWord(*ctx, s0, kData_ReentVar);

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    ctx = callBoundary(*ctx, entry + 0x1cu, kAddr_Libc_MallocLock);
    Libc_MallocLock(gptr<void>(address(*ctx, a0)));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    put(*ctx, a1, low(*ctx, s1));
    ctx = callBoundary(*ctx, entry + 0x28u, kAddr_Libc_MallocReentrant);
    Libc_MallocReentrant(gptr<void>(address(*ctx, a0)), address(*ctx, a1));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    put(*ctx, s1, low(*ctx, v0));
    ctx = callBoundary(*ctx, entry + 0x34u, kAddr_Libc_MallocUnlock);
    Libc_MallocUnlock(gptr<void>(address(*ctx, a0)));
    ctx = ::ga2::g_env.ctx;

    put(*ctx, v0, low(*ctx, s1));
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    finishReturn(*ctx, entry + 0x4cu, frame + 0x20u);
    return gptr<void>(address(*ctx, v0));
}
} // namespace

// orig zettai 0x266820, mugen-1 0x282428, mugen-2 0x2682d0, eigou-1 0x28f1a8, eigou-2 0x283498; cluster C05637
// Public malloc entry. Loads the default newlib reentrancy record for each call. Entered as the guest function (ctx->pc
// at its entry) it reads a0 and finishes as the original; called from C++ it passes the typed size and leaves the
// caller's guest state as it was.
::ga2::gptr<void> Libc_Malloc(uint32_t size)
{
    namespace ne = ::ga2::native_entry;
    if (ne::atGuestEntry(kAddr_Libc_Malloc))
        return mallocGuestEntry();
    const ne::Saved saved;
    saved.arg(a0, size);
    saved.enter(kAddr_Libc_Malloc);
    const auto result = mallocGuestEntry();
    saved.restore();
    return result;
}

// orig zettai 0x2682b8, mugen-1 0x283ec0, mugen-2 0x269d68, eigou-1 0x290c40, eigou-2 0x284f30; cluster C05653
// Lazily allocates and clears the 128-byte buffer at reent +0x1d4.
int32_t Libc_InitReentBuffer_C05653(::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_InitReentBuffer_C05653;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x10u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, ra));
    putWord(*ctx, v0, ::ga2::load<uint32_t>(address(*ctx, s0) + 0x1d4u));
    if (low(*ctx, v0))
        put(*ctx, v0, 0u);
    else
    {
        put(*ctx, a1, 0x80u);
        ctx = callBoundary(*ctx, entry + 0x1cu, kAddr_Libc_MallocReentrant);
        Libc_MallocReentrant(gptr<void>(address(*ctx, a0)), address(*ctx, a1));
        ctx = ::ga2::g_env.ctx;
        put(*ctx, v1, low(*ctx, v0));
        putWord(*ctx, v0, 0xffffffffu);
        ::ga2::store<uint32_t>(address(*ctx, s0) + 0x1d4u, address(*ctx, v1));
        if (low(*ctx, v1))
        {
            putWord(*ctx, v0, address(*ctx, v1) + 0x7cu);
            put(*ctx, v1, 0x1fu);
            for (;;)
            {
                putWord(*ctx, v1, address(*ctx, v1) - 1u);
                ::ga2::store<uint32_t>(address(*ctx, v0), 0u);
                putWord(*ctx, v0, address(*ctx, v0) - 4u);
                ctx->branch_pc = entry + 0x54u;
                if (static_cast<int64_t>(low(*ctx, v1)) < 0)
                    break;
                ctx->pc = entry + 0x40u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }
            put(*ctx, v0, 0u);
        }
    }

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 8u));
    finishReturn(*ctx, entry + 0x68u, frame + 0x10u);
    return static_cast<int32_t>(address(*ctx, v0));
}

// orig zettai 0x266878, mugen-1 0x282480, mugen-2 0x268328, eigou-1 0x28f200, eigou-2 0x2834f0; cluster C05638
// Public free entry. Brackets the reentrant free call with the outer heap lock.
void Libc_Free(::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_Free;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));
    putWord(*ctx, s0, kData_ReentVar);

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    ctx = callBoundary(*ctx, entry + 0x1cu, kAddr_Libc_MallocLock);
    Libc_MallocLock(gptr<void>(address(*ctx, a0)));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    put(*ctx, a1, low(*ctx, s1));
    ctx = callBoundary(*ctx, entry + 0x28u, kAddr_Libc_FreeChunk);
    Libc_FreeChunk(gptr<void>(address(*ctx, a0)), gptr<void>(address(*ctx, a1)));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, a0, ::ga2::load<uint32_t>(address(*ctx, s0)));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    putWord(*ctx, sp, frame + 0x20u);
    // The restored parent continues after the unlock, with no extra JAL charge.
    ctx->branch_pc = entry + 0x40u;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Libc_MallocUnlock;
    Libc_MallocUnlock(gptr<void>(address(*ctx, a0)));
}

// orig zettai 0x268328, mugen-1 0x283f30, mugen-2 0x269dd8, eigou-1 0x290cb0, eigou-2 0x284fa0; cluster C05654
// Exchanges one signal-handler slot in the reentrant table and returns the previous address.
::ga2::gptr<void> Libc_SetSignalHandler_C05654(::ga2::gptr<void>, uint32_t, ::ga2::gptr<void>)
{
    using ::ga2::gptr;
    constexpr uint32_t entry = kAddr_Libc_SetSignalHandler_C05654;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = address(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a1));
    put(*ctx, v0, low(*ctx, s1) < 0x20u);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, s2));
    put(*ctx, s2, low(*ctx, a2));
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, ra));
    put(*ctx, s0, low(*ctx, a0));

    if (!low(*ctx, v0))
    {
        put(*ctx, v1, 0x16u);
        putWord(*ctx, v0, 0xffffffffu);
        ::ga2::store<uint32_t>(address(*ctx, s0), address(*ctx, v1));
    }
    else
    {
        putWord(*ctx, v0, ::ga2::load<uint32_t>(address(*ctx, s0) + 0x1d4u));
        putWord(*ctx, v1, address(*ctx, s1) << 2);
        ctx->branch_pc = entry + 0x3cu;
        bool tableReady = low(*ctx, v0) != 0u;
        if (!tableReady)
        {
            ctx = callBoundary(*ctx, entry + 0x44u, kAddr_Libc_InitReentBuffer_C05653, false);
            const int32_t initialized = Libc_InitReentBuffer_C05653(gptr<void>(address(*ctx, a0)));
            ctx = ::ga2::g_env.ctx;
            putWord(*ctx, v0, 0xffffffffu);
            tableReady = initialized == 0;
            if (tableReady)
            {
                putWord(*ctx, v0, ::ga2::load<uint32_t>(address(*ctx, s0) + 0x1d4u));
                putWord(*ctx, v1, address(*ctx, s1) << 2);
            }
        }
        if (tableReady)
        {
            putWord(*ctx, v1, address(*ctx, v1) + address(*ctx, v0));
            putWord(*ctx, v0, ::ga2::load<uint32_t>(address(*ctx, v1)));
            ::ga2::store<uint32_t>(address(*ctx, v1), address(*ctx, s2));
        }
    }

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, s2, ::ga2::load<uint64_t>(frame + 0x10u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x18u));
    finishReturn(*ctx, entry + 0x78u, frame + 0x20u);
    return gptr<void>(address(*ctx, v0));
}

GA2_END_DISC_NS
