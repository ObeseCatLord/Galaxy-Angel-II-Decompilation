// Synthetic cache-hit checks for the adjusted self pointer through native and guest entry.
#include "ga2gen.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t owner = 0x00940000u;
constexpr uint32_t resource = owner + 0x14u;
constexpr uint32_t head = 0x00943000u;
constexpr uint32_t node = 0x00944000u;
constexpr uint32_t path = 0x00947000u;
constexpr uint32_t object = 0x00948000u;

void setup()
{
    std::memset(mem(owner), 0, 0x100u);
    std::memset(mem(head), 0, 0x100u);
    std::memset(mem(node), 0, 0x100u);
    put32(resource + 0xcu, 1u);
    put32(resource + 8u, head);
    put32(head + 4u, node);
    put32(head + 8u, node);
    put32(head + 0xcu, node);
    put32(node, 1u);
    put32(node + 4u, head);
    put32(node + 0x58u, object);
    std::memcpy(mem(node + 0x10u), "cached.axo", 10u);
    *mem(node + 0x51u) = 10u;
    std::strcpy(reinterpret_cast<char *>(mem(path)), "cached.axo");
}

void cacheCase(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
    env.prepare();
    setup();
    const uint64_t result = t115test::invoke<&Common_LoadModelResource_C00432>(
        env, guest, kAddr_Common_LoadModelResource_C00432,
        gptr<void>(owner), static_cast<uint64_t>(path));
    GA2T_CHECK(result == object);
    GA2T_CHECK(get32(resource + 8u) == head);
    GA2T_CHECK(env.preserved());
}
}

int runW460C00432()
{
    const int before = ::ga2test::counters().failures;
    cacheCase(false);
    cacheCase(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW460C00432);
}
GA2_END_DISC_NS
