// Wave t141, game (part 4): C02977 and C02978, the per-frame steps of two particle emitters. The object's record at +0x60 holds a
// state word (+0x18: 1 = emitting, 2 = finish by queueing the object), a timer (+0x10), a pool of nodes (free list head +8, active
// list head +0xc; node links +0x70 prev / +0x74 next, vtable entry +0x78) and the source object (+0x28). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::floatFromBits;
using ::ga2::gptr;

namespace
{
    int64_t widen141d(uint32_t word) { return static_cast<int64_t>(static_cast<int32_t>(word)); }

    // The node pop and construction both emitters start every iteration with: a node leaves the free list (head +8, next +0x74),
    // goes to the head of the active list (+0xc, prev +0x70 / next +0x74) and its vtable entry (+0x78, +0x10: halfword adjust,
    // function) is called with the node adjusted. Returns the node (0 when the free list is empty).
    uint32_t popNode(uint32_t record)
    {
        const uint32_t node = at<uint32_t>(record + 8u);
        if (node == 0u)
            return 0u;
        const uint32_t next = at<uint32_t>(node + 0x74u);
        const uint32_t head = at<uint32_t>(record + 0xCu);
        at<uint32_t>(record + 8u) = next;
        if (head != 0u)
            at<uint32_t>(head + 0x70u) = node;
        const uint32_t again = at<uint32_t>(record + 0xCu);
        const uint32_t entry = at<uint32_t>(node + 0x78u) + 0x10u;
        at<uint32_t>(node + 0x74u) = again;
        at<uint32_t>(node + 0x70u) = 0u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(at<uint16_t>(entry))));
        at<uint32_t>(record + 0xCu) = node;
        const uint32_t function = at<uint32_t>(entry + 4u);
        (void)::ga2::call<uint64_t(uint64_t)>(function, static_cast<uint64_t>(widen141d(node + adjust)));
        return node;
    }
    // (float)(int)r / 2147483520.0 - 0.5, the random offset of one axis
    float centred(uint32_t r) { return static_cast<float>(static_cast<int32_t>(r)) / floatFromBits(0x4EFFFFFFu) - floatFromBits(0x3F000000u); }
    float flt(uint32_t address) { return at<float>(address); }
    void putFlt(uint32_t address, float v) { at<float>(address) = v; }
}

// orig zettai 0x001bfe68, mugen-1 0x001c3c48, mugen-2 0x001c1908, eigou-1 0x001cb1e8, eigou-2 0x001c47e0; cluster C02977
// Descriptive name. Record p = self + 0x60. State 2: Common_QueueTreeOfWord30_C00090(self). State 1: when p[+0x10] > 2.0 the state
// becomes 2 once it is also above 2.5; otherwise, when p[+0x14] >= 0.099999994, eight nodes are popped (popNode) and filled: a
// random direction (three centred randoms; the frame vector is normalised with vsqrt / vdiv, the unused w lane is the frame's old
// word), scaled by Game_GetFloatByRange168(p[+0x28]); position +0 .. +8 = p[+0x1c ..] + vector, +0x10 .. +0x18 = vector * -3.3333335,
// +0x20 .. +0x28 = vector * -0.5; then p[+0x14] -= 0.099999994. Void.
// Frame 0x60: temporary vector +0, s0 +0x10, s1 +0x18, s2 +0x20, s3 +0x28, ra +0x30, f20 +0x38 .. f24 +0x58.
void Game_StepEmitterBurst_C02977(gptr<void> self)
{
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    for (unsigned n = 0; n < 5u; ++n)
        ::ga2::store<uint32_t>(frame.addr() + 0x38u + 8u * n, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20 + n]));
    const uint32_t p = self.addr + 0x60u;
    const uint32_t sp = frame.addr();
    const uint32_t state = field<uint32_t>(gptr<void>(p), 0x18);
    if (state == 1u)
    {
        const float timer = flt(p + 0x10u);
        if (!(timer <= floatFromBits(0x40000000u)))
        {
            if (timer <= floatFromBits(0x40200000u))
                return;
            at<uint32_t>(p + 0x18u) = 2u;
            return;
        }
        if (!(floatFromBits(0x3DCCCCCCu) <= flt(p + 0x14u)))
            return;
        const vu0::Vec vf0 = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        vu0::Vec vf4 = vu0::reg(4), vf5 = vu0::reg(5), vf6 = vu0::reg(6);
        float q = vu0::q();
        for (int32_t counter = 7; counter >= 0; --counter)
        {
            const uint32_t node = popNode(p);
            if (node != 0u)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                const float f20 = Game_GetFloatByRange168(gptr<void>(at<uint32_t>(p + 0x28u)));
#else
                const float f20 = Game_GetFloatByState16C(gptr<void>(at<uint32_t>(p + 0x28u)));
#endif
                at<float>(sp) = centred(Common_RandomNext31());
                at<float>(sp + 4u) = centred(Common_RandomNext31());
                at<float>(sp + 8u) = centred(Common_RandomNext31());
                vf4 = vu0::lqc2(sp);
                vf5 = vu0::mul<vu0::XYZ>(vf5, vf4, vf4);
                vf5 = vu0::add<vu0::X>(vf5, vf5, vu0::bc<vu0::y>(vf5));
                vf5 = vu0::add<vu0::X>(vf5, vf5, vu0::bc<vu0::z>(vf5));
                q = vu0::sqrt(vu0::lane<vu0::x>(vf5));
                vf5 = vu0::addq<vu0::X>(vf5, vf0, q);
                q = vu0::div(vu0::lane<vu0::w>(vf0), vu0::lane<vu0::x>(vf5));
                vf6 = vu0::sub<vu0::XYZW>(vf6, vf0, vf0);
                vf6 = vu0::mulq<vu0::XYZ>(vf6, vf4, q);
                vu0::sqc2(sp, vf6);
                vf5 = vu0::qmtc2AfterMfc1(f20, 25);
                vf4 = vu0::lqc2(sp);
                vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
                vu0::sqc2(sp, vf4);
                putFlt(node, flt(p + 0x1Cu) + flt(sp));
                putFlt(node + 4u, flt(p + 0x20u) + flt(sp + 4u));
                putFlt(node + 8u, flt(p + 0x24u) + flt(sp + 8u));
                vf5 = vu0::qmtc2AfterMfc1(floatFromBits(0xC0555556u), 25);
                vf4 = vu0::lqc2(sp);
                vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
                vu0::sqc2(sp, vf4);
                putFlt(node + 0x10u, flt(sp));
                putFlt(node + 0x14u, flt(sp + 4u));
                putFlt(node + 0x18u, flt(sp + 8u));
                vf5 = vu0::qmtc2AfterMfc1(floatFromBits(0xBF000000u), 25);
                vf4 = vu0::lqc2(sp);
                vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
                vu0::sqc2(sp, vf4);
                putFlt(node + 0x20u, flt(sp));
                putFlt(node + 0x24u, flt(sp + 4u));
                putFlt(node + 0x28u, flt(sp + 8u));
            }
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::setQ(q);
        putFlt(p + 0x14u, flt(p + 0x14u) - floatFromBits(0x3DCCCCCCu));
        return;
    }
    if (state < 2u)
        return;
    if (state != 2u)
        return;
    Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x001c0140, mugen-1 0x001c3f20, mugen-2 0x001c1be0, eigou-1 0x001cb4c0, eigou-2 0x001c4ab8; cluster C02978
