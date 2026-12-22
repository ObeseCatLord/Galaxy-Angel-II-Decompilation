// Wave t188, axl: applying a display description (next to the GS environment block C04643 it rebuilds). Name descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx188d(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    float bits188(uint32_t value)
    {
        float f;
        std::memcpy(&f, &value, 4);
        return f;
    }

    // The buffer size in 2048 word pages: 64 pixel wide units times `lines` pixel high ones, in `bits` bits.
    uint32_t pages188(uint32_t width, uint32_t height, unsigned lineShift, unsigned bits)
    {
        const uint32_t product = ((width + 0x3fu) >> 6) * ((height + (1u << lineShift) - 1u) >> lineShift);
        return product & ((1u << bits) - 1u);
    }

    // One warning line: printf with s0, s1 and ra as the original holds them there (printf saves them on the stack, which
    // C04643 later reads where it has not written).
    void warn188(uint32_t settings, uint32_t block, uint32_t returnTo, uint32_t format, uint64_t argument)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        __m128i s0{}, s1{}, ra{};
        if (ctx)
        {
            s0 = ctx->r[16];
            s1 = ctx->r[17];
            ra = ctx->r[31];
            ::ga2::abi::setScalarReg(ctx->r[16], sx188d(settings));
            ::ga2::abi::setScalarReg(ctx->r[17], sx188d(block));
            ::ga2::abi::setScalarReg(ctx->r[31], sx188d(returnTo));
        }
        (void)Libc_printf(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
        if (R5900Context *const after = ::ga2::g_env.ctx)
        {
            after->r[16] = s0;
            after->r[17] = s1;
            after->r[31] = ra;
        }
    }
}

