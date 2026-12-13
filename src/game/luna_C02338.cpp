#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu = ::ga2::vu0;
    using vu::Vec;
    using vu::XYZW;

    // The four vmulax/vmadd* instructions used for each 4x4 transform.
    Vec applyMatrix(gptr<float> out, gptr<float> matrix, gptr<float> in)
    {
        const Vec vf4 = vu::lqc2(matrix.addr + 0x00u);
        const Vec vf5 = vu::lqc2(matrix.addr + 0x10u);
        const Vec vf6 = vu::lqc2(matrix.addr + 0x20u);
        const Vec vf7 = vu::lqc2(matrix.addr + 0x30u);
        const Vec vf8 = vu::lqc2(in.addr);
        Vec acc = vu::acc();
        acc = vu::mula<XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
        acc = vu::madda<XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
        acc = vu::madda<XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
        const Vec vf9 = vu::madd<XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
        vu::sqc2(out.addr, vf9);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        return vf9;
    }

    Vec sumXYZ(Vec products)
    {
        products = vu::add<vu::X>(products, products, vu::bc<vu::y>(products));
        return vu::add<vu::X>(products, products, vu::bc<vu::z>(products));
    }

    float dot3(Vec a, Vec b)
    {
        vu::set(5, b);
        vu::set(4, sumXYZ(vu::mul<vu::XYZ>(a, a, b)));
        ::ga2::g_env.ctx->r[25] = _mm_castps_si128(vu::reg(4));
        return vu::lane<vu::x>(vu::reg(4));
    }

    Vec normalize(Vec value, uint32_t scratch)
    {
        vu::set(4, value);
        Vec squares = sumXYZ(vu::mul<vu::XYZ>(vu::reg(5), value, value));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(squares)));
        squares = vu::addq<vu::X>(squares, vu::reg(0), vu::q());
        vu::set(5, squares);
        vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(squares)));
        const Vec zero = vu::sub<XYZW>(vu::reg(6), vu::reg(0), vu::reg(0));
        vu::set(6, vu::mulq<vu::XYZ>(zero, value, vu::q()));
        vu::sqc2(scratch, vu::reg(6));
        return vu::reg(6);
    }

    Vec difference(Vec a, Vec b, uint32_t scratch)
    {
        vu::set(5, b);
        vu::set(4, vu::sub<vu::XYZ>(a, a, b));
        vu::sqc2(scratch, vu::reg(4));
        return vu::lqc2(scratch);
    }

    uint32_t orientAxis(::ga2::GuestFrame &frame, gptr<float> camera, gptr<float> point)
    {
        const auto tmp = frame.ptr<float>();
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t axis = frame.addr() + 0x10u;
        Vec direction = normalize(vu::lqc2(camera.addr - 0x30u), axis);
        const Vec offset = difference(vu::lqc2(point.addr), vu::lqc2(camera.addr), tmp.addr);
        ctx->f[1] = dot3(direction, normalize(offset, tmp.addr));
        ctx->f[0] = 0.0f;
        if (ctx->f[1] < 0.0f)
        {
            ctx->f[0] = -1.0f;
            vu::set(5, vu::qmtc2AfterMfc1(-1.0f, 25));
            direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<vu::x>(vu::reg(5)));
            vu::set(4, direction);
            vu::sqc2(axis, direction);
        }
        return axis;
    }

    Vec transformItem(gptr<void> item, gptr<float> out)
    {
        return applyMatrix(out, gptr<float>(field<uint32_t>(item, 8) + 0x90u), gptr<float>(item.addr + 0xd0u));
    }
}

