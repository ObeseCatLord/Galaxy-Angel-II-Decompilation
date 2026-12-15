#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"
#include "test_support.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
namespace
{
constexpr uint32_t kSelf = 0x00900000u, kTable = 0x00a00000u, kGame = 0x00b00000u;
constexpr uint32_t kReturn = 0x00123450u;
constexpr uint32_t kStack = 0x01fc0000u;

struct RestoreTestGlobals
{
    uint8_t *arena = ::ga2::g_arena;
    ::ga2::Env env = ::ga2::g_env;
    decltype(::ga2::abi::g_checkpointService) checkpointService = ::ga2::abi::g_checkpointService;

    ~RestoreTestGlobals()
    {
        ::ga2::abi::g_checkpointService = checkpointService;
        ::ga2::g_env = env;
        ::ga2::g_arena = arena;
    }
};

void p32(uint32_t a, uint32_t v)
{
    ::ga2::at<uint32_t>(a) = v;
}
void pfloat(uint32_t a, float v)
{
    ::ga2::at<float>(a) = v;
}
uint32_t g32(uint32_t a)
{
    return ::ga2::at<uint32_t>(a);
}
uint64_t reg(const R5900Context &ctx, unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
}
void set64(R5900Context &ctx, unsigned n, uint64_t v)
{
    ::ga2::abi::setScalarReg(ctx.r[n], v);
}
void seedGuest(R5900Context &ctx, uint32_t entry)
{
    ctx = R5900Context{};
    ctx.pc = entry;
    ctx.branch_pc = 0x76543210u;
    set64(ctx, 29u, kStack);
    set64(ctx, 31u, kReturn);
    set64(ctx, 16u, 0x1122334455667780ull);
    set64(ctx, 17u, 0x2233445566778810ull);
    set64(ctx, 18u, 0x3344556677881020ull);
    ctx.f[20] = 19.25f;
}
}

int runCallO6()
{
    const RestoreTestGlobals restore;
    const int before = counters().failures;
    ::ga2::g_env.ctx = nullptr;
    ::ga2::g_env.runtime = nullptr;
    installArena();

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // Exercise both the conditional seek and untouched-stream paths.
    for (unsigned i = 0; i < 4; ++i)
    {
        installArena();
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kTable + 0x104u, static_cast<uint32_t>(i * 0x10u));
        ::ga2::at<int8_t>(kTable + 0x102u) = static_cast<int8_t>(i & 1u ? 0x31 : 0x22);
        p32(kData_GamePtr_2cca6c, kGame);
#if GA2_DISC_IS(EIGOU_1)
        p32(kGame + 0x4f8u, i & 1u ? 0x31u : 0x7fu);
#else
        p32(kGame + 0x458u, i & 1u ? 0x31u : 0x7fu);
#endif
        Game_SeekStreamIfIndexedByteMatches_C02915(::ga2::gptr<void>(kSelf));
        GA2T_CHECK(g32(kTable + 0x10u) == (i & 1u ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i & 1u ? 0x500u + i * 0x10u : kTable + 0x100u));
    }

    // Native-entry path: subsequent child calls resume at PCs inside the
    // wrapper and must retain each child's final scalar-register effects.
    for (unsigned i = 0; i < 2; ++i)
    {
        installArena();
        auto &ctx = installContext();
        seedGuest(ctx, kAddr_Game_SeekStreamIfIndexedByteMatches_C02915);
        set64(ctx, 4u, kSelf);
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kTable + 0x104u, 0x30u);
        ::ga2::at<int8_t>(kTable + 0x102u) = static_cast<int8_t>(i ? 0x31 : 0x22);
        p32(kData_GamePtr_2cca6c, kGame);
#if GA2_DISC_IS(EIGOU_1)
        p32(kGame + 0x4f8u, i ? 0x31u : 0x7fu);
#else
        p32(kGame + 0x458u, i ? 0x31u : 0x7fu);
