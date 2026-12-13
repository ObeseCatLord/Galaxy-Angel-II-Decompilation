// Game projection helper used by the point and object-point wrappers.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if defined(GA2D_C02356_STOCK_PROOF)
void ga2dC02356ProofNote(uint32_t target);
#endif
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::XYZW;
    using vu0::bc;

    inline void setS32(unsigned reg, uint32_t value)
    {
        const __m128i old = ::ga2::gpr128(reg);
        const __m128i low = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(value)));
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(low, _mm_unpackhi_epi64(old, old)));
    }

    inline Vec transform(Vec vf4, Vec vf5, Vec vf6, Vec vf7, Vec vf8, Vec vf9)
    {
        Vec acc = vu0::acc();
        acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
        acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
        acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
        vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
        vu0::setAcc(acc);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        return vf9;
    }
}

// orig zettai 0x00190680, mugen-1 0x0019dd60, mugen-2 0x00192120, eigou-1 0x001a3200, eigou-2 0x0019e8e8; cluster C02356
// Transforms the table entry's vector by its matrix, writes that point, then transforms it by the game projection matrix
// and writes the screen coordinates when W is non-zero. The original's VU0 and FPU state changes are retained.
gptr<void> Game_ProjectObjectPoint(uint64_t, gptr<void> screenOut, gptr<void> pointOut, gptr<void> table, uint32_t index)
{
#if defined(GA2D_C02356_STOCK_PROOF)
    ga2dC02356ProofNote(0xC02356u);
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entryPc = ctx->pc;
    const uint32_t entrySp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
    const uint32_t frame = entrySp - 0x40u;
    const uint64_t entryS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[16]));
    const uint64_t entryS1 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[17]));
    const uint64_t entryRa = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
    ::ga2::abi::setScalarReg(ctx->r[29], frame);
    ::ga2::store<uint64_t>(frame + 0x20u, entryS0);
    ::ga2::abi::setScalarReg(ctx->r[17], static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5])));
    ::ga2::store<uint64_t>(frame + 0x28u, entryS1);
    ::ga2::store<uint64_t>(frame + 0x30u, entryRa);
    const uint32_t entry = field<uint32_t>(table, (index << 2));
    const uint32_t matrix = field<uint32_t>(gptr<void>(entry), 8) + 0x90u;
    const Vec vf4 = vu0::lqc2(matrix + 0x00u);
    const Vec vf5 = vu0::lqc2(matrix + 0x10u);
    const Vec vf6 = vu0::lqc2(matrix + 0x20u);
    const Vec vf7 = vu0::lqc2(matrix + 0x30u);
    const Vec vf8 = vu0::lqc2(entry + 0xD0u);
    const Vec point = transform(vf4, vf5, vf6, vf7, vf8, vu0::reg(9));
    vu0::sqc2(frame, point); // guest local used again after the helper call
    vu0::sqc2(pointOut.addr, point);
    ::ga2::setGpr128(25, _mm_castps_si128(point)); // lq t9, sp+0 before the point store

    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    setS32(8, table.addr + (index << 2));
    setS32(3, entry + 0xD0u);
    setS32(4, game.addr);
    // Generated JAL C01738 at +0x64. Its dispatcher checkpoint is one 8-cycle
    // quantum; the matrix getter itself has no profiled body charge.
    ctx->branch_pc = entryPc + 0x64u;
    ::ga2::abi::setScalarReg(ctx->r[31], entryPc + 0x6cu);
    ::ga2::abi::setScalarReg(ctx->r[16], frame + 0x10u); // JAL delay slot: addiu s0,sp,0x10
    ctx->pc = kAddr_Game_FieldAddr4C0;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    const gptr<void> projection = Game_FieldAddr4C0(game);
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entryPc + 0x6cu;
    ctx->in_delay_slot = false;
    ::ga2::abi::setScalarReg(ctx->r[2], projection.addr);
    const Vec proj4 = vu0::lqc2(projection.addr + 0x00u);
    const Vec proj5 = vu0::lqc2(projection.addr + 0x10u);
    const Vec proj6 = vu0::lqc2(projection.addr + 0x20u);
    const Vec proj7 = vu0::lqc2(projection.addr + 0x30u);
    const Vec projected = transform(proj4, proj5, proj6, proj7, point, vu0::reg(9));
    const float x = vu0::lane<0>(projected);
    const float y = vu0::lane<1>(projected);
    const float w = vu0::lane<3>(projected);

    ctx->f[2] = w;
    ctx->f[0] = 0.0f;
    ctx->f[3] = 2048.0f;
    setS32(1, 0x45000000u); // LUI $at, 0x4500 before the W == 0 branch
    ctx->fcr31 = (w == 0.0f) ? (ctx->fcr31 | 0x00800000u) : (ctx->fcr31 & ~0x00800000u);
    if (w == 0.0f)
    {
        ctx->f[0] = y;
        ctx->branch_pc = entryPc + 0x100u;
        ::ga2::abi::setScalarReg(ctx->r[16], ::ga2::load<uint64_t>(frame + 0x20u));
        ::ga2::abi::setScalarReg(ctx->r[17], ::ga2::load<uint64_t>(frame + 0x28u));
        ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame + 0x30u));
        ::ga2::abi::setScalarReg(ctx->r[29], entrySp);
        return projection;
    }

    ctx->f[0] = y;
    ctx->f[1] = x;
    ctx->f[0] = ::ga2::fdivS(ctx->f[0], ctx->f[2]);
    ctx->f[1] = ::ga2::fdivS(ctx->f[1], ctx->f[2]);
    setS32(1, 0x43A00000u); // final LUI $at, 0x43a0 on the nonzero-W path
    ctx->f[2] = 320.0f;
    ctx->f[0] = ctx->f[0] - ctx->f[3];
    ctx->f[0] = ctx->f[0] + 240.0f;
    ctx->f[1] = ctx->f[1] - ctx->f[3];
    ::ga2::store<uint32_t>(screenOut.addr + 4u, ::ga2::bitsOfFloat(ctx->f[0]));
    ctx->f[1] = ctx->f[1] + ctx->f[2];
    ::ga2::store<uint32_t>(screenOut.addr, ::ga2::bitsOfFloat(ctx->f[1]));
    ctx->branch_pc = entryPc + 0x100u;
    ::ga2::abi::setScalarReg(ctx->r[16], ::ga2::load<uint64_t>(frame + 0x20u));
    ::ga2::abi::setScalarReg(ctx->r[17], ::ga2::load<uint64_t>(frame + 0x28u));
    ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame + 0x30u));
    ::ga2::abi::setScalarReg(ctx->r[29], entrySp);
    return projection;
}

GA2_END_DISC_NS
