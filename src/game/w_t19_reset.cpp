// Reset handlers of the game proper (wave t19): functions that act only for the argument pair (1, 0xffff) (compared as whole
// 64-bit registers), clear one global word and, for two of them, refresh a block of globals. The offsets of every disc are taken
// from that disc's instruction listing; the data addresses are in db/wave/t19.data.tsv.
#include "ga2gen.h"
#include "ga2/init_event.h"

#include "ga2/data_addr_wave_t19.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x0016ee98, mugen-1 0x001797b8, mugen-2 0x00170938, eigou-1 0x0017d480, eigou-2 0x0017a2d8; cluster C01906
// When a1 == 0xffff and a0 == 1 (whole registers): the word kData_Flag_7eb458 = 0.
void Game_ClearFlag1906(int64_t a0, int64_t a1)
{
    init_event::recordWordInit(kAddr_Game_ClearFlag1906, a1, kData_Flag_7eb458);
    if (a1 != 0xFFFF)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Flag_7eb458) = 0u;
}

// orig zettai 0x001d9c00, mugen-1 0x001f22a0, mugen-2 0x001db6a8, eigou-1 0x001fc5d8, eigou-2 0x001f2e80; cluster C03492
// When a1 == 0xffff and a0 == 1 (whole registers): the word kData_Flag_7eb908 = 0.
void Game_ClearFlag3492(int64_t a0, int64_t a1)
{
    init_event::recordWordInit(kAddr_Game_ClearFlag3492, a1, kData_Flag_7eb908);
    if (a1 != 0xFFFF)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Flag_7eb908) = 0u;
}

// orig zettai 0x001f0130, mugen-1 0x00209558, mugen-2 0x001f1be8, eigou-1 0x00215b80, eigou-2 0x0020a2b8; cluster C03856
// When a1 == 0xffff and a0 == 1 (whole registers): the word kData_Flag_7eb970 = 0.
void Game_ClearFlag3856(int64_t a0, int64_t a1)
{
    init_event::recordWordInit(kAddr_Game_ClearFlag3856, a1, kData_Flag_7eb970);
    if (a1 != 0xFFFF)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Flag_7eb970) = 0u;
}

// orig zettai 0x00165048, mugen-1 0x0016f2d8, mugen-2 0x00166ae8, eigou-1 0x00172f80, eigou-2 0x0016fdf8; cluster C01685
// When a1 == 0xffff and a0 == 1 (whole registers): the word kData_Flag_7eb408 = 0, then five words of the table
// kData_Words_2cca20 (+0 .. +0x10) are copied to the same offsets of kData_Words_2cca58. On eigou-1 six words are copied:
// the word +0 of the source to +0 of the destination and the words +8 .. +0x18 to +4 .. +0x14.
void Game_ClearFlagAndCopyWords1685(int64_t a0, int64_t a1)
{
    using init_event::put;
    auto *ctx = init_event::recordBlockInit(kAddr_Game_ClearFlagAndCopyWords1685, a0, a1,
                                             kData_Flag_7eb408, 0x14u, kData_Words_2cca58);
    const uint32_t base = init_event::upper(kData_Words_2cca20);
    if (a1 != 0xFFFF)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Flag_7eb408) = 0u;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t t2 = at<uint32_t>(kData_Words_2cca20 + 0x00);
    const uint32_t t3 = at<uint32_t>(kData_Words_2cca20 + 0x08);
    const uint32_t a0w = at<uint32_t>(kData_Words_2cca20 + 0x0C);
    const uint32_t a1w = at<uint32_t>(kData_Words_2cca20 + 0x10);
    const uint32_t a2w = at<uint32_t>(kData_Words_2cca20 + 0x14);
    const uint32_t v1w = at<uint32_t>(kData_Words_2cca20 + 0x18);
    if (ctx)
    {
        put(*ctx, 3, v1w);
        put(*ctx, 4, a0w);
        put(*ctx, 5, a1w);
        put(*ctx, 6, a2w);
        put(*ctx, 7, base);
        put(*ctx, 8, base);
        put(*ctx, 9, base);
        put(*ctx, 10, t2);
        put(*ctx, 11, t3);
    }
    at<uint32_t>(kData_Words_2cca58 + 0x00) = t2;
    at<uint32_t>(kData_Words_2cca58 + 0x14) = v1w;
    at<uint32_t>(kData_Words_2cca58 + 0x04) = t3;
    at<uint32_t>(kData_Words_2cca58 + 0x08) = a0w;
    at<uint32_t>(kData_Words_2cca58 + 0x0C) = a1w;
    at<uint32_t>(kData_Words_2cca58 + 0x10) = a2w;
