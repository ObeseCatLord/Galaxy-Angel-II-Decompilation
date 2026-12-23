// t212: draws the triangle's edges as a row of fading ribbon pieces (C06982). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    uint64_t sxt212(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void saveFloatTrail212(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    gptr<void> gameTrail212() { return gptr<void>(load<uint32_t>(kData_Ptr_Game_t212)); }

    // vmul.xyz vf4, vf4, ft; vaddy.x vf4, vf4, vf4y; vaddz.x vf4, vf4, vf4z
    vu::Vec dot212(vu::Vec vf4, vu::Vec ft)
    {
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, ft);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        return vf4;
    }
}

// orig zettai 0x00197698, mugen-2 0x00199138; cluster C06982
// A draw callback of the object's block at +0x60: transforms the anchor (+4..+0xc) by the current atom's matrix into
// point +0x40 (of three, 12 bytes each at +0x10), builds the side vector of the edge to the next point (half the width
// +0x4c long), dims it when the edge runs along z or is longer than 100, and draws +0x44 pieces (at least 2) along the
// points in turn. Then puts the render state back and returns 1. Frame 0xF0: identity +0, point +0x40, side +0x50, the
// edge +0x60 and the z axis +0x70.
int32_t Game_DrawTriangleTrail_C06982(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0x98u, w114::kS3);
    w114::save(frame, 0x80u, w114::kS0);
    w114::save(frame, 0x88u, w114::kS1);
    w114::save(frame, 0x90u, w114::kS2);
    w114::save(frame, 0xa0u, w114::kS4);
    w114::save(frame, 0xa8u, w114::kS5);
    w114::save(frame, 0xb0u, 22u);
    w114::save(frame, 0xb8u, 23u);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0xc8u, w114::kRa);
    saveFloatTrail212(frame, 0xe8u, 23u);
    saveFloatTrail212(frame, 0xe0u, 22u);
    saveFloatTrail212(frame, 0xd8u, 21u);
    saveFloatTrail212(frame, 0xd0u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t block = self.addr + 0x60u;

    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetFrameMask(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 0u);
    t35vu::makeIdentity(sp);
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(sxt212(load<uint32_t>(kData_Word_TrailParam_t212)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_ClearFlag(2);
    Axl_SetFlag(4);

    store<float>(sp + 0x40u, load<float>(block + 4u));
    {
        const uint32_t list = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSet_t212) + 0xcu);
        store<float>(sp + 0x44u, load<float>(block + 8u));
        const float z = load<float>(block + 0xcu);
        store<float>(sp + 0x4cu, 1.0f);
        const gptr<void> game = gameTrail212();
        store<float>(sp + 0x48u, z);
        const uint32_t index = Game_GetWord448(game);
        const uint32_t entry = load<uint32_t>(list + (index << 2));
        t35vu::multiplyRows(sp + 0x40u, entry + 0x20u, sp + 0x40u, 1u);
    }
    AxlAddMatrix(0u, gptr<float>(sp));
    {
        const uint32_t first = load<uint32_t>(block + 0x40u);
        const float x = load<float>(sp + 0x40u);
        const uint32_t holder = load<uint32_t>(kData_Ptr_ModelSet_t212);
        const gptr<void> game = gameTrail212();
        const uint32_t list = load<uint32_t>(holder + 0xcu);
        const uint32_t point = first * 12u + block;
        store<float>(point + 0x10u, x);
        store<float>(point + 0x14u, load<float>(sp + 0x44u));
        const float z = load<float>(sp + 0x48u);
        store<float>(point + 0x18u, z);
        const uint32_t index = Game_GetWord448(game);
        const uint32_t current = load<uint32_t>(block + 0x40u);
        const uint32_t next = static_cast<uint32_t>(static_cast<int32_t>(current + 1u) % 3);
        const uint32_t from = current * 12u + block;
        const uint32_t to = next * 12u + block;
        const uint32_t edge = sp + 0x60u;
        const uint32_t axis = sp + 0x70u;
        const uint32_t side = sp + 0x50u;
        const uint32_t matrixOwner = load<uint32_t>(list + (index << 2));
        {
            const float dx = load<float>(from + 0x10u) - load<float>(to + 0x10u);
            store<float>(edge, dx);
            store<float>(edge + 4u, load<float>(from + 0x14u) - load<float>(to + 0x14u));
            const float dz = load<float>(from + 0x18u) - load<float>(to + 0x18u);
            store<float>(edge + 0xcu, 1.0f);
            store<uint32_t>(axis, 0u);
            store<uint32_t>(axis + 4u, 0u);
            store<float>(axis + 8u, 1.0f);
            store<uint32_t>(axis + 0xcu, 0u);
            store<float>(edge + 8u, dz);
        }
        {
            vu::Vec vf4 = vu::lqc2(edge);
            const vu::Vec vf5 = vu::lqc2(axis);
            const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
            vu::setAcc(acc);
            vf4 = vu::opmsub(vf4, acc, vf5, vf4);
            vu::sqc2(side, vf4);
            vu::set(5, vf5);
        }
        const float width = load<float>(block + 0x4cu);
        float length;
        {
            vu::Vec vf4 = vu::lqc2(side);
            vf4 = dot212(vf4, vf4);
            length = vu::sqrt(vu::lane<vu::x>(vf4));
            vu::setQ(length);
            vu::set(4, vf4);
        }
        if (!(length == 0.0f))
        {
            const float ratio = ::ga2::fdivS(width * 0.5f, length);
            vu::Vec vf4 = vu::lqc2(side);
            const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, ratio);
            vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
            vu::sqc2(side, vf4);
            vu::set(4, vf4);
            vu::set(5, vf5);
        }

        float fade = 1.0f;
        if (Game_GetWord448(gameTrail212()) != 0u)
        {
            vu::Vec vf4 = vu::lqc2(edge);
            vf4 = dot212(vf4, vf4);
            const float edgeLength = vu::sqrt(vu::lane<vu::x>(vf4));
            vf4 = vu::lqc2(edge);
            const vu::Vec vf5 = vu::lqc2(axis);
            vf4 = dot212(vf4, vf5);
            const float along = vu::lane<vu::x>(vf4);
            vf4 = vu::lqc2(axis);
            vf4 = dot212(vf4, vf4);
            const float axisLength = vu::sqrt(vu::lane<vu::x>(vf4));
            vu::setQ(axisLength);
            vu::set(4, vf4);
            vu::set(5, vf5);
            const float cosine = ::ga2::fdivS(along, edgeLength * axisLength);
            fade = std::bit_cast<float>(0x3f7ae147u) - cosine; // 0.98
            fade = fade <= 0.0f ? 0.0f : 1.0f;
            float reach = ::ga2::fdivS(200.0f - edgeLength, 100.0f);
            if (reach < 0.0f)
                reach = 0.0f;
            else if (1.0f < reach)
                reach = 1.0f;
            fade = fade * reach;
        }

        const bool pieces = load<int32_t>(block + 0x44u) >= 2;
        uint32_t corner = load<uint32_t>(block + 0x40u);
        if (pieces)
        {
            Axl_BeginPrimitive_C04761(0x13u);
            int32_t done = 0;
            int32_t count = load<int32_t>(block + 0x44u);
            while (count > 0 && done < count)
            {
                const int32_t left = static_cast<int32_t>(static_cast<uint32_t>(count) - static_cast<uint32_t>(done));
                ++done;
                const float total = static_cast<float>(count);
                const float share = ::ga2::fdivS(static_cast<float>(left), total);
                const uint32_t at = corner * 12u;
                const uint32_t pz = block + at + 0x18u;
                const uint32_t px = block + at + 0x10u;
                const uint32_t py = block + at + 0x14u;
                Axl_SetVec4(255.0f, 255.0f, 255.0f, (share * 64.0f) * fade);
                {
                    const float x0 = load<float>(px);
                    const float sx = load<float>(side) * share;
                    const float sy = load<float>(side + 4u) * share;
                    const float y0 = load<float>(py);
                    const float sz = load<float>(side + 8u) * share;
                    const float z0 = load<float>(pz);
                    (void)Axl_AddChunkPoint_C04765(x0 + sx, y0 + sy, z0 + sz);
                }
                {
                    const float x0 = load<float>(px);
                    const float sx = load<float>(side) * share;
                    const float sy = load<float>(side + 4u) * share;
                    const float y0 = load<float>(py);
                    const float sz = load<float>(side + 8u) * share;
                    const float z0 = load<float>(pz);
                    (void)Axl_AddChunkPoint_C04765(x0 - sx, y0 - sy, z0 - sz);
                }
                corner = static_cast<uint32_t>(static_cast<int32_t>(corner + 1u) % 3);
                count = load<int32_t>(block + 0x44u);
            }
            (void)Axl_CountAndFlush_C04764();
        }
        AxlAddMatrix(0u, gptr<float>(matrixOwner + 0x20u));
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    {
        const uint32_t holder = load<uint32_t>(kData_Ptr_ModelSet_t212);
        const uint32_t second = load<uint32_t>(holder + 4u);
        (void)Gs_SetFrameMask(0u, load<uint32_t>(second + 0x40u));
    }
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