// Descriptive name. Record p = self + 0x60. State 2: Common_QueueTreeOfWord30_C00090(self). State 1: when p[+0x10] > 1.0 the state
// becomes 2 once it is also above 2.5; otherwise two nodes are popped (popNode) and filled: the node's position (+0 .. +8) is the
// source record's (p[+0x28] -> +8) floats +0x30 .. +0x38; the frame vector (zeroed by Libc_memset, three centred randoms * 15.0,
// multiplied by +1 / -1 by the low bit of a fourth random) sets +0x10 .. +0x18 = record[+0x20 ..] * 25.0 + vector and +0x20 .. +0x28 =
// those * 5.0. Void.
// Frame 0x80: temporary vector +0, s0 +0x10 .. s6 +0x40, ra +0x48, f20 +0x50 .. f24 +0x70.
void Game_StepEmitterPair_C02978(gptr<void> self)
{
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x38, w114::kS5);
    w114::save(frame, 0x40, 22u);
    w114::save(frame, 0x48, w114::kRa);
    for (unsigned n = 0; n < 5u; ++n)
        ::ga2::store<uint32_t>(frame.addr() + 0x50u + 8u * n, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20 + n]));
    const uint32_t p = self.addr + 0x60u;
    const uint32_t sp = frame.addr();
    const uint32_t state = field<uint32_t>(gptr<void>(p), 0x18);
    if (state == 1u)
    {
        const float timer = flt(p + 0x10u);
        if (!(timer <= floatFromBits(0x3F800000u)))
        {
            if (timer <= floatFromBits(0x40200000u))
                return;
            at<uint32_t>(p + 0x18u) = 2u;
            return;
        }
        vu0::Vec vf4 = vu0::reg(4), vf5 = vu0::reg(5);
        for (int32_t pass = 0; pass < 2; ++pass)
        {
            const uint32_t node = popNode(p);
            if (node == 0u)
                continue;
            const uint32_t source = at<uint32_t>(p + 0x28u);
            uint32_t record = at<uint32_t>(source + 8u);
            putFlt(node, flt(record + 0x30u));
            putFlt(node + 4u, flt(record + 0x34u));
            putFlt(node + 8u, flt(record + 0x38u));
            (void)Libc_memset(gptr<void>(sp), 0, 0x10u);
            const float f22 = floatFromBits(0x41700000u), f21 = floatFromBits(0x41C80000u), f20 = floatFromBits(0x40A00000u);
            at<float>(sp) = centred(Common_RandomNext31()) * f22;
            at<float>(sp + 4u) = centred(Common_RandomNext31()) * f22;
            at<float>(sp + 8u) = centred(Common_RandomNext31()) * f22;
            const float sign = (Common_RandomNext31() & 1u) != 0u ? floatFromBits(0x3F800000u) : floatFromBits(0xBF800000u);
            vf5 = vu0::qmtc2AfterMfc1(sign, 25);
            vf4 = vu0::lqc2(sp);
            vf4 = vu0::mul<vu0::XYZW>(vf4, vf4, vu0::bc<vu0::x>(vf5));
            vu0::sqc2(sp, vf4);
            record = at<uint32_t>(source + 8u);
            float f2 = flt(record + 0x20u) * f21;
            f2 = f2 + flt(sp);
            putFlt(node + 0x10u, f2);
            f2 = f2 * f20;
            float f0 = flt(record + 0x24u) * f21;
            f0 = f0 + flt(sp + 4u);
            putFlt(node + 0x14u, f0);
            f0 = f0 * f20;
            float f1 = flt(record + 0x28u) * f21;
            putFlt(node + 0x24u, f0);
            putFlt(node + 0x20u, f2);
            f1 = f1 + flt(sp + 8u);
            f0 = f1 * f20;
            putFlt(node + 0x18u, f1);
            putFlt(node + 0x28u, f0);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        return;
    }
    if (state < 2u)
        return;
    if (state != 2u)
        return;
    Common_QueueTreeOfWord30_C00090(self);
}

GA2_END_DISC_NS
