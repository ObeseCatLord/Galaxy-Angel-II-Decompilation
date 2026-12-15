#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "ps2_runtime.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kChild = 0x00901000u;
constexpr uint32_t kStack = 0x00f00000u;
constexpr uint64_t kRa = 0x00101234u;
constexpr uint32_t kManager = 0x00b00000u;
constexpr uint32_t kRecords = 0x00b01000u;
constexpr uint32_t kKsegSelf = 0x80900000u;

uint64_t reg(const R5900Context &ctx, unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
}
void set(R5900Context &ctx, unsigned n, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[n], static_cast<int64_t>(value));
}
uint64_t sx(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

struct O2RuntimeEnv
{
    struct RestoreGlobals
    {
        uint8_t *const arena = ::ga2::g_arena;
        const ::ga2::Env env = ::ga2::g_env;
        ~RestoreGlobals()
        {
            ::ga2::g_arena = arena;
            ::ga2::g_env = env;
        }
    } restoreGlobals;
    PS2Runtime runtime;
    uint8_t *ram = nullptr;
    R5900Context *ctx = nullptr;
    bool ready = false;

    O2RuntimeEnv()
    {
        ready = runtime.memory().initialize();
        if (!ready)
            return;
        ram = runtime.memory().getRDRAM();
        resetScheduler();
    }

    void resetScheduler()
    {
        R5900Context seed{};
        seed.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // VF0.w = 1 for VU/vector instructions.
        seed.vu0_q = 1.0f;
        runtime.eeScheduler().reset(ram, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
        ctx = runtime.eeScheduler().currentContext();
        ready = ctx != nullptr;
        if (!ready)
            return;
        ::ga2::g_arena = ram;
        ::ga2::g_env = ::ga2::Env{ram, ctx, &runtime, 0u};
        clearRam();
    }

    void clearRam()
    {
        std::memset(ram, 0, PS2_RAM_SIZE);
    }

    bool bound()
    {
        return ready && ram && ctx && ::ga2::g_arena == ram && ::ga2::g_env.rdram == ram && ::ga2::g_env.ctx == ctx &&
               ::ga2::g_env.runtime == &runtime && runtime.eeScheduler().currentContext() == ctx;
    }
};

void enter(R5900Context &ctx, uint32_t entry)
{
    ctx = R5900Context{};
    for (unsigned n = 1; n < 32; ++n)
        set(ctx, n, 0xa5a5000000000000ull | (0x100u + n));
    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    ctx.vu0_q = 1.0f;
    for (unsigned f = 2u; f < 32u; ++f)
        ctx.f[f] = static_cast<float>(f) * 0.25f - 3.0f;
    set(ctx, 29u, kStack);
    set(ctx, 31u, kRa);
    ctx.pc = entry;
    ctx.branch_pc = 0x00100000u;
    ctx.in_delay_slot = true;
}

void checkReturn(const R5900Context &ctx, uint32_t entry, uint32_t jr)
{
    GA2T_CHECK(ctx.pc == kRa);
    GA2T_CHECK(ctx.branch_pc == entry + jr);
    GA2T_CHECK(!ctx.in_delay_slot);
    GA2T_CHECK(reg(ctx, 29u) == kStack);
    GA2T_CHECK(reg(ctx, 31u) == kRa);
}

void testClearCachePair(R5900Context &ctx)
{
    field<uint32_t>(gptr<void>(kSelf), 0x1c00u) = 0x11111111u;
    field<uint32_t>(gptr<void>(kSelf), 0x1c08u) = 0x22222222u;
    field<uint32_t>(gptr<void>(kSelf), 0x1c0cu) = 0x33333333u;
    enter(ctx, kAddr_Game_ClearResCacheAndInitPair_C03268);
    constexpr uint64_t fullSelf = 0xa5a5000000900000ull;
    set(ctx, 4u, fullSelf);
    Game_ClearResCacheAndInitPair_C03268(gptr<void>(kSelf));
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c00u) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c08u) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c0cu) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c10u) == 0x3e4ccccc);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c18u) == 0x3d872b02);
    GA2T_CHECK(reg(ctx, 2u) == fullSelf);
    GA2T_CHECK(reg(ctx, 1u) == 0x3d872b02u);
    GA2T_CHECK(reg(ctx, 3u) == 0xa5a5000000000103ull);
    GA2T_CHECK(reg(ctx, 4u) == fullSelf);
    GA2T_CHECK(reg(ctx, 31u) == kRa);
    GA2T_CHECK(ctx.f[0] == ::ga2::floatFromBits(0x3e4ccccc));
    GA2T_CHECK(ctx.f[1] == ::ga2::floatFromBits(0x3d872b02));
    GA2T_CHECK(ctx.f[2] == -2.5f && ctx.f[31] == 4.75f);
    GA2T_CHECK(ctx.vu0_vf[0][3] == 1.0f && ctx.vu0_q == 1.0f);
    GA2T_CHECK(reg(ctx, 16u) == 0xa5a5000000000110ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    GA2T_CHECK(ctx.pc == kRa && ctx.branch_pc == kAddr_Game_InitResCachePair_C03270 + 0x34u);
    GA2T_CHECK(!ctx.in_delay_slot);
}

