#include "w_t181_support.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t105.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void checkCase(bool guest,int scenario)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();t181test::seedHeap(kData_Heap_t181,0x00a00000u,0x40000u);
    constexpr uint32_t entry[]={0x1d8bc8u,0x1f1268u,0x1da670u,0x1fb5a0u,0x1f1e48u};
    constexpr uint32_t db[]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
    constexpr uint32_t scene[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
    constexpr uint32_t vt[]={0x2d5df0u,0x2f2608u,0x2d7938u,0x300848u,0x2f36c8u};
    constexpr uint32_t s=0xb00000u,p=0xb20000u,freeList=p+0x3000u;
    put32(db[GA2_DISC],0u);
    put32(scene[GA2_DISC],0xb10000u);put32(0xb1000cu,0xb11000u);
    put32(kData_Ptr_HandleTables_t105,p);
    put32(p+4u,p+0x1000u);put32(p+8u,p+0x1010u);
    put32(p+0x14u,p+0x2000u);put32(p+0x18u,p+0x2010u);
    put32(p+0x20u,freeList);put32(p+0x24u,freeList);
    put32(p+0x28u,freeList+16u);put32(p+0x2cu,freeList+32u);
    for(unsigned i=0;i<4;++i)put32(freeList+4u*i,i);
    std::memset(mem(s),0xa5,0x1acu);
    const uint32_t manager=scenario?0xb30000u:0u,sp=get(env.ctx,29u);
    invoke<&C03482>(env,guest,entry[GA2_DISC],gptr<void>(s),gptr<void>(manager));
    GA2T_CHECK(get32(s+0x34u)==22u && get32(s+0x48u)==manager);
    GA2T_CHECK(get32(p+0x30u+22u*12u)==s+0x1cu);
    GA2T_CHECK(get32(s+8u)==vt[GA2_DISC]-64u);
    GA2T_CHECK(get32(s+0x24u)==vt[GA2_DISC] && get32(s+0x2cu)==vt[GA2_DISC]-24u);
    for(unsigned i=0;i<16;++i)GA2T_CHECK(get32(s+0x4cu+i*4u)==0u);
    GA2T_CHECK(get32(0xb10010u)==0u && get32(0xb11018u)==0xffffffffu && get32(0xb11004u)!=0u);
    GA2T_CHECK(get64(sp-32u)==pattern(16u)&&get64(sp-24u)==pattern(17u));
    GA2T_CHECK(get64(sp-16u)==kReturn && env.preserved());
}
}
int runW713C03482(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(int scenario=0;scenario<2;++scenario)checkCase(guest,scenario);
    return counters().failures-before;
}
GA2T_REGISTER(runW713C03482);
}
GA2_END_DISC_NS
