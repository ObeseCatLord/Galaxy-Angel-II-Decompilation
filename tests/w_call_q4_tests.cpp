#include "ga2/data_addr_wave_t22.h"
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
constexpr uint32_t kStack = 0x00f00000u;
constexpr uint64_t kRa = 0x8877665500101230ull;
constexpr uint64_t kS0 = 0x12345678abcdef01ull;

uint64_t reg(const R5900Context &ctx, unsigned index)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
}

uint64_t sx(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

void set(R5900Context &ctx, unsigned index, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[index], value);
}

struct RuntimeEnv
{
    uint8_t *oldArena = ::ga2::g_arena;
    ::ga2::Env oldEnv = ::ga2::g_env;
    PS2Runtime runtime;
    uint8_t *ram = nullptr;
    R5900Context *ctx = nullptr;
    bool ready = false;

    RuntimeEnv()
    {
        ready = runtime.memory().initialize();
        if (!ready)
            return;
        ram = runtime.memory().getRDRAM();
        R5900Context seed{};
        runtime.eeScheduler().reset(ram, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
        ctx = runtime.eeScheduler().currentContext();
        if (!ctx)
        {
            ready = false;
            return;
        }
        ::ga2::g_arena = ram;
        ::ga2::g_env.rdram = ram;
        ::ga2::g_env.ctx = ctx;
        ::ga2::g_env.runtime = &runtime;
    }

    ~RuntimeEnv()
    {
        ::ga2::g_arena = oldArena;
        ::ga2::g_env = oldEnv;
    }
};

struct Case
{
    uint32_t entry;
    uint32_t object;
    uint32_t name;
    uint32_t parent;
    uint32_t ancestor;
    uint32_t jrOffset;
    ::ga2::gptr<void> (*fn)();
    bool derived;
};

void runCase(const Case &test, bool parentInitialized, bool ancestorInitialized)
{
    RuntimeEnv env;
    GA2T_CHECK(env.ready);
    if (!env.ready)
        return;
    R5900Context &ctx = *env.ctx;
    ::ga2::store<uint32_t>(test.object, 0u);
    if (test.parent)
        ::ga2::store<uint32_t>(test.parent, parentInitialized ? 0xabcdu : 0u);
    if (test.ancestor)
        ::ga2::store<uint32_t>(test.ancestor, ancestorInitialized ? 0xdef0u : 0u);

    ctx = R5900Context{};
    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    ctx.vu0_q = 1.0f;
    for (unsigned i = 1; i < 32; ++i)
        set(ctx, i, 0xa5a5000000000000ull | (uint64_t(i) << 16) | i);
    set(ctx, 16u, kS0);
    set(ctx, 29u, kStack);
    set(ctx, 31u, kRa);
    ctx.pc = test.entry;
    ctx.branch_pc = 0x76543210u;
    ctx.in_delay_slot = false;

    const uint64_t cycles = env.runtime.eeScheduler().eeCycleCount();
    test.fn();

    constexpr uint32_t derivedVtables[]{0x002d66b0u, 0x002f2ec8u, 0x002d81f8u, 0x00301108u, 0x002f3f88u};
    GA2T_CHECK(::ga2::load<uint32_t>(test.object) == test.name);
    GA2T_CHECK(::ga2::load<uint32_t>(test.object + 4u) ==
               (test.derived ? derivedVtables[GA2_DISC] : kData_VtblUserTypeInfo_2d66e0));
    if (test.derived)
        GA2T_CHECK(::ga2::load<uint32_t>(test.object + 8u) == test.parent);
    GA2T_CHECK(reg(ctx, 2u) == sx(test.object));
    GA2T_CHECK(reg(ctx, 4u) == sx(test.object));
    GA2T_CHECK(reg(ctx, 5u) == sx(test.name));
    if (test.derived)
        GA2T_CHECK(reg(ctx, 6u) == sx(test.parent));
    GA2T_CHECK(reg(ctx, 16u) == kS0);
    GA2T_CHECK(reg(ctx, 29u) == kStack);
    GA2T_CHECK(reg(ctx, 31u) == kRa);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kS0);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kRa);
    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kRa));
    GA2T_CHECK(ctx.branch_pc == test.entry + test.jrOffset);
    GA2T_CHECK(!ctx.in_delay_slot);
    const uint64_t nestedCycles =
        test.derived && !parentInitialized ? (test.ancestor ? 16u + (ancestorInitialized ? 0u : 8u) : 8u) : 0u;
    GA2T_CHECK(env.runtime.eeScheduler().eeCycleCount() - cycles == (test.derived ? 16u + nestedCycles : 8u));

    // A second call takes the already-initialized branch: no constructor calls or charged blocks.
    const uint32_t savedWord = ::ga2::load<uint32_t>(test.object + 4u);
    const uint64_t cycles2 = env.runtime.eeScheduler().eeCycleCount();
    set(ctx, 4u, 0x1111222233334444ull);
    set(ctx, 5u, 0x5555666677778888ull);
    set(ctx, 6u, 0x9999aaaabbbbccccull);
    ctx.pc = test.entry;
    ctx.branch_pc = 0x76543210u;
    ctx.in_delay_slot = false;
    test.fn();
    GA2T_CHECK(::ga2::load<uint32_t>(test.object + 4u) == savedWord);
    GA2T_CHECK(reg(ctx, 2u) == sx(test.object));
    GA2T_CHECK(reg(ctx, 3u) == sx(::ga2::load<uint32_t>(test.object)));
    GA2T_CHECK(reg(ctx, 4u) == (test.derived ? 0x1111222233334444ull : sx(test.object)));
    GA2T_CHECK(reg(ctx, 5u) == 0x5555666677778888ull);
    GA2T_CHECK(reg(ctx, 6u) == 0x9999aaaabbbbccccull);
    GA2T_CHECK(reg(ctx, 29u) == kStack);
    GA2T_CHECK(reg(ctx, 31u) == kRa);
    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kRa));
    GA2T_CHECK(ctx.branch_pc == test.entry + test.jrOffset);
    GA2T_CHECK(!ctx.in_delay_slot);
    GA2T_CHECK(env.runtime.eeScheduler().eeCycleCount() == cycles2);
}
}