void setupRecordManager()
{
    ::ga2::store<uint32_t>(kData_RecordMgr_2b68ec, kManager);
#if !GA2_DISC_IS(ZETTAI)
    field<int32_t>(gptr<void>(kManager), 0u) = 4;
#endif
    field<uint32_t>(gptr<void>(kManager), 4u) = kRecords;
    field<int32_t>(gptr<void>(kManager), 8u) = 10;
    field<int32_t>(gptr<void>(kManager), 0xcu) = 0x20;
    field<uint8_t>(gptr<void>(kRecords), 0x10u) = 20u;
    field<uint32_t>(gptr<void>(kRecords), 0x14u) = 0x1c0u;
    const uint32_t record = kRecords + 0x20u;
    field<uint8_t>(gptr<void>(record), 0x10u) = 20u;
    field<uint32_t>(gptr<void>(record), 0x14u) = 0x180u;
}

void testSetLinkedEffect(R5900Context &ctx)
{
    setupRecordManager();
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t keyOff = 0x60u, valueOff = 0x64u, resultOff = 0x68u, zeroOff = 0x6cu;
#else
    constexpr uint32_t keyOff = 0x5cu, valueOff = 0x60u, resultOff = 0x64u, zeroOff = 0x68u;
#endif
    enter(ctx, kAddr_Game_SetLinkedEffect_C03448);
    set(ctx, 4u, kSelf);
    set(ctx, 5u, 1u);
    set(ctx, 6u, 0xabcdef01u);
    Game_SetLinkedEffect_C03448(gptr<void>(kSelf), 1, 0xabcdef01u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), keyOff) == 1u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), valueOff) == 0xabcdef01u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), zeroOff) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), resultOff) == kRecords + 0x180u);
    checkReturn(ctx, kAddr_Game_SetLinkedEffect_C03448, 0x4cu);
    GA2T_CHECK(reg(ctx, 16u) == 0xa5a5000000000110ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kRa);
    GA2T_CHECK(reg(ctx, 2u) == sx(kRecords + 0x180u));
#if GA2_DISC_IS(ZETTAI)
    GA2T_CHECK(reg(ctx, 3u) == 1u && reg(ctx, 4u) == 20u);
    GA2T_CHECK(reg(ctx, 5u) == sx(kRecords + 0x20u) && reg(ctx, 6u) == sx(kRecords));
    GA2T_CHECK(ctx.lo == 0x20u && ctx.hi == 0u);
#else
    GA2T_CHECK(reg(ctx, 3u) == 20u && reg(ctx, 4u) == sx(kRecords + 0x20u));
    GA2T_CHECK(reg(ctx, 5u) == 1u && reg(ctx, 6u) == 1u && reg(ctx, 7u) == sx(kRecords));
    GA2T_CHECK(ctx.lo == 0x20u && ctx.hi == 0u);
#endif

    enter(ctx, kAddr_Game_SetLinkedEffect_C03448);
    set(ctx, 4u, kSelf);
    set(ctx, 5u, 0x0000000100000001ull);
    set(ctx, 6u, 0x2468ace0u);
    Game_SetLinkedEffect_C03448(gptr<void>(kSelf), 0x0000000100000001ll, 0x2468ace0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), keyOff) == 1u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), valueOff) == 0x2468ace0u);