// orig zettai 0x227ff0, mugen-1 0x241a48, mugen-2 0x229aa0, eigou-1 0x24e748, eigou-2 0x242ab8; cluster C04647
// Copies the 0x34 byte display description to the display block, derives the buffer sizes and addresses (in pages), warns
// about and replaces two unsupported formats, rebuilds the GS environment (C04643) and the draw records (C04622), and with
// flag bit 4 patches the flip packet (C04646, a tail jump whose result is the result; else 0).
int32_t Axl_ApplyDisplaySettings_C04647(gptr<const void> source)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t block = kData_DisplayBlock_t188;
        const uint32_t s = block + 0x50u;
        const uint32_t from = source.addr;
        const auto warn = [&](uint32_t offset, uint32_t format, uint32_t argument) {
            warn188(s, block, kAddr_Axl_ApplyDisplaySettings_C04647 + offset, format, sx188d(argument));
        };
        {
            // ldl/ldr: any alignment
            const uint64_t a = at<uint64_t>(from), b = at<uint64_t>(from + 8u), c = at<uint64_t>(from + 0x10u),
                           d = at<uint64_t>(from + 0x18u);
            at<uint64_t>(s) = a;
            at<uint64_t>(s + 8u) = b;
            at<uint64_t>(s + 0x10u) = c;
            at<uint64_t>(s + 0x18u) = d;
            const uint64_t e = at<uint64_t>(from + 0x20u), f = at<uint64_t>(from + 0x28u);
            const uint32_t g = at<uint32_t>(from + 0x30u);
            at<uint64_t>(s + 0x20u) = e;
            at<uint64_t>(s + 0x28u) = f;
            at<uint32_t>(s + 0x30u) = g;
        }
        const uint32_t flags = at<uint32_t>(s);
        const uint32_t width = at<uint32_t>(s + 8u);
        if ((flags & 0x10u) == 0u)
        {
            const uint32_t height = at<uint32_t>(s + 0xcu);
            const uint32_t kind = at<uint32_t>(s + 4u);
            at<uint32_t>(s + 0x1cu) = height;
            at<uint32_t>(s + 0x18u) = width;
            at<uint32_t>(s + 0x14u) = kind;
        }
        uint32_t type = at<uint32_t>(s + 4u);
        const uint32_t drawWidth = at<uint32_t>(s + 0x18u);
        at<uint32_t>(s + 8u) = ((width + 0x3fu) >> 6) << 6;
        at<uint32_t>(s + 0x18u) = ((drawWidth + 0x3fu) >> 6) << 6;

        uint32_t mode = at<uint32_t>(s + 0x10u);
        if (type == 2u && mode - 0x30u < 2u)
        {
            warn(0x108u, kData_Str_DisplayBanner_t188, kData_Str_DisplayName_t188);
            warn(0x114u, kData_Str_DisplayDepth_t188, 0u);
            at<uint32_t>(s + 4u) = 10u;
            type = 10u;
            mode = at<uint32_t>(s + 0x10u);
        }
        if (type < 2u && mode == 0x32u)
        {
            warn(0x150u, kData_Str_DisplayBanner_t188, kData_Str_DisplayName_t188);
            warn(0x15cu, kData_Str_DisplayFilter_t188, 0u);
            at<uint32_t>(s + 0x10u) = 0x3au;
            mode = 0x3au;
            type = at<uint32_t>(s + 4u);
        }

        const uint32_t depth = at<uint32_t>(s + 0x14u);
        at<uint32_t>(s + 0x20u) = 0u;
        if (depth < 2u)
            at<uint32_t>(s + 0x24u) = pages188(at<uint32_t>(s + 0x18u), at<uint32_t>(s + 0x1cu), 5u, 21u);
        else if (depth == 2u || depth == 10u)
            at<uint32_t>(s + 0x24u) = pages188(at<uint32_t>(s + 0x18u), at<uint32_t>(s + 0x1cu), 6u, 20u);
        const uint32_t aligned = at<uint32_t>(s + 0x18u);

        uint32_t next = at<uint32_t>(s + 0x24u);
        at<uint32_t>(s + 0x28u) = next;
        if (type < 2u)
            at<uint32_t>(s + 0x28u) = next + pages188(at<uint32_t>(s + 8u), at<uint32_t>(s + 0xcu), 5u, 21u);
        else if (type == 2u || type == 10u)
            at<uint32_t>(s + 0x28u) = next + pages188(at<uint32_t>(s + 8u), at<uint32_t>(s + 0xcu), 6u, 20u);
        next = at<uint32_t>(s + 0x28u);

        at<uint32_t>(s + 0x2cu) = next;
        if (mode - 0x30u < 2u)
            at<uint32_t>(s + 0x2cu) = next + pages188(at<uint32_t>(s + 8u), at<uint32_t>(s + 0xcu), 5u, 21u);
        if (mode == 0x32u || mode == 0x3au)
        {
            const uint32_t pages = pages188(at<uint32_t>(s + 8u), at<uint32_t>(s + 0xcu), 6u, 20u);
            at<uint32_t>(s + 0x2cu) = at<uint32_t>(s + 0x2cu) + pages;
        }

        if (aligned == 0u)
            trap::breakAt(kAddr_Axl_ApplyDisplaySettings_C04647 + 0x2ecu, kAddr_Axl_ApplyDisplaySettings_C04647 + 0x2e8u);
        const uint32_t quotient = aligned != 0u ? (aligned + 0x9ffu) / aligned : 0xffffffffu; // LO of divu
        const uint32_t current = at<uint32_t>(s);
        float scale = static_cast<float>(static_cast<int32_t>(quotient)) * bits188(0x3e70a3d7u); // 0.235f
        if ((current & 6u) != 4u)
            scale = scale * bits188(0x3f000000u);
        at<float>(s + 0x30u) = scale; // the delay slot of the call
        Axl_BuildGsEnvBlock_C04643();

        uint32_t page;
        if ((at<uint32_t>(s) & 0x10u) != 0u)
            page = at<uint32_t>(s + 0x24u);
        else
            page = at<uint32_t>(s + 0x20u + (at<uint32_t>(block + 0x88u) << 2));
        const uint32_t a1 = at<uint32_t>(s + 8u), a2 = at<uint32_t>(s + 0xcu), a3 = at<uint32_t>(s + 4u),
                       t0 = at<uint32_t>(s + 0x28u), t1 = at<uint32_t>(s + 0x10u);
        Axl_InitRecordPair_7f8e10(page, a1, a2, sx188d(a3), t0, t1);
        if ((at<uint32_t>(s) & 0x10u) == 0u)
            return 0;
    } // the frame is gone before the tail jump
    return AxlFBufCreateCopyFlipPacket();
}
GA2_END_DISC_NS
