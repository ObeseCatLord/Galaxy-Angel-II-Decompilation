// t171: the parameter packets selected by id (C04723).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // `count` quadwords: all loaded before the first store (lq t0..t3, then sq).
    void t171CopyQuads(uint32_t dst, uint32_t src, uint32_t count)
    {
        __m128i quad[4];
        for (uint32_t i = 0; i < count; ++i)
            quad[i] = ::ga2::load128(src + 0x10u * i);
        for (uint32_t i = 0; i < count; ++i)
            ::ga2::store128(dst + 0x10u * i, quad[i]);
    }

    // out = m * d, four rows on VU0 macro mode (vf4-7 = m, vf8 the row of d, vf9 the result, ACC), each row of d read after
    // the previous row was stored.
    void t171MulMatrix(uint32_t out, uint32_t m, uint32_t d)
    {
        namespace vu0 = ::ga2::vu0;
        const vu0::Vec vf4 = vu0::lqc2(m), vf5 = vu0::lqc2(m + 0x10u), vf6 = vu0::lqc2(m + 0x20u), vf7 = vu0::lqc2(m + 0x30u);
        vu0::Vec acc = vu0::acc(), vf8 = vu0::reg(8), vf9 = vu0::reg(9);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = vu0::lqc2(d + 0x10u * row);
            acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }

    void t171Submit(uint32_t packet) { Axl_SubmitPacketCopy(gptr<void>(packet)); }
} // namespace

// orig zettai 0x0022f498, mugen-1 0x00248ef0, mugen-2 0x00230f48, eigou-1 0x00255bf0, eigou-2 0x00249f60; cluster C04723
// Clears the renderer flag (+0x48), then writes the data for parameter `id` into that parameter's packet and submits it
// (result 1). Id 0: two matrices times the data matrix, a third matrix and a vector; 1, 3, 4: a matrix; 2, 6: a quadword;
// 7: eight doublewords; 8: the point (w = 1) through the inverse of a fixed matrix. Ids 5 and 9 upwards go to the current
// renderer's function +0x28 (id, data), whose result is returned.
uint64_t Axl_SetRenderParam_C04723(uint64_t id, uint64_t data)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t src = static_cast<uint32_t>(data);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    at<uint32_t>(kData_Obj_7fb780_t171 + 0x48u) = 0u;
    switch (id < 9u ? static_cast<uint32_t>(id) : 9u)
    {
    case 0:
    {
        const uint32_t packet = kData_Param_7fb830_t171;
        const uint32_t view = kData_ViewMatrices_t171;
        t171MulMatrix(packet + 0x10u, view, src);
        t171MulMatrix(packet + 0x50u, view + 0x40u, src);
        t171CopyQuads(packet + 0x90u, view + 0x80u, 4u);
        t171Submit(packet);
        t171CopyQuads(kData_Param_7fba00_t171 + 0x10u, view + 0x190u, 1u);
        t171Submit(kData_Param_7fba00_t171);
        return 1u;
    }
    case 1:
        t171CopyQuads(kData_Param_7fb7d0_t171 + 0x10u, src, 4u);
        t171Submit(kData_Param_7fb7d0_t171);
        return 1u;
    case 2:
        t171CopyQuads(kData_Param_7fb9d0_t171 + 0x10u, src, 1u);
        t171Submit(kData_Param_7fb9d0_t171);
        return 1u;
    case 3:
        t171CopyQuads(kData_Param_7fb910_t171 + 0x10u, src, 4u);
        t171Submit(kData_Param_7fb910_t171);
        return 1u;
    case 4:
        t171CopyQuads(kData_Param_7fb970_t171 + 0x10u, src, 4u);
        t171Submit(kData_Param_7fb970_t171);
        return 1u;
    case 6:
        t171CopyQuads(kData_Param_7fba00_t171 + 0x10u, src, 1u);
        t171Submit(kData_Param_7fba00_t171);
        return 1u;
    case 7:
        for (uint32_t i = 0; i < 8u; ++i)
        {
            const uint64_t value = at<uint64_t>(src + 8u * i);
            at<uint64_t>(kData_Param_7fba60_t171 + 0x10u + 8u * i) = value;
        }
        t171Submit(kData_Param_7fba60_t171);
        return 1u;
    case 8:
    {
        const uint32_t point = kData_Param_7fba30_t171 + 0x10u;
        t171CopyQuads(point, src, 1u);
        at<float>(kData_Param_7fba30_t171 + 0x1cu) = 1.0f;
        sceVu0InversMatrix(gptr<float>(frame.addr()), gptr<float>(kData_InverseSource_t171));
        sceVu0ApplyMatrix(gptr<float>(point), gptr<float>(frame.addr()), gptr<float>(point));
        t171Submit(kData_Param_7fba30_t171);
        return 1u;
    }
    default:
    {
        const uint32_t object = at<uint32_t>(kData_Obj_7fb780_t171);
        const uint32_t function = at<uint32_t>(object + 0x28u);
        // a2 is still the data and a3 the lui half of the program's data addresses
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kUpper = 0x00800000u;
#else
        constexpr uint32_t kUpper = 0x00520000u;
#endif
        return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint32_t)>(function, id, data, data, kUpper);
    }
    }
}

GA2_END_DISC_NS
