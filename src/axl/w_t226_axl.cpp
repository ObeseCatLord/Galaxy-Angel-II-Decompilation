// Wave t226, axl: pose interpolation, texture state of a pass, two packet / display routines and the drawing of an object
// with its matrix. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu226 = ::ga2::vu0;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxAxl226(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // lqc2 / vsub / vmulx / vadd / sqc2 of one vector: from + (to - from) * t, the w lane of `from` kept.
    void lerpVector226(uint32_t out, uint32_t from, uint32_t to, float t)
    {
        const vu226::Vec start = vu226::lqc2(from);
        const vu226::Vec end = vu226::lqc2(to);
        const vu226::Vec factor = vu226::qmtc2AfterMfc1(t, 25); // mfc1 $t9, $f20; qmtc2.ni $t9, $vf6
        const vu226::Vec difference = vu226::sub<vu226::XYZ>(end, end, start);
        const vu226::Vec part = vu226::mul<vu226::XYZ>(difference, difference, vu226::bc<vu226::x>(factor));
        const vu226::Vec sum = vu226::add<vu226::XYZ>(start, start, part);
        vu226::set(4, sum);
        vu226::set(5, part);
        vu226::set(6, factor);
        vu226::sqc2(out, sum);
    }

    // Whether the texture's own state is applied: a format nibble (+0x5a, bits 1..3), or a raster (+0x24) whose first word
    // has a bit of 0x1c while the second raster (+0x28) is absent or has one too.
    bool hasState226(uint32_t texture)
    {
        if ((load<uint8_t>(texture + 0x5au) & 0xeu) != 0u)
            return true;
        if ((load<uint32_t>(load<uint32_t>(texture + 0x24u)) & 0x1cu) == 0u)
            return false;
        const uint32_t second = load<uint32_t>(texture + 0x28u);
        return second == 0u || (load<uint32_t>(second) & 0x1cu) != 0u;
    }

    int32_t setState226(uint32_t texture, int32_t context)
    {
        return AxlTexSetTextureStateRaw(gptr<void>(texture), context);
    }
}

// orig zettai 0x0023c698, mugen-1 0x00256118, mugen-2 0x0023e148, eigou-1 0x00262e18, eigou-2 0x00257188; cluster C04897
// Interpolates the node poses of two key sets (+0x14 arrays of 0x50 byte nodes; the count is the first one's +8): the
// vectors +0x10 and +0x30 linearly, their w lanes then set to 1, and the quaternion +0x40 by slerp. t is clamped to 0..1.
// Frame 0x50: s0..s4 +0..+0x20, ra +0x28, f20 +0x30, f21 +0x38, f22 +0x40.
void Axl_InterpolateNodePoses_C04897(gptr<void> out, gptr<void> from, gptr<void> to, float t)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    R5900Context *ctx = ::ga2::g_env.ctx;
    store<float>(sp + 0x30u, ctx->f[20]);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    store<float>(sp + 0x40u, ctx->f[22]);
    store<float>(sp + 0x38u, ctx->f[21]);

    float clamped = 1.0f;
    if (t < 1.0f)
        clamped = t < 0.0f ? 0.0f : t;
    uint32_t node = load<uint32_t>(out.addr + 0x14u);
    uint32_t index = 0u;
    uint32_t second = load<uint32_t>(to.addr + 0x14u);
    uint32_t count = load<uint16_t>(from.addr + 8u);
    uint32_t first = load<uint32_t>(from.addr + 0x14u);
    if (count != 0u)
    {
        do
        {
            lerpVector226(node + 0x10u, first + 0x10u, second + 0x10u, clamped);
            lerpVector226(node + 0x30u, first + 0x30u, second + 0x30u, clamped);
            store<float>(node + 0x1cu, 1.0f);
            store<float>(node + 0x3cu, 1.0f);
            const uint32_t quat = node + 0x40u, quatFrom = first + 0x40u, quatTo = second + 0x40u;
            node += 0x50u;
            first += 0x50u;
            second += 0x50u;
            ++index;
            Axl_QuatSlerp_C04807(gptr<float>(quat), gptr<float>(quatFrom), gptr<float>(quatTo), clamped);
            count = load<uint16_t>(from.addr + 8u);
        } while (static_cast<int32_t>(index) < static_cast<int32_t>(count));
    }
}

