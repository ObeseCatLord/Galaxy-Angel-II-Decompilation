#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kManagerSlot[5] = {
    0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u,
};
constexpr uint32_t kIndexedValue[5] = {
    0x002b6638u, 0x002d2b38u, 0x002b8138u, 0x002e0bb8u, 0x002d3bb8u,
};
constexpr uint32_t kMode[5] = {
    0x002cfa28u, 0x002ec028u, 0x002d1528u, 0x002fa128u, 0x002ed0e8u,
};
constexpr uint32_t kClear[5] = {
    0x002cfa1cu, 0x002ec01cu, 0x002d151cu, 0x002fa11cu, 0x002ed0dcu,
};
constexpr uint32_t kSelf = 0x00a00000u;
constexpr uint32_t kRequest = 0x00a01000u;
constexpr uint32_t kManager = 0x00a02000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x1196f8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x119778u;
#else
constexpr uint32_t kEntry = 0x119850u;
#endif

void put64(uint32_t address, uint64_t value)
{
    std::memcpy(mem(address), &value, sizeof(value));
}

void run(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
    e.prepare();
    std::memset(mem(kSelf), 0, 0x80u);
    std::memset(mem(kRequest), 0, 0x20u);
    put32(kSelf + 0x2cu, 0xffffffffu); // invalid signed index: C05043 has no indexed-state write
    put64(kSelf + 0x60u, 0x1122334455667788ull);
    put32(kManagerSlot[GA2_DISC], kManager); // existing manager still calls Timer_ElapsedSince
    constexpr uint32_t timer = kData_StateBlock_7f8d20 + 0x98u;
    put32(timer - 4u, 0u);
    put32(timer, 0x00620000u);
    put32(timer + 4u, 0x00620004u);
    put32(timer + 0x18u, 0xffffffffu);
    put32(kData_TickScaleInt, 60u);
    put32(0x00620000u, 3u);
    put32(0x00620004u, 0x1234u);
    put64(kManager + 0x10u, 0x1000u);
    put32(kMode[GA2_DISC], 0u);               // real C05025 clears its word and returns zero
    put32(kClear[GA2_DISC], 0x76543210u);
    put32(kRequest + 4u, kSelf);                // real C00469's no-request early return
    const uint64_t indexed = load<uint64_t>(kIndexedValue[GA2_DISC]);
    const uint32_t sp = get(e.ctx, 29u);
    const uint64_t result = invoke<&C00466>(e, guest, kEntry, gptr<void>(kSelf), gptr<void>(kRequest));

    GA2T_CHECK(result == 0u);
    GA2T_CHECK(load<uint64_t>(kSelf + 0x60u) == indexed);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x2cu) == 0xffffffffu);
    GA2T_CHECK(load<uint32_t>(kManagerSlot[GA2_DISC]) == kManager);
    GA2T_CHECK(load<uint32_t>(kMode[GA2_DISC]) == 0u);
    GA2T_CHECK(load<uint32_t>(kClear[GA2_DISC]) == 0u);
    GA2T_CHECK(load<uint32_t>(kRequest + 4u) == kSelf);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(get64(sp - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(sp - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(sp - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(sp - 0x18u) == pattern(19u));
    GA2T_CHECK(get64(sp - 0x10u) == pattern(20u));
    GA2T_CHECK(get64(sp - 0x08u) == kReturn);
}
}}

namespace tests {
int runW766C00466()
{
    const int before = ::ga2test::counters().failures;
    run(false);
    run(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW766C00466);
}
GA2_END_DISC_NS
