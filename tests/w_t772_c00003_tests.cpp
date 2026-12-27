#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr_heap_lock.h"
#include "w_t115_support.h"
#include "w_d1_support.h"
#include "w_strtod_env.h"
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
// The game never returns. Leave at the scene's first update, after real boot and frame service.
struct FirstUpdate772
{
};
void stop772(unsigned index, R5900Context *)
{
    if (index == 0)
        throw FirstUpdate772{};
}
void boot772(bool guest, int64_t argc, bool match)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    // The cache sweep writes through the uncached mirror of the heap.
    struct RestoreArena
    {
        ::ga2::abi::CheckpointService previous = ::ga2::abi::g_checkpointService;
        uint8_t *arena = ::ga2::g_arena;
        uint8_t *ram = ::ga2::g_env.rdram;
        ~RestoreArena()
        {
            ::ga2::abi::g_checkpointService = previous;
            ::ga2::g_arena = arena;
            ::ga2::g_env.rdram = ram;
        }
    } restore;
    auto &runtime = env.scope.runtime;
    ::ga2::g_arena = ::ga2::g_env.rdram = runtime.memory().getRDRAM();
    runtime.eeScheduler().reset(::ga2::g_arena, env.ctx);
    // A single thread clears the entire heap across several scheduler budgets.
    ::ga2::abi::g_checkpointService = [](PS2Runtime &rt, R5900Context *) {
        rt.eeScheduler().holdCheckpoints(false);
        rt.eeScheduler().holdCheckpoints(true);
        return true;
    };
    runtime.eeScheduler().holdCheckpoints(true);
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t top[] = {0x839a00u, 0x557600u, 0x83b700u, 0x565f00u, 0x558b00u};
    constexpr uint32_t slots[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
    constexpr uint32_t obj = 0x460000u, child = obj + 0x1000u, table = obj + 0x2000u, flags = obj + 0x3000u,
                       clockword = obj + 0x4000u, argv = obj + 0x5000u;
    set(env.ctx, 29u, 0x1ff8000u);
    strtodenv::seedDivisionTables();
    d1::seedNewlibHeap(top[GA2_DISC], 0x1fe0000u - top[GA2_DISC]);
    const int sema = env.scope.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
    GA2T_CHECK(sema > 0);
    put32(kData_HeapLockOwner, 0xffffffffu);
    put32(kData_HeapLockDepth, 0u);
    put32(kData_HeapLockSema, static_cast<uint32_t>(sema));
    put32(kData_Flag_82fb18_t120, 1u);
    put32(slots[GA2_DISC], obj);
    put32(slots[GA2_DISC] + 4u, child);
    put32(child + 0x1cu, flags);
    put32(flags, 0x77u);
    put32(flags + 4u, 0x88u);
    put32(argv + 4u, argv + 0x20u);
    std::strcpy(reinterpret_cast<char *>(mem(argv + 0x20u)), match ? "boot" : "other");
    std::strcpy(reinterpret_cast<char *>(mem(kData_Tag_2d7180_t148 + 16u)), "boot");
    put32(kData_StateBlock_7f8d20 + 0x94, 0);
    const uint32_t timer = kData_StateBlock_7f8d20 + 0x98;
    put32(timer + 4, clockword);
    put32(timer + 0x18, 0xffffffffu);
    put32(clockword, 0xfedcba98u);
    put32(kData_State_AxlMs_t201 + 0x1d4, 3);
    put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
    put32(kData_V2cdc18_C04239_t160, 1);
    put32(kData_Word_RpcPending_t159, 0);
    std::memset(mem(kData_SlotFlags_7fea00), 0, 0x1a0);
    put32(kData_Ptr_FileStream_t237, 0);
    put32(child + 0x14, table);
    put16(table + 0x10, 0xfff8);
    put32(table + 0x14, stubAddress(0));
    put32(obj + 8, floatBitsOf(0.5f));
    put32(obj + 0x18u, 7u);
    put32(obj + 0x1cu, 6u);
    stubs().effect = &stop772;
    bool reached = false;
    try
    {
        invoke<&Common_RunGame_C00003>(env, guest, 0x100258u, argc, gptr<void>(argv));
    }
    catch (const FirstUpdate772 &)
    {
        reached = true;
    }
    stubs().effect = nullptr;
    GA2T_CHECK(reached && stubs().seen.size() == 1u);
    if (reached)
        GA2T_CHECK(stubs().seen[0].a0 == child - 8u && stubs().seen[0].f12 == floatBitsOf(3.0f));
    GA2T_CHECK(get32(obj + 4u) == child && get64(obj + 0x10u) == 0xfedcba98u);
    GA2T_CHECK(get32(kData_Heap_2b6420_t148 + 0x1cu) == kData_Tag_2d7180_t148);
    GA2T_CHECK(get32(kData_Heap_2b6420_t148 + 0x20u) == top[GA2_DISC] + 16u);
    const bool option = !GA2_DISC_IS(ZETTAI) && argc >= 2 && match;
    GA2T_CHECK(get32(flags) == (option ? 1u : 0x77u));
    GA2T_CHECK(get32(flags + 4u) == (option && GA2_DISC_IS(MUGEN_2) ? 0u : 0x88u));
}
} // namespace
int runW772C00003()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        boot772(guest, 1, true);
        boot772(guest, 2, false);
        boot772(guest, 0x100000001ll, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW772C00003);
} // namespace tests
GA2_END_DISC_NS
