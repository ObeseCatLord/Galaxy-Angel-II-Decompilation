#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
namespace
{
struct Case
{
    ::ga2::gptr<void> (*fn)();
    uint32_t pc, obj, epilogue, name, parent;
    bool derived;
};
#if GA2_DISC_IS(ZETTAI)
constexpr Case cases[] = {
    {&Common_TypeInfo_C06194, kAddr_Common_TypeInfo_C06194, 0x4e6518u, 0x38u, 0x2da1b0u, 0u, false},
    {&Common_TypeInfo_C06195, kAddr_Common_TypeInfo_C06195, 0x4e6520u, 0x38u, 0x2da1d0u, 0u, false},
    {&Common_TypeInfo_C06154, kAddr_Common_TypeInfo_C06154, 0x4e64d0u, 0x38u, 0x2d9f68u, 0u, false},
    {&Common_TypeInfo_C06508, kAddr_Common_TypeInfo_C06508, 0x838f18u, 0x48u, 0x2e3710u, 0x838d68u, true},
    {&Common_TypeInfo_C06515, kAddr_Common_TypeInfo_C06515, 0x838f48u, 0x48u, 0x2e3d78u, 0x838d68u, true},
    {&Common_TypeInfo_C06500, kAddr_Common_TypeInfo_C06500, 0x838ed8u, 0x48u, 0x2e32e8u, 0x838d68u, true}};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Case cases[] = {
    {&Common_TypeInfo_C06194, kAddr_Common_TypeInfo_C06194, 0x504098u, 0x38u, 0x2f69c0u, 0u, false},
    {&Common_TypeInfo_C06195, kAddr_Common_TypeInfo_C06195, 0x5040a0u, 0x38u, 0x2f69e0u, 0u, false},
    {&Common_TypeInfo_C06154, kAddr_Common_TypeInfo_C06154, 0x504050u, 0x38u, 0x2f6778u, 0u, false},
    {&Common_TypeInfo_C06508, kAddr_Common_TypeInfo_C06508, 0x556a68u, 0x48u, 0x300c30u, 0x5568d8u, true},
    {&Common_TypeInfo_C06515, kAddr_Common_TypeInfo_C06515, 0x556a98u, 0x48u, 0x300e40u, 0x5568d8u, true},
    {&Common_TypeInfo_C06500, kAddr_Common_TypeInfo_C06500, 0x556a28u, 0x48u, 0x300878u, 0x5568d8u, true}};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Case cases[] = {
    {&Common_TypeInfo_C06194, kAddr_Common_TypeInfo_C06194, 0x4e8198u, 0x38u, 0x2dbd30u, 0u, false},
    {&Common_TypeInfo_C06195, kAddr_Common_TypeInfo_C06195, 0x4e81a0u, 0x38u, 0x2dbd50u, 0u, false},
    {&Common_TypeInfo_C06154, kAddr_Common_TypeInfo_C06154, 0x4e8150u, 0x38u, 0x2dbae8u, 0u, false},
    {&Common_TypeInfo_C06508, kAddr_Common_TypeInfo_C06508, 0x83aba8u, 0x48u, 0x2e53b0u, 0x83a9f8u, true},
    {&Common_TypeInfo_C06515, kAddr_Common_TypeInfo_C06515, 0x83abd8u, 0x48u, 0x2e5a18u, 0x83a9f8u, true},
    {&Common_TypeInfo_C06500, kAddr_Common_TypeInfo_C06500, 0x83ab68u, 0x48u, 0x2e4f88u, 0x83a9f8u, true}};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Case cases[] = {
    {&Common_TypeInfo_C06194, kAddr_Common_TypeInfo_C06194, 0x512918u, 0x38u, 0x304c40u, 0u, false},
    {&Common_TypeInfo_C06195, kAddr_Common_TypeInfo_C06195, 0x512920u, 0x38u, 0x304c60u, 0u, false},
    {&Common_TypeInfo_C06154, kAddr_Common_TypeInfo_C06154, 0x5128d0u, 0x38u, 0x3049f8u, 0u, false},
    {&Common_TypeInfo_C06508, kAddr_Common_TypeInfo_C06508, 0x565308u, 0x48u, 0x30f1d0u, 0x565178u, true},
    {&Common_TypeInfo_C06515, kAddr_Common_TypeInfo_C06515, 0x565338u, 0x48u, 0x30f448u, 0x565178u, true},
    {&Common_TypeInfo_C06500, kAddr_Common_TypeInfo_C06500, 0x5652c8u, 0x48u, 0x30ee18u, 0x565178u, true}};
#else
constexpr Case cases[] = {
    {&Common_TypeInfo_C06194, kAddr_Common_TypeInfo_C06194, 0x505518u, 0x38u, 0x2f7ac0u, 0u, false},
    {&Common_TypeInfo_C06195, kAddr_Common_TypeInfo_C06195, 0x505520u, 0x38u, 0x2f7ae0u, 0u, false},
    {&Common_TypeInfo_C06154, kAddr_Common_TypeInfo_C06154, 0x5054d0u, 0x38u, 0x2f7878u, 0u, false},
    {&Common_TypeInfo_C06508, kAddr_Common_TypeInfo_C06508, 0x557ee8u, 0x48u, 0x302060u, 0x557d58u, true},
    {&Common_TypeInfo_C06515, kAddr_Common_TypeInfo_C06515, 0x557f18u, 0x48u, 0x302270u, 0x557d58u, true},
    {&Common_TypeInfo_C06500, kAddr_Common_TypeInfo_C06500, 0x557ea8u, 0x48u, 0x301ca8u, 0x557d58u, true}};
#endif
constexpr uint32_t kStack = 0x01fc0000u, kReturn = 0x00123450u;
constexpr uint64_t kSavedS0 = 0xabcdef0187654321ull, kSavedRa = 0x8877665500123450ull;
uint64_t get(const R5900Context &c, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
}
uint64_t signWord(uint32_t v)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}
void initRegs(R5900Context &ctx, uint32_t pc)
{
    ctx = R5900Context{};
    for (unsigned r = 1; r < 32; ++r)
        ::ga2::abi::setScalarReg(ctx.r[r], 0x1122334400000000ull + r);
    ::ga2::abi::setScalarReg(ctx.r[16], kSavedS0);
    ::ga2::abi::setScalarReg(ctx.r[29], kStack);
    ::ga2::abi::setScalarReg(ctx.r[31], kSavedRa);
    ctx.pc = pc;
    ctx.branch_pc = 0x76543210u;
    ctx.in_delay_slot = true;
    // test_support's EE context starts with VF0=(0,0,0,1); retain that architectural constant.
    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
}
struct RestoreGlobals
{
    uint8_t *arena = ::ga2::g_arena;
    using Env = decltype(::ga2::g_env);
    Env env = ::ga2::g_env;
    ~RestoreGlobals()
    {
        ::ga2::g_env = env;
        ::ga2::g_arena = arena;
    }
};

