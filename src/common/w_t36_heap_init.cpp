// t36: heap descriptor initialisation (common memory manager; file gap/unknown/start_to_memmgr_01).
#include "ga2gen.h"

#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00101018, mugen-1 0x00101078, mugen-2 0x001010a0, eigou-1 0x00101078, eigou-2 0x00101078; cluster C00012
// Clears the heap descriptor, rounds its base up to 16 bytes, fills the arena with 0xcbcbcbcb, builds the first free
// block (sentinel header and trailer) and inserts it into the size tree.
// Descriptive name: the callee C00009 is the size-tree insert of the same allocator; the signature is unverified beyond
// the listing (a1 base, a2 length and a3 stored word are used only through 32-bit operations).
void Common_HeapInit_C00012(gptr<void> self, uint32_t base, uint32_t length, uint32_t tag)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Common_HeapInit_C00012;
    // Plain C++: heap descriptor initialisation (first free block over [base, base+length), size tree insert).
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        using namespace ::ga2::t36::rd;
        const uint32_t aligned = ((base + 0xfu) / 16u) * 16u;
        st32(self.addr + 0x1cu, tag);
        for (uint32_t off = 0; off <= 0x18u; off += 4u)
            st32(self.addr + off, 0u);
        st32(self.addr + 0x20u, aligned);
        const uint32_t size = (length - (aligned - base)) & ~0xfu;
        st32(self.addr + 0x24u, size);
        // The arena is filled with the byte 0xcb (the 0xcbcbcbcb pattern). The stock fill (C00005) also sweeps the data cache
// over the range, which has no guest-memory effect; it only runs on the guest-entry path below, because that native
// is built around a guest frame and cannot be called from plain C++.
for (uint32_t i = 0; i < size; ++i)
    ::ga2::store<uint8_t>(aligned + i, 0xcbu);
const uint32_t block = ld32(self.addr + 0x20u);
        for (uint32_t off : {0x30u, 0x34u, 0x38u, 0x3cu, 0x40u, 0x44u, 0x48u, 0x50u, 0x5cu, 0x60u, 0x6cu})
            st32(self.addr + off, 0u);
        st32(self.addr + 0x64u, 1u);
        st32(block + 8u, 3u);
        st32(block, 0u);
        st32(block + 4u, 0u);
        st32(self.addr + 0x28u, 0u);
        const uint32_t last = ld32(self.addr + 0x24u) - 0x20u;
        st32(block + 0xcu, last);
        const uint32_t trailer = block + ld32(self.addr + 0x24u) - 0x10u;
        st32(trailer, last);          // free-block trailer: size, then in-use flag 1
        st32(trailer + 8u, 1u);
        st32(trailer + 0xcu, 0u);
        st32(trailer + 4u, 0u);
        Common_SizeTreeInsert(self, gptr<void>(block));
        st32(self.addr + 0x5cu, ld32(block + 0xcu));
        st32(self.addr + 0x60u, ld32(block + 0xcu));
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(base));
    r.arg(a2, sx(length));
    r.arg(a3, sx(tag));
    auto *ctx = r.ctx();

    r.put(t0, r.get(a1));
    r.put(a1, lui(0xcbcbu));
    r.put(v1, 0x10u);
    r.putw(v0, r.w(t0) + 0xfu);
    // divu $zero, $v0, $v1 (the divisor is the constant 16; the break in the beql delay slot is never executed)
    const uint32_t quotient = r.w(v0) / r.w(v1);
    const uint32_t remainder = r.w(v0) % r.w(v1);
    if (ctx)
    {
        ctx->lo = sx(quotient);
        ctx->hi = sx(remainder);
    }
    const uint32_t frame = r.enter(0x20u);
    r.save(frame, s0, 0x0u);
    r.put(s0, r.get(a0));
    r.save(frame, s1, 0x8u);
    r.put(a1, r.get(a1) | 0xcbcbu);
    r.save(frame, ra, 0x10u);
    st(r.w(s0) + 0x1cu, r.get(a3));
    for (uint32_t off : {0x0u, 0x4u, 0x8u, 0xcu, 0x10u, 0x14u, 0x18u})
        st(r.w(s0) + off, 0u);
    r.putw(v0, quotient); // mflo
    r.putw(v0, r.w(v0) << 4);
    r.putw(t0, r.w(v0) - r.w(t0));
    st(r.w(s0) + 0x20u, r.get(v0));
    r.putw(a2, r.w(a2) - r.w(t0));
    r.put(a0, r.get(v0));
    r.putw(a2, r.w(a2) >> 4);
    r.putw(a2, r.w(a2) << 4);
    st(r.w(s0) + 0x24u, r.get(a2));
    r.jal(0x74u, kAddr_Game_FillMemoryWithCacheSweep);
    Game_FillMemoryWithCacheSweep(r.get(a0), r.get(a1), r.get(a2));
    r.back();
    ctx = r.ctx();

    st(r.w(s0) + 0x30u, 0u);
    r.put(s1, lw(r.w(s0) + 0x20u));
    r.put(v0, 1u);
    r.put(v1, 3u);
    st(r.w(s0) + 0x64u, r.get(v0));
    st(r.w(s0) + 0x34u, 0u);
    r.put(a2, 1u);
    st(r.w(s0) + 0x38u, 0u);
    r.put(a0, r.get(s0));
    st(r.w(s0) + 0x3cu, 0u);
    r.put(a1, r.get(s1));
    for (uint32_t off : {0x40u, 0x44u, 0x48u, 0x50u, 0x5cu, 0x60u, 0x6cu})
        st(r.w(s0) + off, 0u);
    st(r.w(s1) + 8u, r.get(v1));
    st(r.w(s1), 0u);
    st(r.w(s1) + 4u, 0u);
    st(r.w(s0) + 0x28u, 0u);
    r.put(v1, lw(r.w(s0) + 0x24u));
    r.putw(v1, r.w(v1) - 0x20u);
    st(r.w(s1) + 0xcu, r.get(v1));
    r.put(v0, lw(r.w(s0) + 0x24u));
    r.putw(v0, r.w(s1) + r.w(v0));
    r.putw(v0, r.w(v0) - 0x10u);
    st(r.w(v0), r.get(v1));
    st(r.w(v0) + 8u, r.get(a2));
    st(r.w(v0) + 0xcu, 0u);
    st(r.w(v0) + 4u, 0u); // the delay slot of the jal
    r.jal(0xf8u, kAddr_Common_SizeTreeInsert);
    Common_SizeTreeInsert(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)));
    r.back();

    r.put(v0, lw(r.w(s1) + 0xcu));
    r.restore(frame, ra, 0x10u);
    st(r.w(s0) + 0x5cu, r.get(v0));
    r.put(v1, lw(r.w(s1) + 0xcu));
    r.restore(frame, s1, 0x8u);
    st(r.w(s0) + 0x60u, r.get(v1));
    r.restore(frame, s0, 0x0u);
    r.putw(sp, frame + 0x20u);
    r.ret(0x11cu);
}

GA2_END_DISC_NS
