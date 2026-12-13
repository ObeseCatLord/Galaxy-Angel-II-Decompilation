#include "ga2gen.h"

#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;

    vu::Vec sumXyz(vu::Vec value)
    {
        value = vu::add<vu::X>(value, value, vu::bc<vu::y>(value));
        return vu::add<vu::X>(value, value, vu::bc<vu::z>(value));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x001044e8, mugen-1 0x00104548, mugen-2 0x00104570, eigou-1 0x00104548, eigou-2 0x00104548; cluster C00070
// Normalizes the direction in place, then writes the near nonnegative ray-sphere intersection when one exists.
uint32_t Common_RaySphereNearIntersection_C00070(float radius, ::ga2::gptr<void> out, ::ga2::gptr<const void> center,
                                                ::ga2::gptr<const void> origin, ::ga2::gptr<void> direction)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Common_RaySphereNearIntersection_C00070;
    const uint32_t frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 0x10u;
    ::ga2::abi::setScalarReg(ctx->r[29], signWord(frame));

    const vu::Vec vf0 = vu::reg(0);
    ctx->pc = entry + 4u;
    vu::Vec vf4 = vu::lqc2(direction.addr);
    vu::Vec vf5 = sumXyz(vu::mul<vu::XYZ>(vu::reg(5), vf4, vf4));
    const float length = vu::sqrt(vu::lane<vu::x>(vf5));
    vf5 = vu::addq<vu::X>(vf5, vf0, length);
    const float q = vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5));
    vu::setQ(q);
    const vu::Vec vf6 = vu::mulq<vu::XYZ>(vu::sub<vu::XYZW>(vu::reg(6), vf0, vf0), vf4, q);
    vu::set(6, vf6);

    ctx->pc = entry + 0x38u;
    vu::sqc2(direction.addr, vf6);
    ctx->pc = entry + 0x3cu;
    vf4 = vu::lqc2(origin.addr);
    ctx->pc = entry + 0x40u;
    vf5 = vu::lqc2(center.addr);
    vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
    ctx->pc = entry + 0x48u;
    vu::sqc2(frame, vf4);
    ctx->pc = entry + 0x4cu;
    vf4 = vu::lqc2(frame);
    ctx->pc = entry + 0x50u;
    vf5 = vu::lqc2(direction.addr);
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    ctx->f[2] = vu::lane<vu::x>(vf4);

    ctx->pc = entry + 0x68u;
    vf4 = vu::lqc2(frame);
    ctx->pc = entry + 0x6cu;
    vf5 = vu::lqc2(frame);
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    ctx->f[1] = vu::lane<vu::x>(vf4);
    ctx->f[3] = 0.0f;

    ctx->f[0] = ctx->f[2] * ctx->f[2];
    ctx->f[12] = radius * radius;
    ctx->f[0] = ctx->f[0] - ctx->f[1];
    ctx->f[0] = ctx->f[0] + ctx->f[12];
    constexpr uint32_t condition = 0x800000u;
    const bool misses = ctx->f[0] < ctx->f[3];
    ctx->fcr31 = (ctx->fcr31 & ~condition) | (misses ? condition : 0u);
    ctx->branch_pc = entry + 0x9cu;
    ctx->in_delay_slot = false;
    uint32_t result = 0;
    if (!misses)
    {
        ctx->f[1] = vu::sqrt(ctx->f[0]);
        ctx->f[0] = -ctx->f[2];
        ctx->f[0] = ctx->f[0] - ctx->f[1];
        const bool behind = ctx->f[0] < ctx->f[3];
        ctx->fcr31 = (ctx->fcr31 & ~condition) | (behind ? condition : 0u);
        ctx->branch_pc = entry + 0xb4u;
        if (!behind)
        {
            ::ga2::abi::setScalarReg(ctx->r[25], signWord(vu::bits(ctx->f[0])));
            ctx->pc = entry + 0xc0u;
            vf4 = vu::lqc2(direction.addr);
            vf5 = vu::qmtc2(ctx->r[25]);
            vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
            ctx->pc = entry + 0xccu;
            vu::sqc2(out.addr, vf4);
            ctx->pc = entry + 0xd0u;
            vf4 = vu::lqc2(out.addr);
            ctx->pc = entry + 0xd4u;
            vf5 = vu::lqc2(origin.addr);
            vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
            ctx->pc = entry + 0xdcu;
            vu::sqc2(out.addr, vf4);
            result = 1u;
        }
    }

    vu::set(4, vf4);
    vu::set(5, vf5);
    ::ga2::abi::setScalarReg(ctx->r[2], result);
    ::ga2::abi::setScalarReg(ctx->r[29], signWord(frame + 0x10u));
    ctx->branch_pc = entry + 0xe4u;
    ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    return result;
}

GA2_END_DISC_NS
