// t124, game (b): C02727 (orbit position around a target model).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t124.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    float fl(uint32_t address, uint32_t offset) { return field<float>(gptr<void>(address), offset); }
}

// orig mugen-1 0x001bafe0, eigou-1 0x001c0a48, eigou-2 0x001bbb78; cluster C02727
// descriptive name (gap range slg_sys_modelcol_to_rescache, owner game; the same global object pointer as C02724): positions
// out (a0) at a distance from the target's vector (word +0x340 of the global object, +0x360 on eigou-1; its +0x190 vector) as seen
// from the object's own +0x190 vector. When there is no object or no target out + 0x190 is set to -1 and nothing else
// happens. Otherwise: d = target - object (VU0, w too); yaw = atan2f(d.x, d.z) (C05484), distance = |d| (vsqrt, read back with
// cfc2 of vi22 as a float) + scale * 2.5, pitch = atan2f(d.y, sqrt(d.x*d.x + d.z*d.z)) + the float at out + 0x198, where
// scale is the float at +0x30 of the object's model (word +0x684, +0x764 on eigou-1) when the state word +0x16c is 10 (0x14 on
// eigou-1), else the float at +0x24 of the word +0x20 of the result of the model's virtual function (vtable +0xa8: halfword
// adjustment, function word; jalr through ga2::call). out + 0x198 grows by out + 0x1a0 * dt (f12). The result is
// out.xyz = target - distance * (cos(pitch) * sin(yaw), sin(pitch), cos(pitch) * cos(yaw)) and out.w = 0; the target vector is
// copied to out + 0x1c0, (0, 0, 0, 1) of vf0 stored at out + 0x1b0 and 1.0 at out + 0x1b4. Frame 0x70: s0 +0x30, s1 +0x38,
// ra +0x40, f20 +0x48, f21 +0x50, f22 +0x58, f23 +0x60; the vectors are at +0, +0x10 and +0x20.
void Game_OrbitAroundTarget_C02727(gptr<void> out, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14u, kModelWord = 0x764u, kTargetWord = 0x360u;
#else
    constexpr uint32_t kState = 0xau, kModelWord = 0x684u, kTargetWord = 0x340u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x30u, gpr(16));
    ::ga2::store<uint32_t>(sp + 0x58u, ::ga2::bitsOfFloat(ctx->f[22]));
    ::ga2::store<uint64_t>(sp + 0x38u, gpr(17));
    ::ga2::store<uint64_t>(sp + 0x40u, gpr(31));
    ::ga2::store<uint32_t>(sp + 0x60u, ::ga2::bitsOfFloat(ctx->f[23]));
    ::ga2::store<uint32_t>(sp + 0x50u, ::ga2::bitsOfFloat(ctx->f[21]));
    ::ga2::store<uint32_t>(sp + 0x48u, ::ga2::bitsOfFloat(ctx->f[20]));
    ctx->f[22] = dt;
    const uint32_t object = field<uint32_t>(gptr<void>(kData_Ptr_C02724_Object_t124), 0);
    uint32_t target = 0u;
    if (object != 0u)
        target = field<uint32_t>(gptr<void>(object), kTargetWord);
    if (object == 0u || target == 0u)
    {
        field<uint32_t>(out, 0x190) = 0xffffffffu;
    }
    else
    {
        const uint32_t model = field<uint32_t>(gptr<void>(object), kModelWord);
        ::ga2::store128(sp, ::ga2::load128(target + 0x190u));
        const uint32_t s1 = sp + 0x10u;
        ::ga2::store128(s1, ::ga2::load128(object + 0x190u));
        float f20;
        if (field<uint32_t>(gptr<void>(object), 0x16c) == kState)
            f20 = fl(model, 0x30);
        else
        {
            const uint32_t slot = field<uint32_t>(gptr<void>(model), 0) + 0xa8u;
            const int32_t adjust = field<int16_t>(gptr<void>(slot), 0);
            const uint32_t function = field<uint32_t>(gptr<void>(slot), 4);
            const uint64_t result = ::ga2::call<uint64_t(uint64_t)>(
                function, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(model + static_cast<uint32_t>(adjust)))));
            const uint32_t data = field<uint32_t>(gptr<void>(static_cast<uint32_t>(result)), 0x20);
            f20 = fl(data, 0x24);
        }
        // d = target - object; the squared length (x + y, then + z) through Q
        Vec vf4 = lqc2(sp);
        const Vec vf5 = lqc2(s1);
        vf4 = vu0::sub<vu0::XYZW>(vf4, vf4, vf5);
        sqc2(sp + 0x20u, vf4);
        vf4 = lqc2(sp + 0x20u);
        vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vf4);
        vf4 = vu0::add<vu0::X>(vf4, vf4, bc<vu0::y>(vf4));
        vf4 = vu0::add<vu0::X>(vf4, vf4, bc<vu0::z>(vf4));
        const float length = vu0::sqrt(vu0::lane<vu0::x>(vf4));
        vu0::setQ(length);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        float f21 = length;
        const float dx = fl(sp, 0x20), dy = fl(sp, 0x24), dz = fl(sp, 0x28);
        const float yaw = Libc_Atan2fWrapper_C05484(dx, dz); // f23
        float squares = dx * dx;
        squares = squares + dz * dz;
        const float horizontal = sqrtf(fabsf(squares)); // sqrt.s (FPU_SQRT_S)
        const float pitchPart = Libc_Atan2fWrapper_C05484(dy, horizontal);
        const float quarter = ::ga2::floatFromBits(0x40200000u); // 2.5
        float f2 = f20 * quarter;
        float f3 = fl(out.addr, 0x1a0) * dt;
        float f1 = fl(out.addr, 0x198);
        const float pitch = pitchPart + f1; // f22
        f21 = f21 + f2;
        f1 = f1 + f3;
        field<float>(out, 0x198) = f1;
        float cosPitch = Libc_cosf(pitch);
        float f20b = f21 * cosPitch;
        const float sinYaw = Libc_sinf(yaw);
        f20b = f20b * sinYaw;
        f1 = fl(sp, 0) - f20b;
        field<float>(out, 0) = f1;
        float sinPitch = Libc_sinf(pitch);
        sinPitch = f21 * sinPitch;
        f1 = fl(sp, 4) - sinPitch;
        field<float>(out, 4) = f1;
        const float cosPitch2 = Libc_cosf(pitch);
        f21 = f21 * cosPitch2;
        const float cosYaw = Libc_cosf(yaw);
        f21 = f21 * cosYaw;
        f1 = fl(sp, 8) - f21;
        field<uint32_t>(out, 0xc) = 0u;
        field<float>(out, 8) = f1;
        ::ga2::store128(out.addr + 0x1c0u, ::ga2::load128(sp));
        sqc2(out.addr + 0x1b0u, vu0::reg(0));
        field<float>(out, 0x1b4) = ::ga2::floatFromBits(0x3f800000u);
    }
    ctx->f[22] = ::ga2::floatFromBits(::ga2::load<uint32_t>(sp + 0x58u));
}

GA2_END_DISC_NS