#endif
        Game_SeekStreamIfIndexedByteMatches_C02915(::ga2::gptr<void>(kSelf));
        GA2T_CHECK(g32(kTable + 0x10u) == (i ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i ? 0x530u : kTable + 0x100u));
        GA2T_CHECK(reg(ctx, 2u) == 0u && reg(ctx, 3u) == (i ? kTable : kTable + 0x100u));
        GA2T_CHECK(reg(ctx, 4u) == kSelf && reg(ctx, 5u) == (i ? 0x30u : 0u));
        GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667780ull && reg(ctx, 17u) == 0x2233445566778810ull);
        GA2T_CHECK(reg(ctx, 29u) == kStack && reg(ctx, 31u) == kReturn);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_SeekStreamIfIndexedByteMatches_C02915 + 0x58u);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0x1122334455667780ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0x2233445566778810ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
    }
#endif

#if GA2_DISC_IS(EIGOU_1)
    for (unsigned i = 0; i < 4; ++i)
    {
        installArena();
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kTable + 0x104u, 0x3u);
        p32(kTable + 0x108u, 0x44u);
        p32(kSelf + 0xe0u, i & 1u ? 1u : 4u);
        Game_SeekStreamIfMaskMatches_C02936(::ga2::gptr<uint32_t>(kSelf), ::ga2::gptr<void>(kSelf));
        GA2T_CHECK(g32(kTable + 0x10u) == (i & 1u ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i & 1u ? 0x544u : kTable + 0x100u));
    }

    for (unsigned i = 0; i < 2; ++i)
    {
        installArena();
        auto &ctx = installContext();
        seedGuest(ctx, kAddr_Game_SeekStreamIfMaskMatches_C02936);
        set64(ctx, 4u, kSelf);
        set64(ctx, 5u, kSelf);
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kTable + 0x104u, 3u);
        p32(kTable + 0x108u, 0x44u);
        p32(kSelf + 0xe0u, i ? 1u : 4u);
        Game_SeekStreamIfMaskMatches_C02936(::ga2::gptr<uint32_t>(kSelf), ::ga2::gptr<void>(kSelf));
        GA2T_CHECK(g32(kTable + 0x10u) == (i ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i ? 0x544u : kTable + 0x100u));
        GA2T_CHECK(reg(ctx, 2u) == 0u && reg(ctx, 3u) == (i ? kTable : 0u));
        GA2T_CHECK(reg(ctx, 4u) == kSelf && reg(ctx, 5u) == (i ? 0x44u : 1u));
        GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667780ull && reg(ctx, 17u) == 0x2233445566778810ull);
        GA2T_CHECK(reg(ctx, 29u) == kStack && reg(ctx, 31u) == kReturn);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_SeekStreamIfMaskMatches_C02936 + 0x5cu);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0x1122334455667780ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0x2233445566778810ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
    }
