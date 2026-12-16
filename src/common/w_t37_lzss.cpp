// t37: the streaming LZSS decoder of the ARZ block format (C00201).
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    int64_t S(uint32_t x) { return static_cast<int64_t>(static_cast<int32_t>(x)); }
    uint32_t L(int64_t x) { return static_cast<uint32_t>(x); }
    int64_t lw(uint32_t addr) { return S(::ga2::load<uint32_t>(addr)); }
    void sw(uint32_t addr, int64_t v) { ::ga2::store<uint32_t>(addr, L(v)); }
    int64_t lbu(uint32_t addr) { return field<uint8_t>(gptr<void>(addr), 0); }
    void sb(uint32_t addr, int64_t v) { field<uint8_t>(gptr<void>(addr), 0) = static_cast<uint8_t>(v); }
}

// orig zettai 0x0010c3e8, mugen-1 0x0010c450, mugen-2 0x0010c468, eigou-1 0x0010c450, eigou-2 0x0010c450; cluster C00201
// Streaming decoder of the ARZ method-1 LZSS payload (bytes xor 0x72, flag bytes with a 0x100 sentinel, 4096-byte ring
// at +0x2c). The state block s: +4 match position, +8 match length - 2.., +0xc match index (-1 = none), +0x10 ring
// write position, +0x14 flag shift register, +0x18 source position, +0x1c output count, +0x20 source, +0x24 source size,
// +0x28 output limit. Writes up to count bytes to dst (not when dst is 0) and returns how many were produced. The
// destination and the count are tested as whole 64-bit registers (BLEZ a2, BEQZ t4, BNE t3,a2). Written as the
// listing's state machine over its registers.
int32_t Arz_StreamDecode_C00201(gptr<void> state, uint64_t dst, int64_t count)
{
    T37Entry g(kAddr_Arz_StreamDecode_C00201);
    const uint32_t a3 = state.addr;
    const uint32_t t4a = static_cast<uint32_t>(dst);
    const int64_t a2 = count;
    int64_t v0 = 0, v1 = 0, a0 = 0, a1 = 0, t0 = 0, t1 = 0, t2 = 0, t3 = 0;
    if (g)
    {
        v0 = static_cast<int64_t>(g.get(V0));
        v1 = static_cast<int64_t>(g.get(V1));
        a0 = static_cast<int64_t>(g.get(A0));
        a1 = static_cast<int64_t>(g.get(A1));
        t0 = static_cast<int64_t>(g.get(T0));
        t1 = static_cast<int64_t>(g.get(T1));
        t2 = static_cast<int64_t>(g.get(T2));
        t3 = static_cast<int64_t>(g.get(T3));
    }
    const bool t4nz = dst != 0u;
    uint32_t jr = 0x294u;

    if (a2 <= 0)
    {
        v0 = 0;
        goto L_end;
    }
    a1 = lw(a3 + 0xc);
    v0 = -1;
    t0 = a1;
    if (a1 == v0)
    {
        v1 = lw(a3 + 0x18);
        a0 = lw(a3 + 0x24);
        v1 = v1 < a0 ? 1 : 0;
        v0 = 0;
        if (v1 == 0)
            goto L_end;
    }
    v1 = lw(a3 + 0x1c);
    a0 = lw(a3 + 0x28);
    v1 = v1 < a0 ? 1 : 0;
    v0 = 0;
    if (v1 == 0)
        goto L_end;
    v0 = -1;
    t3 = 0;
    if (t0 != v0)
        goto L_5a0;
    v0 = lw(a3 + 0x14);
    goto L_654;

L_448:
    v1 = lw(a3 + 0x20);
    v0 = lw(L(a1));
    v1 = S(L(v1) + L(v0));
    v0 = S(L(v0) + 1u);
    a0 = lbu(L(v1));
    sw(L(a1), v0);
    t1 = a0 ^ 0x72;
    v0 = t1 | 0xff00;
    a1 = lw(a3 + 0xc);
    sw(a3 + 0x14, v0);
L_470:
    v0 = -1;
    if (a1 != v0)
    {
        v0 = lw(a3 + 0x8); // BNEL delay slot, executed when taken
        goto L_5a4;
    }
    v0 = lw(a3 + 0x14) & 1;
    {
        const int64_t literalBit = v0;
        v0 = lw(a3 + 0x18); // BEQZ delay slot
        if (literalBit == 0)
            goto L_518;
    }
    v1 = lw(a3 + 0x24);
    v0 = v0 < v1 ? 1 : 0;
    if (v0 == 0)
    {
        v0 = t3;
        goto L_end;
    }
    v0 = lw(a3 + 0x1c);
    v1 = lw(a3 + 0x28);
    v0 = v0 < v1 ? 1 : 0;
    if (v0 == 0)
    {
        v0 = t3;
        goto L_end;
    }
    a1 = S(a3 + 0x18);
    v1 = lw(a3 + 0x20);
    v0 = lw(a3 + 0x18);
    v1 = S(L(v1) + L(v0));
    v0 = S(L(v0) + 1u);
    a0 = lbu(L(v1));
    sw(a3 + 0x18, v0);
    t1 = a0 ^ 0x72;
    if (t4nz)
    {
        v0 = S(t4a + L(t3));
        sb(L(v0), t1);
    }
    v1 = lw(a3 + 0x1c);
    a0 = S(a3 + 0x10);
    t3 = S(L(t3) + 1u);
    v1 = S(L(v1) + 1u);
    sw(a3 + 0x1c, v1);
    v0 = lw(a3 + 0x10);
    v1 = S(L(v0) + a3);
    v0 = S(L(v0) + 1u);
    v0 = v0 & 0xfff;
    sb(L(v1) + 0x2c, t1);
    sw(a3 + 0x10, v0);
    if (t3 != a2)
        goto L_640;
    v0 = t3;
    jr = 0x124u;
    goto L_end;

L_518:
    v1 = lw(a3 + 0x24);
    v0 = v0 < v1 ? 1 : 0;
    if (v0 == 0)
    {
        v0 = t3;
        goto L_end;
    }
    t0 = S(a3 + 0x18);
    a1 = lw(a3 + 0x20);
    a0 = lw(a3 + 0x18);
    v0 = S(L(a1) + L(a0));
    a0 = S(L(a0) + 1u);
    v1 = lbu(L(v0));
    v1 = v1 ^ 0x72;
    sw(a3 + 0x4, v1);
    sw(a3 + 0x18, a0);
    v0 = lw(a3 + 0x24);
    v0 = a0 < v0 ? 1 : 0;
    if (v0 == 0)
    {
        v0 = t3;
        goto L_end;
    }
    v1 = S(L(a1) + L(a0));
    a0 = S(L(a0) + 1u);
    v0 = lbu(L(v1));
    a1 = 0;
    v0 = v0 ^ 0x72;
    sw(a3 + 0x8, v0);
    sw(a3 + 0x18, a0);
    sw(a3 + 0xc, 0);
    v0 = lw(a3 + 0x8);
    a0 = lw(a3 + 0x4);
    v1 = v0 & 0xf0;
    v0 = v0 & 0xf;
    v1 = S(L(v1) << 4);
    v0 = S(L(v0) + 2u);
    a0 = a0 | v1;
    sw(a3 + 0x8, v0);
    sw(a3 + 0x4, a0);
L_5a0:
    v0 = lw(a3 + 0x8);
L_5a4:
    v0 = v0 < a1 ? 1 : 0;
    if (v0 != 0)
    {
        v0 = -1;
        goto L_638;
    }
    t2 = S(a3 + 0x10);
L_5b8:
    t0 = S(a3 + 0xc); // delay slot of the BEQ
    if (t3 == a2)
        goto L_678;
    v0 = lw(a3 + 0x4);
    a0 = lw(a3 + 0xc);
    a1 = lw(a3 + 0x1c);
    v0 = S(L(v0) + L(a0));
    v1 = lw(a3 + 0x28);
    v0 = v0 & 0xfff;
    v0 = S(L(v0) + L(t0));
    v1 = a1 < v1 ? 1 : 0;
    t1 = lbu(L(v0) + 0x20); // BEQZ delay slot
    if (v1 == 0)
        goto L_678;
    v0 = S(t4a + L(t3)); // BEQZ t4 delay slot
    if (t4nz)
    {
        sb(L(v0), t1);
        a1 = lw(a3 + 0x1c);
    }
    v1 = S(L(a1) + 1u);
    sw(a3 + 0x1c, v1);
    v0 = lw(L(t2));
    v1 = S(L(v0) + L(t0));
    v0 = S(L(v0) + 1u);
    v0 = v0 & 0xfff;
    sb(L(v1) + 0x20, t1);
    sw(L(t2), v0);
    v1 = lw(L(t0));
    v1 = S(L(v1) + 1u);
    sw(L(t0), v1);
    v0 = lw(a3 + 0x8);
    v0 = v0 < v1 ? 1 : 0;
    t3 = S(L(t3) + 1u); // BEQZ delay slot
    if (v0 == 0)
        goto L_5b8;
    v0 = -1;
L_638:
    sw(a3 + 0xc, v0); // BEQ delay slot
    if (t3 == a2)
        goto L_678;
L_640:
    v0 = lw(a3 + 0xc);
    v1 = -1;
    a1 = v0; // BNE delay slot
    if (v0 != v1)
        goto L_5a0;
    v0 = lw(a3 + 0x14);
L_654:
    v0 = S(L(v0) >> 1);
    v1 = v0 & 0x100;
    sw(a3 + 0x14, v0); // BNEZ delay slot
    if (v1 != 0)
        goto L_470;
    v0 = lw(a3 + 0x18);
    v1 = lw(a3 + 0x24);
    v0 = v0 < v1 ? 1 : 0;
    if (v0 != 0)
    {
        a1 = S(a3 + 0x18); // BNEL delay slot, executed when taken
        goto L_448;
    }
L_678:
    v0 = t3;
L_end:
    if (g)
    {
        g.reg(V0, static_cast<uint64_t>(v0));
        g.reg(V1, static_cast<uint64_t>(v1));
        g.reg(A0, static_cast<uint64_t>(a0));
        g.reg(A1, static_cast<uint64_t>(a1));
        g.reg(A3, sext(a3));
        g.reg(T0, static_cast<uint64_t>(t0));
        g.reg(T1, static_cast<uint64_t>(t1));
        g.reg(T2, static_cast<uint64_t>(t2));
        g.reg(T3, static_cast<uint64_t>(t3));
        g.reg(T4, dst);
        g.leave(jr);
    }
    return static_cast<int32_t>(v0);
}
GA2_END_DISC_NS
