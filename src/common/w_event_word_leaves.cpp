// Leaf event handlers with the compiler's two branch delay-slot results preserved.
#include "ga2gen.h"

#if GA2_DISC_IS(ZETTAI)
#define GA2_EVENT_BASE(z, m1, m2, e1, e2) (z)
#define GA2_EVENT_DISP(z, m1, m2, e1, e2) (z)
#elif GA2_DISC_IS(MUGEN_1)
#define GA2_EVENT_BASE(z, m1, m2, e1, e2) (m1)
#define GA2_EVENT_DISP(z, m1, m2, e1, e2) (m1)
#elif GA2_DISC_IS(MUGEN_2)
#define GA2_EVENT_BASE(z, m1, m2, e1, e2) (m2)
#define GA2_EVENT_DISP(z, m1, m2, e1, e2) (m2)
#elif GA2_DISC_IS(EIGOU_1)
#define GA2_EVENT_BASE(z, m1, m2, e1, e2) (e1)
#define GA2_EVENT_DISP(z, m1, m2, e1, e2) (e1)
#else
#define GA2_EVENT_BASE(z, m1, m2, e1, e2) (e2)
#define GA2_EVENT_DISP(z, m1, m2, e1, e2) (e2)
#endif

GA2_BEGIN_DISC_NS
namespace
{
    // The JR has a nop delay slot. The guest retains the last conditional
    // branch, including when the first BNE skips the word test entirely.
    void recordEventBranch(uint32_t entry, int64_t kind)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + (kind == 0xffff ? 0xcu : 4u);
            ctx->in_delay_slot = false;
        }
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x17bb20, eigou-1 0x17f928, eigou-2 0x17c640; cluster C01927
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C01927(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C01927, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6fe0, 0x0, 0x78a0, -0x5b60);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x18c9f8, eigou-1 0x1920a8, eigou-2 0x18d518; cluster C02169
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02169(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02169, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6f78, 0x0, 0x7908, -0x5af8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x193fb8, eigou-1 0x199658, eigou-2 0x194b18; cluster C02240
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02240(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02240, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6f58, 0x0, 0x7928, -0x5ad8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x19c958; cluster C02298
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02298(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02298, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, 0x0, 0x0, 0x7960, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x19e958, eigou-1 0x1a3e18, eigou-2 0x19f4e0; cluster C02362
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02362(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02362, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6ef8, 0x0, 0x7988, -0x5a78);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a0570, eigou-1 0x1a5a60, eigou-2 0x1a10f8; cluster C02369
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02369(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02369, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6ee8, 0x0, 0x7998, -0x5a68);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a5160, eigou-1 0x1aa6f0, eigou-2 0x1a5ce8; cluster C02402
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02402(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02402, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6ec8, 0x0, 0x79b8, -0x5a48);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a5ec8, eigou-1 0x1ab468, eigou-2 0x1a6a50; cluster C02409
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02409(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02409, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6ec0, 0x0, 0x79c0, -0x5a40);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a64f8, eigou-1 0x1aba98, eigou-2 0x1a7080; cluster C02416
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02416(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02416, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6eb8, 0x0, 0x79c8, -0x5a38);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a6f98, eigou-1 0x1ac538, eigou-2 0x1a7b20; cluster C02422
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02422(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02422, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6eb0, 0x0, 0x79d0, -0x5a30);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1b2278; cluster C02521
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C02521(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C02521, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, 0x0, 0x0, 0x7a50, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1cd360, eigou-1 0x1d49e0, eigou-2 0x1cdef8; cluster C03061
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03061(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03061, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6cb0, 0x0, 0x7bd8, -0x5830);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1cec10, eigou-1 0x1d62c0, eigou-2 0x1cf7a8; cluster C03067
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03067(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03067, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6ca8, 0x0, 0x7be0, -0x5828);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d0ac0, eigou-1 0x1d8208, eigou-2 0x1d1658; cluster C03081
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03081(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03081, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c90, 0x0, 0x7bf8, -0x5810);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d1680, eigou-1 0x1d8de0, eigou-2 0x1d2218; cluster C03089
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03089(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03089, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c88, 0x0, 0x7c00, -0x5808);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d3a68, eigou-1 0x1db230, eigou-2 0x1d4600; cluster C03097
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03097(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03097, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c80, 0x0, 0x7c08, -0x5800);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d5800, eigou-1 0x1dcff0, eigou-2 0x1d6398; cluster C03103
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03103(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03103, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c78, 0x0, 0x7c10, -0x57f8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d5c18, eigou-1 0x1dd408, eigou-2 0x1d67b0; cluster C03109
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03109(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03109, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c70, 0x0, 0x7c18, -0x57f0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d5f38, eigou-1 0x1dd728, eigou-2 0x1d6ad0; cluster C03114
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03114(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03114, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c68, 0x0, 0x7c20, -0x57e8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d71c0, eigou-1 0x1dea78, eigou-2 0x1d7d58; cluster C03121
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03121(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03121, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c60, 0x0, 0x7c28, -0x57e0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d7c98, eigou-1 0x1df568, eigou-2 0x1d8830; cluster C03127
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03127(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03127, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c58, 0x0, 0x7c30, -0x57d8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d9688, eigou-1 0x1e0fb8, eigou-2 0x1da220; cluster C03135
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03135(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03135, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c50, 0x0, 0x7c38, -0x57d0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1daac8, eigou-1 0x1e2408, eigou-2 0x1db660; cluster C03142
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03142(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03142, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c48, 0x0, 0x7c40, -0x57c8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1dc450, eigou-1 0x1e3e28, eigou-2 0x1dcfe8; cluster C03148
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03148(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03148, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c40, 0x0, 0x7c48, -0x57c0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1dcec8, eigou-1 0x1e48a0, eigou-2 0x1dda60; cluster C03154
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03154(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03154, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c38, 0x0, 0x7c50, -0x57b8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1ddb00, eigou-1 0x1e54e8, eigou-2 0x1de698; cluster C03159
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03159(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03159, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c30, 0x0, 0x7c58, -0x57b0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1dedf0, eigou-1 0x1e68d0, eigou-2 0x1df988; cluster C03166
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03166(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03166, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c28, 0x0, 0x7c60, -0x57a8);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1df548, eigou-1 0x1e7048, eigou-2 0x1e00e0; cluster C03170
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03170(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03170, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c20, 0x0, 0x7c68, -0x57a0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1e00b0, eigou-1 0x1e7bc8, eigou-2 0x1e0c48; cluster C03177
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03177(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03177, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c18, 0x0, 0x7c70, -0x5798);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1ea008; cluster C03185
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03185(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03185, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, 0x0, 0x0, 0x7c78, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1e1cf8, eigou-1 0x1ebc38, eigou-2 0x1e28d8; cluster C03194
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03194(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03194, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c10, 0x0, 0x7c80, -0x5790);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1e21f0, eigou-1 0x1ec130, eigou-2 0x1e2dd0; cluster C03206
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C03206(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C03206, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(0x0, -0x6c08, 0x0, 0x7c88, -0x5788);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

// orig zettai 0x207698, mugen-1 0x220e90, mugen-2 0x209148, eigou-1 0x22db90, eigou-2 0x221f00; cluster C04210
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Unknown_ClearWordOnEvent1FFFF_C04210(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Unknown_ClearWordOnEvent1FFFF_C04210, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x510000u, 0x7f0000u, 0x510000u, 0x510000u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4618, -0x6af8, -0x2988, 0x7d98, -0x5678);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1712b0, mugen-2 0x172d50; cluster C06845
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06845(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06845, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4b40, 0x0, -0x2eb0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1816c8, mugen-2 0x183168; cluster C06899
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06899(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06899, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4ad8, 0x0, -0x2e48, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x187050, mugen-2 0x188af0; cluster C06931
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06931(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06931, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4ab8, 0x0, -0x2e28, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x191118, mugen-2 0x192bb8; cluster C06951
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06951(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06951, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a60, 0x0, -0x2dd0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x192d08, mugen-2 0x1947a8; cluster C06958
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06958(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06958, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a58, 0x0, -0x2dc8, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x197168, mugen-2 0x198c08; cluster C06977
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06977(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06977, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a40, 0x0, -0x2db0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x197e60, mugen-2 0x199900; cluster C06984
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06984(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06984, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a38, 0x0, -0x2da8, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1984c0, mugen-2 0x199f60; cluster C06991
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06991(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06991, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a30, 0x0, -0x2da0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x198f30, mugen-2 0x19a9d0; cluster C06997
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C06997(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C06997, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a28, 0x0, -0x2d98, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x199b20, mugen-2 0x19b5c0; cluster C07001
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07001(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07001, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4a10, 0x0, -0x2d80, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1adcf8, mugen-2 0x1af798; cluster C07034
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07034(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07034, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4830, 0x0, -0x2ba0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1ae078, mugen-2 0x1afb18; cluster C07040
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07040(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07040, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4828, 0x0, -0x2b98, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1afd60, mugen-2 0x1b1800; cluster C07047
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07047(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07047, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4820, 0x0, -0x2b90, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b0080, mugen-2 0x1b1b20; cluster C07052
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07052(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07052, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4818, 0x0, -0x2b88, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b0e48, mugen-2 0x1b28e8; cluster C07059
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07059(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07059, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4810, 0x0, -0x2b80, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b1fd0, mugen-2 0x1b3a70; cluster C07065
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07065(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07065, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4808, 0x0, -0x2b78, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b2828, mugen-2 0x1b42c8; cluster C07071
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07071(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07071, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4800, 0x0, -0x2b70, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b39b8, mugen-2 0x1b5458; cluster C07077
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07077(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07077, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47f8, 0x0, -0x2b68, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b5280, mugen-2 0x1b6d20; cluster C07083
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07083(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07083, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47f0, 0x0, -0x2b60, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b5cc8, mugen-2 0x1b7768; cluster C07089
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07089(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07089, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47e8, 0x0, -0x2b58, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b6b90, mugen-2 0x1b8630; cluster C07094
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07094(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07094, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47e0, 0x0, -0x2b50, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b7988, mugen-2 0x1b9428; cluster C07101
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07101(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07101, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47d8, 0x0, -0x2b48, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b8fc0, mugen-2 0x1baa60; cluster C07107
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07107(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07107, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47d0, 0x0, -0x2b40, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b92e0, mugen-2 0x1bad80; cluster C07112
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07112(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07112, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47c8, 0x0, -0x2b38, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b96d0, mugen-2 0x1bb170; cluster C07118
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07118(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07118, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47c0, 0x0, -0x2b30, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b9ab0, mugen-2 0x1bb550; cluster C07124
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07124(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07124, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47b8, 0x0, -0x2b28, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1bac68, mugen-2 0x1bc708; cluster C07131
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07131(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07131, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x47b0, 0x0, -0x2b20, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1c8c90, mugen-2 0x1ca730; cluster C07175
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07175(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07175, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4738, 0x0, -0x2aa8, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1ca0e8, mugen-2 0x1cbb88; cluster C07180
// a1 mismatch returns 1; otherwise return the LUI base and clear its signed-offset word only for a0 == 1.
int32_t Game_ClearWordOnEvent1FFFF_C07180(int64_t a0, int64_t a1)
{
    recordEventBranch(kAddr_Game_ClearWordOnEvent1FFFF_C07180, a1);
    if (a1 != 0xffff)
        return 1;
    const uint32_t base = GA2_EVENT_BASE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u);
    constexpr int32_t displacement = GA2_EVENT_DISP(-0x4730, 0x0, -0x2aa0, 0x0, 0x0);
    if (a0 == 1)
        ::ga2::store<uint32_t>(base + static_cast<uint32_t>(displacement), 0u);
    return static_cast<int32_t>(base);
}
#endif

GA2_END_DISC_NS
#undef GA2_EVENT_BASE
#undef GA2_EVENT_DISP