// orig zettai 0x18fc18, mugen-1 0x19d250, mugen-2 0x1916b8, eigou-1 0x1a26f0, eigou-2 0x19ddd8; cluster 2338
// Filter existing entries by distance, then scan candidates backwards and fill open slots within the projected bounds.
void Game_FilterProjectedItems_C02338(float radius, gptr<void> self, gptr<uint32_t> items,
                                      int32_t count, gptr<float> bounds, gptr<float> point)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_FilterProjectedItems_C02338;
    ::ga2::GuestFrame frame(0xc0);
    const uint32_t sp = frame.addr();
    const auto reg = [ctx](unsigned i) { return uint64_t(_mm_cvtsi128_si64(ctx->r[i])); };
    const auto set = [ctx](unsigned i, uint32_t value) {
        ::ga2::abi::setScalarReg(ctx->r[i], uint64_t(int64_t(int32_t(value))));
    };
    const auto condition = [ctx](bool value) {
        ctx->fcr31 = (ctx->fcr31 & ~0x800000u) | (value ? 0x800000u : 0u);
        return value;
    };
    const auto edge = [&](uint32_t target, uint32_t branch, uint32_t cycles) {
        ctx->pc = entry + target;
        ctx->branch_pc = entry + branch;
        ctx->in_delay_slot = false;
        if (::ga2::g_env.runtime) ::ga2::abi::spin(cycles);
    };
    constexpr unsigned savedRegs[] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 31};
    for (unsigned i = 0; i < 10; ++i)
        ::ga2::store<uint64_t>(sp + 0x60u + i * 8u, reg(savedRegs[i]));
    ::ga2::store<float>(sp + 0xb0u, ctx->f[20]);
    ::ga2::store<float>(sp + 0xb8u, ctx->f[21]);

    // The common epilogue at entry+0x518 restores these saves, then JR's delay-slot
    // ADDIU SP,SP,0xc0. Preserve the original RA before restoring it into the context.
    const auto finish = [&]() {
        const uint32_t returnPc = uint32_t(::ga2::load<uint64_t>(sp + 0xa8u));
        for (unsigned i = 0; i < 10; ++i)
            ::ga2::abi::setScalarReg(ctx->r[savedRegs[i]], ::ga2::load<uint64_t>(sp + 0x60u + i * 8u));
        ctx->f[20] = ::ga2::load<float>(sp + 0xb0u);
        ctx->f[21] = ::ga2::load<float>(sp + 0xb8u);
        ctx->branch_pc = entry + 0x518u;
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
        set(29, sp + 0xc0u);
    };

    set(18, items.addr);
    set(19, uint32_t(count));
    set(22, bounds.addr);
    set(23, 0);
    set(30, self.addr);
    const auto origin = [&] {
        const gptr<void> owner(field<uint32_t>(self, 0x14));
        set(3, owner.addr);
        return field<uint32_t>(owner, 8) + 0xc0u;
    };
    const auto camera = gptr<float>(origin());
    set(2, camera.addr - 0x30u);
    const auto tmp = frame.ptr<float>();
    ctx->f[3] = point[2];
    tmp[0] = camera[0] - point[0];
    ctx->f[0] = camera[1] - point[1];
    tmp[1] = ctx->f[0];
    ctx->f[1] = camera[2] - ctx->f[3];
    tmp[2] = ctx->f[1];
    const Vec delta = vu::lqc2(tmp.addr);
    ctx->f[2] = dot3(delta, delta);
    ctx->f[12] = radius * radius;
    if (condition(ctx->f[12] < ctx->f[2]))
    {
        set(3, 0);
        for (int32_t i = 0; i < count; ++i)
        {
            set(3, uint32_t(i) + 1u);
            items[i] = 0;
            set(2, i + 1 < count);
            set(5, items.addr + (uint32_t(i) + 1u) * 4u);
            if (i + 1 < count) edge(0xb8u, 0xccu, 32u);
        }
        return finish();
    }
    set(2, camera.addr);
    const uint32_t axis = orientAxis(frame, camera, point);
    set(21, axis);
    if (condition(ctx->f[1] < 0.f))
    {
        set(1, 0xbf800000u);
        set(25, 0xbf800000u);
    }
    if (count > 0)
    {
        set(6, sp + 0x20u);
        set(7, sp);
        set(4, items.addr);
        set(5, uint32_t(count));
        for (;;)
        {
            const uint32_t slotAddress = uint32_t(reg(4));
            const uint32_t itemAddress = ::ga2::load<uint32_t>(slotAddress);
            set(3, itemAddress); // lw v1,0(a0)

            if (itemAddress != 0u) // BEQL v1,zero at +0x1e4
            {
                const int32_t life = field<int32_t>(gptr<void>(itemAddress), 0x8cu);
                set(2, uint32_t(life)); // signed lw v0,0x8c(v1)
                if (life <= 0) // BLEZL at +0x1f0; delay slot clears items[a0]
                {
                    ::ga2::store<uint32_t>(slotAddress, 0u);
                }
                else
                {
                    const gptr<void> item(itemAddress);
                    const uint32_t model = field<uint32_t>(item, 8);
                    set(2, model + 0x90u);
                    set(3, itemAddress + 0xd0u);
                    const Vec world = transformItem(item, frame.ptr<float>(0x20));
                    const Vec diff = difference(world, vu::lqc2(point.addr), frame.ptr<float>().addr);
                    ctx->f[0] = dot3(diff, diff);

                    if (condition(ctx->f[0] <= ctx->f[2])) // C.LE.S at +0x258
                    {
                        set(23, uint32_t(reg(23)) + 1u); // s7 retained++
                    }
                    else
                    {
                        ::ga2::store<uint32_t>(slotAddress, 0u); // SW zero,0(a0)
                    }
                }
            }

            // Null takes the BEQL and decrements in its delay slot; non-null
            // reaches ADDIU a1,-1 at +0x268. Each path decrements exactly once.
            set(5, uint32_t(reg(5)) - 1u);
            set(4, slotAddress + 4u); // BNEZ delay slot at +0x270
            if (reg(5) == 0u)
                break;

            // Generated BNEZ backedge reaches +0x1e0 after its pointer-advance
            // delay slot. Preserve that resumable PC/branch pair at checkpoints.
            edge(0x1e0u, 0x26cu, 32u);
        }
    }

    set(20, self.addr + 4u);
    if (reg(23) == reg(19)) return finish();
    set(1, 0x45000000u);
    ctx->f[21] = 2048.f;
    set(17, field<uint32_t>(self, 0xc) - 4u);
    set(7, sp + 0x40u);
    for (;;)
    {
        const uint32_t cursor = uint32_t(reg(17));
        const gptr<void> item(::ga2::load<uint32_t>(cursor));
        set(4, item.addr);
        if (field<int32_t>(item, 0x8c) > 0)
        {
            set(5, 0);
            set(6, 0);
            for (int32_t i = 0; i < count; ++i)
            {
                set(2, items[i]);
                if (items[i] == item.addr)
                {
                    set(6, 1);
                    break;
                }
                set(5, uint32_t(i) + 1u);
                edge(0x2b8u, 0x2d4u, 32u);
                set(3, i + 1 < count);
            }
            if (reg(6))
            {
                set(2, field<uint32_t>(self, 8));
                set(17, cursor - 4u);
                if (cursor == uint32_t(reg(2))) break;
                set(4, ::ga2::load<uint32_t>(cursor - 4u));
                edge(0x294u, 0x2f4u, 32u);
                continue;
            }
            set(4, item.addr + 0xd0u);
            set(16, sp + 0x30u);
            const auto transformed = frame.ptr<float>(0x30);
            const Vec world = transformItem(item, transformed);
            const uint32_t cameraPosition = origin();
            const Vec diff = difference(world, vu::lqc2(cameraPosition), sp);
            ctx->f[1] = dot3(vu::lqc2(axis), normalize(diff, sp));
            ctx->f[20] = 0.f;
            if (!condition(0.f <= ctx->f[1]))
            {
                set(2, field<uint32_t>(self, 8));
                if (cursor != uint32_t(reg(2)))
                {
                    set(17, cursor - 4u);
                    edge(0x290u, 0x3b8u, 32u);
                    continue;
                }
            }
            const gptr<void> game(::ga2::at<uint32_t>(kData_GamePtr_2cca6c));
            set(2, (kData_GamePtr_2cca6c + 0x8000u) & 0xffff0000u);
            ::ga2::store128(sp + 0x50u, ctx->r[7]);
            set(31, entry + 0x3d0u);
            set(4, game.addr);
            ctx->branch_pc = entry + 0x3c8u;
            ctx->pc = kAddr_Game_FieldAddr4C0;
            if (::ga2::g_env.runtime) ::ga2::abi::spin(8u);
            const auto projection = Game_FieldAddr4C0(gptr<void>(uint32_t(reg(4)))).cast<float>();
            set(2, projection.addr);
            ctx->r[7] = ::ga2::load128(sp + 0x50u);
            const auto screen = frame.ptr<float>(0x40);
            applyMatrix(screen, projection, transformed);
            ctx->f[5] = screen[3];
            ctx->f[0] = screen[0];
            if (!condition(ctx->f[5] == 0.f))
            {
                ctx->f[0] = ::ga2::fdivS(screen[0], screen[3]) - ctx->f[21];
                ctx->f[3] = bounds[0];
                set(1, 0x43700000u);
                ctx->f[4] = 240.f;
                ctx->f[2] = ctx->f[0] + 320.f;
                ctx->f[1] = (::ga2::fdivS(screen[1], screen[3]) - ctx->f[21]) + ctx->f[4];
                const float x = ctx->f[2], y = ctx->f[1];
                if (condition(ctx->f[3] <= x) && condition(x <= (ctx->f[0] = bounds[2])) &&
                    condition((ctx->f[0] = bounds[1]) <= y) && condition(y <= (ctx->f[0] = bounds[3])))
                {
                    uint32_t slot = 0;
                    set(5, 0);
                    while (items[slot])
                    {
                        set(5, ++slot);
                        if (slot > 1u) edge(0x498u, 0x4acu, 32u);
                        set(4, slot * 4u);
                        set(2, items.addr + slot * 4u);
                        set(3, items[slot]);
                    }
                    set(2, ::ga2::load<uint32_t>(cursor));
                    set(23, uint32_t(reg(23)) + 1u);
                    set(3, items.addr + slot * 4u);
                    set(4, int32_t(reg(23)) < count);
                    items[slot] = uint32_t(reg(2));
                    if (!reg(4)) break;
                }
            }
        }
        set(2, field<uint32_t>(self, 8));
        set(17, cursor - 4u);
        if (cursor == uint32_t(reg(2))) break;
        edge(0x290u, 0x4e0u, 32u);
    }
    finish();
}