#endif

    // Three independent table reads, with output reachable through the original two-pointer chain.
    for (unsigned i = 0; i < 2; ++i)
    {
        installArena();
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kData_ObjPtr_2b6640, kGame);
        p32(kGame + 0xcu, kGame + 0x40u);
        p32(kGame + 0x40u, kGame + 0x80u);
        pfloat(kTable + 0x104u, 1.25f + static_cast<float>(i));
        pfloat(kTable + 0x108u, 2.5f + static_cast<float>(i));
        pfloat(kTable + 0x10cu, 4.0f + static_cast<float>(i));
        GA2T_CHECK(Game_CopyTableFloatsToGlobal_C02884(::ga2::gptr<uint32_t>(kSelf)) == 0u);
        GA2T_CHECK(::ga2::at<float>(kGame + 0x80u) == 1.25f + static_cast<float>(i));
        GA2T_CHECK(::ga2::at<float>(kGame + 0x84u) == 2.5f + static_cast<float>(i));
        GA2T_CHECK(::ga2::at<float>(kGame + 0x88u) == 4.0f + static_cast<float>(i));
    }

    for (unsigned i = 0; i < 2; ++i)
    {
        installArena();
        auto &ctx = installContext();
        seedGuest(ctx, kAddr_Game_CopyTableFloatsToGlobal_C02884);
        set64(ctx, 4u, kSelf);
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kData_ObjPtr_2b6640, kGame);
        p32(kGame + 0xcu, kGame + 0x40u);
        p32(kGame + 0x40u, kGame + 0x80u);
        pfloat(kTable + 0x104u, 1.25f + static_cast<float>(i));
        pfloat(kTable + 0x108u, 2.5f + static_cast<float>(i));
        pfloat(kTable + 0x10cu, 4.0f + static_cast<float>(i));
        GA2T_CHECK(Game_CopyTableFloatsToGlobal_C02884(::ga2::gptr<uint32_t>(kSelf)) == 0u);
        GA2T_CHECK(::ga2::at<float>(kGame + 0x80u) == 1.25f + static_cast<float>(i));
        GA2T_CHECK(::ga2::at<float>(kGame + 0x84u) == 2.5f + static_cast<float>(i));
        GA2T_CHECK(::ga2::at<float>(kGame + 0x88u) == 4.0f + static_cast<float>(i));
        GA2T_CHECK(reg(ctx, 2u) == 0u && reg(ctx, 3u) == kTable + 0x100u && reg(ctx, 4u) == kSelf);
        GA2T_CHECK(reg(ctx, 5u) == kTable + 0x108u);
        GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667780ull && reg(ctx, 17u) == 0x2233445566778810ull);
        GA2T_CHECK(reg(ctx, 29u) == kStack && reg(ctx, 31u) == kReturn);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_CopyTableFloatsToGlobal_C02884 + 0x60u);
        GA2T_CHECK(ctx.f[0] == 4.0f + static_cast<float>(i) && ctx.f[20] == 19.25f);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0x1122334455667780ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0x2233445566778810ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    for (unsigned i = 0; i < 4; ++i)
    {
        installArena();
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kData_GamePtr_2cca6c, kGame);
#if GA2_DISC_IS(EIGOU_1)
        pfloat(kGame + 0xba4u, 2.0f);
#else
        pfloat(kGame + 0xa98u, 2.0f);