#if GA2_DISC_IS(ZETTAI)
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), resultOff) == kRecords + 0x180u);
    GA2T_CHECK(reg(ctx, 2u) == sx(kRecords + 0x180u));
    GA2T_CHECK(reg(ctx, 3u) == 1u && reg(ctx, 5u) == sx(kRecords + 0x20u));
    GA2T_CHECK(ctx.lo == 0x20u && ctx.hi == 0u);
#else
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), resultOff) == kRecords + 0x1c0u);
    GA2T_CHECK(reg(ctx, 2u) == sx(kRecords + 0x1c0u));
    GA2T_CHECK(reg(ctx, 3u) == 20u && reg(ctx, 4u) == sx(kRecords));
    GA2T_CHECK(reg(ctx, 5u) == 0u && reg(ctx, 6u) == 1u && reg(ctx, 7u) == sx(kRecords));
    GA2T_CHECK(ctx.lo == 0u && ctx.hi == 0u);
#endif
    checkReturn(ctx, kAddr_Game_SetLinkedEffect_C03448, 0x4cu);

    enter(ctx, kAddr_Game_SetLinkedEffect_C03448);
    set(ctx, 4u, kSelf);
    set(ctx, 5u, sx(0xffffffffu));
    set(ctx, 6u, 0x76543210u);
    field<uint32_t>(gptr<void>(kSelf), 0x10u) = kChild;
    field<uint32_t>(gptr<void>(kChild), 0u) = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t childClear = 0xa0u;
    constexpr uint32_t resetJr = 0x28u;
#else
    constexpr uint32_t childClear = 0xacu;
    constexpr uint32_t resetJr = 0x34u;
#endif
    field<uint32_t>(gptr<void>(kChild), childClear) = 0xdeadbeefu;
    Game_SetLinkedEffect_C03448(gptr<void>(kSelf), -1, 0x76543210u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), keyOff) == 0xffffffffu);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), valueOff) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), resultOff) == 0u);
    GA2T_CHECK(reg(ctx, 29u) == kStack);
    GA2T_CHECK(reg(ctx, 31u) == kRa);
    GA2T_CHECK(ctx.pc == kRa);
    GA2T_CHECK(ctx.branch_pc == kAddr_Game_ResetLinkedEffect_C03449 + resetJr);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0u);
    GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), childClear) == 0xdeadbeefu);
}

