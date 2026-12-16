#pragma once
// Red-black insertion fix-up shared by the t36 tree inserts (C06337, C06413, C06526, C06172, C06174, C06343, C06376):
// from the node's link initialisation to the bump of the node count at tree+8, instruction by instruction as in the
// listing (PAR = the saved parent register, TREE = the tree, RES = the result slot; node in t1). `B` is the function
// offset of the first instruction, so the loop checkpoints report the stock branch addresses.
#include "ga2/w_t36_regs.h"
#include "ga2/guest.h"
#include <cstdint>

namespace ga2::t36
{
    template <unsigned PAR, unsigned TREE, unsigned RES>
    inline void rbFixup(Regs &r, uint32_t B)
    {
        st(r.w(t1), r.get(zero));
        st(r.w(v1), r.get(PAR));
        st(r.w(t1)+8u, r.get(zero));
        st(r.w(t1)+12u, r.get(zero));
        r.put(v0, lw(r.w(TREE)+4u));
        r.putw(a3, r.w(v0) + 0x4u);
        r.put(a2, lw(r.w(a3)));
        { const bool taken = r.get(t1) == r.get(a2); r.put(t0, r.get(t1)); if (taken) { goto L_348; } }
        r.put(v1, lw(r.w(v1)));
        r.put(v0, lw(r.w(v1)));
        if (r.get(v0) != 0u) { r.put(v1, lw(r.w(TREE)+8u)); goto L_34c; }
        r.put(a0, r.get(v1));
        r.put(t2, 0x1ull);
        r.put(a1, lw(r.w(a0)+4u));
    L_168:
        r.put(v1, lw(r.w(a1)+8u));
        if (r.get(a0) != r.get(v1)) { goto L_248; }
        r.put(v1, lw(r.w(a1)+12u));
        if (r.get(v1) == 0u) { r.put(a1, lw(r.w(a0)+12u)); goto L_190; }
        r.put(v0, lw(r.w(v1)));
        if (r.get(v0) == 0u) { st(r.w(a0), r.get(t2)); goto L_260; }
        r.put(a1, lw(r.w(a0)+12u));
    L_190:
        if (r.get(t0) != r.get(a1)) { r.put(a1, lw(r.w(a0)+4u)); goto L_1f0; }
        r.put(v0, lw(r.w(a1)+8u));
        st(r.w(a0)+12u, r.get(v0));
        r.put(v0, lw(r.w(a1)+8u));
        { const bool taken = r.get(v0) == 0u; r.put(t0, r.get(a0)); if (taken) { goto L_1b0; } }
        st(r.w(v0)+4u, r.get(a0));
    L_1b0:
        r.put(v0, lw(r.w(a0)+4u));
        st(r.w(a1)+4u, r.get(v0));
        r.put(v1, lw(r.w(a3)));
        if (r.get(a0) != r.get(v1)) { r.put(v1, lw(r.w(a0)+4u)); goto L_1d0; }
        st(r.w(a3), r.get(a1)); goto L_1e0;
    L_1d0:
        r.put(v0, lw(r.w(v1)+8u));
        if (r.get(a0) != r.get(v0)) { st(r.w(v1)+12u, r.get(a1)); goto L_1e0; }
        st(r.w(v1)+8u, r.get(a1));
    L_1e0:
        st(r.w(a1)+8u, r.get(a0));
        st(r.w(a0)+4u, r.get(a1));
        r.put(a0, r.get(a1));
        r.put(a1, lw(r.w(a0)+4u));
    L_1f0:
        st(r.w(a0), r.get(t2));
        r.put(a0, lw(r.w(a1)+8u));
        st(r.w(a1), r.get(zero));
        r.put(v0, lw(r.w(a0)+12u));
        st(r.w(a1)+8u, r.get(v0));
        r.put(v0, lw(r.w(a0)+12u));
        if (r.get(v0) != 0u) { st(r.w(v0)+4u, r.get(a1)); goto L_210; }
    L_210:
        r.put(v0, lw(r.w(a1)+4u));
        st(r.w(a0)+4u, r.get(v0));
        r.put(v1, lw(r.w(a3)));
        if (r.get(a1) != r.get(v1)) { r.put(v1, lw(r.w(a1)+4u)); goto L_230; }
        st(r.w(a3), r.get(a0)); goto L_240;
    L_230:
        r.put(v0, lw(r.w(v1)+12u));
        if (r.get(a1) != r.get(v0)) { st(r.w(v1)+8u, r.get(a0)); goto L_240; }
        st(r.w(v1)+12u, r.get(a0));
    L_240:
        st(r.w(a0)+12u, r.get(a1)); goto L_324;
    L_248:
        if (r.get(v1) == 0u) { r.put(a1, lw(r.w(a0)+8u)); goto L_270; }
        r.put(v0, lw(r.w(v1)));
        if (r.get(v0) != 0u) { r.put(a1, lw(r.w(a0)+8u)); goto L_270; }
        st(r.w(a0), r.get(t2));
    L_260:
        r.put(t0, r.get(a1));
        st(r.w(v1), r.get(t2));
        st(r.w(a1), r.get(zero)); goto L_32c;
    L_270:
        if (r.get(t0) != r.get(a1)) { r.put(a1, lw(r.w(a0)+4u)); goto L_2d0; }
        r.put(v0, lw(r.w(a1)+12u));
        st(r.w(a0)+8u, r.get(v0));
        r.put(v0, lw(r.w(a1)+12u));
        { const bool taken = r.get(v0) == 0u; r.put(t0, r.get(a0)); if (taken) { goto L_290; } }
        st(r.w(v0)+4u, r.get(a0));
    L_290:
        r.put(v0, lw(r.w(a0)+4u));
        st(r.w(a1)+4u, r.get(v0));
        r.put(v1, lw(r.w(a3)));
        if (r.get(a0) != r.get(v1)) { r.put(v1, lw(r.w(a0)+4u)); goto L_2b0; }
        st(r.w(a3), r.get(a1)); goto L_2c0;
    L_2b0:
        r.put(v0, lw(r.w(v1)+12u));
        if (r.get(a0) != r.get(v0)) { st(r.w(v1)+8u, r.get(a1)); goto L_2c0; }
        st(r.w(v1)+12u, r.get(a1));
    L_2c0:
        st(r.w(a1)+12u, r.get(a0));
        st(r.w(a0)+4u, r.get(a1));
        r.put(a0, r.get(a1));
        r.put(a1, lw(r.w(a0)+4u));
    L_2d0:
        st(r.w(a0), r.get(t2));
        r.put(a0, lw(r.w(a1)+12u));
        st(r.w(a1), r.get(zero));
        r.put(v0, lw(r.w(a0)+8u));
        st(r.w(a1)+12u, r.get(v0));
        r.put(v0, lw(r.w(a0)+8u));
        if (r.get(v0) != 0u) { st(r.w(v0)+4u, r.get(a1)); goto L_2f0; }
    L_2f0:
        r.put(v0, lw(r.w(a1)+4u));
        st(r.w(a0)+4u, r.get(v0));
        r.put(v1, lw(r.w(a3)));
        if (r.get(a1) != r.get(v1)) { r.put(v1, lw(r.w(a1)+4u)); goto L_310; }
        st(r.w(a3), r.get(a0)); goto L_320;
    L_310:
        r.put(v0, lw(r.w(v1)+8u));
        if (r.get(a1) != r.get(v0)) { st(r.w(v1)+12u, r.get(a0)); goto L_320; }
        st(r.w(v1)+8u, r.get(a0));
    L_320:
        st(r.w(a0)+8u, r.get(a1));
    L_324:
        st(r.w(a1)+4u, r.get(a0));
        r.put(a2, lw(r.w(a3)));
    L_32c:
        if (r.get(t0) == r.get(a2)) { r.put(v1, lw(r.w(TREE)+8u)); goto L_34c; }
        r.put(v0, lw(r.w(t0)+4u));
        r.put(a0, r.get(v0));
        r.put(v1, lw(r.w(v0)));
        if (r.get(v1) == 0u) { r.put(a1, lw(r.w(a0)+4u)); r.loop(B + 0x21cu, B + 0x44u); goto L_168; }
    L_348:
        r.put(v1, lw(r.w(TREE)+8u));
    L_34c:
        r.put(v0, 0x1ull);
        st(r.w(a2), r.get(v0));
        r.put(v0, r.get(RES));
        r.putw(v1, r.w(v1) + 0x1u);
        st(r.w(RES), r.get(t1));
        st(r.w(TREE)+8u, r.get(v1));
    }
}