// orig zettai 0x0022e268, mugen-1 0x00247cc0, mugen-2 0x0022fd18, eigou-1 0x002549c0, eigou-2 0x00248d30; cluster C04695
// Sets the texture state of the two textures of a pass (either may be null). Returns 1 when the state was set for the
// pair (or for the only one) through the CLUT manager's answer, else 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Axl_SetTexturePairStates_C04695(gptr<void> first, gptr<void> second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t a = first.addr, b = second.addr;
    if (a == 0u)
    {
        if (b == 0u || AxlClutMgrSetRasterUsed(second) == 0)
            return 0;
        (void)setState226(b, 1);
        return 1;
    }
    if (b == 0u)
    {
        if (AxlClutMgrSetRasterUsed(first) == 0)
            return 0;
        (void)setState226(a, 0);
        return 1;
    }
    if (Axl_UseTexturePair_C04669(sxAxl226(a), sxAxl226(b)) != 0)
    {
        (void)setState226(a, 0);
        (void)setState226(b, 1);
        return 1;
    }
    if (hasState226(a))
        (void)setState226(a, 0);
    if (hasState226(b))
        (void)setState226(b, 0);
    return 0;
}

// orig zettai 0x00231f18, mugen-1 0x0024b978, mugen-2 0x002339c8, eigou-1 0x00258678, eigou-2 0x0024c9e8; cluster C04773
// Copies the 3 quadword block to the packet (a tail call). The rest of the cluster's range is other entry points and is
// not part of this function.
gptr<void> Axl_CopyScreenBlockToPacket_C04773()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
    }
    return Axl_CopyToPacket(gptr<void>(kData_Obj_ScreenBlock_t226), 3);
}

