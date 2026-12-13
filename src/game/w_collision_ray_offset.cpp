#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/vu0.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void buildRayDirection(R5900Context &ctx, uint32_t entry, uint32_t ray, uint32_t direction)
    {
        ctx.pc = entry + 0x64u;
        const vu::Vec end = vu::lqc2(ray + 0x10u);
        ctx.pc = entry + 0x68u;
        const vu::Vec start = vu::lqc2(ray);
        ctx.pc = entry + 0x70u;
        vu::sqc2(direction, vu::sub<vu::XYZW>(end, end, start));
        ctx.pc = entry + 0x74u;
        const vu::Vec delta = vu::lqc2(direction);
        const vu::Vec zero = vu::reg(0);
        vu::Vec lengths = vu::mul<vu::XYZ>(start, delta, delta);
        lengths = vu::add<vu::X>(lengths, lengths, vu::bc<vu::y>(lengths));
        lengths = vu::add<vu::X>(lengths, lengths, vu::bc<vu::z>(lengths));
        lengths = vu::addq<vu::X>(lengths, zero, vu::sqrt(vu::lane<vu::x>(lengths)));
        const float q = vu::div(vu::lane<vu::w>(zero), vu::lane<vu::x>(lengths));
        const vu::Vec unit = vu::mulq<vu::XYZ>(vu::sub<vu::XYZW>(vu::reg(6), zero, zero), delta, q);
        vu::set(4, delta);
        vu::set(5, lengths);
        vu::set(6, unit);
        vu::setQ(q);
        ctx.pc = entry + 0xa8u;
        vu::sqc2(direction, unit);
    }

    void setMatrixOffset(R5900Context &ctx, uint32_t entry, uint32_t self, uint32_t ray, uint32_t scratch)
    {
        const auto put = [&ctx](unsigned reg, uint32_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], signWord(value)); };
        ctx.f[0] = 1.0f;
        put(1, 0x3f800000u);
        ctx.pc = entry + 0xe8u;
        const uint32_t transform = load<uint32_t>(self + 0x34u);
        put(4, transform);
        store<uint32_t>(scratch, 0u);
        store<uint32_t>(scratch + 4u, 0u);
        store<uint32_t>(scratch + 0xcu, 0u);
        store<float>(scratch + 8u, ctx.f[0]);
        ctx.pc = entry + 0xfcu;
        const uint32_t matrix = load<uint32_t>(transform + 8u);
        put(3, matrix);

        ctx.pc = entry + 0x100u;
        const vu::Vec rowX = vu::lqc2(matrix);
        ctx.pc = entry + 0x104u;
        const vu::Vec rowY = vu::lqc2(matrix + 0x10u);
        ctx.pc = entry + 0x108u;
        const vu::Vec rowZ = vu::lqc2(matrix + 0x20u);
        ctx.pc = entry + 0x10cu;
        const vu::Vec rowW = vu::lqc2(matrix + 0x30u);
        ctx.pc = entry + 0x110u;
        const vu::Vec basis = vu::lqc2(scratch);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), rowX, vu::bc<vu::x>(basis));
        acc = vu::madda<vu::XYZW>(acc, rowY, vu::bc<vu::y>(basis));
        acc = vu::madda<vu::XYZW>(acc, rowZ, vu::bc<vu::z>(basis));
        const vu::Vec transformed = vu::madd<vu::XYZW>(vu::reg(9), acc, rowW, vu::bc<vu::w>(basis));
        vu::setAcc(acc);
        vu::set(6, rowZ);
        vu::set(7, rowW);
        vu::set(8, basis);
        vu::set(9, transformed);
        ctx.pc = entry + 0x124u;
        vu::sqc2(scratch, transformed);

        ctx.pc = entry + 0x128u;
        ctx.f[0] = load<float>(ray + 0x60u);
        put(25, vu::bits(ctx.f[0]));
        ctx.pc = entry + 0x130u;
        const vu::Vec offset = vu::lqc2(scratch);
        const vu::Vec scale = vu::qmtc2(ctx.r[25]);
        const vu::Vec scaled = vu::mul<vu::XYZ>(offset, offset, vu::bc<vu::x>(scale));
        vu::set(4, scaled);
        vu::set(5, scale);
        ctx.pc = entry + 0x13cu;
        vu::sqc2(scratch, scaled);

        ctx.f[3] = load<float>(scratch);
        ctx.f[2] = load<float>(self + 0xcu);
        ctx.f[1] = load<float>(scratch + 4u);
        ctx.f[0] = load<float>(scratch + 8u);
        ctx.f[3] += ctx.f[2];
        ctx.f[4] = load<float>(self + 0x10u);
        ctx.f[2] = load<float>(self + 0x14u);
        ctx.f[1] += ctx.f[4];
        ctx.f[0] += ctx.f[2];
        store<float>(self + 0x18u, ctx.f[3]);
        store<float>(self + 0x1cu, ctx.f[1]);
        store<float>(self + 0x20u, ctx.f[0]);
    }
}