void testParticlePredicate(R5900Context &ctx)
{
    auto self = gptr<void>(kSelf);
    field<uint32_t>(self, 0x20u) = 0u;
    field<uint32_t>(self, 0x28u) = 0u;
    enter(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511);
    set(ctx, 4u, kSelf);
    GA2T_CHECK(AdvMode_CParticleEffect_vfn_2_C03511(self) == 0u);
    checkReturn(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511, 0x60u);
    GA2T_CHECK(reg(ctx, 4u) == 0u);
    GA2T_CHECK(reg(ctx, 3u) == 0xa5a5000000000103ull);
    GA2T_CHECK(reg(ctx, 16u) == 0xa5a5000000000110ull);
    GA2T_CHECK(reg(ctx, 17u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0xa5a5000000000110ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);

    field<uint32_t>(self, 0x20u) = kChild;
    field<uint32_t>(gptr<void>(kChild), 0x1cu) = 0u;
    field<float>(gptr<void>(kChild), 0x20u) = 2.0f;
    field<float>(gptr<void>(kChild), 0x24u) = 1.0f;
    field<float>(self, 0x28u) = 5.0f;
    enter(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511);
    set(ctx, 4u, kSelf);
    GA2T_CHECK(AdvMode_CParticleEffect_vfn_2_C03511(self) == 0u);
    checkReturn(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511, 0x60u);
    GA2T_CHECK(reg(ctx, 4u) == kChild && reg(ctx, 3u) == 0u);
    GA2T_CHECK(reg(ctx, 16u) == 0xa5a5000000000110ull);
    GA2T_CHECK(reg(ctx, 17u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0xa5a5000000000110ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    GA2T_CHECK((ctx.fcr31 & 0x00800000u) == 0u);

    field<uint32_t>(gptr<void>(kChild), 0x1cu) = 7u;
    field<float>(self, 0x28u) = 0.0f;
    enter(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511);
    set(ctx, 4u, kSelf);
    GA2T_CHECK(AdvMode_CParticleEffect_vfn_2_C03511(self) == 1u);
    checkReturn(ctx, kAddr_AdvMode_CParticleEffect_vfn_2_C03511, 0x60u);
    GA2T_CHECK(reg(ctx, 4u) == kChild && reg(ctx, 3u) == 0u);
    GA2T_CHECK(reg(ctx, 16u) == 0xa5a5000000000110ull);
    GA2T_CHECK(reg(ctx, 17u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 0xa5a5000000000110ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 0xa5a5000000000111ull);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    GA2T_CHECK((ctx.fcr31 & 0x00800000u) != 0u);
    GA2T_CHECK(ctx.f[0] == 0.0f && ctx.f[1] == 0.0f);
}

void testTranspose(R5900Context &ctx)
{
    for (uint32_t i = 0; i < 16u; ++i)
        ::ga2::store<uint32_t>(kSelf + i * 4u, 0x3f000000u + i);
    const __m128i row0 = ::ga2::load128(kSelf), row1 = ::ga2::load128(kSelf + 0x10u);
    const __m128i row2 = ::ga2::load128(kSelf + 0x20u), row3 = ::ga2::load128(kSelf + 0x30u);
    const __m128i t4 = _mm_unpacklo_epi32(row0, row1), t5 = _mm_unpackhi_epi32(row0, row1);
    const __m128i t6 = _mm_unpacklo_epi32(row2, row3), t7 = _mm_unpackhi_epi32(row2, row3);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(::ga2::load128(kKsegSelf), row0)) == 0xffff);
    enter(ctx, kAddr_Common_TransposeMatrixInPlace_C00767);
    const uint64_t oldV0 = reg(ctx, 2u), oldV1 = reg(ctx, 3u);
    set(ctx, 4u, kKsegSelf);
    set(ctx, 5u, kKsegSelf);
    Common_TransposeMatrixInPlace_C00767(gptr<void>(kSelf));
    for (uint32_t row = 0; row < 4u; ++row)
        for (uint32_t col = 0; col < 4u; ++col)
            GA2T_CHECK(::ga2::load<uint32_t>(kSelf + 4u * (row * 4u + col)) == 0x3f000000u + col * 4u + row);
    const __m128i a = ::ga2::load128(kSelf), b = ::ga2::load128(kSelf + 0x10u);
    const __m128i c = ::ga2::load128(kSelf + 0x20u), d = ::ga2::load128(kSelf + 0x30u);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[8], a)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[9], b)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[10], c)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[11], d)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[12], t4)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[13], t5)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[14], t6)) == 0xffff);
    GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[15], t7)) == 0xffff);
    GA2T_CHECK(reg(ctx, 2u) == oldV0 && reg(ctx, 3u) == oldV1);
    GA2T_CHECK(reg(ctx, 4u) == kKsegSelf && reg(ctx, 5u) == kKsegSelf);
    GA2T_CHECK(reg(ctx, 6u) == 0xa5a5000000000106ull);
    GA2T_CHECK(reg(ctx, 7u) == 0xa5a5000000000107ull);
    GA2T_CHECK(ctx.vu0_vf[0][3] == 1.0f);
    checkReturn(ctx, kAddr_Common_TransposeMatrixInPlace_C00767, 0x14u);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
}
}

int runWCallO2()
{
    const int before = counters().failures;
    O2RuntimeEnv env;
    GA2T_CHECK(env.bound());
    if (!env.bound())
        return counters().failures - before;

    env.resetScheduler();
    GA2T_CHECK(env.bound());
    testClearCachePair(*env.ctx);
    env.resetScheduler();
    GA2T_CHECK(env.bound());
    testSetLinkedEffect(*env.ctx);
    env.resetScheduler();
    GA2T_CHECK(env.bound());
    testParticlePredicate(*env.ctx);
    env.resetScheduler();
    GA2T_CHECK(env.bound());
    testTranspose(*env.ctx);
    return counters().failures - before;
}
GA2T_REGISTER(runWCallO2);
}
GA2_END_DISC_NS
