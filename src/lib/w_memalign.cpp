#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/native_entry.h"

GA2_BEGIN_DISC_NS

void Libgcc_UmodGuestEffects_C06056();

namespace
{
    using ::ga2::gptr;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, sp = 29u, ra = 31u;
    constexpr uint64_t sizeMask = UINT64_MAX - 3u;

    struct GuestRegisters
    {
        R5900Context *ctx{::ga2::g_env.ctx};

        uint64_t low(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }
        uint32_t word(unsigned reg) const { return static_cast<uint32_t>(low(reg)); }
        void put(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void putWord(unsigned reg, uint32_t value)
        {
            put(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        }

        void dispatch(uint32_t site, uint32_t target)
        {
            putWord(ra, site + 8u);
            ctx->branch_pc = site;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            refresh();
        }

        void refresh() { ctx = ::ga2::g_env.ctx; }

        void finish(uint32_t frame, unsigned saved, uint32_t returnSite)
        {
            for (unsigned i = 0u; i < saved; ++i)
                put(s0 + i, ::ga2::load<uint64_t>(frame + i * 8u));
            put(ra, ::ga2::load<uint64_t>(frame + saved * 8u));
            putWord(sp, frame + (saved == 5u ? 0x30u : 0x20u));
            ctx->pc = word(ra);
            ctx->branch_pc = returnSite;
            ctx->in_delay_slot = false;
        }
    };
}

// orig zettai 0x266658, mugen-1 0x282260, mugen-2 0x268108, eigou-1 0x28efe0, eigou-2 0x2832d0; cluster C05636
// Allocates an aligned payload and returns any usable prefix and suffix to the heap.
::ga2::gptr<void> Libc_MemalignReentrant(::ga2::gptr<void>, uint32_t, uint32_t)
{
    constexpr uint32_t entry = kAddr_Libc_MemalignReentrant;
    GuestRegisters regs;
    const uint32_t frame = regs.word(sp) - 0x30u;
    regs.putWord(sp, frame);
    ::ga2::store<uint64_t>(frame, regs.low(s0));
    regs.put(s0, regs.low(a1));
    regs.put(v0, regs.low(s0) < 0x11u);
    ::ga2::store<uint64_t>(frame + 0x20u, regs.low(s4));
    ::ga2::store<uint64_t>(frame + 8u, regs.low(s1));
    regs.put(a1, regs.low(a2));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.low(s2));
    regs.put(s4, regs.low(a0));
    ::ga2::store<uint64_t>(frame + 0x18u, regs.low(s3));
    ::ga2::store<uint64_t>(frame + 0x28u, regs.low(ra));

    if (regs.low(v0))
    {
        regs.finish(frame, 5u, entry + 0x48u);
        regs.ctx->pc = kAddr_Libc_MallocReentrant;
        return Libc_MallocReentrant(gptr<void>(regs.word(a0)), regs.word(a1));
    }

