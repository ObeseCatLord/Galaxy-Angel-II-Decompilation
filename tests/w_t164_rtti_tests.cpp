// t164: the guarded RTTI initializers C06315, C06495, C06510, cold and warm (the form of tests/w_call_o4_tests.cpp).
#include "ga2gen.h"
#include "ga2/data_addr_wave_t164.h"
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
constexpr Case cases[] = {
    {&__tf11CHGObjAnime_C06315, kAddr___tf11CHGObjAnime_C06315, kData_Obj_C06315_t164, 0x38u, kData_Str_C06315_Name_t164, 0u, false},
    {&__tf14CMapViewCamera_C06495, kAddr___tf14CMapViewCamera_C06495, kData_Obj_C06495_t164, 0x48u, kData_Str_C06495_Name_t164,
     kData_Obj_CslgCamera_t164, true},
    {&__tf18CHyperWeaponCamera_C06510, kAddr___tf18CHyperWeaponCamera_C06510, kData_Obj_C06510_t164, 0x48u,
     kData_Str_C06510_Name_t164, kData_Obj_CslgCamera_t164, true}};
// The listings' objects and name strings (lui / addiu pairs), independent of the data table.
#if GA2_DISC_IS(ZETTAI)
static_assert(kData_Obj_C06315_t164 == 0x4e65b0u && kData_Str_C06315_Name_t164 == 0x2e4330u);
static_assert(kData_Obj_C06495_t164 == 0x838eb8u && kData_Str_C06495_Name_t164 == 0x2e3138u && kData_Obj_CslgCamera_t164 == 0x838d68u);
static_assert(kData_Obj_C06510_t164 == 0x838f28u && kData_Str_C06510_Name_t164 == 0x2e3740u);
#elif GA2_DISC_IS(MUGEN_1)
static_assert(kData_Obj_C06315_t164 == 0x5040f8u && kData_Str_C06315_Name_t164 == 0x2fbac8u);
static_assert(kData_Obj_C06495_t164 == 0x556a08u && kData_Str_C06495_Name_t164 == 0x300688u && kData_Obj_CslgCamera_t164 == 0x5568d8u);
static_assert(kData_Obj_C06510_t164 == 0x556a78u && kData_Str_C06510_Name_t164 == 0x300cb0u);
#elif GA2_DISC_IS(MUGEN_2)
static_assert(kData_Obj_C06315_t164 == 0x4e8230u && kData_Str_C06315_Name_t164 == 0x2e5fd0u);
static_assert(kData_Obj_C06495_t164 == 0x83ab48u && kData_Str_C06495_Name_t164 == 0x2e4dd8u && kData_Obj_CslgCamera_t164 == 0x83a9f8u);
static_assert(kData_Obj_C06510_t164 == 0x83abb8u && kData_Str_C06510_Name_t164 == 0x2e53e0u);
#elif GA2_DISC_IS(EIGOU_1)
static_assert(kData_Obj_C06315_t164 == 0x512978u && kData_Str_C06315_Name_t164 == 0x309e80u);
static_assert(kData_Obj_C06495_t164 == 0x5652a8u && kData_Str_C06495_Name_t164 == 0x30ec28u && kData_Obj_CslgCamera_t164 == 0x565178u);
static_assert(kData_Obj_C06510_t164 == 0x565318u && kData_Str_C06510_Name_t164 == 0x30f250u);
#else
static_assert(kData_Obj_C06315_t164 == 0x505578u && kData_Str_C06315_Name_t164 == 0x2fcee0u);
static_assert(kData_Obj_C06495_t164 == 0x557e88u && kData_Str_C06495_Name_t164 == 0x301ab8u && kData_Obj_CslgCamera_t164 == 0x557d58u);
static_assert(kData_Obj_C06510_t164 == 0x557ef8u && kData_Str_C06510_Name_t164 == 0x3020e0u);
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
int runW164Rtti()
{
    const int before = counters().failures;
    runCases();
    return counters().failures - before;
}
GA2T_REGISTER(runW164Rtti);
}
GA2_END_DISC_NS
