#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
using ::ga2::gptr;
struct RestoreEnv
{
    uint8_t *ram = ::ga2::g_env.rdram;
    R5900Context *ctx = ::ga2::g_env.ctx;
    uint8_t *arena = ::ga2::g_arena;
    PS2Runtime *runtime = ::ga2::g_env.runtime;
    ~RestoreEnv()
    {
        ::ga2::g_env.rdram = ram;
        ::ga2::g_env.ctx = ctx;
        ::ga2::g_arena = arena;
        ::ga2::g_env.runtime = runtime;
    }
};
uint64_t reg(const R5900Context &c, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
}
void set(R5900Context &c, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(v));
}
int runWCallQ2()
{
    const int failures = counters().failures;
    RestoreEnv restore;
    PS2Runtime runtime;
    GA2T_CHECK(runtime.memory().initialize());
    if (!runtime.memory().getRDRAM())
        return counters().failures - failures;
    auto *ram = runtime.memory().getRDRAM();
    R5900Context initial{};
    runtime.eeScheduler().reset(ram, initial);
    runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
    auto *ctx = runtime.eeScheduler().currentContext();
    GA2T_CHECK(ctx != nullptr);
    if (!ctx)
        return counters().failures - failures;
    ::ga2::g_env.rdram = ram;
    ::ga2::g_env.ctx = ctx;
    ::ga2::g_env.runtime = &runtime;
    ::ga2::g_arena = ram;
    constexpr uint32_t base = 0x900000u, aux = 0x901000u, stack = 0x1fc0000u, ret = 0x12345678u;
    auto put = [](uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); };
    auto reset = [&](uint32_t entry) {
        *ctx = R5900Context{};
        for (unsigned r = 1; r < 32; ++r)
            set(*ctx, r, 0x1122334400000000ull | r);
        set(*ctx, 29u, stack);
        set(*ctx, 31u, ret);
        ctx->pc = entry;
        ctx->branch_pc = 0xabcdefu;
        ctx->in_delay_slot = true;
    };

    reset(kAddr_Game_C05099);
    put(base + 0x14u, 0xfffffffdu);
    put(base + 0x40u, 0u);
    put(base + 0x48u, 0xfffffffeu);
    put(base + 0x4cu, 0x12345678u);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0x100000005ull);
    Game_C05099(gptr<void>(base), 0x100000005ull);
    GA2T_CHECK(::ga2::load<uint32_t>(base + 0x14u) == 2u);
    GA2T_CHECK(::ga2::load<uint64_t>(base + 0x48u) == 0x1234567a00000003ull);
    GA2T_CHECK(reg(*ctx, 29u) == stack && reg(*ctx, 31u) == ret);

    reset(kAddr_SceFsIobSemaMK_C05884);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t fsGlobal = 0x002d25c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t fsGlobal = 0x002eebc8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t fsGlobal = 0x002d40c8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t fsGlobal = 0x002fccc8u;
#else
    constexpr uint32_t fsGlobal = 0x002efc88u;
#endif
    put(fsGlobal, 0xffffffffu);
    SceFsIobSemaMK_C05884();
    GA2T_CHECK(::ga2::load<uint32_t>(fsGlobal) > 0u);
    GA2T_CHECK(reg(*ctx, 29u) == stack && reg(*ctx, 31u) == ret);
    reset(kAddr_SceFsIobSemaMK_C05884);
    put(fsGlobal, 7u);
    SceFsIobSemaMK_C05884();
    GA2T_CHECK(reg(*ctx, 2u) == 7u && static_cast<uint32_t>(reg(*ctx, 3u)) == 0xffffffffu);

