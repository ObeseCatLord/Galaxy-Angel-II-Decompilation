// Wave t142, game: more routines of the slg_sys_modelcol_to_rescache gap area (see w_t142_modelcol_a.cpp and w_t142_pool.h).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"
#include "w_t142_pool.h"
#include "w_t35_vu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::bitsOfFloat;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using t142::gpr;

    void spill(uint32_t sp, uint32_t offset, unsigned reg) { ::ga2::store<uint64_t>(sp + offset, gpr(reg)); }
    void spillF(uint32_t sp, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint32_t>(sp + offset, bitsOfFloat(::ga2::g_env.ctx->f[reg]));
    }
    // mtc1 v0, f0; cvt.s.w f0, f0 on a generator word
    float intToFloat(uint32_t word) { return static_cast<float>(static_cast<int32_t>(word)); }
    // the unsigned conversion of C02983: bltz v0 -> ((v0 & 1) | (v0 >> 1)) converted and doubled
    float unsignedToFloat(uint32_t word)
    {
        if (static_cast<int32_t>(word) < 0)
        {
            const float half = intToFloat((word & 1u) | (word >> 1));
            return half + half;
        }
        return intToFloat(word);
    }
    // vmulx.xyz vf4, vf4, vf5x with vf5 = "mfc1 t9, f; qmtc2.ni t9, vf5": the vector at `from` scaled in xyz, stored at `to`
    void scaleRow(uint32_t from, uint32_t to, float factor)
    {
        vu::Vec vf4 = vu::lqc2(from);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, factor);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::sqc2(to, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
    }
    // div / mfhi with the divisor test of the listing (beql divisor, zero; break 0, 7): the remainder; HI of a division by zero is
    // the dividend (UNVERIFIED: the zero divisor is not exercised by the tests, they run without a trap handler)
    int32_t remainderChecked(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = trapBranch;
                ctx->pc = trapBranch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
            return dividend;
        }
        if (divisor == -1)
            return 0;
        return dividend % divisor;
    }
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x1c4a08, eigou-1 0x1cbfa8, eigou-2 0x1c55a0; cluster C02983
// descriptive name: state 1 of the manager (m = a0 + 0x60) spawns 16 nodes once ([m + 0x2c]): each gets the position words of
// m + 0x1c .. 0x24, w 1.0, a random rotation row (Game_RandomRotationRow2_C02242 on an identity matrix of the frame) scaled by
// 20 * u + 80 and a second row scaled by -(0.2 * u + 0.8), the u being Rng_NextGlobal words as unsigned fractions of 2^32;
// afterwards state 2 once 8.0 < [m + 0x10]. State 2 queues the tree. Frame 0x80.
void Game_SpawnModelColRows_C02983(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    spill(sp, 0x48u, 17u);
    spill(sp, 0x40u, 16u);
    spill(sp, 0x50u, 18u);
    spill(sp, 0x58u, 19u);
    spill(sp, 0x60u, 20u);
    spill(sp, 0x68u, 31u);
    spillF(sp, 0x78u, 21u);
    spillF(sp, 0x70u, 20u);
    const uint32_t m = self.addr + 0x60u;
    const int32_t state = at<int32_t>(m + 0x18u);
    if (state == 2)
    {
        Common_QueueTreeOfWord30_C00090(self);
        return;
    }
    if (state != 1)
        return;
    if (at<int32_t>(m + 0x2Cu) != 0)
    {
        if (floatFromBits(0x41000000u) < at<float>(m + 0x10u))
            at<int32_t>(m + 0x18u) = 2;
        return;
    }
    const float f21 = floatFromBits(0x4F7FFFFFu);
    int32_t counter = 0xF;
    do
    {
        const uint32_t node = t142::popAndConstruct(m);
        if (node != 0u)
        {
            t35vu::makeIdentity(sp);
            float f1 = unsignedToFloat(Rng_NextGlobal());
            at<uint32_t>(node + 0x0u) = at<uint32_t>(m + 0x1Cu);
            float f20 = f1 / f21;
            const uint32_t s0 = node + 0x10u;
            at<uint32_t>(node + 0x4u) = at<uint32_t>(m + 0x20u);
            const uint32_t z = at<uint32_t>(m + 0x24u);
            at<uint32_t>(node + 0xCu) = bitsOfFloat(floatFromBits(0x3F800000u));
            at<uint32_t>(node + 0x8u) = z;
            Game_RandomRotationRow2_C02242(gptr<void>(s0), gptr<void>(sp), floatFromBits(0x40490FDAu), 0.0f);
            f1 = f20 * floatFromBits(0x41A00000u);
            f1 = f1 + floatFromBits(0x42A00000u);
            scaleRow(s0, s0, f1);
            float f0 = unsignedToFloat(Rng_NextGlobal());
            f20 = f0 / f21;
            f0 = f20 * floatFromBits(0x3E4CCCCCu);
            f0 = f0 + floatFromBits(0x3F4CCCCCu);
            f0 = -f0;
            scaleRow(s0, node + 0x20u, f0);
        }
        counter -= 1;
    } while (counter >= 0);
    at<int32_t>(m + 0x2Cu) = 1;
}