void runCases()
{
    RestoreGlobals restore;
    PS2Runtime runtime;
    const bool ready = runtime.memory().initialize();
    GA2T_CHECK(ready);
    if (!ready)
        return;
    // All target globals and stack addresses are physical RDRAM addresses (not KSEG aliases).
    // Use runtime-owned RDRAM so any guest address translation in nested native calls is backed by mapped RAM.
    uint8_t *const ram = runtime.memory().getRDRAM();
    ::ga2::g_arena = ram;
    R5900Context ctx{};
    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    ::ga2::g_env.ctx = &ctx;
    ::ga2::g_env.rdram = ram;
    ::ga2::g_env.runtime = &runtime;
    runtime.eeScheduler().reset(ram, ctx);
    runtime.eeScheduler().bindMainContextForSyscall(ctx, ram);

    for (const auto &item : cases)
    {
        ::ga2::store<uint32_t>(item.obj, 0u);
        ::ga2::store<uint32_t>(item.obj + 4u, 0u);
        if (item.parent)
        {
            ::ga2::store<uint32_t>(item.parent, 0u);
            ::ga2::store<uint32_t>(item.parent + 4u, 0u);
        }
        initRegs(ctx, item.pc);
        const uint64_t before = runtime.eeScheduler().eeCycleCount();
        const auto result = item.fn();
        GA2T_CHECK(result.addr == item.obj);
        GA2T_CHECK(get(ctx, 2) == signWord(item.obj));
        GA2T_CHECK(get(ctx, 16) == kSavedS0 && get(ctx, 29) == kStack && get(ctx, 31) == kSavedRa);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kSavedS0);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kSavedRa);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == item.pc + item.epilogue && !ctx.in_delay_slot);
        GA2T_CHECK(_mm_cvtss_f32(_mm_shuffle_ps(ctx.vu0_vf[0], ctx.vu0_vf[0], _MM_SHUFFLE(3, 3, 3, 3))) == 1.0f);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before >= 8u);
        GA2T_CHECK(::ga2::load<uint32_t>(item.obj) == item.name);
        GA2T_CHECK(::ga2::load<uint32_t>(item.obj + 4u) != 0u);
        GA2T_CHECK(get(ctx, 4) == signWord(item.obj));
        GA2T_CHECK(get(ctx, 5) == signWord(item.name));
        if (!item.derived)
            GA2T_CHECK(get(ctx, 3) == 0u);
        else
            GA2T_CHECK(get(ctx, 6) != 0u); // C05573's third argument is the disc's base RTTI object.

        // Preinitialized path: no constructor calls, no cycles, and exact branch-delay register residue.
        constexpr uint32_t guard = 0x13579bdfu, untouchedWord = 0x2468ace0u;
        ::ga2::store<uint32_t>(item.obj, guard);
        ::ga2::store<uint32_t>(item.obj + 4u, untouchedWord);
        initRegs(ctx, item.pc);
        const uint64_t warm = runtime.eeScheduler().eeCycleCount();
        const auto initialized = item.fn();
        GA2T_CHECK(initialized.addr == item.obj);
        GA2T_CHECK(get(ctx, 2) == signWord(item.obj));
        GA2T_CHECK(get(ctx, 3) == signWord(guard));
        GA2T_CHECK(get(ctx, 16) == kSavedS0 && get(ctx, 29) == kStack && get(ctx, 31) == kSavedRa);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kSavedS0);
        GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kSavedRa);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == item.pc + item.epilogue && !ctx.in_delay_slot);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == warm);
        GA2T_CHECK(::ga2::load<uint32_t>(item.obj + 4u) == untouchedWord);
        if (item.derived)
        {
            // The bnez path skips the later JAL delay-slot daddu a0,s0; a0/a1/a2 remain entry values.
            GA2T_CHECK(get(ctx, 4) == 0x1122334400000004ull);
            GA2T_CHECK(get(ctx, 5) == 0x1122334400000005ull);
            GA2T_CHECK(get(ctx, 6) == 0x1122334400000006ull);
        }
        else
        {
            GA2T_CHECK(get(ctx, 4) == signWord(item.obj));
            GA2T_CHECK(get(ctx, 5) == 0x1122334400000005ull);
        }
        for (unsigned r = 1; r < 32; ++r)
        {
            if (r == 2u || r == 3u || r == 16u || r == 29u || r == 31u || (!item.derived && r == 4u))
                continue;
            GA2T_CHECK(get(ctx, r) == 0x1122334400000000ull + r);
        }
        GA2T_CHECK(_mm_cvtss_f32(_mm_shuffle_ps(ctx.vu0_vf[0], ctx.vu0_vf[0], _MM_SHUFFLE(3, 3, 3, 3))) == 1.0f);
    }
}
}
int runWCallO4Tests()
{
    const int before = counters().failures;
    runCases();
    return counters().failures - before;
}
GA2T_REGISTER(runWCallO4Tests);
}
GA2_END_DISC_NS