    regs.putWord(a1, regs.word(a1) + 0x13u);
    regs.put(v0, regs.low(s0) < 0x10u);
    regs.put(v1, 0x10u);
    regs.put(a0, regs.low(a1) < 0x1fu);
    if (regs.low(v0))
        regs.put(s0, regs.low(v1));
    if (regs.low(a0))
        regs.put(s3, 0x10u);
    else
    {
        regs.putWord(v0, 0xfffffff0u);
        regs.put(s3, regs.low(a1) & regs.low(v0));
    }
    regs.putWord(a1, regs.word(s3) + regs.word(s0) + 0x10u);
    regs.put(a0, regs.low(s4));
    regs.dispatch(entry + 0x84u, kAddr_Libc_MallocReentrant);
    Libc_MallocReentrant(gptr<void>(regs.word(a0)), regs.word(a1));
    regs.refresh();
    regs.put(s1, regs.low(v0));
    if (regs.low(s1))
    {
        regs.put(a0, regs.low(s4));
        regs.putWord(s2, regs.word(s1) - 8u);
        regs.dispatch(entry + 0x9cu, kAddr_Libc_MallocLock);
        Libc_MallocLock(gptr<void>(regs.word(a0)));
        regs.refresh();

        regs.put(a1, regs.word(s0));
        regs.put(a0, regs.low(s1));
        regs.dispatch(entry + 0xacu, kAddr_Libgcc_umoddi3);
        Libgcc_UmodGuestEffects_C06056();
        regs.refresh();
        regs.putWord(a3, regs.word(s1) + regs.word(s0));
        if (regs.low(v0))
        {
            regs.putWord(v0, 0u - regs.word(s0));
            regs.putWord(a3, regs.word(a3) - 1u);
            regs.putWord(a2, ::ga2::load<uint32_t>(regs.word(s2) + 4u));
            regs.put(a3, regs.low(a3) & regs.low(v0));
            regs.put(v1, sizeMask);
            regs.putWord(a3, regs.word(a3) - 8u);
            regs.put(a2, regs.low(a2) & regs.low(v1));
            regs.putWord(v0, regs.word(a3) - regs.word(s2));
            regs.put(a1, regs.low(s1));
            regs.put(v0, static_cast<int64_t>(regs.low(v0)) < 0x10);
            regs.put(a0, regs.low(s4));
            const int64_t product = static_cast<int64_t>(static_cast<int32_t>(regs.word(v0))) *
                                    static_cast<int64_t>(static_cast<int32_t>(regs.word(s0)));
            regs.putWord(v1, static_cast<uint32_t>(product));
            regs.ctx->lo = regs.low(v1);
            regs.ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product >> 32)));
            regs.putWord(a3, regs.word(v1) + regs.word(a3));
            regs.putWord(t0, regs.word(a3) - regs.word(s2));
            regs.putWord(a2, regs.word(a2) - regs.word(t0));
            regs.put(v1, regs.low(a2) | 1u);
            regs.putWord(a2, regs.word(a3) + regs.word(a2));
            ::ga2::store<uint32_t>(regs.word(a3) + 4u, regs.word(v1));
            regs.putWord(v0, ::ga2::load<uint32_t>(regs.word(a2) + 4u));
            regs.put(v0, regs.low(v0) | 1u);
            ::ga2::store<uint32_t>(regs.word(a2) + 4u, regs.word(v0));
            regs.putWord(v1, ::ga2::load<uint32_t>(regs.word(s2) + 4u));
            regs.put(v1, (regs.low(v1) & 1u) | regs.low(t0));
            ::ga2::store<uint32_t>(regs.word(s2) + 4u, regs.word(v1));
            regs.put(s2, regs.low(a3));
            regs.dispatch(entry + 0x120u, kAddr_Libc_FreeChunk);
            Libc_FreeChunk(gptr<void>(regs.word(a0)), gptr<void>(regs.word(a1)));
            regs.refresh();
        }

        regs.putWord(v0, ::ga2::load<uint32_t>(regs.word(s2) + 4u));
        regs.put(v1, sizeMask);
        regs.put(v0, regs.low(v0) & regs.low(v1));
        const uint32_t chunkSize = regs.word(v0);
        const bool shortChunk = regs.low(v0) < regs.low(s3);
        regs.put(a0, shortChunk ? 0u - static_cast<uint64_t>(regs.word(s3) - chunkSize) :
                                  static_cast<uint64_t>(chunkSize - regs.word(s3)));
        regs.put(v0, 1u);
        if (static_cast<int64_t>(regs.low(a0)) >= 0x10)
        {
            regs.putWord(a2, regs.word(s2) + regs.word(s3));
            regs.putWord(v0, regs.word(a0) | 1u);
            regs.put(a0, regs.low(s4));
            regs.putWord(a1, regs.word(a2) + 8u);
            ::ga2::store<uint32_t>(regs.word(a2) + 4u, regs.word(v0));
            regs.putWord(v1, ::ga2::load<uint32_t>(regs.word(s2) + 4u));
            regs.put(v1, (regs.low(v1) & 1u) | regs.low(s3));
            ::ga2::store<uint32_t>(regs.word(s2) + 4u, regs.word(v1));
            regs.dispatch(entry + 0x194u, kAddr_Libc_FreeChunk);
            Libc_FreeChunk(gptr<void>(regs.word(a0)), gptr<void>(regs.word(a1)));
            regs.refresh();
        }

        regs.put(a0, regs.low(s4));
        regs.dispatch(entry + 0x19cu, kAddr_Libc_MallocUnlock);
        Libc_MallocUnlock(gptr<void>(regs.word(a0)));
        regs.refresh();
        regs.putWord(v0, regs.word(s2) + 8u);
    }

    regs.finish(frame, 5u, entry + 0x1c0u);
    return gptr<void>(regs.word(v0));
}

