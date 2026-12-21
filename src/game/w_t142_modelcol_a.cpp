// Wave t142, game: routines of the slg_sys_modelcol_to_rescache gap area (effect managers whose nodes sit on a free list and
// an active list; see w_t142_pool.h). No symbols: the names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "w_t142_pool.h"
#include "w_t35_vu.h"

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

    
    // The original's entry spills (sd of the callee-saved registers and ra, swc1 of f20 - f23) into its frame; the callees run
    // below it.
    void spill(uint32_t sp, uint32_t offset, unsigned reg) { ::ga2::store<uint64_t>(sp + offset, gpr(reg)); }
    void spillF(uint32_t sp, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint32_t>(sp + offset, bitsOfFloat(::ga2::g_env.ctx->f[reg]));
    }

    // vmr32 identity matrix at the frame, vf4 .. vf7 left as the listing leaves them; the node's rotation row 2 is then made by
    // Game_RandomRotationRow2_C02242(node + 0x10, identity, pi, 0) and scaled by two vmulx.xyz steps (the second reads the
    // result of the first): [node + 0x10] = row * first, [node + 0x20] = row * first * second.
    // The node's first words come from the manager (m + 0x1c, 0x20, 0x24) and +0xC is 1.0 (the f22 of the listing).
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    void makeRotatedRows(uint32_t sp, uint32_t m, uint32_t node, float first, float second)
    {
        t35vu::makeIdentity(sp);
        const uint32_t row = node + 0x10u;
        at<uint32_t>(node + 0x0u) = at<uint32_t>(m + 0x1Cu);
        at<uint32_t>(node + 0x4u) = at<uint32_t>(m + 0x20u);
        const uint32_t z = at<uint32_t>(m + 0x24u);
        at<uint32_t>(node + 0xCu) = bitsOfFloat(1.0f);
        at<uint32_t>(node + 0x8u) = z;
        Game_RandomRotationRow2_C02242(gptr<void>(row), gptr<void>(sp), floatFromBits(0x40490fdau), 0.0f); // f12 = pi
        vu::Vec vf4 = vu::lqc2(row);
        vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, first);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::sqc2(row, vf4);
        vf4 = vu::lqc2(row);
        vf5 = t35vu::mfc1Qmtc2(25u, second);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::sqc2(node + 0x20u, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
    }

    // C02972 and C02975 (identical code): the node a1 of the manager a0 is updated: its two direction vectors at +0x10 and +0x20
    // are cleared to vf0 when their xyz dot product is positive, the vtable entry at +0x18 of the node is called, the two fade
    // words +0x44 and +0x48 become 1 - [node + 0x40] / 5 and a node whose [+0x40] reaches 5 leaves the active list and joins the
    // free list (head at manager + 0x68).
    void updateNode(gptr<void> manager, gptr<void> node)
    {
        ::ga2::GuestFrame frame(0x20u);
        const uint32_t sp = frame.addr();
        spill(sp, 0x00u, 16u);
        spill(sp, 0x08u, 17u);
        spill(sp, 0x10u, 31u);
        const uint32_t n = node.addr;
        vu::Vec vf4 = vu::lqc2(n + 0x10u);
        const vu::Vec vf5 = vu::lqc2(n + 0x20u);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25u, vu::qmfc2(vf4)); // qmfc2.ni t9, vf4
        if (0.0f < vu::lane<vu::x>(vf4))
        {
            vu::sqc2(n + 0x10u, vu::reg(0));
            vu::sqc2(n + 0x20u, vu::reg(0));
        }
        const uint32_t vtable = at<uint32_t>(n + 0x78u) + 0x18u;
        const int32_t adjust = at<int16_t>(vtable);
        const uint32_t target = at<uint32_t>(vtable + 4u);
        ::ga2::call<void(gptr<void>)>(target, gptr<void>(n + static_cast<uint32_t>(adjust)));
        const float age = at<float>(n + 0x40u);
        const float fade = 1.0f - age / 5.0f;
        at<float>(n + 0x48u) = fade;
        at<float>(n + 0x44u) = fade;
        if (5.0f <= age)
        {
            const uint32_t head = manager.addr + 0x60u;
            const uint32_t next = at<uint32_t>(n + 0x74u);
            if (next != 0u)
            {
                const uint32_t prev = at<uint32_t>(n + 0x70u);
                if (prev == 0u)
                {
                    at<uint32_t>(head + 0xCu) = next;
                    at<uint32_t>(next + 0x70u) = 0u;
                }
                else
                {
                    at<uint32_t>(next + 0x70u) = prev;
                    at<uint32_t>(prev + 0x74u) = at<uint32_t>(n + 0x74u);
                }
            }
            else
            {
                const uint32_t prev = at<uint32_t>(n + 0x70u);
                if (prev == 0u)
                    at<uint32_t>(head + 0xCu) = 0u;
                else
                    at<uint32_t>(prev + 0x74u) = 0u;
            }
            at<uint32_t>(n + 0x74u) = at<uint32_t>(head + 8u);
            at<uint32_t>(head + 8u) = n;
        }
    }

    // C02979 and C02982: state word [m + 0x18] (m = manager + 0x60): state 1 spawns `count` rotated-row nodes once ([m + 0x2c]
    // marks that), state 2 queues the tree of the manager (Common_QueueTreeOfWord30_C00090(a0)). The two differ in the count, the
    // two scale floats and the way state 1 ends (`finish`).
    template <int Count, uint32_t FirstBits, class Finish>
    void spawnRows(gptr<void> self, Finish finish)
    {
        ::ga2::GuestFrame frame(0x90u);
        const uint32_t sp = frame.addr();
        spill(sp, 0x48u, 17u);
        spill(sp, 0x40u, 16u);
        spill(sp, 0x50u, 18u);
        spill(sp, 0x58u, 19u);
        spill(sp, 0x60u, 20u);
        spill(sp, 0x68u, 31u);
        spillF(sp, 0x80u, 22u);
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
            finish(m);
            return;
        }
        int32_t counter = Count;
        do
        {
            const uint32_t node = t142::popAndConstruct(m);
            if (node != 0u)
                makeRotatedRows(sp, m, node, floatFromBits(FirstBits), -1.0f);
            counter -= 1;
        } while (counter >= 0);
        at<int32_t>(m + 0x2Cu) = 1;
    }