int runCallQ4Tests()
{
    const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(ZETTAI)
    const Case cases[] = {
        {0x00286d70u, 0x00838c88u, 0x002deb68u, 0x004e6488u, 0u, 0x48u, &Common_DerivedTypeInfo_C06302, true},
        {0x00283a78u, 0x00837a00u, 0x002da060u, 0x004e64c8u, 0u, 0x48u, &Common_DerivedTypeInfo_C06182, true},
        {0x00283ad8u, 0x004e64f0u, 0x002da080u, 0u, 0u, 0x38u, &Common_TypeInfo_C06187, false},
        {0x00290810u, 0x004e65b0u, 0x002e4330u, 0u, 0u, 0x38u, &Common_TypeInfo_C06315, false},
        {0x002901d0u, 0x00838eb8u, 0x002e3138u, 0x00838d68u, 0x004e64f8u, 0x48u, &Common_DerivedTypeInfo_C06495, true},
        {0x00290618u, 0x00838f28u, 0x002e3740u, 0x00838d68u, 0x004e64f8u, 0x48u, &Common_DerivedTypeInfo_C06510, true},
    };
#elif GA2_DISC_IS(MUGEN_1)
    const Case cases[] = {
        {0x002a2d00u, 0x005567d8u, 0x002fb6b8u, 0x00504008u, 0u, 0x48u, &Common_DerivedTypeInfo_C06302, true},
        {0x0029f5d8u, 0x00555540u, 0x002f6870u, 0x00504048u, 0u, 0x48u, &Common_DerivedTypeInfo_C06182, true},
        {0x0029f870u, 0x00504070u, 0x002f6890u, 0u, 0u, 0x38u, &Common_TypeInfo_C06187, false},
        {0x002a30a8u, 0x005040f8u, 0x002fbac8u, 0u, 0u, 0x38u, &Common_TypeInfo_C06315, false},
        {0x002ac708u, 0x00556a08u, 0x00300688u, 0x005568d8u, 0x00504078u, 0x48u, &Common_DerivedTypeInfo_C06495, true},
        {0x002acb40u, 0x00556a78u, 0x00300cb0u, 0x005568d8u, 0x00504078u, 0x48u, &Common_DerivedTypeInfo_C06510, true},
    };
#elif GA2_DISC_IS(MUGEN_2)
    const Case cases[] = {
        {0x00288830u, 0x0083a908u, 0x002e0718u, 0x004e8108u, 0u, 0x48u, &Common_DerivedTypeInfo_C06302, true},
        {0x00285538u, 0x00839680u, 0x002dbbe0u, 0x004e8148u, 0u, 0x48u, &Common_DerivedTypeInfo_C06182, true},
        {0x00285598u, 0x004e8170u, 0x002dbc00u, 0u, 0u, 0x38u, &Common_TypeInfo_C06187, false},
        {0x00292320u, 0x004e8230u, 0x002e5fd0u, 0u, 0u, 0x38u, &Common_TypeInfo_C06315, false},
        {0x00291ce0u, 0x0083ab48u, 0x002e4dd8u, 0x0083a9f8u, 0x004e8178u, 0x48u, &Common_DerivedTypeInfo_C06495, true},
        {0x00292128u, 0x0083abb8u, 0x002e53e0u, 0x0083a9f8u, 0x004e8178u, 0x48u, &Common_DerivedTypeInfo_C06510, true},
    };
#elif GA2_DISC_IS(EIGOU_1)
    const Case cases[] = {
        {0x002afc50u, 0x00565078u, 0x00309aa8u, 0x00512888u, 0u, 0x48u, &Common_DerivedTypeInfo_C06302, true},
        {0x002ac358u, 0x00563dc0u, 0x00304af0u, 0x005128c8u, 0u, 0x48u, &Common_DerivedTypeInfo_C06182, true},
        {0x002ac5f0u, 0x005128f0u, 0x00304b10u, 0u, 0u, 0x38u, &Common_TypeInfo_C06187, false},
        {0x002b0018u, 0x00512978u, 0x00309e80u, 0u, 0u, 0x38u, &Common_TypeInfo_C06315, false},
        {0x002ba750u, 0x005652a8u, 0x0030ec28u, 0x00565178u, 0x005128f8u, 0x48u, &Common_DerivedTypeInfo_C06495, true},
        {0x002bab88u, 0x00565318u, 0x0030f250u, 0x00565178u, 0x005128f8u, 0x48u, &Common_DerivedTypeInfo_C06510, true},
    };
#else
    const Case cases[] = {
        {0x002a3d80u, 0x00557c58u, 0x002fcad8u, 0x00505488u, 0u, 0x48u, &Common_DerivedTypeInfo_C06302, true},
        {0x002a0658u, 0x005569c0u, 0x002f7970u, 0x005054c8u, 0u, 0x48u, &Common_DerivedTypeInfo_C06182, true},
        {0x002a08f0u, 0x005054f0u, 0x002f7990u, 0u, 0u, 0x38u, &Common_TypeInfo_C06187, false},
        {0x002a4128u, 0x00505578u, 0x002fcee0u, 0u, 0u, 0x38u, &Common_TypeInfo_C06315, false},
        {0x002ad788u, 0x00557e88u, 0x00301ab8u, 0x00557d58u, 0x005054f8u, 0x48u, &Common_DerivedTypeInfo_C06495, true},
        {0x002adbc0u, 0x00557ef8u, 0x003020e0u, 0x00557d58u, 0x005054f8u, 0x48u, &Common_DerivedTypeInfo_C06510, true},
    };
#endif
    for (const Case &test : cases)
    {
        runCase(test, false, false);
        if (test.derived)
        {
            runCase(test, true, false);
            if (test.ancestor)
                runCase(test, false, true);
        }
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runCallQ4Tests);
}
GA2_END_DISC_NS
