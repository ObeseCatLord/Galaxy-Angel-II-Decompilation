// t40: rectangle rescaling between two sized objects.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

namespace
{
    // The sign-corrected half of a 32-bit difference (SRL 31, ADDU, SRA 1): rounds toward zero.
    int32_t halfOf(int32_t difference)
    {
        const uint32_t sign = static_cast<uint32_t>(difference) >> 31;
        return static_cast<int32_t>(static_cast<uint32_t>(difference) + sign) >> 1;
    }
}

// orig zettai 0x120be0, mugen-1 0x120df8, mugen-2 0x120c60, eigou-1 0x120df8, eigou-2 0x120df8; cluster C00570
// Rescales a rectangle (position posX/posY, size sizeX/sizeY) from the size of object from (C04715 width, C04716 height) to
// the size of object to: the size is multiplied by the ratio to/from; the position is multiplied by the same ratio when
// center is zero, otherwise it is moved by half the size difference times the per-axis step (stepX, stepY). An axis whose
// two sizes are equal is left alone. center is tested as a whole register.
void Common_RescaleRect_C00570(float stepX, float stepY, gptr<void> from, gptr<void> to, uint64_t center,
                               gptr<float> posX, gptr<float> posY, gptr<float> sizeX, gptr<float> sizeY)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    Entry g(kAddr_Common_RescaleRect_C00570, 0x60);
    float f0 = ctx->f[0], f1 = ctx->f[1], f2 = ctx->f[2];

    g.put32(A0, from.addr);
    uint64_t ep = g.call(0x54u, kAddr_Axl_GetU16_54, 0x5cu);
    const int32_t fromWidth = static_cast<int32_t>(Axl_GetU16_54(from));
    if (!g.resume(ep))
        return;
    g.put32(A0, from.addr);
    ep = g.call(0x60u, kAddr_Axl_GetU16_56, 0x68u);
    const int32_t fromHeight = static_cast<int32_t>(Axl_GetU16_56(from));
    if (!g.resume(ep))
        return;
    g.put32(A0, to.addr);
    ep = g.call(0x6cu, kAddr_Axl_GetU16_54, 0x74u);
    const int32_t toWidth = static_cast<int32_t>(Axl_GetU16_54(to));
    if (!g.resume(ep))
        return;
    g.put32(A0, to.addr);
    ep = g.call(0x78u, kAddr_Axl_GetU16_56, 0x80u);
    const int32_t toHeight = static_cast<int32_t>(Axl_GetU16_56(to));
    if (!g.resume(ep))
        return;

    if (fromWidth != toWidth)
    {
        f0 = static_cast<float>(toWidth);
        f1 = field<float>(sizeX, 0);
        f2 = static_cast<float>(fromWidth);
        f2 = ::ga2::fdivS(f0, f2);
        f1 = f1 * f2;
        field<float>(sizeX, 0) = f1;
        if (center != 0u)
        {
            f1 = field<float>(posX, 0);
            f0 = static_cast<float>(halfOf(toWidth - fromWidth));
            f0 = f0 * stepX;
            f1 = f1 + f0;
            field<float>(posX, 0) = f1;
        }
        else
        {
            f0 = field<float>(posX, 0);
            f0 = f0 * f2;
            field<float>(posX, 0) = f0;
        }
    }
    if (fromHeight != toHeight)
    {
        f0 = static_cast<float>(toHeight);
        f1 = field<float>(sizeY, 0);
        f2 = static_cast<float>(fromHeight);
        f2 = ::ga2::fdivS(f0, f2);
        f1 = f1 * f2;
        field<float>(sizeY, 0) = f1;
        if (center != 0u)
        {
            f1 = field<float>(posY, 0);
            f0 = static_cast<float>(halfOf(toHeight - fromHeight));
            f0 = f0 * stepY;
            f1 = f1 + f0;
            field<float>(posY, 0) = f1;
        }
        else
        {
            f0 = field<float>(posY, 0);
            f0 = f0 * f2;
            field<float>(posY, 0) = f0;
        }
    }
    ctx->f[0] = f0;
    ctx->f[1] = f1;
    ctx->f[2] = f2;
    g.leave(0x18cu);
}
GA2_END_DISC_NS
