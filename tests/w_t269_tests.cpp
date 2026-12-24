// t269: synthetic libpad DMA headers, including closed ports and rejected queries.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t dma269=0x009a0000u, out269=0x009a1000u;
constexpr uint32_t record269=kData_PadPorts_t188+0x70u+2u*0x1cu;
void seed269() {
    std::memset(mem(dma269),0,0x100u);
    std::memset(mem(out269),0xcc,0x100u);
    std::memset(mem(record269),0,0x1cu);
    put32(record269,dma269); put32(record269+0x10u,1u);
    put32(dma269+0x58u,10u); put32(dma269+0xd8u,9u);
    mem(dma269)[0]=0x31u; mem(dma269)[1]=0x42u;
    put32(dma269+0x60u,8u);
    mem(dma269)[0x64u]=2u; mem(dma269)[0x65u]=0x73u; mem(dma269)[0x66u]=2u;
    mem(dma269)[0x68u]=2u; mem(dma269)[0x69u]=3u; mem(dma269)[0x6au]=2u;
    mem(dma269)[0x70u]=6u; mem(dma269)[0x71u]=2u; mem(dma269)[0x72u]=1u;
    mem(dma269)[0x34u]=41u; mem(dma269)[0x35u]=42u;
    mem(dma269)[0x36u]=43u; mem(dma269)[0x37u]=44u;
    put16(dma269+0x52u,0x1234u); put16(dma269+0x56u,0xab34u);
}
uint64_t act269(Env &e,bool guest,int64_t a,int64_t m) {
    e.prepare();
    return invoke<&scePadInfoAct>(e,guest,kAddr_scePadInfoAct,int32_t(1),int32_t(2),a,m);
}
uint64_t mode269(Env &e,bool guest,int64_t m,int64_t i) {
    e.prepare();
    return invoke<&scePadInfoMode>(e,guest,kAddr_scePadInfoMode,int32_t(1),int32_t(2),m,i);
}
void cases269(Env &e,bool guest) {
    seed269(); e.prepare();
    GA2T_CHECK(invoke<&scePadRead>(e,guest,kAddr_scePadRead,int32_t(1),int32_t(2),gptr<void>(out269))==8u);
    GA2T_CHECK(std::memcmp(mem(out269),mem(dma269),8u)==0 && mem(out269)[8]==0xccu);
    put32(dma269+0xd8u,11u); mem(dma269+0x80u)[0]=0x55u; put32(dma269+0xe0u,4u);
    e.prepare();
    GA2T_CHECK(invoke<&scePadRead>(e,guest,kAddr_scePadRead,int32_t(1),int32_t(2),gptr<void>(out269))==4u);
    GA2T_CHECK(mem(out269)[0]==0x55u);
    put32(record269+0x10u,0u); e.prepare();
    GA2T_CHECK(invoke<&scePadRead>(e,guest,kAddr_scePadRead,int32_t(1),int32_t(2),gptr<void>(out269))==0u);
    e.prepare(); GA2T_CHECK(invoke<&scePadGetState>(e,guest,kAddr_scePadGetState,int32_t(1),int32_t(2))==99u);
    e.prepare(); GA2T_CHECK(invoke<&scePadGetReqState>(e,guest,kAddr_scePadGetReqState,int32_t(1),int32_t(2))==0u);
    e.prepare(); GA2T_CHECK(invoke<&scePadInfoPressMode>(e,guest,kAddr_scePadInfoPressMode,int32_t(1),int32_t(2))==0u);
    GA2T_CHECK(act269(e,guest,0,2)==0u && mode269(e,guest,1,0)==0u);
    seed269(); e.prepare();
    GA2T_CHECK(invoke<&scePadGetState>(e,guest,kAddr_scePadGetState,int32_t(1),int32_t(2))==5u);
    mem(dma269)[0x71u]=1u; e.prepare();
    GA2T_CHECK(invoke<&scePadGetState>(e,guest,kAddr_scePadGetState,int32_t(1),int32_t(2))==6u);
    e.prepare(); GA2T_CHECK(invoke<&scePadGetReqState>(e,guest,kAddr_scePadGetReqState,int32_t(1),int32_t(2))==1u);
    e.prepare(); GA2T_CHECK(invoke<&scePadInfoPressMode>(e,guest,kAddr_scePadInfoPressMode,int32_t(1),int32_t(2))==1u);
    GA2T_CHECK(act269(e,guest,-1,2)==2u && act269(e,guest,2,2)==0u);
    for (int64_t m=1;m<=4;++m) GA2T_CHECK(act269(e,guest,1,m)==static_cast<uint64_t>(41+m-1));
    GA2T_CHECK(act269(e,guest,1,0)==0u && act269(e,guest,1,5)==0u);
    GA2T_CHECK(act269(e,guest,1,0x100000002ll)==0u);
    GA2T_CHECK(act269(e,guest,0x100000000ll,2)==0u);
    GA2T_CHECK(mode269(e,guest,1,0)==7u && mode269(e,guest,2,0)==0xab34u && mode269(e,guest,3,0)==3u);
    GA2T_CHECK(mode269(e,guest,4,-1)==2u && mode269(e,guest,4,1)==0x1234u && mode269(e,guest,4,2)==0u);
    mem(dma269)[0x65u]=0xf3u; GA2T_CHECK(mode269(e,guest,1,0)==0u);
    mem(dma269)[0x64u]=1u; GA2T_CHECK(act269(e,guest,-1,2)==0u && mode269(e,guest,4,-1)==0u);
    e.prepare(); GA2T_CHECK(invoke<&scePadInfoPressMode>(e,guest,kAddr_scePadInfoPressMode,int32_t(1),int32_t(2))==0u);
    mem(dma269)[0x64u]=2u; mem(dma269)[0x66u]=0u;
    e.prepare(); GA2T_CHECK(invoke<&scePadInfoPressMode>(e,guest,kAddr_scePadInfoPressMode,int32_t(1),int32_t(2))==0u);
    mem(dma269)[0x72u]=0u;
    GA2T_CHECK(act269(e,guest,-1,2)==0u && mode269(e,guest,1,0)==0u);
}
}
int runW269Pad() {
    const int before = counters().failures;
    Env env; GA2T_CHECK(env.ok);
    if (env.ok) for (bool guest : {false,true}) cases269(env,guest);
    return counters().failures - before;
}
GA2T_REGISTER(runW269Pad);
}
GA2_END_DISC_NS
