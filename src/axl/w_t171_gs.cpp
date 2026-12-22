// t171: a GS register write through its shadow, and the clump's frame update.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00226ab0, mugen-1 0x00240508, mugen-2 0x00228560, eigou-1 0x0024d208, eigou-2 0x00241578; cluster C04635
// Writes SCISSOR_1/2 (GS register 0x40 + ctx) = a | b << 16 | c << 32 | d << 48 (the operands are not masked) and keeps
// it in the shadow (0x50 bytes per context). Result 1, or 0 for ctx > 1 (nothing written). The cluster also holds the
// code of four unreferenced neighbours (no call or pointer to them on any disc); only the entry is replaced.
int32_t Gs_SetScissor(uint64_t ctx, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const uint64_t value = static_cast<uint64_t>(a) | (static_cast<uint64_t>(d) << 48) |
                           (static_cast<uint64_t>(c) << 32) | (static_cast<uint64_t>(b) << 16);
    if (!(ctx < 2u))
        return 0;
    at<uint64_t>(kData_RegShadow_t171 + static_cast<uint32_t>(ctx) * 0x50u) = value;
    Gs_WriteRegister(ctx + 0x40u, value);
    return 1;
}

// orig zettai 0x002398b8, mugen-1 0x00253338, mugen-2 0x0023b368, eigou-1 0x00260038, eigou-2 0x002543a8; cluster C04856
// AxlClumpUpdateFrame (the assertion's function name, axl_clump.c): each frame in the clump's chain (+0xc, then +0x18)
// gets world (+0x70) = matrix * local (+0x30) on VU0 and its children (+0x20) through Axl_ConcatNodeMatrices; then every
// plug-in of the table with a function at +0x60 is called with (clump, matrix). Result 1.
int32_t AxlClumpUpdateFrame(gptr<void> clump, gptr<float> matrix)
{
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    if (clump.addr == 0u)
        trap::assertionFailed({kData_Str_ClumpFmt_t171, kData_Str_ClumpFile_t171, GA2_FAMILY_IS(A) ? 0x545u : 0x548u,
                               kData_Str_ClumpUpdateFn_t171, kData_Str_ClumpExpr_t171},
                              kAddr_AxlClumpUpdateFrame + 0x48u);
    uint32_t node = at<uint32_t>(clump.addr + 0xcu);
    do
    {
        const vu0::Vec vf4 = vu0::lqc2(matrix.addr), vf5 = vu0::lqc2(matrix.addr + 0x10u);
        const vu0::Vec vf6 = vu0::lqc2(matrix.addr + 0x20u), vf7 = vu0::lqc2(matrix.addr + 0x30u);
        vu0::Vec acc = vu0::acc(), vf8 = vu0::reg(8), vf9 = vu0::reg(9);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = vu0::lqc2(node + 0x30u + 0x10u * row);
            acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(node + 0x70u + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
        const uint32_t child = at<uint32_t>(node + 0x20u);
        if (child != 0u)
            Axl_ConcatNodeMatrices(gptr<void>(child), gptr<float>(node + 0x70u));
        node = at<uint32_t>(node + 0x18u);
    } while (node != 0u);
    int32_t count = AxlPlgGetPlugInTable(gptr<uint32_t>(frame.addr()));
    if (count > 0)
    {
        do
        {
            const uint32_t plugin = at<uint32_t>(at<uint32_t>(frame.addr()));
            const uint32_t function = at<uint32_t>(plugin + 0x60u);
            if (function != 0u)
                ::ga2::call<void(gptr<void>, gptr<float>)>(function, clump, matrix);
            at<uint32_t>(frame.addr()) = at<uint32_t>(frame.addr()) + 4u;
            --count;
        } while (count != 0);
    }
    return 1;
}

GA2_END_DISC_NS