// orig mugen-1 0x001d1728, eigou-1 0x001d8e88, eigou-2 0x001d22c0; cluster C03092
// Updates the hit position with a ray-sphere test, or uses the scaled matrix offset in game mode 5.
uint32_t Game_UpdateRaySphereOffset_C03092(gptr<void> self, gptr<void> collisionObject, gptr<const void> ray)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGameIndexOffset = 0x5fcu, kModeOffset = 0x4f0u, kRadiusScaleOffset = 0x964u;
#else
    constexpr uint32_t kGameIndexOffset = 0x554u, kModeOffset = 0x450u, kRadiusScaleOffset = 0x85cu;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_UpdateRaySphereOffset_C03092;
    const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto address = [&low](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const uint32_t frame = address(29) - 0x50u;
    const bool guestEntry = ctx->pc == entry;
    put(29, signWord(frame));
    store<uint64_t>(frame + 0x30u, low(16));
    put(16, guestEntry ? low(4) : signWord(self.addr));
    store<uint64_t>(frame + 0x38u, low(17));
    put(17, guestEntry ? low(6) : signWord(ray.addr));
    store<uint64_t>(frame + 0x40u, low(18));
    put(18, guestEntry ? low(5) : signWord(collisionObject.addr));
    store<uint64_t>(frame + 0x48u, low(31));

    ctx->pc = entry + 0x24u;
    const uint32_t game = load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    put(7, signWord(game));
    const uint32_t owner = load<uint32_t>(address(16) + 0x2cu);
    put(3, signWord(owner));
    const uint32_t gameIndex = load<uint32_t>(game + kGameIndexOffset);
    put(5, signWord(gameIndex));
    const uint32_t ownerIndex = load<uint32_t>(owner + 0x168u);
    put(2, signWord(ownerIndex));
    put(4, low(18));
    ctx->branch_pc = entry + 0x34u;
    ctx->in_delay_slot = false;

    bool useMatrixOffset = false;
    if (ownerIndex == gameIndex)
    {
        ctx->pc = entry + 0x3cu;
        useMatrixOffset = load<uint32_t>(game + kModeOffset) == 5u;
        put(2, signWord(frame + 0x20u));
        ctx->branch_pc = entry + 0x44u;
    }

    if (useMatrixOffset)
    {
        setMatrixOffset(*ctx, entry, address(16), address(17), frame + 0x20u);
    }
    else
    {
        // The first JAL's NOP delay slot leaves branch_pc at the preceding conditional branch.
        put(31, entry + 0x54u);
        ctx->pc = kAddr_Game_GetFloatByState16C;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const float radius = Game_GetFloatByState16C(gptr<void>(address(4)));

        ctx->pc = entry + 0x54u;
        ctx->f[1] = load<float>(address(18) + kRadiusScaleOffset);
        put(7, signWord(address(29) + 0x10u));
        put(2, signWord(address(17) + 0x10u));
        ctx->f[0] = radius * ctx->f[1];
        buildRayDirection(*ctx, entry, address(17), address(7));

        put(5, signWord(address(18) + 0x190u));
        ctx->f[12] = ctx->f[0];
        put(6, low(17));
        put(31, entry + 0xc0u);
        put(4, low(29));
        ctx->branch_pc = entry + 0xb8u;
        ctx->pc = kAddr_Common_RaySphereNearIntersection_C00070;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t hit = Common_RaySphereNearIntersection_C00070(ctx->f[12], gptr<void>(address(4)),
            gptr<const void>(address(5)), gptr<const void>(address(6)), gptr<void>(address(7)));
        ctx->pc = entry + 0xc4u;
        ctx->branch_pc = entry + 0xc0u;
        ctx->in_delay_slot = true;
        const uint32_t output = address(29);
        ctx->f[0] = load<float>(output);
        ctx->in_delay_slot = false;
        if (hit != 0u)
        {
            ctx->f[1] = load<float>(output + 4u);
            ctx->f[2] = load<float>(output + 8u);
            store<float>(address(16) + 0x18u, ctx->f[0]);
            store<float>(address(16) + 0x1cu, ctx->f[1]);
            ctx->pc = entry + 0xdcu;
            ctx->branch_pc = entry + 0xd8u;
            ctx->in_delay_slot = true;
            store<float>(address(16) + 0x20u, ctx->f[2]);
        }
    }

    ctx->pc = entry + 0x170u;
    ctx->in_delay_slot = false;
    store<uint32_t>(address(16) + 0x3cu, 0u);
    const uint32_t liveFrame = address(29);
    put(17, load<uint64_t>(liveFrame + 0x38u));
    put(16, load<uint64_t>(liveFrame + 0x30u));
    put(18, load<uint64_t>(liveFrame + 0x40u));
    const uint64_t savedRa = load<uint64_t>(liveFrame + 0x48u);
    put(31, savedRa);
    put(29, signWord(liveFrame + 0x50u));
    ctx->branch_pc = entry + 0x184u;
    ctx->pc = static_cast<uint32_t>(savedRa);
    return address(2);
}

