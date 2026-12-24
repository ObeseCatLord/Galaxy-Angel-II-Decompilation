// Synthetic cache, bank and indexed record fixtures for t315.
#include "ga2gen.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "w_t44_idx_env.h"

#include <cstdio>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000u, path=0xa01000u, node=0xa02000u, header=0xa03000u,
    entry=0xa04000u, data=0xa05000u, heap=0xb00000u, packet=0xc00000u;
constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t fmt=GA2_DISC_IS(MUGEN_1)?0x2f88b0u:GA2_DISC_IS(EIGOU_1)?0x306b30u:0x2f99b0u;
constexpr uint32_t stride=20u;
#else
constexpr uint32_t fmt=GA2_DISC_IS(ZETTAI)?0x2dc0a0u:0x2ddc20u;
constexpr uint32_t stride=16u;
#endif
void text(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void cache315(bool guest) {
    Env env;
    if(!env.ok) return;
    boot(env);
    const uint32_t sentinel=self+0x78u, link=node+0x88u;
    std::memset(mem(self),0,0xa0u);
    std::memset(mem(node),0,0xc0u);
    text(path,"bank"); text(node,"bank");
    put32(sentinel,link); put32(sentinel+4u,link);
    put32(link,sentinel); put32(link+4u,sentinel);
    put32(node+0x90u,1u); put32(node+0x94u,9u);
    put32(kStack,29u);
    (void)invoke<&C00736>(env,guest,kAddr_C00736,gptr<void>(self),gptr<const char>(path),
                          1ull,17ull,1ull,0ull,0ull,23u,29u);
    GA2T_CHECK(get32(node+0x94u)==17u && get32(node+0x90u)==3u);
    GA2T_CHECK(get32(sentinel)==link && get32(sentinel+4u)==link);
    GA2T_CHECK(!guest || env.preserved());
}
void bank315(bool guest,uint32_t state,bool pending) {
    Env env;
    if(!env.ok) return;
    boot(env);
    std::memset(mem(self),0,0x200u);
    put32(self,state); put32(self+4u,7u);
    put32(self+0x18u,pending?1u:0u);
    put32(kData_GlobalObjectPtr,0u);
    put32(kData_Flag1CC,0xffffffffu);
    put32(kData_Flag1D0,0xffffffffu);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    text(self+0x9cu,"missing/");
    put32(kData_Word_ScreamHold_t200,1u);
    put32(kData_Word_ScreamPending_t200,0u);
    put32(kData_Word_ScreamIndex_t200,0u);
    put32(kData_Ptr_ScreamSend_t200,packet);
    put32(kData_Word_ScreamFree_t200,0x800u);
    put32(packet,3u);
    (void)invoke<&C00791>(env,guest,kAddr_C00791,gptr<void>(self));
    GA2T_CHECK(get32(self)==(state==4u?0u:state));
    GA2T_CHECK(get32(self+4u)==(state==4u?0u:7u));
    GA2T_CHECK(get32(self+0x18u)==(state==4u && pending?0u:pending?1u:0u));
    if(state==4u) {
        GA2T_CHECK(get16(packet+0x800u)==5u && get16(packet+0x802u)==0u);
        if(pending) GA2T_CHECK(*mem(self+0x9cu)==0u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void loader315(bool guest) {
    Env env;
    if(!env.ok) return;
    boot(env);
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
    constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
    put32(hook[GA2_DISC],0u);
    put32(kData_PathTableBase,0u);
    put32(kData_FcacheEnabled_4e90e8,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Ptr_FileStream_t237,0u);
    put32(kData_GlobalObjectPtr,0u);
    put32(kData_Flag1CC,0xffffffffu);
    put32(kData_Flag1D0,0xffffffffu);
    put32(kData_List_FreeLoads_t216,1u);
    put32(kData_List_FreeLoads_t216+4u,node);
    put32(kData_List_FreeLoads_t216+8u,node);
    put32(kData_List_DoneLoads_t216,0u);
    std::memset(mem(self),0,0x100u);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header);
    put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+12u,data);
    put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u);
    text(path,"idx");
    text(prefix[GA2_DISC],"tag:");
    text(fmt,"A%u"); text(fmt+0x10u,"B%u");
    for(uint32_t i=0;i<stride/4u;++i) {
        char key[8]; std::snprintf(key,sizeof key,"F%u",i);
        text(fmt+0x18u+(i==4u?0x28u:8u*i),key);
    }
    const uint32_t keys=fmt+(stride==20u?0x50u:0x40u);
    const char *ints[]{"I0","I1","I2","FL","F2"};
    for(uint32_t i=0;i<(stride==20u?5u:4u);++i) text(keys+8u*i,ints[i]);
    std::string contents;
    for(unsigned i=0;i<2;++i) {
        contents+="[A"+std::to_string(i)+"]\n";
        for(unsigned j=0;j<stride/4u;++j)
            contents+="F"+std::to_string(j)+"="+std::to_string(i*5u+j+1u)+"\n";
    }
    contents+="[B0]\nI0=12\nI1=34\nI2=7\nFL=1\nF2=0\n";
    contents+="[B1]\nI0=5\nI1=6\nI2=1\nFL=0\nF2=1\n";
    std::memcpy(mem(data),contents.c_str(),contents.size()+1u);
    put32(entry,path); put32(entry+4u,0u);
    put32(entry+8u,static_cast<uint32_t>(contents.size())); put32(entry+12u,0u);
    // Both ranges start with spare capacity; first has one excess element, second is empty.
    put32(self+0x84u,node+0x100u);
    put32(self+0x88u,node+0x100u+3u*stride);
    put32(self+0x8cu,node+0x400u);
    put32(self+0x94u,node+0x500u); put32(self+0x98u,node+0x500u);
    put32(self+0x9cu,node+0x700u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    (void)invoke<&C00927>(env,guest,kAddr_C00927,gptr<void>(self),gptr<const char>(path));
#else
    (void)invoke<&C06717>(env,guest,kAddr_C06717,gptr<void>(self),gptr<const char>(path));
#endif
    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(self)),"idx")==0);
    GA2T_CHECK(get32(self+0x88u)==node+0x100u+2u*stride);
    GA2T_CHECK(get32(self+0x98u)==node+0x510u);
    for(uint32_t i=0;i<2u;++i)
        for(uint32_t j=0;j<stride/4u;++j) {
            const float want=static_cast<float>(i*5u+j+1u);
            uint32_t bits; std::memcpy(&bits,&want,4u);
            GA2T_CHECK(get32(node+0x100u+i*stride+4u*j)==bits);
        }
    GA2T_CHECK(get16(node+0x500u)==1u && get16(node+0x506u)==0u);
    GA2T_CHECK(get16(node+0x502u)==12u && get16(node+0x504u)==34u);
    GA2T_CHECK(get16(node+0x508u)==(stride==20u?2u:0u));
    GA2T_CHECK(get16(node+0x50eu)==1u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW315Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        cache315(guest);
        bank315(guest,3u,false);
        bank315(guest,4u,false);
        bank315(guest,4u,true);
        loader315(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW315Functions);
}
GA2_END_DISC_NS