// orig mugen-1 0x1c4628, eigou-1 0x1cbbc8, eigou-2 0x1c51c0; cluster C02981
// descriptive name: the manager (m = a0 + 0x60) has a source object at [m + 0x28] with a count/limit pair at +0x10 / +0x14. State 1:
// [source + 4] = 1; with [source + 8] != 0 it waits for the active list to empty (state 2); otherwise, when
// (float)[source + 0x14] / 100 * 0.0166.. <= [m + 0x14], a node is taken from the free list and gets quadword
// [source + 0x20 + 16 * [source + 0x10]], a random scaled row from source + 0x660 + 16 * index, the float [source + 0xca0]
// at +0x48 / +0x4c; the index becomes (index + 1) mod [source + 0x14] (divide trap when that is 0); [m + 0x14] -= the step.
// State 2: [source + 0xc] = 1, then Common_QueueTreeOfWord30_C00090(a0). Frame 0x40.
void Game_SpawnModelColSource_C02981(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    spill(sp, 0x18u, 19u);
    spill(sp, 0x00u, 16u);
    spill(sp, 0x08u, 17u);
    spill(sp, 0x10u, 18u);
    spill(sp, 0x20u, 20u);
    spill(sp, 0x28u, 31u);
    spillF(sp, 0x30u, 20u);
    const uint32_t m = self.addr + 0x60u;
    const int32_t state = at<int32_t>(m + 0x18u);
    const uint32_t source = at<uint32_t>(m + 0x28u);
    if (state == 2)
    {
        at<uint32_t>(source + 0xCu) = 1u;
        Common_QueueTreeOfWord30_C00090(self);
        return;
    }
    if (state != 1)
        return;
    at<uint32_t>(source + 4u) = 1u;
    if (at<int32_t>(source + 8u) != 0)
    {
        if (at<int32_t>(m + 0xCu) == 0)
            at<int32_t>(m + 0x18u) = 2;
        return;
    }
    float f0 = static_cast<float>(at<int32_t>(source + 0x14u));
    const float f3 = at<float>(m + 0x14u);
    f0 = f0 / floatFromBits(0x42C80000u);
    const float step = f0 * floatFromBits(0x3C888888u);
    if (!(step <= f3))
        return;
    const uint32_t node = t142::popAndConstruct(m);
    if (node != 0u)
    {
        const int32_t index = at<int32_t>(source + 0x10u);
        ::ga2::store128(node, ::ga2::load128(source + (static_cast<uint32_t>(index) << 4) + 0x20u));
        ::ga2::setGpr128(25u, ::ga2::load128(source + (static_cast<uint32_t>(index) << 4) + 0x20u));
        const uint32_t s0 = source + (static_cast<uint32_t>(at<int32_t>(source + 0x10u)) << 4) + 0x660u;
        float g = intToFloat(Common_RandomNext31());
        g = g / floatFromBits(0x4EFFFFFFu);
        g = g * floatFromBits(0x42B40000u);
        g = g + floatFromBits(0x42B40000u);
        scaleRow(s0, node + 0x10u, g);
        scaleRow(node + 0x10u, node + 0x20u, floatFromBits(0xBF800000u));
        const int32_t next = at<int32_t>(source + 0x10u) + 1;
        const int32_t limit = at<int32_t>(source + 0x14u);
        const float keep = at<float>(source + 0xCA0u);
        at<int32_t>(source + 0x10u) = next;
        at<float>(node + 0x4Cu) = keep;
        at<float>(node + 0x48u) = keep;
        at<int32_t>(source + 0x10u) = remainderChecked(next, limit, kAddr_Game_SpawnModelColSource_C02981 + 0x1A8u);
    }
    at<float>(m + 0x14u) = at<float>(m + 0x14u) - step;
}
#endif