#endif
        pfloat(kTable + 0x104u, i & 1u ? 1.0f : 3.0f);
        p32(kTable + 0x108u, 0x80u);
        p32(kTable + 0x10cu, 0u);
        (void)Game_SeekStreamIfTableFloat0Le_C02920(::ga2::gptr<uint32_t>(kSelf));
        GA2T_CHECK(g32(kTable + 0x10u) == (i & 1u ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i & 1u ? 0x580u : kTable + 0x100u));
    }

    for (unsigned i = 0; i < 2; ++i)
    {
        installArena();
        auto &ctx = installContext();
        seedGuest(ctx, kAddr_Game_SeekStreamIfTableFloat0Le_C02920);
        set64(ctx, 4u, kSelf);
        p32(kSelf, kTable);
        p32(kTable + 4u, 0x500u);
        p32(kTable + 8u, kTable + 0x100u);
        p32(kTable + 0x10u, 0xccccccccu);
        p32(kData_GamePtr_2cca6c, kGame);
#if GA2_DISC_IS(EIGOU_1)
        pfloat(kGame + 0xba4u, 2.0f);
#else
        pfloat(kGame + 0xa98u, 2.0f);
#endif
        pfloat(kTable + 0x104u, i ? 1.0f : 3.0f);
        p32(kTable + 0x108u, 0x80u);
        GA2T_CHECK(Game_SeekStreamIfTableFloat0Le_C02920(::ga2::gptr<uint32_t>(kSelf)) == 0u);
        GA2T_CHECK(g32(kTable + 0x10u) == (i ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(kTable + 8u) == (i ? 0x580u : kTable + 0x100u));
        GA2T_CHECK(reg(ctx, 2u) == 0u && reg(ctx, 3u) == (i ? kTable : kTable + 0x100u));
        GA2T_CHECK(reg(ctx, 4u) == kSelf && reg(ctx, 5u) == (i ? 0x80u : 1u));
        GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667780ull && reg(ctx, 29u) == kStack && reg(ctx, 31u) == kReturn);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_SeekStreamIfTableFloat0Le_C02920 + 0x60u);
        GA2T_CHECK(ctx.f[0] == (i ? 1.0f : 3.0f) && ctx.f[20] == 19.25f);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0x1122334455667780ull);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == kReturn);
        GA2T_CHECK(::ga2::load<float>(kStack - 0x10u) == 19.25f);
    }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    for (unsigned i = 0; i < 4; ++i)
    {
        installArena();
        auto &ctx = installContext();
        ctx.pc = 0u;
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        p32(kSelf + 0x168u, i & 1u ? 10u : 0u);
        p32(kSelf + 0x650u, 0xccccccccu);
        p32(kSelf + 0x654u, 0xddddddddu);
        p32(0x00c00000u, 0xccccccccu);
        p32(0x00c00004u, 0xddddddddu);
        Game_ClearRangeWordsWhenTen_C06924(::ga2::gptr<void>(kSelf), ::ga2::gptr<void>(0x00c00000u), 1);
        GA2T_CHECK(g32(0x00c00000u) == (i & 1u ? 0u : 0xccccccccu));
        GA2T_CHECK(g32(0x00c00004u) == 0xddddddddu);
        if (i & 1u)
        {
            // The typed wrapper reaches C02355 once. Its single iteration updates a1/a2,
            // then the leaf's JR returns through the seeded ra without spinning.
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[5])) == 0x00c00004u);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[6])) == 0u);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31])) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_ClearWordArray_C02355 + 0x1cu);
            GA2T_CHECK(!ctx.in_delay_slot);
        }
        else
        {
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[5])) == 0u);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[6])) == 0u);
            GA2T_CHECK(ctx.pc == 0u && ctx.branch_pc == 0u);
        }
        ::ga2::g_env.ctx = nullptr;
    }

    installArena();
    auto &clearCtx = installContext();
    seedGuest(clearCtx, kAddr_Game_ClearRangeWordsWhenTen_C06924);
    set64(clearCtx, 4u, kSelf);
    set64(clearCtx, 5u, 0x00c00000u);
    set64(clearCtx, 6u, 1u);
    p32(kSelf + 0x168u, 10u);
    p32(kSelf + 0x650u, 0xccccccccu);
    p32(0x00c00000u, 0xddddddddu);
    p32(0x00c00004u, 0xeeeeeeeeu);
    Game_ClearRangeWordsWhenTen_C06924(::ga2::gptr<void>(kSelf), ::ga2::gptr<void>(0x00c00000u), 1);
    GA2T_CHECK(g32(kSelf + 0x650u) == 0xccccccccu);
    GA2T_CHECK(g32(0x00c00000u) == 0u && g32(0x00c00004u) == 0xeeeeeeeeu);
    GA2T_CHECK(reg(clearCtx, 2u) == 0u && reg(clearCtx, 4u) == kSelf + 0x650u);
    GA2T_CHECK(reg(clearCtx, 5u) == 0x00c00004u && reg(clearCtx, 6u) == 0u);
    GA2T_CHECK(reg(clearCtx, 16u) == 0x1122334455667780ull);
    GA2T_CHECK(reg(clearCtx, 17u) == 0x2233445566778810ull);
    GA2T_CHECK(reg(clearCtx, 18u) == 0x3344556677881020ull);
    GA2T_CHECK(reg(clearCtx, 29u) == kStack && reg(clearCtx, 31u) == kReturn);
    GA2T_CHECK(clearCtx.pc == kReturn && clearCtx.branch_pc == kAddr_Game_ClearRangeWordsWhenTen_C06924 + 0x50u);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0x1122334455667780ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0x2233445566778810ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == 0x3344556677881020ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kReturn);
#endif

    for (unsigned i = 0; i < 8; ++i)
    {
        installArena();
        const uint64_t state = 0x1234567800000001ull + static_cast<uint64_t>(i) * 0x102030405ull;
        ::ga2::at<uint64_t>(kSelf) = state;
        const uint64_t next = state * 0x5851f42d4c957f2dull + 1u;
        const uint32_t want = static_cast<uint32_t>((next >> 32u) & 0x7fffffffu);
        GA2T_CHECK(Game_NextRandom31_C03783(::ga2::gptr<uint64_t>(kSelf)) == want);
        GA2T_CHECK(::ga2::at<uint64_t>(kSelf) == next);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runCallO6);
}
GA2_END_DISC_NS
