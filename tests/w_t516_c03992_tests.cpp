// Exercise C03992's taken and skipped resource paths through both entry modes.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t scene=0x910000u, child=0x920000u, values=0x940000u, event=0x950000u, handles=0x960000u, db=0x970000u, reader=0x980000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t eventSlots[]{0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t dbSlots[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
void run(bool guest) {
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(scene),0,0x40u); std::memset(mem(child),0,0x12000u);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
    put32(kData_Ptr_HandleTables_t105,handles); put32(eventSlots[GA2_DISC],event);
    put32(event+0x24u,0u); put32(dbSlots[GA2_DISC],db); put32(db+0x150u,reader);
    put16(values,0x8123u); put16(values+2u,0xfedcu); put16(values+4u,7u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t offset=0x134u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset=0x13cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset=0x1b3cu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset=0x1808u;
#else
    constexpr uint32_t offset=0x1804u;
#endif
    constexpr uint32_t half=GA2_DISC_IS(EIGOU_1)?0x5c80u:0x5c40u;
    put16(child+offset+half,0x1357u); put16(child+offset+half+2u,0x2468u);
    invoke<&C03992>(env,guest,kAddr_C03992,gptr<const int16_t>(values),0x100000000ull);
    GA2T_CHECK(get16(child+offset+half)==0x1357u && get16(child+offset+half+2u)==0x2468u);
    GA2T_CHECK(!guest || env.preserved());
    invoke<&C03992>(env,guest,kAddr_C03992,gptr<const int16_t>(values),0u);
    GA2T_CHECK(get16(child+offset+half)==0x8123u && get16(child+offset+half+2u)==0xfedcu);
    GA2T_CHECK(get32(sceneSlots[GA2_DISC])==scene && get32(eventSlots[GA2_DISC])==event);
    GA2T_CHECK(get32(kData_Ptr_HandleTables_t105)==handles);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW516C03992() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) run(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW516C03992);
}
GA2_END_DISC_NS
