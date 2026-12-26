// Synthetic mapping, high-word mismatch, duplicate key and skipped dispatch.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, scene=0x910000u, child=0x920000u,
    values=0x940000u, event=0x950000u, handles=0x960000u, db=0x970000u,
    reader=0x980000u, record=0x990000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t eventSlots[]{0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t handleSlots[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t dbSlots[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
void boot335(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void runCase(bool guest,int scenario) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    boot335(env);
    std::memset(mem(scene),0,0x40u);
    std::memset(mem(child),0,0x12000u);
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
    constexpr uint32_t entries[]={0x1fcb78u,0x216128u,0x1fe620u,0x222aa0u,0x216e88u};
    constexpr uint32_t tables[]={0x2e5f88u,0x303718u,0x2e7c28u,0x311f58u,0x304b98u};
    const uint32_t table=tables[GA2_DISC];
    for(uint32_t i=0;i<11u;++i){
        put32(table+i*8u,0x1234u+i);
        put32(table+i*8u+4u,14u);
    }
    put32(table+80u,0xfffffffeu); put32(table+84u,3u);
    if(scenario==1)put32(table,0xfffffffeu);
    const int64_t key=scenario==2?0xfffffffeLL:-2LL;
    invoke<&C04038>(env,guest,entries[GA2_DISC],uint64_t(77),key,gptr<void>(values-16u),
                     uint64_t(scenario==3),int64_t(1));
    GA2T_CHECK(get16(child+offset+half)==(scenario==0?0x8123u:0u));
    GA2T_CHECK(get16(child+offset+half+2u)==(scenario==0?0xfedcu:0u));
    GA2T_CHECK(get64(kStack-16u)==kReturn && env.preserved());
    for(uint32_t i=0;i<88u;i+=4u)GA2T_CHECK(get32(kStack-0x70u+i)==get32(table+i));
}
}
int runW723C04038()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(int i=0;i<4;++i) runCase(guest,i);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW723C04038);
}
GA2_END_DISC_NS