GA2_END_DISC_NS
#endif

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS

// orig eigou-1 0x001e7c70; cluster C03180
// Updates the ray offset from the hit point, or applies the game-mode-5 matrix basis.
uint32_t Game_UpdateRaySphereOffset_C03180(gptr<void> self, gptr<void> collisionObject, gptr<const void> ray)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_UpdateRaySphereOffset_C03180;
    const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto address = [&low](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const uint32_t entrySp = address(29);
    const uint32_t frame = entrySp - 0x50u;
    const bool guestEntry = ctx->pc == entry;
    const auto setPc = [&ctx, entry](uint32_t offset) { ctx->pc = entry + offset; };

    setPc(0x00u);
    put(29, signWord(frame));
    setPc(0x08u);
    store<uint64_t>(frame + 0x30u, low(16));
    put(16, guestEntry ? low(4) : signWord(self.addr));
    setPc(0x10u);
    store<uint64_t>(frame + 0x38u, low(17));
    put(17, guestEntry ? low(6) : signWord(ray.addr));
    setPc(0x18u);
    store<uint64_t>(frame + 0x40u, low(18));
    put(18, guestEntry ? low(5) : signWord(collisionObject.addr));
    setPc(0x20u);
    store<uint64_t>(frame + 0x48u, low(31));

    setPc(0x24u);
    const uint32_t game = load<uint32_t>(kData_GameObjectPtr_C02874_2cca6c);
    put(7, signWord(game));
    setPc(0x28u);
    const uint32_t owner = load<uint32_t>(address(16) + 0x30u);
    put(3, signWord(owner));
    setPc(0x2cu);
    const uint32_t gameIndex = load<uint32_t>(game + 0x5fcu);
    put(5, signWord(gameIndex));
    setPc(0x30u);
    const uint32_t ownerIndex = load<uint32_t>(owner + 0x168u);
    put(2, signWord(ownerIndex));
    setPc(0x34u);
    put(4, low(18)); // bne delay slot: daddu a0,s2,zero
    ctx->branch_pc = entry + 0x34u;
    ctx->in_delay_slot = false;

    bool useMatrixOffset = false;
    if (ownerIndex == gameIndex)
    {
        setPc(0x3cu);
        const uint32_t mode = load<uint32_t>(game + 0x4f0u);
        put(2, signWord(mode ^ 5u));
        setPc(0x44u);
        put(2, signWord(frame + 0x20u)); // beqz delay slot: addiu v0,sp,0x20
        ctx->branch_pc = entry + 0x44u;
        useMatrixOffset = mode == 5u;
    }

    if (!useMatrixOffset)
    {
        // The JAL has a NOP delay slot, leaving branch_pc at the preceding conditional.
        put(31, entry + 0x54u);
        ctx->pc = kAddr_Game_GetFloatByState16C;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const float radius = Game_GetFloatByState16C(gptr<void>(address(4)));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x54u;
        ctx->f[1] = load<float>(address(18) + 0x964u); // loaded after the JAL returns
        put(7, signWord(address(29) + 0x10u));
        put(2, signWord(address(17) + 0x10u));
        ctx->f[0] = radius * ctx->f[1];
        buildRayDirection(*ctx, entry, address(17), address(7));

        put(5, signWord(address(18) + 0x190u));
        ctx->f[12] = ctx->f[0];
        put(6, low(17));
        put(31, entry + 0xc0u);
        put(4, low(29)); // JAL delay slot at +0xbc is daddu a0,sp,zero
        ctx->pc = kAddr_Common_RaySphereNearIntersection_C00070;
        ctx->branch_pc = entry + 0xb8u;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t hit = Common_RaySphereNearIntersection_C00070(ctx->f[12], gptr<void>(address(4)),
            gptr<const void>(address(5)), gptr<const void>(address(6)), gptr<void>(address(7)));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0xc4u;
        ctx->branch_pc = entry + 0xc0u;
        ctx->in_delay_slot = true;
        const uint32_t output = address(29);
        ctx->f[0] = load<float>(output); // beqz delay slot
        ctx->in_delay_slot = false;
        // A miss branches to the shared epilogue; the mode-5 matrix block below is not a miss fallback.
        if (hit != 0u)
        {
            ctx->f[1] = load<float>(output + 4u);
            ctx->f[2] = load<float>(output + 8u);
            store<float>(address(16) + 0x1cu, ctx->f[0]);
            store<float>(address(16) + 0x20u, ctx->f[1]);
            ctx->pc = entry + 0xdcu;
            ctx->branch_pc = entry + 0xd8u;
            ctx->in_delay_slot = true;
            store<float>(address(16) + 0x24u, ctx->f[2]); // unconditional branch delay slot
            ctx->in_delay_slot = false;
        }
    }
    else
    {
        // v0 names the stack vector. The object supplies the matrix directly in v1.
        put(1, signWord(0x3f800000u));
        ctx->f[0] = 1.0f;
        setPc(0xe8u);
        store<uint32_t>(frame + 0x20u, 0u);
        setPc(0xecu);
        store<uint32_t>(frame + 0x24u, 0u);
        setPc(0xf0u);
        store<uint32_t>(frame + 0x2cu, 0u);
        setPc(0xf4u);
        const uint32_t matrix = load<uint32_t>(address(16) + 0x34u);
        put(3, signWord(matrix));
        setPc(0xf8u);
        store<float>(frame + 0x28u, ctx->f[0]);
        setPc(0xfcu);
        const vu::Vec rowX = vu::lqc2(matrix);
        setPc(0x100u);
        const vu::Vec rowY = vu::lqc2(matrix + 0x10u);
        setPc(0x104u);
        const vu::Vec rowZ = vu::lqc2(matrix + 0x20u);
        setPc(0x108u);
        const vu::Vec rowW = vu::lqc2(matrix + 0x30u);
        const uint32_t scratch = address(2);
        setPc(0x10cu);
        const vu::Vec basis = vu::lqc2(scratch);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), rowX, vu::bc<vu::x>(basis));
        acc = vu::madda<vu::XYZW>(acc, rowY, vu::bc<vu::y>(basis));
        acc = vu::madda<vu::XYZW>(acc, rowZ, vu::bc<vu::z>(basis));
        const vu::Vec transformed = vu::madd<vu::XYZW>(vu::reg(9), acc, rowW, vu::bc<vu::w>(basis));
        vu::setAcc(acc);
        vu::set(6, rowZ);
        vu::set(7, rowW);
        vu::set(8, basis);
        vu::set(9, transformed);
        setPc(0x120u);
        vu::sqc2(scratch, transformed);
        setPc(0x124u);
        ctx->f[0] = load<float>(address(17) + 0x60u);
        put(25, signWord(vu::bits(ctx->f[0])));
        setPc(0x12cu);
        const vu::Vec offset = vu::lqc2(scratch);
        const vu::Vec scale = vu::qmtc2(ctx->r[25]);
        const vu::Vec scaled = vu::mul<vu::XYZ>(offset, offset, vu::bc<vu::x>(scale));
        vu::set(4, scaled);
        vu::set(5, scale);
        setPc(0x138u);
        vu::sqc2(scratch, scaled);
        ctx->f[3] = load<float>(frame + 0x20u);
        ctx->f[2] = load<float>(address(16) + 0x10u);
        ctx->f[1] = load<float>(frame + 0x24u);
        ctx->f[0] = load<float>(frame + 0x28u);
        ctx->f[3] += ctx->f[2];
        ctx->f[4] = load<float>(address(16) + 0x14u);
        ctx->f[2] = load<float>(address(16) + 0x18u);
        ctx->f[1] += ctx->f[4];
        ctx->f[0] += ctx->f[2];
        store<float>(address(16) + 0x1cu, ctx->f[3]);
        store<float>(address(16) + 0x20u, ctx->f[1]);
        store<float>(address(16) + 0x24u, ctx->f[0]);
    }

    setPc(0x16cu);
    ctx->in_delay_slot = false;
    store<uint32_t>(address(16) + 0x40u, 0u);
    const uint32_t liveFrame = address(29);
    put(17, load<uint64_t>(liveFrame + 0x38u));
    put(16, load<uint64_t>(liveFrame + 0x30u));
    put(18, load<uint64_t>(liveFrame + 0x40u));
    const uint64_t savedRa = load<uint64_t>(liveFrame + 0x48u);
    put(31, savedRa);
    put(29, signWord(liveFrame + 0x50u));
    ctx->branch_pc = entry + 0x180u;
    ctx->pc = static_cast<uint32_t>(savedRa);
    return static_cast<uint32_t>(low(2));
}
GA2_END_DISC_NS
#endif