// orig zettai 0x18f878, mugen-1 0x19ceb0, mugen-2 0x191318, eigou-1 0x1a2350, eigou-2 0x19da38; cluster 2337
// Return the projected screen pairs and matching world vectors for visible candidates, in reverse list order.
int32_t Game_CollectProjectedItems_C02337(float radius, gptr<void> scene, gptr<float> screenOut,
                                         gptr<float> vectorOut, int32_t cap, gptr<float> clip, gptr<float> point)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_CollectProjectedItems_C02337;
    ::ga2::GuestFrame frame(0xc0);
    const uint32_t sp = frame.addr();
    const auto reg = [ctx](unsigned i) { return uint64_t(_mm_cvtsi128_si64(ctx->r[i])); };
    const auto set = [ctx](unsigned i, uint32_t value) {
        ::ga2::abi::setScalarReg(ctx->r[i], uint64_t(int64_t(int32_t(value))));
    };
    const auto condition = [ctx](bool value) {
        ctx->fcr31 = (ctx->fcr31 & ~0x800000u) | (value ? 0x800000u : 0u);
        return value;
    };
    // The caller can still observe the spill area after SP is restored.
    constexpr unsigned saved[] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 31};
    for (unsigned i = 0; i < 10; ++i)
        ::ga2::store<uint64_t>(sp + 0x60u + i * 8u, reg(saved[i]));
    ::ga2::store<float>(sp + 0xb0u, ctx->f[20]);
    ::ga2::store<float>(sp + 0xb8u, ctx->f[21]);
    ::ga2::store<int32_t>(sp + 0x40u, cap);
    set(21, point.addr);
    set(22, clip.addr);
    set(23, 0);
    const auto finish = [&]() {
        const int32_t count = int32_t(reg(23));
        for (unsigned i = 0; i < 10; ++i)
            ::ga2::abi::setScalarReg(ctx->r[saved[i]], ::ga2::load<uint64_t>(sp + 0x60u + i * 8u));
        ctx->f[20] = ::ga2::load<float>(sp + 0xb0u);
        ctx->f[21] = ::ga2::load<float>(sp + 0xb8u);
        ctx->branch_pc = entry + 0x394u;
        ctx->in_delay_slot = false;
        ctx->pc = uint32_t(reg(31));
        set(2, count);
        return count;
    };
    const auto tmp = frame.ptr<float>();
    const gptr<void> owner(field<uint32_t>(scene, 0x14));
    const gptr<float> camera(field<uint32_t>(owner, 8) + 0xc0u);
    set(3, camera.addr - 0x30u);
    ctx->f[2] = point[1];
    ctx->f[3] = point[2];
    tmp[0] = camera[0] - point[0];
    tmp[1] = camera[1] - ctx->f[2];
    ctx->f[1] = camera[2] - ctx->f[3];
    tmp[2] = ctx->f[1];
    const Vec delta = vu::lqc2(tmp.addr);
    ctx->f[0] = dot3(delta, delta);
    ctx->f[12] = radius * radius;
    if (condition(ctx->f[12] < ctx->f[0]))
        return finish();

    const uint32_t axis = orientAxis(frame, camera, point);
    condition(ctx->f[1] < 0.0f);
    const auto world = frame.ptr<float>(0x20);
    const auto screen = frame.ptr<float>(0x30);
    set(20, axis);
    set(30, scene.addr + 4u);
    set(1, 0x45000000u);
    ctx->f[21] = 2048.f;
    set(18, screenOut.addr);
    set(19, vectorOut.addr);
    set(5, screen.addr);
    set(17, field<uint32_t>(scene, 0xc) - 4u);
    for (;;)
    {
        const uint32_t cursor = uint32_t(reg(17));
        const gptr<void> item(::ga2::load<uint32_t>(cursor));
        set(3, item.addr);
        set(4, item.addr + 0xd0u);
        if (field<int32_t>(item, 0x8c) > 0)
        {
            set(16, world.addr);
            const Vec position = transformItem(item, world);
            const Vec diff = difference(vu::lqc2(point.addr), position, tmp.addr);
            ctx->f[1] = dot3(vu::lqc2(axis), normalize(diff, tmp.addr));
            ctx->f[20] = 0.f;
            if (condition(0.f <= ctx->f[1]))
            {
                const gptr<void> game(::ga2::at<uint32_t>(kData_GamePtr_2cca6c));
                ::ga2::store128(sp + 0x50u, ctx->r[5]);
                set(2, (kData_GamePtr_2cca6c + 0x8000u) & 0xffff0000u);
                set(4, game.addr);
                set(31, entry + 0x278u);
                ctx->branch_pc = entry + 0x270u;
                ctx->pc = kAddr_Game_FieldAddr4C0;
                if (::ga2::g_env.runtime) ::ga2::abi::spin(8u);
                const auto projection = Game_FieldAddr4C0(gptr<void>(uint32_t(reg(4)))).cast<float>();
                set(2, projection.addr);
                ctx->r[5] = ::ga2::load128(sp + 0x50u);
                applyMatrix(screen, projection, world);
                ctx->f[3] = screen[3];
                ctx->f[4] = 320.f;
                set(1, 0x43700000u);
                ctx->f[5] = 240.f;
                ctx->f[0] = screen[0];
                if (!condition(screen[3] == 0.f))
                {
                    ctx->f[0] = ::ga2::fdivS(screen[0], screen[3]) - 2048.f;
                    ctx->f[2] = clip[0];
                    ctx->f[3] = ctx->f[0] + 320.f;
                    ctx->f[1] = (::ga2::fdivS(screen[1], screen[3]) - 2048.f) + 240.f;
                    const float x = ctx->f[3], y = ctx->f[1];
                    if (condition(ctx->f[2] <= x) && condition(x <= (ctx->f[0] = clip[2])) &&
                        condition((ctx->f[0] = clip[1]) <= y) && condition(y <= (ctx->f[0] = clip[3])))
                    {
                        ::ga2::store<float>(uint32_t(reg(18)), x);
                        ::ga2::store<float>(uint32_t(reg(18)) + 4u, y);
                        ctx->r[25] = ::ga2::load128(world.addr);
                        ::ga2::store128(uint32_t(reg(19)), ctx->r[25]);
                        set(3, ::ga2::load<uint32_t>(sp + 0x40u));
                        set(23, uint32_t(reg(23)) + 1u);
                        set(19, uint32_t(reg(19)) + 16u);
                        set(18, uint32_t(reg(18)) + 8u);
                        if (int32_t(reg(23)) >= int32_t(reg(3)))
                            break;
                    }
                }
            }
        }
        set(2, field<uint32_t>(scene, 8));
        set(17, cursor - 4u);
        if (cursor == uint32_t(reg(2)))
            break;
        ctx->branch_pc = entry + 0x358u;
        ctx->pc = entry + 0x1b0u;
        if (::ga2::g_env.runtime) ::ga2::abi::spin(32u);
    }
    return finish();
}
GA2_END_DISC_NS
