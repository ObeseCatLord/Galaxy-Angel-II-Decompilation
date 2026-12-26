#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack603 = 0x01fc0000u;
constexpr uint32_t kSelf603 = 0x00960000u;
constexpr uint32_t kPath603 = 0x00950000u;
constexpr uint32_t kGame603 = 0x00970000u;
constexpr uint32_t kManager603 = 0x00980000u;
constexpr uint32_t kGameSlot603[5] = {0u, 0x002e8fbcu, 0u, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset603[5] = {0u, 0x460u, 0u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot603[5] = {0u, 0x002d2b88u, 0u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kEntry603[5] = {0u, 0x001bdab0u, 0u, 0x001c35d8u, 0x001be648u};
constexpr unsigned d603 = GA2_DISC;

void setup603(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    stubs().reset();
    std::memset(mem(kSelf603), 0, 0x80u);
    std::memcpy(mem(kPath603), "fixture.unsupported", 20u);
    put32(kGameSlot603[d603], kGame603);
    put32(kGame603 + kManagerOffset603[d603], kManager603);
    put32(kManagerSlot603[d603], kManager603);
}

void unsupportedResource603(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup603(e);
    constexpr uint32_t index = 3u;
    put32(kSelf603 + 0x10u + index * 4u, 0xfeedbeefu);
    put32(kSelf603 + 0x10u + (index + 1u) * 4u, 0xcafebabeu);

    invoke<&C02781>(e, guest, kEntry603[d603], gptr<void>(kSelf603), gptr<const char>(kPath603), index);

    GA2T_CHECK(get32(kSelf603 + 0x10u + index * 4u) == 0u);
    GA2T_CHECK(get32(kSelf603 + 0x10u + (index + 1u) * 4u) == 0xcafebabeu);
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x10u) == pattern(18u));
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x18u) == pattern(19u));
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x20u) == pattern(20u));
    GA2T_CHECK(get64(kStack603 - 0x30u + 0x28u) == kReturn);
    GA2T_CHECK(get(e.ctx, 29u) == kStack603 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW603C02781()
{
    const int before = ::ga2test::counters().failures;
    unsupportedResource603(false);
    unsupportedResource603(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW603C02781);
}
GA2_END_DISC_NS
#endif
