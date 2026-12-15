#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
uint64_t reg(const R5900Context &ctx, unsigned index)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
}

void setReg(R5900Context &ctx, unsigned index, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[index], value);
}

struct RuntimeFixture
{
    ::ga2::Env savedEnv = ::ga2::g_env;
    uint8_t *savedArena = ::ga2::g_arena;
    PS2Runtime runtime;

    ~RuntimeFixture()
    {
        ::ga2::g_env = savedEnv;
        ::ga2::g_arena = savedArena;
    }
};

bool installRuntimeArena(RuntimeFixture &fixture, R5900Context *&ctx)
{
    using namespace ::ga2test;
    if (!fixture.runtime.memory().initialize())
    {
        GA2T_CHECK(false);
        return false;
    }

    auto *ram = fixture.runtime.memory().getRDRAM();
    ::ga2::g_arena = ram;
    ctx = &installContext();
    ::ga2::g_env.runtime = &fixture.runtime;
    ::ga2::g_env.rdram = ram;
    auto &scheduler = fixture.runtime.eeScheduler();
    scheduler.reset(ram, *ctx);
    scheduler.bindMainContextForSyscall(*ctx, ram);
    GA2T_CHECK(scheduler.currentContext() != nullptr);

    alignas(16) float vf0[4]{};
    _mm_store_ps(vf0, ctx->vu0_vf[0]);
    GA2T_CHECK(vf0[3] == 1.0f);

    constexpr uint32_t physical = 0x001d0000u;
    constexpr uint32_t kseg0 = 0x801d0000u;
    ::ga2::at<uint32_t>(physical) = 0x51a7c0deu;
    GA2T_CHECK(::ga2::at<uint32_t>(kseg0) == 0x51a7c0deu);
    return true;
}

void testStaticsAndFixString()
{
    using namespace ::ga2test;
    RuntimeFixture fixture;
    R5900Context *ctxPtr = nullptr;
    if (!installRuntimeArena(fixture, ctxPtr))
        return;
    auto &runtime = fixture.runtime;
    auto &ctx = *ctxPtr;

    constexpr uint32_t savedRa = 0x00123400u;
    constexpr uint64_t savedRaFull = 0x1234567800000000ull | savedRa;
    constexpr uint32_t stack = 0x0001e000u;
    constexpr uint32_t src = 0x00011000u;
    constexpr uint32_t dst = 0x00012000u;
    constexpr uint64_t savedS0 = 0x1111222233334444ull;
    constexpr uint64_t savedS1 = 0x5555666677778888ull;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t initFlag = 0x82fc00u, object = 0x82fb20u;
    constexpr uint32_t head = 0x82fc98u, sema = 0x2d25fcu, global = 0x82fc08u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t initFlag = 0x54d740u, object = 0x54d660u;
    constexpr uint32_t head = 0x54d7d8u, sema = 0x2eebfcu, global = 0x54d748u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t initFlag = 0x831880u, object = 0x8317a0u;
    constexpr uint32_t head = 0x831918u, sema = 0x2d40fcu, global = 0x831888u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t initFlag = 0x55bfc0u, object = 0x55bee0u;
    constexpr uint32_t head = 0x55c058u, sema = 0x2fccfcu, global = 0x55bfc8u;
#else
    constexpr uint32_t initFlag = 0x54ebc0u, object = 0x54eae0u;
    constexpr uint32_t head = 0x54ec58u, sema = 0x2efcbcu, global = 0x54ebc8u;
#endif

    // Already-initialized and first-initialization branches of C05523.
    ::ga2::at<uint32_t>(initFlag) = 1u;
    ctx.pc = kAddr_Libgcc_EhContextStatic;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    setReg(ctx, 4u, 0x4444555566667777ull);
    setReg(ctx, 5u, 0x5555666677778888ull);
    setReg(ctx, 6u, 0x6666777788889999ull);
    const auto already = Libgcc_EhContextStatic();
    GA2T_CHECK(already.addr == object && reg(ctx, 2u) == object);
    GA2T_CHECK(reg(ctx, 3u) == 1u && reg(ctx, 7u) == initFlag);
    GA2T_CHECK(reg(ctx, 4u) == 0x4444555566667777ull && reg(ctx, 5u) == 0x5555666677778888ull &&
               reg(ctx, 6u) == 0x6666777788889999ull);
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot && ctx.branch_pc == kAddr_Libgcc_EhContextStatic + 0x5cu);

    ::ga2::at<uint32_t>(initFlag) = 0u;
    std::memset(mem(object), 0xa5, 0xe0u);
    ctx.pc = kAddr_Libgcc_EhContextStatic;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    (void)Libgcc_EhContextStatic();
    GA2T_CHECK(::ga2::at<uint32_t>(initFlag) == 1u);
    GA2T_CHECK(::ga2::at<uint32_t>(object + 4u) == global);
    GA2T_CHECK(::ga2::at<uint32_t>(object + 0xacu) == 0u);
    GA2T_CHECK(::ga2::at<uint32_t>(head) == 0u);
    GA2T_CHECK(reg(ctx, 2u) == object && reg(ctx, 3u) == global && reg(ctx, 7u) == initFlag);
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot && ctx.branch_pc == kAddr_Libgcc_EhContextStatic + 0x5cu);

    // C06534: verify payload, length, per-disc vtable, and callee-saved return
    // state.
    std::memcpy(mem(src), "abc", 4u);
    ::ga2::at<uint16_t>(src + 0x20u) = 3u;
    ctx.pc = kAddr_Common_FixString30_Copy;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    setReg(ctx, 4u, dst);
    setReg(ctx, 5u, src);
    Common_FixString30_Copy(::ga2::gptr<void>(dst), ::ga2::gptr<const void>(src));
    GA2T_CHECK(std::memcmp(mem(dst), "abc", 4u) == 0);
    GA2T_CHECK(::ga2::at<uint16_t>(dst + 0x20u) == 3u);
    GA2T_CHECK(reg(ctx, 2u) == dst);
