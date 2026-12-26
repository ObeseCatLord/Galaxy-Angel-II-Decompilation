// C00535 regression tests for allocator failure and the successful empty-owner callback path.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner = 0xa00000u, node = 0xa10000u, callbackTable = 0xa20000u;
constexpr uint32_t pools[]{0x2b6690u, 0x2d2b90u, 0x2b8190u, 0x2e0c10u, 0x2d3c10u};
constexpr uint32_t callbackSlots[]{0x2b6688u, 0x2d2b88u, 0x2b8188u, 0x2e0c08u, 0x2d3c08u};

void exhausted535(bool guest, uint64_t path, uint64_t name)
{
    Env env;
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    // A zero free-node count makes C04825 return null. Its listing then branches to the common epilogue.
    put32(pools[GA2_DISC] + 0xcu, 0u);
    put32(pools[GA2_DISC] + 0x10u, 0u);
    // Keep owner memory zeroed: the exhausted branch must not read its count or write state.
    const uint32_t beforeCount = get32(owner + 0x14u);
    const auto result =
        invoke<&C00535>(env, guest, kAddr_C00535, gptr<void>(owner), path, name, 0x13579bdfu, 0x2468ace0u, 0x89abcdefu);
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(get32(owner + 0x14u) == beforeCount);
    GA2T_CHECK(get32(pools[GA2_DISC] + 0xcu) == 0u && get32(pools[GA2_DISC] + 0x10u) == 0u);
    GA2T_CHECK(env.preserved());
}

void allocated535(bool guest, uint32_t count)
{
    Env env;
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    stubs().results[0].push_back(0xa30000u);
    const uint32_t pool = pools[GA2_DISC];
    put32(pool + 0xcu, 1u);
    put32(pool + 0x10u, node);
    put32(node, 0u);
    // The static global points to a two-word callback table: data, then function.
    put32(callbackSlots[GA2_DISC], callbackTable);
    put32(callbackTable, 0x13572468u);
    put32(callbackTable + 4u, stubAddress(0));
    put32(owner + 0x14u, count);
    if (count)
    {
        std::memcpy(mem(owner + 0x18u), "dir/one.unknown", 16u);
        put32(0xa30000u, 0x55555555u);
    }
    const auto result =
        invoke<&C00535>(env, guest, kAddr_C00535, gptr<void>(owner), 0u, 0u, 0x13579bdfu, 0x2468ace0u, 0x89abcdefu);
    GA2T_CHECK(result == node);
    if (count)
        GA2T_CHECK(get32(0xa30000u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        GA2T_CHECK(stubs().seen[0].a0 == 0x13572468u);
        GA2T_CHECK(stubs().seen[0].a1 == count * 4u && stubs().seen[0].a2 == 16u);
        GA2T_CHECK(stubs().seen[0].a3 != 0u);
        GA2T_CHECK(stubs().seen[0].ra != 0u);
    }
    GA2T_CHECK(get32(node + 8u) == 4u && get32(node + 0xcu) == 0x2468ace0u);
    GA2T_CHECK(get32(node + 0x10u) == 0x40000000u && get32(node + 0x2cu) == 0xa30000u);
    GA2T_CHECK(get32(node + 0x28u) == owner && get32(owner) == 1u);
    GA2T_CHECK(get32(pool + 0xcu) == 0u && get32(pool + 0x10u) == 0u);
    GA2T_CHECK(env.preserved());
}
} // namespace

int runW429C00535Tests()
{
    const int before = ::ga2test::counters().failures;
    // Full-register nonzero arguments with nonzero upper words follow the listing's bnez tests.
    exhausted535(false, 0x1122334400a10000ull, 0x5566778800a20000ull);
    exhausted535(true, 0x1122334400a10000ull, 0x5566778800a20000ull);
    // Zero defaults are also selected before the pool allocation, then the same exhaustion return is taken.
    exhausted535(false, 0u, 0u);
    exhausted535(true, 0u, 0u);
    allocated535(false, 0);
    allocated535(false, 1);
    allocated535(true, 0);
    allocated535(true, 1);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C00535Tests);
} // namespace tests
GA2_END_DISC_NS