#else
    const uint32_t a3w = at<uint32_t>(kData_Words_2cca20 + 0x00);
    const uint32_t t1w = at<uint32_t>(kData_Words_2cca20 + 0x04);
    const uint32_t t0w = at<uint32_t>(kData_Words_2cca20 + 0x08);
    const uint32_t a0w = at<uint32_t>(kData_Words_2cca20 + 0x0C);
    const uint32_t v1w = at<uint32_t>(kData_Words_2cca20 + 0x10);
    if (ctx)
    {
        put(*ctx, 3, v1w);
        put(*ctx, 4, a0w);
        put(*ctx, 5, base);
        put(*ctx, 6, base);
        put(*ctx, 7, a3w);
        put(*ctx, 8, t0w);
        put(*ctx, 9, t1w);
    }
    at<uint32_t>(kData_Words_2cca58 + 0x00) = a3w;
    at<uint32_t>(kData_Words_2cca58 + 0x10) = v1w;
    at<uint32_t>(kData_Words_2cca58 + 0x04) = t1w;
    at<uint32_t>(kData_Words_2cca58 + 0x08) = t0w;
    at<uint32_t>(kData_Words_2cca58 + 0x0C) = a0w;
#endif
}

// orig zettai 0x00178b18, mugen-1 0x00183898, mugen-2 0x0017a5b8, eigou-1 0x001877b8, eigou-2 0x001843b8; cluster C02028
// When a1 == 0xffff and a0 == 1 (whole registers): the word kData_Flag_7eb4e8 = 0 and the float block kData_Floats_2cd010 is
// refreshed from its first float F (word +0): +8 = F + F, +0x10 = F * 0.125, +0x18 = F + F, +0x30 = F + F, +0x38 = F, then the
// words +0x60 .. +0x70 are copied to +0x80, +0x88, +0x90, +0x98, +0xa0.
void Game_ClearFlagAndSetFloats2028(int64_t a0, int64_t a1)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_ClearFlagAndSetFloats2028;
    if (ctx && ctx->pc == entry)
    {
        using init_event::put;
        ctx->in_delay_slot = false;
        ctx->branch_pc = entry + 4u;
        put(*ctx, 2, 1u);
        if (a1 == 0xffff)
        {
            // An a0 miss reaches the final BNE via the earlier ORI delay slot.
            ctx->branch_pc = entry + 0xe4u;
            put(*ctx, 6, 1u);
            put(*ctx, 7, 0xffffu);
            put(*ctx, 2, init_event::upper(kData_Floats_2cd010 + 0x70u));
            if (a0 == 1)
            {
                put(*ctx, 1, 0x3e000000u);
                put(*ctx, 3, init_event::upper(kData_Floats_2cd010 + 0xa0u));
                ctx->f[0] = at<float>(kData_Floats_2cd010 + 0x70u);
                ctx->f[1] = 0.125f;
            }
        }
    }
    if (a1 != 0xFFFF)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Flag_7eb4e8) = 0u;
    const uint32_t b = kData_Floats_2cd010;
    at<float>(b + 0x08) = at<float>(b) + at<float>(b);
    at<float>(b + 0x10) = at<float>(b) * 0.125f;
    at<float>(b + 0x18) = at<float>(b) + at<float>(b);
    at<float>(b + 0x30) = at<float>(b) + at<float>(b);
    at<float>(b + 0x38) = at<float>(b);
    at<uint32_t>(b + 0x80) = at<uint32_t>(b + 0x60);
    at<uint32_t>(b + 0x88) = at<uint32_t>(b + 0x64);
    at<uint32_t>(b + 0x90) = at<uint32_t>(b + 0x68);
    at<uint32_t>(b + 0x98) = at<uint32_t>(b + 0x6C);
    at<uint32_t>(b + 0xA0) = at<uint32_t>(b + 0x70);
}
GA2_END_DISC_NS
