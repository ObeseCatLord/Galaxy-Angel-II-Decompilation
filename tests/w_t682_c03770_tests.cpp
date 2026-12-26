#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t36.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00970000u;
constexpr uint32_t kEvent = 0x00971000u;
constexpr uint32_t kEntry[5] = {0x001ebd60u, 0x00204b20u, 0x001ed808u, 0x00210aa0u, 0x00205788u};
constexpr uint32_t kHandleSlot[5] = {0x002b64c0u, 0x002d29c0u, 0x002b7fc0u, 0x002e0a40u, 0x002d3a40u};
constexpr uint32_t kInterfaceSlot[5] = {0x002d481cu, 0x002f0e60u, 0x002d631cu, 0x002feff0u, 0x002f1f20u};

void invokeCase(bool guest, uint32_t query, uint32_t active, uint32_t expected)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t36test::seedHeap(kData_Heap_Default, 0x00a00000u, 0x00040000u);
    std::memset(mem(kSelf), 0, 0x100u);
    put32(kEvent, 0x13579bdfu);
    constexpr uint32_t table=0x980000,slots=0x982000,gen=0x982100,mgr=0x983000,panel=0x984000;
    std::memset(mem(table),0,0x5000);
    put32(kHandleSlot[GA2_DISC],table);
    put32(kInterfaceSlot[GA2_DISC],mgr);
    put32(table+4,slots);put32(table+8,slots+8);put32(table+0x14,gen);
    put32(slots+4,panel);put32(gen+4,1);
    put32(mgr+(GA2_DISC_IS(EIGOU_1)?0x34:0x30),0x10001);
    put32(panel+0x5c,query==2?7:0);
    const uint32_t sp = get(e.ctx, 29u);
    const uint64_t result = invoke<&C03770>(e, guest, kEntry[GA2_DISC], gptr<void>(kSelf), uint64_t{0}, query, active, gptr<const uint32_t>(kEvent));
    GA2T_CHECK(static_cast<uint32_t>(result) == expected);
    if (active == 1u)
    {
        GA2T_CHECK(get32(kHandleSlot[GA2_DISC]) != 0u);
        GA2T_CHECK(get32(kInterfaceSlot[GA2_DISC]) != 0u);
    }
    GA2T_CHECK(get(e.ctx, 29u) == sp);
    GA2T_CHECK(get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
    GA2T_CHECK(get64(sp-0x10)==kReturn);
    for(unsigned i=0;i<4;++i)GA2T_CHECK(get64(sp-0x30+8*i)==pattern(16+i));
}
}

int runW682C03770()
{
    const int before = ::ga2test::counters().failures;
    invokeCase(false, 0u, 0u, 4u);
    invokeCase(true, 0u, 0u, 4u);
    invokeCase(false, 1u, 1u, 0u);
    invokeCase(true, 1u, 1u, 0u);
    invokeCase(false, 2u, 1u, 1u);
    invokeCase(true, 2u, 1u, 1u);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW682C03770);
}
GA2_END_DISC_NS
