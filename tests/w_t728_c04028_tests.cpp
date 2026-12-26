// Inactive, empty, populated and skipped child lists.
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
    constexpr uint32_t entries[]={0x1fc5f0u,0x215ba0u,0x1fe098u,0x222518u,0x216900u};
    constexpr uint32_t tables[]={0x2e5f88u,0x303718u,0x2e7c28u,0x311f58u,0x304b98u};
    constexpr uint32_t parent=0x9b0000u,left=0x9c0000u,right=values-32u,head=parent+16u;
    std::memset(mem(tables[GA2_DISC]),0,88u);
    put16(parent+10u,0xffffu);put16(parent+8u,scenario==0?0u:2u);
    put32(head,scenario==1?head:left);
    put32(left,right);put32(right,head);
    put16(left+10u,3u);put16(left+32u,55u);put16(left+34u,66u);put16(left+36u,7u);
    put16(right+10u,3u);
    invoke<&C04028>(env,guest,entries[GA2_DISC],uint64_t(77),gptr<void>(parent),
                     uint64_t(scenario==3),int64_t(1));
    GA2T_CHECK(get16(child+offset+half)==(scenario==2?0x8123u:0u));
    GA2T_CHECK(get16(child+offset+half+2u)==(scenario==2?0xfedcu:0u));
    for(unsigned i=0;i<5u;++i)GA2T_CHECK(get64(kStack-48u+i*8u)==pattern(16u+i));
    GA2T_CHECK(get64(kStack-8u)==kReturn && env.preserved());
}
}
int runW728C04028()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(int i=0;i<4;++i) runCase(guest,i);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW728C04028);
}
GA2_END_DISC_NS