// orig zettai 0x00237500, mugen-1 0x00250f60, mugen-2 0x00238fb0, eigou-1 0x0025dc60, eigou-2 0x00251fd0; cluster C04831
// Restarts the display with a new description (the sibling of C04830): refused with two prints while C04706 is positive.
// With vertical blank interrupts off it drains the pending packet lists, starts the display, re-reads the screen size and
// sends the list of ten register writes. Returns 0 or 1. Frame 0xc0: the register list +0, s0 +0xa0, s1 +0xa8, ra +0xb0.
int32_t Axl_RestartDisplay_C04831(gptr<const void> description)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0xa8u, w114::kS1);
    w114::save(frame, 0xa0u, w114::kS0);
    w114::save(frame, 0xb0u, w114::kRa);
    const uint32_t sp = frame.addr();
    if (C04706() > 0)
    {
        (void)Libc_printf(gptr<const char>(kData_Str_DisplayBusyFormat_t226), sxAxl226(kData_Str_DisplayBusyName_t226), 0u,
                          0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Libc_printf(gptr<const char>(kData_Str_DisplayBusy_t226), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        return 0;
    }
    const int32_t disabled = DisableIntc(2u);
    store<uint64_t>(0x12000000u, 4u);
    Axl_FinishPacketBuffer();
    while (Unknown_GlobalWordPositive_C04590() != 0u)
    {
        (void)Axl_WaitPacketSlot_C04591(0u);
        (void)Gs_KickPendingList_C04576(0u);
        ::ga2::abi::spin();
    }
    (void)Axl_WaitPacketSlot_C04591(0u);
    (void)Axl_StartDisplay_C04648(description, 1u);
    if (disabled != 0)
        (void)EnableIntc(2u);
    (void)C04724();
    const uint32_t state = Axl_GetStateMember().addr;
    Axl_SetScreenSizeWords_2cf360(load<uint32_t>(state + 8u), load<uint32_t>(state + 0xcu));
    for (uint32_t at = 0u; at < 0xa0u; at += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = load<uint64_t>(kData_Regs_DisplayRestart_t226 + at + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            store<uint64_t>(sp + at + 8u * i, words[i]);
    }
    Gs_WriteRegisterList(gptr<void>(sp), 0xa);
    return 1;
}

// orig zettai 0x0023f658, mugen-1 0x00259198, mugen-2 0x00241108, eigou-1 0x00265e98, eigou-2 0x0025a208; cluster C04947
// Draws an object (+0x1c the drawn object, +8 flags, +0x10 a transform, +0x14 a material): its matrix (or the unit one)
// is pushed as id 1, the material's parameter block, table matrix and texture state are set as the flags ask, and the
// object's callbacks run with the flags word on the frame. Always returns 1. Frame 0xb0: two matrices +0 and +0x40, the
// flags +0x80, s0 +0x90, s1 +0x98, s2 +0xa0, ra +0xa8.
int32_t Axl_DrawObjectWithMaterial_C04947(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame, 0x98u, w114::kS1);
    w114::save(frame, 0x90u, w114::kS0);
    w114::save(frame, 0xa0u, w114::kS2);
    w114::save(frame, 0xa8u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s = self.addr;
    if (load<uint32_t>(s + 0x1cu) == 0u)
        return 1;
    // The texture and callback routines spill these guest registers. The
    // pipeline can read those stack words back as part of a matrix packet.
    auto &ctx = *::ga2::g_env.ctx;
    const auto reg = [&](unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(ctx.r[n], v); };
    const auto link = [&](uint32_t offset) { reg(31, kAddr_Axl_DrawObjectWithMaterial_C04947 + offset); };
    reg(17, sxAxl226(s));
    const uint32_t flags = load<uint32_t>(s + 8u);
    const uint32_t transform = load<uint32_t>(s + 0x10u);
    store<uint32_t>(sp + 0x80u, flags);
    if (transform != 0u)
    {
        link(0x40u);
        AxlAddMatrix(1u, gptr<float>(transform + 0x70u));
    }
    else
    {
        link(0x50u);
        sceVu0UnitMatrix(gptr<float>(sp));
        link(0x5cu);
        AxlAddMatrix(1u, gptr<float>(sp));
    }
    const uint32_t material = load<uint32_t>(s + 0x14u);
    if (material != 0u)
    {
        const uint32_t pass = material + 0x5cu;
        reg(18, sxAxl226(pass));
        if (load<uint32_t>(sp + 0x80u) != 0u)
        {
            const uint32_t scaled = load<uint32_t>(s + 0x10u);
            link(scaled != 0u ? 0x88u : 0x98u);
            if (scaled != 0u)
                (void)Axl_SetScaledParam7_C04747(gptr<void>(material + 0x10u), load<float>(scaled + 0xb0u));
            else
                (void)Axl_SetRenderParam7_C04746(sxAxl226(material + 0x10u));
        }
        if ((load<uint32_t>(sp + 0x80u) & 0x100u) != 0u)
        {
            const uint32_t table = load<uint32_t>(pass + 0xcu);
            reg(16, sxAxl226(sp + 0x40u));
            link(table != 0u ? 0xbcu : 0xd0u);
            if (table != 0u)
                Axl_SetTableMatrix(gptr<const void>(table), 0);
            else
            {
                sceVu0UnitMatrix(gptr<float>(sp + 0x40u));
                link(0xdcu);
                Axl_SetTableMatrix(gptr<const void>(sp + 0x40u), 0);
            }
        }
        link(0xe8u);
        if (Axl_GetListElementWord0(gptr<void>(load<uint32_t>(s + 0x14u)), 0u) != 0u)
        {
            const uint32_t clamp = load<uint32_t>(pass + 4u) & 0xfu;
            link(0x110u);
            (void)Axl_SetRasterTextureStateModified_C04712(sxAxl226(load<uint32_t>(pass)), 0, 8u, 0u, 0u, 0u, clamp);
        }
    }
    link(0x11cu);
    Axl_RunObjectCallbacks_C04840(sxAxl226(load<uint32_t>(s + 0x1cu)), sxAxl226(sp + 0x80u));
    reg(16, load<uint64_t>(sp + 0x90u));
    reg(17, load<uint64_t>(sp + 0x98u));
    reg(18, load<uint64_t>(sp + 0xa0u));
    reg(31, load<uint64_t>(sp + 0xa8u));
    return 1;
}
GA2_END_DISC_NS