// orig zettai 0x1c03f8, mugen-1 0x1c43b0, mugen-2 0x1c1e98, eigou-1 0x1cb950, eigou-2 0x1c4f48; cluster C02980
// descriptive name: state 1 (m = a0 + 0x60) while [m + 0x10] <= 1.0: once ([m + 0x2c]) 256 nodes are taken from the free list; each
// gets the position [m + 0x28] + 0x180 (0x190 on mugen-1 and both eigou discs) plus a random direction of length 100 - 50 * u
// (four Common_RandomNext31 draws: the length, then x, y, z as u - 0.5 normalised with the vf unit). Above 1.0 it goes to state 2 when
// [m + 0x10] > 2.5. State 2 queues the tree. Frame 0x60.
void Game_SpawnModelColBurst_C02980(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 0x180u;
#else
    constexpr uint32_t kBase = 0x190u;
#endif
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    spill(sp, 0x18u, 17u);
    spill(sp, 0x10u, 16u);
    spill(sp, 0x20u, 18u);
    spill(sp, 0x28u, 19u);
    spill(sp, 0x30u, 20u);
    spill(sp, 0x38u, 31u);
    spillF(sp, 0x50u, 22u);
    spillF(sp, 0x48u, 21u);
    spillF(sp, 0x40u, 20u);
    const uint32_t m = self.addr + 0x60u;
    const int32_t state = at<int32_t>(m + 0x18u);
    if (state == 2)
    {
        Common_QueueTreeOfWord30_C00090(self);
        return;
    }
    if (state != 1)
        return;
    const float x = at<float>(m + 0x10u);
    if (!(x <= floatFromBits(0x3F800000u)))
    {
        if (x <= floatFromBits(0x40200000u))
            return;
        at<int32_t>(m + 0x18u) = 2;
        return;
    }
    if (at<int32_t>(m + 0x2Cu) != 0)
        return;
    const float f22 = floatFromBits(0x4EFFFFFFu), f21 = floatFromBits(0x3F000000u);
    int32_t counter = 0xFF;
    do
    {
        const uint32_t node = t142::popAndConstruct(m);
        if (node != 0u)
        {
            const uint32_t s0load = at<uint32_t>(m + 0x28u);
            float f0 = intToFloat(Common_RandomNext31());
            const float f1 = floatFromBits(0x42480000u);
            float f20 = floatFromBits(0x42C80000u);
            f0 = f0 / f22;
            f0 = f0 - f21;
            f0 = f0 * f1;
            f20 = f20 - f0;
            f0 = intToFloat(Common_RandomNext31());
            f0 = f0 / f22;
            f0 = f0 - f21;
            at<float>(sp + 0x0u) = f0;
            f0 = intToFloat(Common_RandomNext31());
            f0 = f0 / f22;
            f0 = f0 - f21;
            at<float>(sp + 0x4u) = f0;
            f0 = intToFloat(Common_RandomNext31());
            f0 = f0 / f22;
            f0 = f0 - f21;
            at<float>(sp + 0x8u) = f0;
            vu::Vec vf4 = vu::lqc2(sp);
            vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
            vu::Vec vf6 = vu::reg(6);
            vf6 = t35vu::normalise(vf4, vf5, vf6);
            vu::sqc2(sp, vf6);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::set(6, vf6);
            scaleRow(sp, sp, f20);
            const uint32_t s0 = s0load + kBase;
            float a = at<float>(s0 + 0x0u), b = at<float>(sp + 0x0u);
            at<float>(node + 0x0u) = a + b;
            b = at<float>(sp + 0x4u);
            a = at<float>(s0 + 0x4u);
            at<float>(node + 0x4u) = a + b;
            a = at<float>(s0 + 0x8u);
            b = at<float>(sp + 0x8u);
            at<float>(node + 0x8u) = a + b;
        }
        counter -= 1;
    } while (counter >= 0);
    at<int32_t>(m + 0x2Cu) = 1;
}

