// Wave t163, common: an out-of-line getter copy (C00569), an asserting frame matrix copy (C00780) and a whole-file writer (C04479).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t163.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // An assert of the program: printf(format, file, line, function, expression), then `break` at `breakPc`, after which the
    // code goes on.
    void assertionFailed163(uint32_t format, uint32_t file, uint32_t line, uint32_t function, uint32_t expression,
                            uint32_t breakPc)
    {
        Libc_printf(gptr<const char>(format), file, line, function, expression, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                    0.0f, 0.0f, 0.0f);
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t pc = ctx->pc;
            ctx->pc = breakPc;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = pc;
        }
    }
}

// orig zettai 0x00120b10, mugen-1 0x00120d28, mugen-2 0x00120b90, eigou-1 0x00120d28, eigou-2 0x00120d28; cluster C00569
// descriptive name: the tail jump to Axl_GetU16_54 at the cluster's entry. The cluster's other words (a second such jump and
// the body with the CalcDisplayListBufferSize assert) have no reference in the program and are not part of it.
uint32_t Common_GetU16_54_C00569(gptr<void> self)
{
    return Axl_GetU16_54(self);
}

// orig zettai 0x0012cd48, mugen-1 0x0012d5c0, mugen-2 0x0012d408, eigou-1 0x0012d720, eigou-2 0x0012d5c0; cluster C00780
// name from the inlined assert ("AxlFrameGetLocal", "pFrame != NULL", axl_clump.h line 0x216): copies the four quadwords at
// `matrix` to frame + 0x30 (lq / sq, so both addresses are rounded down to 16) and returns frame + 0x30. The frame register
// is tested whole.
gptr<void> Common_AxlFrameCopyLocal_C00780(uint64_t frame, gptr<const void> matrix)
{
    ::ga2::GuestFrame stack(0x20u);
    w114::save(stack, 0x00, w114::kS0);
    w114::save(stack, 0x08, w114::kS1);
    w114::save(stack, 0x10, w114::kRa);
    if (frame == 0u)
        assertionFailed163(kData_Str_AssertFormat_t163, kData_Str_AssertFile_t163, 0x216u, kData_Str_FrameGetLocal_t163,
                           kData_Str_FrameExpr_t163, kAddr_Common_AxlFrameCopyLocal_C00780 + 0x44u);
    const uint32_t local = static_cast<uint32_t>(frame) + 0x30u;
    uint8_t rows[0x40];
    for (uint32_t i = 0; i < 4u; ++i)
        std::memcpy(rows + 0x10u * i, gptr<const uint8_t>((matrix.addr + 0x10u * i) & ~15u).get(), 0x10u);
    for (uint32_t i = 0; i < 4u; ++i)
        std::memcpy(gptr<uint8_t>((local + 0x10u * i) & ~15u).get(), rows + 0x10u * i, 0x10u);
    return gptr<void>(local);
}

// orig zettai 0x0021bf40, mugen-1 0x00235928, mugen-2 0x0021d9f0, eigou-1 0x00242628, eigou-2 0x00236998; cluster C04479
// descriptive name: opens `path` with the mode string, writes `size` bytes of `buf` once and closes; 1, or 0 when the open fails.
int32_t Common_WriteFile_C04479(gptr<const char> path, gptr<void> buf, uint64_t size)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const gptr<void> fp = Libc_fopen_C05626(path, gptr<const char>(kData_Str_WriteMode_t163));
    if (fp.addr == 0u)
        return 0;
    // UNVERIFIED: the program's open stub always fails, so the tests cannot reach the write.
    const uint64_t stream = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(fp.addr)));
    Libc_fwrite_C05632(buf, size, 1u, stream);
    Libc_fclose(stream);
    return 1;
}
GA2_END_DISC_NS