#if GA2_DISC_IS(ZETTAI)
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 0x24u) == 0x2d5be0u);
#elif GA2_DISC_IS(MUGEN_1)
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 0x24u) == 0x2f23f8u);
#elif GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 0x24u) == 0x2d7728u);
#elif GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 0x24u) == 0x300638u);
#else
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 0x24u) == 0x2f34b8u);
#endif
    GA2T_CHECK(reg(ctx, 3u) == 3u);
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot && ctx.branch_pc == kAddr_Common_FixString30_Copy + 0x44u);

    // C06535 equality branch: no memcpy call and no delay-slot length load.
    ctx.pc = kAddr_Common_FixString30_CopyRange28;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    setReg(ctx, 18u, 0x9999aaaabbbbccccull);
    setReg(ctx, 2u, 0x2222333344445555ull);
    setReg(ctx, 4u, dst);
    setReg(ctx, 5u, dst);
    setReg(ctx, 6u, src);
    Common_FixString30_CopyRange28(::ga2::gptr<void>(dst), ::ga2::gptr<void>(dst), ::ga2::gptr<const void>(src));
    GA2T_CHECK(reg(ctx, 2u) == 0x2222333344445555ull);
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1 && reg(ctx, 18u) == 0x9999aaaabbbbccccull);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot &&
               ctx.branch_pc == kAddr_Common_FixString30_CopyRange28 + 0x5cu);

    // C06535 one-element path: call, copy length, and return with all saved
    // registers restored.
    ::ga2::at<uint16_t>(src + 0x20u) = 2u;
    std::memcpy(mem(src), "xy\0", 3u);
    ctx.pc = kAddr_Common_FixString30_CopyRange28;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    setReg(ctx, 18u, 0x9999aaaabbbbccccull);
    setReg(ctx, 4u, dst);
    setReg(ctx, 5u, dst + 0x28u);
    setReg(ctx, 6u, src);
    Common_FixString30_CopyRange28(::ga2::gptr<void>(dst), ::ga2::gptr<void>(dst + 0x28u),
                                   ::ga2::gptr<const void>(src));
    GA2T_CHECK(std::memcmp(mem(dst), "xy\0", 3u) == 0);
    GA2T_CHECK(::ga2::at<uint16_t>(dst + 0x20u) == 2u);
    GA2T_CHECK(reg(ctx, 2u) == dst);
    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() >= 40u);
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1 && reg(ctx, 18u) == 0x9999aaaabbbbccccull);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot &&
               ctx.branch_pc == kAddr_Common_FixString30_CopyRange28 + 0x5cu);

    // C05558: valid semaphore path, node links at the previous head, and saved
    // frame restoration.
    ::ga2::at<uint32_t>(head) = 0u;
    const int32_t semaphoreId = runtime.eeScheduler().createSemaphore(1, 1, 0, 0);
    GA2T_CHECK(semaphoreId > 0);
    ::ga2::at<uint32_t>(sema) = static_cast<uint32_t>(semaphoreId);
    ctx.pc = kAddr_Libgcc_RegisterFrameInfoTable;
    setReg(ctx, 29u, stack);
    setReg(ctx, 31u, savedRaFull);
    setReg(ctx, 16u, savedS0);
    setReg(ctx, 17u, savedS1);
    setReg(ctx, 4u, src);
    setReg(ctx, 5u, dst);
    Libgcc_RegisterFrameInfoTable(::ga2::gptr<const void>(src), ::ga2::gptr<void>(dst));
    GA2T_CHECK(::ga2::at<uint32_t>(head) == dst);
    GA2T_CHECK(::ga2::at<uint32_t>(dst + 8u) == src && ::ga2::at<uint32_t>(dst + 0xcu) == src);
    GA2T_CHECK(::ga2::at<uint32_t>(dst) == 0u && ::ga2::at<uint32_t>(dst + 4u) == 0u &&
               ::ga2::at<uint32_t>(dst + 0x10u) == 0u && ::ga2::at<uint32_t>(dst + 0x14u) == 0u);
    GA2T_CHECK(runtime.eeScheduler().semaphore(semaphoreId)->count == 1);
    GA2T_CHECK(reg(ctx, 2u) == static_cast<uint32_t>(semaphoreId) && reg(ctx, 3u) == 0x42u &&
               reg(ctx, 4u) == static_cast<uint32_t>(semaphoreId));
    GA2T_CHECK(reg(ctx, 16u) == savedS0 && reg(ctx, 17u) == savedS1);
    GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == savedRaFull);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x20u) == savedS0);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x18u) == savedS1);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == savedRaFull);
    GA2T_CHECK(ctx.pc == savedRa && !ctx.in_delay_slot && ctx.branch_pc == kAddr_Libgcc_RegisterFrameInfoTable + 0x60u);
}
} // namespace

int runWCallO3()
{
    const int before = ::ga2test::counters().failures;
    testStaticsAndFixString();
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runWCallO3);
} // namespace tests
GA2_END_DISC_NS