#endif
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x1c3520, eigou-1 0x1caac0, eigou-2 0x1c40b8; cluster C02972
// descriptive name: see updateNode (the same code as C02975).
void Game_UpdateModelColNode_C02972(gptr<void> manager, gptr<void> node) { updateNode(manager, node); }

// orig mugen-1 0x1c3908, eigou-1 0x1caea8, eigou-2 0x1c44a0; cluster C02975
// descriptive name: see updateNode (the same code as C02972).
void Game_UpdateModelColNode_C02975(gptr<void> manager, gptr<void> node) { updateNode(manager, node); }

// orig mugen-1 0x1c4838, eigou-1 0x1cbdd8, eigou-2 0x1c53d0; cluster C02982
// descriptive name: state 1 spawns twelve rotated-row nodes (scale 300.0, then -1.0); once spawned it waits until the active
// list of the manager is empty ([m + 0xC] == 0) and then goes to state 2.
void Game_SpawnModelColRows_C02982(gptr<void> self)
{
    spawnRows<0xB, 0x43960000u>(self, [](uint32_t m) {
        if (at<uint32_t>(m + 0xCu) == 0u)
            at<int32_t>(m + 0x18u) = 2;
    });
}

// orig mugen-1 0x1c41d8, eigou-1 0x1cb778, eigou-2 0x1c4d70; cluster C02979
// descriptive name: as C02982 with 32 nodes (scale 600.0, then -1.0); once spawned it goes to state 2 when 8.0 < [m + 0x10].
void Game_SpawnModelColRows_C02979(gptr<void> self)
{
    spawnRows<0x1F, 0x44160000u>(self, [](uint32_t m) {
        if (8.0f < at<float>(m + 0x10u))
            at<int32_t>(m + 0x18u) = 2;
    });
}
#endif

// orig zettai 0x1bfc38, mugen-1 0x1c3a18, mugen-2 0x1c16d8, eigou-1 0x1cafb8, eigou-2 0x1c45b0; cluster C02976
// descriptive name: state 1 of the manager (m = a0 + 0x60): while [m + 0x10] <= 2.0 and [m + 0x14] >= 0.05 a node is taken from
// the free list (popAndConstruct) and given a position from m + 0x1c .. 0x24 and random velocities (three Common_RandomNext31
// draws, each ((float)r / 2147483520.0 - 0.5) * 10.0 * 200.0 style), and [m + 0x14] is reduced by 0.05; above 2.0 the state
// becomes 2 once [m + 0x10] > 2.5. State 2 queues the tree of the manager.
void Game_SpawnModelColNode_C02976(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    spill(sp, 0x00u, 16u);
    spill(sp, 0x08u, 17u);
    spill(sp, 0x10u, 31u);
    spillF(sp, 0x30u, 23u);
    spillF(sp, 0x28u, 22u);
    spillF(sp, 0x20u, 21u);
    spillF(sp, 0x18u, 20u);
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
    if (!(x <= floatFromBits(0x40000000u))) // 2.0
    {
        if (x <= floatFromBits(0x40200000u)) // 2.5
            return;
        at<int32_t>(m + 0x18u) = 2;
        return;
    }
    if (!(floatFromBits(0x3D4CCCCCu) <= at<float>(m + 0x14u))) // 0.05
        return;
    const uint32_t node = t142::popAndConstruct(m);
    if (node != 0u)
    {
        const float f20 = floatFromBits(0x4EFFFFFFu), f23 = floatFromBits(0x3F000000u), f22 = floatFromBits(0x41200000u),
                    f21 = floatFromBits(0x43480000u);
        at<uint32_t>(node + 0x0u) = at<uint32_t>(m + 0x1Cu);
        at<uint32_t>(node + 0x4u) = at<uint32_t>(m + 0x20u);
        const uint32_t z = at<uint32_t>(m + 0x24u);
        at<uint32_t>(node + 0x8u) = z; // the delay slot of the first jal
        float f0 = static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
        f0 = f0 / f20;
        f0 = f0 - f23;
        f0 = f0 * f22;
        f0 = f0 * f21;
        at<float>(node + 0x10u) = f0;
        f0 = static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
        f0 = f0 / f20;
        f0 = f0 - f23;
        f0 = f0 * f22;
        f0 = f0 * f21;
        at<float>(node + 0x14u) = f0;
        float f1 = static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
        float f2 = at<float>(node + 0x10u);
        f0 = at<float>(node + 0x14u);
        const float f3 = floatFromBits(0x40800000u); // 4.0
        f2 = -f2;
        f0 = -f0;
        f1 = f1 / f20;
        f2 = f2 * f3;
        f0 = f0 * f3;
        at<float>(node + 0x20u) = f2;
        at<float>(node + 0x24u) = f0;
        f1 = f1 - f23;
        f1 = f1 * f22;
        f1 = f1 * f21;
        f0 = -f1;
        at<float>(node + 0x18u) = f1;
        f0 = f0 * f3;
        at<float>(node + 0x28u) = f0;
    }
    at<float>(m + 0x14u) = at<float>(m + 0x14u) - floatFromBits(0x3D4CCCCCu);
}

GA2_END_DISC_NS
