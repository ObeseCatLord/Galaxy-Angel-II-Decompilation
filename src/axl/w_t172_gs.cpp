// t172: GS register writes of the Axl library (register numbers are the GS ones: 0x08/0x09 CLAMP_1/2, 0x18/0x19 XYOFFSET,
// 0x40/0x41 SCISSOR_1/2). Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / addiu result: the 32-bit value sign-extended to the register.
    uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00226a18, mugen-1 0x00240470, mugen-2 0x002284c8, eigou-1 0x0024d170, eigou-2 0x002414e0; cluster C04633
// SCISSOR of context ctx (0 or 1): stores the value in the shadow word (state block + 0x120, 0x50 bytes per context), then
// writes register 0x40 + ctx. Result 1; 0 (nothing done) when ctx, compared as a whole register, is not below 2.
int32_t Gs_SetScissorValue(uint64_t ctx, uint64_t value)
{
    if (!(ctx < 2u))
        return 0;
    const uint32_t index = static_cast<uint32_t>(ctx);
    at<uint64_t>(kData_StateBlock_7f8d20 + 0x120u + index * 0x50u) = value;
    (void)Gs_WriteRegister(sext(index + 0x40u), value);
    return 1;
}

// orig zettai 0x00226ce0, mugen-1 0x00240738, mugen-2 0x00228790, eigou-1 0x0024d438, eigou-2 0x002417a8; cluster C04638
// CLAMP of context ctx: writes register ctx + 8 (32-bit sum) with value. Result 1.
int32_t Gs_SetClamp(uint32_t ctx, uint64_t value)
{
    (void)Gs_WriteRegister(sext(ctx + 8u), value);
    return 1;
}

// orig zettai 0x00229640, mugen-1 0x00243098, mugen-2 0x0022b0f0, eigou-1 0x0024fd98, eigou-2 0x00244108; cluster C04663
// Flips the packet buffer and writes a fixed state packet: the VIF FLUSH/DIRECT tag (13 quadwords), a GIF A+D tag (12
// registers) and the 0xc0 bytes of register writes of the object Axl_AddrOf_7f8e10 returns; the buffer base goes behind it.
void Axl_SubmitGsStatePacket_C04663()
{
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    ::ga2::store128(buffer, _mm_set_epi64x(0x5000000d11000000ll, 0x1000000dll));
    ::ga2::store128(buffer + 0x10u, _mm_set_epi64x(0xell, 0x100000000000800cll));
    uint32_t dst = buffer + 0x20u;
    uint32_t src = Axl_AddrOf_7f8e10().addr;
    const uint32_t end = src + 0xc0u;
    do
    {
        const uint64_t a = at<uint64_t>(src), b = at<uint64_t>(src + 8u), c = at<uint64_t>(src + 0x10u), d = at<uint64_t>(src + 0x18u);
        at<uint64_t>(dst) = a;
        at<uint64_t>(dst + 8u) = b;
        at<uint64_t>(dst + 0x10u) = c;
        at<uint64_t>(dst + 0x18u) = d;
        src += 0x20u;
        dst += 0x20u;
    } while (src != end);
    Axl_SetPacketBase(buffer + 0x20u + 0xc0u);
}

// orig zettai 0x0022d470, mugen-1 0x00246ec8, mugen-2 0x0022ef20, eigou-1 0x00253bc8, eigou-2 0x00247f38; cluster C04689
// Writes the seven texture registers of the texture entry `self` for the context whose number is `ctx` (register numbers
// ctx + 0x4c, 0x4e, 0x47, 0x18, 0x40 and the two fixed writes) as one A+D list. Only entries with bit 1 of byte +0x5a
// set whose kind (byte +0x58) is below 3 or equal to 10 are written (result 1, else 0). The list is built on the stack
// frame (0xb0 bytes, the original's) from the entry's first doubleword (address, 64-texel width) and its sizes.
int32_t Axl_SetTextureRegisters_C04689(gptr<void> self, uint32_t ctx)
{
    if ((field<uint8_t>(self, 0x5a) & 2u) == 0u)
        return 0;
    const uint32_t kind = Axl_GetByte_58(self);
    if (!(kind < 3u) && kind != 10u)
        return 0;
    const uint64_t word = at<uint64_t>(self.addr);
    const uint32_t width = Axl_GetU16_54(self);
    const uint32_t height = Axl_GetU16_56(self);
    const uint32_t low = static_cast<uint32_t>(word & 0x3fffu);
    const uint64_t pitch = (word >> 14) & 0x3fu;

    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t list = frame.addr();
    const auto put = [list](uint32_t offset, uint64_t v) { at<uint64_t>(list + offset) = v; };
    put(0x00u, static_cast<uint64_t>(low >> 5) | (pitch << 16) | (static_cast<uint64_t>(kind) << 24));
    put(0x08u, sext(ctx + 0x4cu));
    put(0x10u, kind == 2u ? (0x9900ull << 17) : (0x9880ull << 17));
    const uint64_t size = (static_cast<uint64_t>(width - 1u) << 16) | (static_cast<uint64_t>(height - 1u) << 48);
    put(0x18u, sext(ctx + 0x4eu));
    put(0x20u, 0x30000u);
    put(0x28u, sext(ctx + 0x47u));
    put(0x38u, sext(ctx + 0x18u));
    put(0x40u, size);
    put(0x48u, sext(ctx + 0x40u));
    put(0x30u, 0u);
    if (kind == 2u || kind == 10u)
    {
        put(0x50u, 1u);
        put(0x58u, 0x45u);
        put(0x60u, 0x6071243571603524ull);
        put(0x68u, 0x44u);
    }
    else
    {
        put(0x50u, 0u);
        put(0x68u, 0x45u);
        put(0x58u, 0x45u);
        put(0x60u, 0u);
    }
    Gs_WriteRegisterList(gptr<void>(list), 7);
    return 1;
}
GA2_END_DISC_NS