#if !GA2_DISC_IS(ZETTAI)
    reset(kAddr_Game_ApplySceneWordWrapper_C01446);
    put(base + 0x1cu, 0xfeed1234u);
    put(aux + 0x1f0u, 0xabcdef01u);
    set(*ctx, 4u, aux);
    set(*ctx, 5u, 1u);
    set(*ctx, 6u, base);
    Game_ApplySceneWordWrapper_C01446(gptr<void>(aux), 1u, gptr<void>(base));
    GA2T_CHECK(::ga2::load<uint32_t>(base + 0x24u) == 0xfeed1234u && reg(*ctx, 29u) == stack && ctx->pc == ret);
    reset(kAddr_Game_ApplySceneWordWrapper_C01446);
    put(base + 0x24u, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t wordOffset = 0x1f8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t wordOffset = 0x1f4u;
#else
    constexpr uint32_t wordOffset = 0x258u;
#endif
    put(aux + wordOffset, 0x87654321u);
    set(*ctx, 4u, aux);
    set(*ctx, 5u, 0u);
    set(*ctx, 6u, base);
    Game_ApplySceneWordWrapper_C01446(gptr<void>(aux), 0u, gptr<void>(base));
    GA2T_CHECK(::ga2::load<uint32_t>(base + 0x24u) == 0x87654321u && ctx->pc == ret);
#endif

    reset(kAddr_SceFsWaitS_C05891);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t waitGlobal = 0x002d25c4u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t waitGlobal = 0x002eebc4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t waitGlobal = 0x002d40c4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t waitGlobal = 0x002fccc4u;
#else
    constexpr uint32_t waitGlobal = 0x002efc84u;
#endif
    put(waitGlobal, 0xffffffffu);
    SceFsWaitS_C05891();
    GA2T_CHECK(reg(*ctx, 2u) == 0u && ctx->pc == ret && reg(*ctx, 29u) == stack);

    reset(kAddr_Game_SjisLineLength_C03600);
    put(base, 0x000aa082u);
    put(base + 4u, 0u);
    set(*ctx, 4u, base);
    const uint64_t sjisCycles = runtime.eeScheduler().eeCycleCount();
    const int32_t length = Game_SjisLineLength_C03600(gptr<const char>(base));
    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - sjisCycles == 48u);
    GA2T_CHECK(length == 2 && reg(*ctx, 2u) == 2u && reg(*ctx, 3u) == 10u && ctx->pc == ret && reg(*ctx, 29u) == stack);
    reset(kAddr_Game_SjisLineLength_C03600);
    put(base, 0x00000000u);
    set(*ctx, 4u, base);
    GA2T_CHECK(Game_SjisLineLength_C03600(gptr<const char>(base)) == 0 && reg(*ctx, 3u) == 0u && reg(*ctx, 4u) == 0u);

    constexpr uint32_t list = aux, sentinel = list + 0x10u, n0 = list + 0x100u, n1 = list + 0x120u;
    auto setState = [&](uint32_t node, uint16_t state) {
        put(node + 8u, static_cast<uint32_t>(state) << 16u); // lhu reads node+0xa.
    };
    put(list + 0x18u, 2u);
    put(sentinel, n0);
    put(sentinel + 4u, n1);
    put(n0, n1);
    put(n0 + 4u, sentinel);
    put(n1, sentinel);
    put(n1 + 4u, n0);
    setState(n0, 2u);
    setState(n1, 3u);
    put(base + 4u, list);

    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0) == 1u && reg(*ctx, 2u) == 1u && reg(*ctx, 3u) == 2u &&
               reg(*ctx, 4u) == 1u && ctx->pc == ret);

    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 1u);
    const uint64_t listCycles = runtime.eeScheduler().eeCycleCount();
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 1) == 2u && reg(*ctx, 2u) == 2u && reg(*ctx, 3u) == 3u &&
               reg(*ctx, 4u) == 2u);
    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - listCycles == 40u);

    setState(n0, 0u);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 0u &&
               reg(*ctx, 4u) == 3u);

    setState(n0, 1u);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0) == 0u && reg(*ctx, 2u) == 0u && reg(*ctx, 3u) == 1u &&
               reg(*ctx, 4u) == 0u);

    setState(n0, 4u);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 4u &&
               reg(*ctx, 4u) == 3u);

    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0xffffffffffffffffull);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), -1) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 0u &&
               reg(*ctx, 4u) == base);

    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0x100000000ull);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0x100000000ll) == 3u && reg(*ctx, 2u) == 3u &&
               reg(*ctx, 3u) == 0u && reg(*ctx, 4u) == list && ctx->pc == ret);

    // Forward traversal reaches the sentinel before the requested index.
    put(sentinel, n0);
    put(n0, sentinel);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 1u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 1) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 0u &&
               reg(*ctx, 4u) == sentinel);

    // Reverse success: stock starts at tail n1 and reaches n0 at loop index 1.
    put(list + 0x18u, 5u);
    put(sentinel, n0);
    put(sentinel + 4u, n1);
    put(n0, n1);
    put(n0 + 4u, sentinel);
    put(n1, sentinel);
    put(n1 + 4u, n0);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 3u);
    const uint64_t reverseCycles = runtime.eeScheduler().eeCycleCount();
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 3) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 4u &&
               reg(*ctx, 4u) == 3u);
    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - reverseCycles == 40u);

    // Reverse traversal falls out at the sentinel after its branch delay count.
    put(n1 + 4u, sentinel);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 3u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 3) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 0u &&
               reg(*ctx, 4u) == sentinel);

    // Empty sentinel with a nonzero count exits before either traversal loop.
    put(sentinel, sentinel);
    reset(kAddr_Game_ListNodeStatus_C04030);
    set(*ctx, 4u, base);
    set(*ctx, 5u, 0u);
    GA2T_CHECK(Game_ListNodeStatus_C04030(gptr<void>(base), 0) == 3u && reg(*ctx, 2u) == 3u && reg(*ctx, 3u) == 0u &&
               reg(*ctx, 4u) == sentinel);
    return counters().failures - failures;
}
GA2T_REGISTER(runWCallQ2);
} // namespace tests
GA2_END_DISC_NS
