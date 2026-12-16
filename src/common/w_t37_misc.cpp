// t37: small object scans and matrix builders.
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t addr) { return field<uint32_t>(gptr<void>(addr), 0); }
}

// orig zettai 0x00121aa0, mugen-1 0x00121cb8, mugen-2 0x00121b20, eigou-1 0x00121cb8, eigou-2 0x00121cb8; cluster C00588
// For an object whose word at +8 is 4: scans its pointer array (+0x2c, length = word +0x14 of the object at +0x28) for
// the first entry that is non-null, has a non-negative word at +0x34 and bit 24 set in the word at +0x10, and returns
// it; 0 otherwise. The object pointer is tested as a whole 64-bit register (BEQZ a1); a0 is not used.
gptr<void> Common_FindFlaggedEntry_C00588(uint64_t a0, uint64_t obj)
{
    (void)a0;
    T37Entry g(kAddr_Common_FindFlaggedEntry_C00588);
    if (obj == 0u)
    {
        g.w(V0, 0u);
        g.leave(0x28u);
        return gptr<void>(0);
    }
    const uint32_t base = static_cast<uint32_t>(obj);
    const uint32_t kind = lw(base + 8u);
    uint32_t a3 = 0, t0 = 0, v0, v1 = 0, a2 = 0, a0r = 0;
    bool v1set = false, a0set = false, a2set = false;
    if ((kind ^ 4u) != 0u)
    {
        g.w(V0, 0u);
        g.w(A3, 0u);
        g.leave(0x28u);
        return gptr<void>(0);
    }
    t0 = lw(lw(base + 0x28u) + 0x14u);
    for (;;)
    {
        v0 = a3 < t0 ? 1u : 0u;
        if (v0 == 0u)
            break;
        v1 = lw(base + 0x2cu);
        v1set = true;
        a2 = lw(v1 + a3 * 4u);
        a2set = true;
        a3 += 1u;
        if (a2 == 0u)
            continue;
        v0 = lw(a2 + 0x34u);
        if (static_cast<int32_t>(v0) < 0)
            continue; // BLTZ delay slot: lui a0,0x100
        a0r = 0x1000000u;
        a0set = true;
        v1 = lw(a2 + 0x10u) & a0r;
        if (v1 != 0u)
        {
            if (g)
            {
                g.w(V0, a2);
                g.w(V1, v1);
                g.w(A0, a0r);
                g.w(A2, a2);
                g.w(A3, a3);
                g.w(T0, t0);
                g.leave(0x70u);
            }
            return gptr<void>(a2);
        }
    }
    if (g)
    {
        g.w(V0, 0u);
        if (v1set)
            g.w(V1, v1);
        if (a0set)
            g.w(A0, a0r);
        if (a2set)
            g.w(A2, a2);
        g.w(A3, a3);
        g.w(T0, t0);
        g.leave(0x70u);
    }
    return gptr<void>(0);
}

// orig zettai 0x0012c640, mugen-1 0x0012ceb8, mugen-2 0x0012cd00, eigou-1 0x0012d018, eigou-2 0x0012ceb8; cluster C00771
// Builds the orthonormal rows at out (C00750 with a1 = a, a2 = b), clears the w words of the three rows and stores the
// vector at pos with w = 1.0 as the fourth row. The words are copied as raw 32-bit float registers (LWC1/SWC1).
void Vu0_BuildBasisMatrix_C00771(uint64_t out, gptr<float> pos, gptr<float> a, uint64_t b)
{
    T37Entry g(kAddr_Vu0_BuildBasisMatrix_C00771, 0x20);
    if (g)
    {
        g.reg(A1, sext(a.addr));
        g.reg(A2, b);
    }
    uint64_t ep = g.begin(0x1cu, kAddr_Vu0_BuildOrthonormalBasis_C00750, 0x24u);
    Vu0_BuildOrthonormalBasis_C00750(out, a, b);
    if (!g.resume(ep))
        return;
    const uint32_t o = static_cast<uint32_t>(out);
    field<uint32_t>(gptr<void>(o), 0x30) = field<uint32_t>(pos, 0);
    const uint32_t f1 = field<uint32_t>(pos, 4);
    field<uint32_t>(gptr<void>(o), 0x34) = f1;
    const uint32_t f2 = field<uint32_t>(pos, 8);
    field<uint32_t>(gptr<void>(o), 0xc) = 0u;
    field<uint32_t>(gptr<void>(o), 0x38) = f2;
    field<uint32_t>(gptr<void>(o), 0x3c) = 0x3f800000u;
    field<uint32_t>(gptr<void>(o), 0x2c) = 0u;
    field<uint32_t>(gptr<void>(o), 0x1c) = 0u;
    if (g)
    {
        auto *ctx = g.ctx();
        std::memcpy(&ctx->f[0], &f1, 4);
        std::memcpy(&ctx->f[1], &f2, 4);
        const uint32_t zero = 0u, one = 0x3f800000u;
        std::memcpy(&ctx->f[2], &zero, 4);
        std::memcpy(&ctx->f[3], &one, 4);
        g.leave(0x64u);
    }
}
GA2_END_DISC_NS