// orig zettai 0x1c76e0, mugen-1 0x1cbd80, mugen-2 0x1c9180, eigou-1 0x1d3400, eigou-2 0x1cc918; cluster C03043
// descriptive name: per-frame update of a rotating object (dt = f12): its matrix at +0x60 is rotated about Z by dt * 4 pi (negated
// when [self + 0xb0] is 0) through sceVu0RotMatrixZ and a row-times-matrix product, the speed [+0xa4] decays by speed * dt / 10 and
// moves the position at +0x90 along the vector at +0x80; the age [+0xac] grows by dt. When it passes 4.0 or the speed falls
// under 0.001 the queued tree of [+0xb8] is released, the object's tree is queued (Game_QueueTreeAt58AndClear_C03054), state
// [+0xa0] = 4, [+0xac] = 0 and the position is copied to +0xc0. Frame 0x60.
void Game_UpdateSpinningModelCol_C03043(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    spill(sp, 0x40u, 16u);
    spillF(sp, 0x58u, 20u);
    spill(sp, 0x48u, 17u);
    spill(sp, 0x50u, 31u);
    const uint32_t s0 = self.addr;
    t35vu::makeIdentity(sp);
    float f12 = dt * floatFromBits(0x41490FDAu);
    if (at<int32_t>(s0 + 0xB0u) == 0)
        f12 = -f12;
    sceVu0RotMatrixZ(gptr<float>(sp), gptr<float>(sp), f12);
    const uint32_t v0 = s0 + 0x60u;
    t35vu::multiplyRows(v0, sp, v0, 4);
    const uint32_t s1 = s0 + 0x90u;
    float f2 = at<float>(s0 + 0xA4u);
    float f0 = at<float>(s0 + 0xACu);
    float f1 = f2 * dt;
    float f3 = at<float>(s0 + 0x80u);
    f0 = f0 + dt;
    f1 = f1 / floatFromBits(0x41200000u);
    at<float>(s0 + 0xACu) = f0;
    f2 = f2 - f1;
    f3 = f3 * f2;
    at<float>(s0 + 0xA4u) = f2;
    f1 = at<float>(s1 + 0u);
    f2 = at<float>(s1 + 4u);
    f3 = f3 * dt;
    float f4 = at<float>(s1 + 8u);
    f1 = f1 + f3;
    at<float>(s1 + 0u) = f1;
    f1 = at<float>(s0 + 0xA4u);
    f0 = at<float>(s0 + 0x84u);
    f0 = f0 * f1;
    f0 = f0 * dt;
    f2 = f2 + f0;
    at<float>(s1 + 4u) = f2;
    f0 = at<float>(s0 + 0x88u);
    f1 = at<float>(s0 + 0xA4u);
    f0 = f0 * f1;
    f0 = f0 * dt;
    f4 = f4 + f0;
    at<float>(s1 + 8u) = f4;
    f0 = at<float>(s0 + 0xACu);
    if (!(floatFromBits(0x40800000u) < f0))
    {
        f0 = at<float>(s0 + 0xA4u);
        f0 = std::fabs(f0); // abs.s
        if (!(f0 < floatFromBits(0x3A83126Eu)))
            return;
    }
    const uint32_t queued = at<uint32_t>(s0 + 0xB8u);
    if (queued != 0u)
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(queued));
        at<uint32_t>(s0 + 0xB8u) = 0u;
    }
    Game_QueueTreeAt58AndClear_C03054(self);
    at<int32_t>(s0 + 0xA0u) = 4;
    at<uint32_t>(s0 + 0xACu) = 0u;
    ::ga2::setGpr128(25u, ::ga2::load128(s1));
    ::ga2::store128(s0 + 0xC0u, ::ga2::load128(s1));
}

GA2_END_DISC_NS