namespace
{
::ga2::gptr<void> memalignGuestEntry()
{
    constexpr uint32_t entry = kAddr_Libc_Memalign;
    GuestRegisters regs;
    const uint32_t frame = regs.word(sp) - 0x20u;
    regs.putWord(sp, frame);
    ::ga2::store<uint64_t>(frame, regs.low(s0));
    ::ga2::store<uint64_t>(frame + 8u, regs.low(s1));
    regs.put(s1, regs.low(a1));
    ::ga2::store<uint64_t>(frame + 0x10u, regs.low(s2));
    regs.put(s2, regs.low(a0));
    ::ga2::store<uint64_t>(frame + 0x18u, regs.low(ra));
    regs.putWord(s0, kData_ReentVar);

    regs.putWord(a0, ::ga2::load<uint32_t>(regs.word(s0)));
    regs.dispatch(entry + 0x24u, kAddr_Libc_MallocLock);
    Libc_MallocLock(gptr<void>(regs.word(a0)));
    regs.refresh();

    regs.putWord(a0, ::ga2::load<uint32_t>(regs.word(s0)));
    regs.put(a1, regs.low(s2));
    regs.put(a2, regs.low(s1));
    regs.dispatch(entry + 0x34u, kAddr_Libc_MemalignReentrant);
    Libc_MemalignReentrant(gptr<void>(regs.word(a0)), regs.word(a1), regs.word(a2));
    regs.refresh();

    regs.putWord(a0, ::ga2::load<uint32_t>(regs.word(s0)));
    regs.put(s1, regs.low(v0));
    regs.dispatch(entry + 0x40u, kAddr_Libc_MallocUnlock);
    Libc_MallocUnlock(gptr<void>(regs.word(a0)));
    regs.refresh();

    regs.put(v0, regs.low(s1));
    regs.finish(frame, 3u, entry + 0x5cu);
    return gptr<void>(regs.word(v0));
}
} // namespace

// orig zettai 0x2665f0, mugen-1 0x2821f8, mugen-2 0x2680a0, eigou-1 0x28ef78, eigou-2 0x283268; cluster C05635
// Uses the default reentrant record for an aligned allocation under the outer heap lock. Entered as the guest function
// (ctx->pc at its entry) it reads a0/a1 and finishes as the original; called from C++ it passes the typed alignment and
// size and leaves the caller's guest state as it was.
::ga2::gptr<void> Libc_Memalign(uint32_t alignment, uint32_t size)
{
    namespace ne = ::ga2::native_entry;
    if (ne::atGuestEntry(kAddr_Libc_Memalign))
        return memalignGuestEntry();
    const ne::Saved saved;
    saved.arg(a0, alignment);
    saved.arg(a1, size);
    saved.enter(kAddr_Libc_Memalign);
    const auto result = memalignGuestEntry();
    saved.restore();
    return result;
}

GA2_END_DISC_NS
