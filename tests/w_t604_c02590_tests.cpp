#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack604 = 0x01fc0000u;
constexpr uint32_t kSelf604 = 0x00960000u;
constexpr uint32_t kGame604 = 0x00970000u;
constexpr uint32_t kManager604 = 0x00980000u;
constexpr uint32_t kItems604 = 0x00990000u;
constexpr uint32_t kPath604 = 0x00950000u;
constexpr uint32_t kGameSlot604[5] = {
    0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset604[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot604[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kEntry604[5] = {0x001a3350u, 0x001b0de0u, 0x001a4df0u, 0x001b68a8u, 0x001b1978u};
constexpr unsigned d604 = GA2_DISC;

void setup604(Env &e, bool selectFirst)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    stubs().reset();
    std::memset(mem(kSelf604), 0, 0xb0u);
    std::memset(mem(kGame604), 0, 0x600u);
    std::memset(mem(kManager604), 0, 0x100u);
    std::memset(mem(kItems604), 0, 0x20u);
    std::memcpy(mem(kPath604), "fixture.unsupported", 20u);

    put32(kGameSlot604[d604], kGame604);
    put32(kGame604 + kManagerOffset604[d604], kManager604);
    put32(kManagerSlot604[d604], kManager604);
    put32(kSelf604 + 0x84u, 0x12345678u);
    put32(kSelf604 + 0x88u, 0x42a00000u); // 80.0f
    put32(kSelf604 + 0x8cu, 0x42200000u); // 40.0f

    const uint32_t list = kSelf604 + 0x60u;
    put32(list + 4u, kItems604);
    put32(list + 8u, kItems604);
    put32(list + 0xcu, kItems604 + 0x20u);
    put32(list + 0x10u, selectFirst ? 0xffffffffu : 0u);
    put32(list + 0x1cu, 0x1200u);

    const uint32_t sp = kStack604 - 0x40u;
    put32(sp, 0x41240000u);      // 10.25
    put32(sp + 4u, 0xc0900000u); // -4.5
    put32(sp + 8u, 0x424b0000u); // 50.75
    put32(sp + 0xcu, 0x41780000u); // 15.5
}

void appendMeasurePosition604(bool guest, bool selectFirst)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup604(e, selectFirst);

    invoke<&C02590>(e, guest, kEntry604[d604], gptr<void>(kSelf604), gptr<const char>(kPath604));

    const uint32_t list = kSelf604 + 0x60u;
    GA2T_CHECK(get32(list + 4u) == kItems604 && get32(list + 8u) == kItems604 + 4u);
    GA2T_CHECK(get32(list + 0xcu) == kItems604 + 0x20u && get32(kItems604) == 0u);
    GA2T_CHECK(get32(list + 0x10u) == 0u);
    GA2T_CHECK(get32(kSelf604 + 0x74u) == 0x41a20000u); // (50.75 - 10.25) / 2
    GA2T_CHECK(get32(kSelf604 + 0x78u) == 0x41200000u); // (15.5 - -4.5) / 2
    GA2T_CHECK(get64(kStack604 - 0x40u + 0x10u) == pattern(16u));
    GA2T_CHECK(get64(kStack604 - 0x40u + 0x18u) == pattern(17u));
    GA2T_CHECK(get64(kStack604 - 0x40u + 0x20u) == pattern(18u));
    GA2T_CHECK(get64(kStack604 - 0x40u + 0x28u) == pattern(19u));
    GA2T_CHECK(get64(kStack604 - 0x40u + 0x30u) == kReturn);
    GA2T_CHECK(get(e.ctx, 29u) == kStack604 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW604C02590()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        appendMeasurePosition604(guest, false);
        appendMeasurePosition604(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW604C02590);
}
GA2_END_DISC_NS
