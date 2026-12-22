// Wave t154, game: a particle emitter step (C03521). The name is descriptive; fields have no symbols.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS

// orig zettai 0x001dafc0, mugen-1 0x001f3660, mugen-2 0x001dca68, eigou-1 0x001fd998, eigou-2 0x001f4240; cluster C03521
// descriptive name: emits [emitter+0xcc] + rand % ([emitter+0xd0] + 1) particles (emitter = self+0x10) from the free list
// at self+0x18, counting them at +0x1c. Each takes a lifetime (+0x3c) and a speed from the emitter's range fields
// (+0x9c.. +0xa8) and a position (+0) and direction (+0x10) chosen by the shape at +0xd8: 0 box around self, 1 sphere
// shell direction, 2 disc (random radius), 3 blend of two discs; then colour (+0x20 from emitter+0x10) and size (+0x30).
void Game_EmitParticles_C03521(::ga2::gptr<void> self)
{
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp = frame.addr();
    const uint32_t s2 = self.addr;
    const uint32_t s3 = load<uint32_t>(s2 + 0x10u);

    const int32_t first = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
    const uint32_t range = load<uint32_t>(s2 + 0x10u);
    const int32_t divisor = static_cast<int32_t>(load<uint32_t>(range + 0xD0u) + 1u);
    int32_t rest = 0;
    if (divisor == 0)
    {
        rest = first; // R5900: HI = dividend
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t branch = kAddr_Game_EmitParticles_C03521 + 0x78u;
            ctx->lo = first < 0 ? 1u : UINT64_MAX;
            ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(first));
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->branch_pc = branch;
            ctx->pc = branch + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
    }
    else if (divisor != -1)
        rest = first % divisor;
    const int32_t total = static_cast<int32_t>(load<uint32_t>(range + 0xCCu) + static_cast<uint32_t>(rest));
    if (total <= 0)
        return;

    const auto real = [](uint32_t b) {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    };
    const float kScale = real(0x34000001u), kPi = real(0x40490FDAu), kSmall = real(0x3A83126Eu);
    // the next random number as a float: (int32(r) >> 8) * 2^-23 (the generator returns 31 bits, so [0, 1))
    const auto random = [&] {
        return static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState()) >> 8) * kScale;
    };
    const auto f = [](uint32_t address) { return load<float>(address); };
    const auto put = [](uint32_t address, float value) { store<float>(address, value); };
    // mfc1/qmtc2 leaves the general register holding the value moved into the VU register
    const auto scalar = [](unsigned vf, unsigned gpr, float value) {
        const vu0::Vec v = vu0::qmtc2AfterMfc1(value, gpr);
        vu0::set(vf, v);
        ::ga2::setGpr128(gpr, vu0::qmfc2(v));
    };
    const auto scaleVector = [&](uint32_t out, uint32_t in, float s) {
        Vu0_ScaleVector(::ga2::gptr<float>(out), ::ga2::gptr<float>(in), s);
        ::ga2::setGpr128(8, vu0::qmfc2(vu0::reg(5))); // C05153 moves the scale through t0
    };
    const auto scaleBy = [&](uint32_t vector, float s) { // the inline vmulx.xyz by a scalar moved through t9
        vu0::set(4, vu0::lqc2(vector));
        scalar(5, 25, s);
        vu0::set(4, vu0::mul<vu0::XYZ>(vu0::reg(4), vu0::reg(4), vu0::bc<vu0::x>(vu0::reg(5))));
        vu0::sqc2(vector, vu0::reg(4));
    };
    const auto addVectors = [](uint32_t out, uint32_t a, uint32_t b) {
        vu0::set(4, vu0::lqc2(a));
        vu0::set(5, vu0::lqc2(b));
        vu0::set(4, vu0::add<vu0::XYZ>(vu0::reg(4), vu0::reg(4), vu0::reg(5)));
        vu0::sqc2(out, vu0::reg(4));
    };
    const auto moveQuad = [](uint32_t from, uint32_t to) {
        ::ga2::setGpr128(25, ::ga2::load128(from));
        ::ga2::store128(to, ::ga2::gpr128(25));
    };
    const auto emitter = [&] { return load<uint32_t>(s2 + 0x10u); };

    for (int32_t index = 0; index < total;)
    {
        const uint32_t s1 = load<uint32_t>(s2 + 0x18u);
        if (s1 == 0u)
            break;
        store<uint32_t>(s2 + 0x18u, load<uint32_t>(s1));

        float u = random();
        const float life = f(s3 + 0x9Cu) + f(s3 + 0xA0u) * u;
        u = random();
        const int32_t shape = static_cast<int32_t>(load<uint32_t>(emitter() + 0xD8u));
        const float speed = f(s3 + 0xA4u) + f(s3 + 0xA8u) * u;

        if (shape == 0)
        {
            // position: self + extent[i] * (rand - 0.5); direction: direction[i] + spread[i] * (rand - 0.5)
            for (uint32_t i = 0; i < 3u; ++i)
            {
                u = random() - 0.5f;
                const float value = f(s2 + 4u * i) + f(emitter() + 0xDCu + 4u * i) * u;
                if (i == 2u)
                    put(s1 + 0xCu, 1.0f);
                put(s1 + 4u * i, value);
            }
            u = random() - 0.5f;
            put(s1 + 0x10u, f(emitter() + 0xE8u) + f(emitter() + 0xF4u) * u);
            u = random() - 0.5f;
            put(s1 + 0x14u, f(emitter() + 0xECu) + f(emitter() + 0xF8u) * u);
            u = random() - 0.5f;
            const uint32_t e = emitter();
            const float x = f(s1 + 0x10u);
            const float z = f(e + 0xF0u) + f(e + 0xFCu) * u;
            store<uint32_t>(s1 + 0x1Cu, 0u);
            put(s1 + 0x18u, z);
            if (kSmall < x && kSmall < f(s1 + 0x14u) && kSmall < z)
            {
                // normalise the direction, then scale it by the speed
                vu0::set(4, vu0::lqc2(s1 + 0x10u));
                vu0::set(5, vu0::mul<vu0::XYZ>(vu0::reg(5), vu0::reg(4), vu0::reg(4)));
                vu0::set(5, vu0::add<vu0::X>(vu0::reg(5), vu0::reg(5), vu0::bc<vu0::y>(vu0::reg(5))));
                vu0::set(5, vu0::add<vu0::X>(vu0::reg(5), vu0::reg(5), vu0::bc<vu0::z>(vu0::reg(5))));
                vu0::setQ(vu0::sqrt(vu0::lane<vu0::x>(vu0::reg(5))));
                vu0::set(5, vu0::addq<vu0::X>(vu0::reg(5), vu0::reg(0), vu0::q()));
                vu0::setQ(vu0::div(vu0::lane<vu0::w>(vu0::reg(0)), vu0::lane<vu0::x>(vu0::reg(5))));
                vu0::set(6, vu0::sub<vu0::XYZW>(vu0::reg(6), vu0::reg(0), vu0::reg(0)));
                vu0::set(6, vu0::mulq<vu0::XYZ>(vu0::reg(6), vu0::reg(4), vu0::q()));
                vu0::sqc2(s1 + 0x10u, vu0::reg(6));
                scaleBy(s1 + 0x10u, speed);
            }
        }
        else if (shape == 1)
        {
            u = random();
            float phi = u;
            u = random();
            const uint32_t e = emitter();
            const float a = f(e + 0xECu), b = f(e + 0xE8u);
            phi = phi + phi;
            const float rest1 = 1.0f - u;
            const float theta = b * u + a * rest1;
            phi = phi * kPi;
            const float sinTheta = Axl_Sin(theta);
            const float minusCos = -Axl_Cos(theta);
            const float sinPhi = Axl_Sin(phi);
            const float z = sinTheta * sinPhi;
            const float x = sinTheta * Axl_Cos(phi);
            store<uint32_t>(s1 + 0x1Cu, 0u);
            put(s1 + 0x14u, minusCos);
            put(s1 + 0x18u, z);
            put(s1 + 0x10u, x);
            scaleBy(s1 + 0x10u, speed);
            moveQuad(s2, s1);
        }
        else if (shape == 2)
        {
            u = random();
            const uint32_t e = emitter();
            const float a = f(e + 0xE0u);
            const float radius = f(e + 0xDCu) * u + a * (1.0f - u);
            float phi = random();
            phi = (phi + phi) * kPi;
            const float sinPhi = Axl_Sin(phi);
            const float minusCos = -Axl_Cos(phi);
            put(s1 + 0x10u, sinPhi);
            store<uint32_t>(s1 + 0x1Cu, 0u);
            store<uint32_t>(s1 + 0x18u, 0u);
            put(s1 + 0x14u, minusCos);
            scaleVector(sp, s1 + 0x10u, radius);
            addVectors(s1, s2, sp);
            scaleBy(s1 + 0x10u, speed);
        }
        else if (shape == 3)
        {
            const float r1 = random(), r2 = random(), r3 = random();
            const uint32_t e = emitter();
            const float b = f(e + 0xF8u);
            float mix = f(e + 0xF4u);
            float theta = r1 + r1;
            const float phi = r2 * kPi;
            const float rest1 = 1.0f - r3;
            mix = mix * r3;
            theta = theta * kPi;
            const float sinPhi = Axl_Sin(phi);
            mix = mix + b * rest1;
            const float minusCos = -Axl_Cos(phi);
            const float z = sinPhi * Axl_Sin(theta);
            const float x = sinPhi * Axl_Cos(theta);
            store<uint32_t>(s1 + 0x1Cu, 0u);
            const uint32_t e2 = emitter();
            put(s1 + 0x14u, minusCos);
            put(s1 + 0x18u, z);
            put(s1 + 0x10u, x);
            for (uint32_t i = 0; i < 3u; ++i)
                put(sp + 0x30u + 4u * i, f(e2 + 0xDCu + 4u * i));
            put(sp + 0x3Cu, 1.0f);
            for (uint32_t i = 0; i < 3u; ++i)
                put(sp + 0x40u + 4u * i, f(e2 + 0xE8u + 4u * i));
            put(sp + 0x4Cu, 1.0f);
            const float t = random();
            vu0::set(4, vu0::lqc2(sp + 0x30u));
            vu0::set(5, vu0::lqc2(sp + 0x40u));
            scalar(6, 8, t);
            vu0::set(7, vu0::add<vu0::X>(vu0::reg(7), vu0::reg(0), vu0::bc<vu0::w>(vu0::reg(0))));
            vu0::set(8, vu0::sub<vu0::X>(vu0::reg(8), vu0::reg(7), vu0::reg(6)));
            vu0::setAcc(vu0::mula<vu0::XYZW>(vu0::acc(), vu0::reg(4), vu0::bc<vu0::x>(vu0::reg(6))));
            vu0::set(9, vu0::madd<vu0::XYZW>(vu0::reg(9), vu0::acc(), vu0::reg(5), vu0::bc<vu0::x>(vu0::reg(8))));
            vu0::sqc2(sp + 0x20u, vu0::reg(9));
            scaleVector(sp + 0x10u, s1 + 0x10u, mix);
            addVectors(s1, s2, sp + 0x20u);
            addVectors(s1, s1, sp + 0x10u);
            scaleBy(s1 + 0x10u, speed);
        }

        moveQuad(s3 + 0x10u, s1 + 0x20u);
        const uint32_t size0 = load<uint32_t>(s3 + 0x50u);
        ++index;
        const uint32_t count = load<uint32_t>(s2 + 0x1Cu);
        store<uint32_t>(s1 + 0x30u, size0);
        const uint32_t size1 = load<uint32_t>(s3 + 0x54u);
        store<uint32_t>(s2 + 0x1Cu, count + 1u);
        store<uint32_t>(s1 + 0x34u, size1);
        put(s1 + 0x3Cu, life);
        store<uint32_t>(s1 + 0x38u, 0u);
    }
}

GA2_END_DISC_NS
