// Synthetic cases for the t318 common routines.
#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000u, name=0xa10000u, node=0xa20000u, other=0xa21000u,
                   data=0xa30000u, heap=0xb00000u, table=0xa40000u;
constexpr uint32_t pools[]{0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t idx[]{0x2dbcb0u,0x2f84c0u,0x2dd830u,0x306740u,0x2f95c0u};
void text(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void texture318(bool guest,bool available,uint64_t extra=0) {
    Env env; if(!env.ok) return;
    boot(env);
    const uint32_t pool=pools[GA2_DISC];
    put32(pool+0xcu,available?1u:0u);
    put32(pool+0x10u,available?node:0u);
    put32(node,0u);
    text(name,"abcdefghijklmnopq");
    put16(data+0x54u,640u); put16(data+0x56u,480u);
    const auto result=invoke<&C00533>(env,guest,kAddr_C00533,gptr<void>(self),gptr<const char>(name),
                                       gptr<void>(data),extra,0x12345678u,0u);
    GA2T_CHECK(static_cast<uint32_t>(result)==(available?node:0u));
    if(available) {
        GA2T_CHECK(get32(node+0xcu)==0x12345678u && get32(node+0x10u)==(extra?0x60000000u:0x40000000u));
        GA2T_CHECK(get32(node+0x28u)==data && get32(node+0x34u)==0xffffffffu);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(node+0x18u)),"abcdefghijklmno")==0);
        GA2T_CHECK(get32(node+0x44u)==floatBitsOf(320.f) && get32(node+0x48u)==floatBitsOf(240.f));
        GA2T_CHECK(get32(node+0x4cu)==floatBitsOf(640.f) && get32(node+0x50u)==floatBitsOf(480.f));
        GA2T_CHECK(get32(pool+0xcu)==0u && get32(pool+0x10u)==0u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void list318(bool guest,bool lookup) {
    Env env; if(!env.ok) return;
    boot(env);
    const uint32_t head=self+0x34u;
    text(name,"dir/item.ext"); text(data+4u,"item");
    put32(head,other); put32(head+4u,node);
    put32(other,node); put32(other+4u,head); put32(other+8u,data+0x100u);
    text(data+0x104u,"else");
    put32(node,head); put32(node+4u,other); put32(node+8u,data);
    const auto r=invoke<&C04489>(env,guest,kAddr_C04489,gptr<void>(self),gptr<const char>(name),lookup?1ull:0ull);
    GA2T_CHECK(static_cast<uint32_t>(r)==node);
    GA2T_CHECK(get32(head)==node && get32(node)==other && get32(node+4u)==head);
    GA2T_CHECK(get32(other)==head && get32(other+4u)==node && get32(head+4u)==other);
    // An absent name in lookup mode must not change the list or allocate.
    text(name,"dir/missing.ext");
    GA2T_CHECK(invoke<&C04489>(env,guest,kAddr_C04489,gptr<void>(self),gptr<const char>(name),1ull)==0u);
    GA2T_CHECK(get32(head)==node && get32(node)==other);
    text(name,"abcdefghijklmnopqrstuvwxyz0123456789");
    GA2T_CHECK(invoke<&C04489>(env,guest,kAddr_C04489,gptr<void>(self),gptr<const char>(name),0ull)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
// A cached index descriptor and a synthetic named text file; no device reads are needed.
void indexBoot() {
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    seedHeap(kData_Heap_t181,heap,0x40000u);
    constexpr uint32_t tables[]{0x4e90f8u,0x506c78u,0x4ead78u,0x5154f8u,0x5080f8u};
    const uint32_t cache=tables[GA2_DISC];
    std::memset(mem(cache),0,0x140u);
    put32(cache,node); put32(node,idx[GA2_DISC]); put32(cache+0x10u,1u);
    put32(kData_NamedTables+4u,node+0x100u);
    put32(kData_NamedTables+8u,node+0x200u);
    put32(kData_NamedTables+0xcu,data);
    put32(kData_NamedTables+0x24u,1u);
    put32(node+0x104u,1u);
    text(name,"test"); text(idx[GA2_DISC],"index"); text(idx[GA2_DISC]+8u,"B");
    text(idx[GA2_DISC]+16u,"D");
    const char contents[]="[B]\n#0=first\n#1=second\n";
    std::memcpy(mem(data),contents,sizeof contents);
    put32(node+0x200u,name); put32(node+0x204u,0u);
    put32(node+0x208u,sizeof(contents)-1u); put32(node+0x20cu,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
}
// Copy the strings before the reader releases its backing text.
std::vector<std::string> streamNames318;
void streamStub318(uint8_t *ram,R5900Context *ctx,PS2Runtime *runtime) {
    const uint32_t p=static_cast<uint32_t>(get(*ctx,5u));
    streamNames318.emplace_back(p?reinterpret_cast<const char *>(mem(p)):"");
    stubHandler<0>(ram,ctx,runtime);
}
void streams318(bool guest) {
    Env env; if(!env.ok) return;
    boot(env); indexBoot(); env.prepare();
    std::memset(mem(self),0,0x10000u);
    // Capture stream requests without accessing a sound device. Both the original
    // and the native call the same dependency through the guest function table.
    auto &runtime=env.scope.runtime;
    const uint32_t stream=kAddr_Common_RequestBgmStream_C00684;
    const auto old=runtime.hasFunction(stream)?runtime.lookupFunction(stream):PS2Runtime::RecompiledFunction{};
    const bool installed=runtime.registerFunction(stream,&streamStub318);
    GA2T_CHECK(installed);
    if(!installed) return;
    streamNames318.clear();
    invoke<&C00685>(env,guest,kAddr_C00685,gptr<void>(self),gptr<const char>(name));
    // #0 and #1 exist; #10 is absent, so the second iteration exits
    // before the increment. The stored count is the number of iterations advanced.
    GA2T_CHECK(get32(self+8u)==1u);
    GA2T_CHECK(stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        const auto &a=stubs().seen[0], &b=stubs().seen[1];
        constexpr uint32_t second[]{0x3c0cu,0x55acu,0x41acu,0x6c2cu,0x55acu};
        GA2T_CHECK(a.a0==self+0xcu && b.a0==self+second[GA2_DISC]);
        GA2T_CHECK(a.a1 && b.a1);
        GA2T_CHECK(streamNames318.size()==2u);
        if(streamNames318.size()==2u) {
            GA2T_CHECK(streamNames318[0]=="first" && streamNames318[1]=="second");
        }
    }
    runtime.registerFunction(stream,old);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void keyed318(bool guest,bool present) {
    Env env; if(!env.ok) return;
    boot(env);
    std::memset(mem(self),0,0xa0u);
    if(present) {
        indexBoot();
        text(self,"test");
        put32(kData_Ptr_2badf0_t119,table);
        put32(table+0x20u,table+0x20u);
        text(idx[GA2_DISC],"index");
        constexpr uint32_t formats[]{0u,0x2f88b0u,0u,0x306b30u,0x2f99b0u};
        const uint32_t fmt=formats[GA2_DISC];
        text(fmt,"A%u"); text(fmt+0x10u,"B%u");
        for(uint32_t i=0;i<5;++i) {
            const char keys[][3]={"F0","F1","F2","F3","F4"};
            text(fmt+0x18u+(i==4?0x28u:8u*i),keys[i]);
        }
        const char keys[][3]={"I0","I1","I2","FL","F2"};
        for(uint32_t i=0;i<5;++i) text(fmt+0x50u+8u*i,keys[i]);
        const char contents[]="[A0]\nF0=1\nF1=2\nF2=3\nF3=4\nF4=5\n[B0]\nI0=0\nI1=0\nI2=0\nFL=1\nF2=1\n";
        std::memcpy(mem(data),contents,sizeof contents);
        put32(node+0x208u,sizeof contents-1u);
        put32(self+0x84u,other+0x1000u); put32(self+0x88u,other+0x1000u);
        put32(self+0x8cu,other+0x1100u);
        put32(self+0x94u,other+0x1200u); put32(self+0x98u,other+0x1200u);
        put32(self+0x9cu,other+0x1300u);
        const uint32_t object=table+0x1000u, vtable=table+0x1100u;
        put32(table+0x20u,object+4u);
        put32(object,vtable); put32(object+4u,table+0x20u);
        put32(object+0xcu,1u); put32(object+0x20u,1u);
        put32(table+0x30u,object); put32(table+0x830u,1u);
        put16(vtable+0x30u,0u); put32(vtable+0x34u,stubAddress(0));
        put16(vtable+0x38u,0u); put32(vtable+0x3cu,stubAddress(1));
        stubs().results[0].push_back(1u);
    }
    env.prepare();
    invoke<&C00929>(env,guest,kAddr_C00929,gptr<void>(self));
    GA2T_CHECK(*mem(self)==(present?'t':0u));
    if(present) {
        GA2T_CHECK(get32(self+0x88u)==other+0x1014u);
        GA2T_CHECK(get32(self+0x98u)==other+0x1208u);
        GA2T_CHECK(get32(other+0x1000u)==floatBitsOf(1.f));
        GA2T_CHECK(stubs().served[0]==1u && stubs().served[1]==1u);
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen.front().a0==table+0x1000u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void projectionStack318() {
    Env env; if(!env.ok) return;
    boot(env);
    env.prepare();
    // The comparison adapter compensates for the callout link area.
    // The ninth float still occupies one additional aligned stack slot.
    uint32_t viewSp=get(env.ctx,29u), setupSp=viewSp;
#ifdef runNative
    if(::origcheck::find(reinterpret_cast<void *>(&sceVu0ViewScreenMatrix))) viewSp-=16u;
    if(::origcheck::find(reinterpret_cast<void *>(&Axl_SetupViewScreenMatrices))) setupSp-=16u;
#endif
    sceVu0ViewScreenMatrix(gptr<float>(self),1.f,2.f,3.f,4.f,5.f,0.f,1.f,1.f,100.f);
    GA2T_CHECK(get32(viewSp-0xa0u)==floatBitsOf(2.f));
    GA2T_CHECK(get32(viewSp-0xa0u+0x14u)==floatBitsOf(3.f));
    Axl_SetupViewScreenMatrices(gptr<void>(self),1.f,2.f,3.f,4.f,5.f,0.f,1.f,1.f,100.f);
    GA2T_CHECK(get32(setupSp-0x120u+0x30u)==floatBitsOf(4.f));
    GA2T_CHECK(get32(setupSp-0x120u+0x34u)==floatBitsOf(5.f));
}
void framework318(bool guest,bool lazy) {
    Env env; if(!env.ok) return;
    boot(env);
    seedHeap(kData_Heap_t181,heap,0x100000u);
    const uint32_t state=Axl_GetStateMember().addr;
    put32(state+8u,640u); put32(state+0xcu,480u); put32(state+0x18u,320u);
    put32(state+0x1cu,480u); put32(state+0x30u,floatBitsOf(2.f));
    constexpr uint32_t fw[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t handles[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t obj[]{0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
    put32(fw[GA2_DISC],node);
    put32(node+0x30u,stubAddress(0));
    put32(handles[GA2_DISC],lazy?0u:other);
    put32(obj[GA2_DISC],lazy?0u:other);
    put32(obj[GA2_DISC]+4u,lazy?0u:other);
    put32(kData_Ptr_BgmMgr_t216,other); put32(kData_Ptr_VoiceMgr_t216,other);
    put32(kData_Vtbl_2d4038_t120+0x10u,0u);
    put32(kData_Vtbl_2d4038_t120+0x14u,stubAddress(1));
    for(uint32_t i=0;i<8u;++i) put32(kData_AngleIn_2dc340_t120+4u*i,0u);
    env.prepare();
    invoke<&C00313>(env,guest,kAddr_C00313,gptr<void>(self));
    constexpr uint32_t bankSlot[]{0x2b694cu,0x2d2e4cu,0x2b844cu,0x2e0eccu,0x2d3eccu};
    const uint32_t first=get32(get32(bankSlot[GA2_DISC])+4u);
    GA2T_CHECK(first!=0u);
    GA2T_CHECK(get32(first+0x100u)==handles[GA2_DISC]);
    GA2T_CHECK(get32(self+0x10u)!=0u && get32(self+4u)!=0u);
    GA2T_CHECK(get32(kData_AxlTab+0x210u)==floatBitsOf(640.f));
    GA2T_CHECK(get32(kData_AxlTab+0x214u)==floatBitsOf(480.f));
    GA2T_CHECK(get32(get32(self+0x10u)+0x20u)==floatBitsOf(1.f));
    GA2T_CHECK(get32(get32(self+0x10u))==0x3f860a91u);
    GA2T_CHECK(get32(handles[GA2_DISC])!=0u && get32(obj[GA2_DISC]+4u)!=0u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW318Functions() {
    const int before=::ga2test::counters().failures;
    projectionStack318();
    for(bool guest:{false,true}) {
        texture318(guest,false); texture318(guest,true); texture318(guest,true,1u);
        list318(guest,false); list318(guest,true);
        streams318(guest);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        keyed318(guest,false); keyed318(guest,true);
#endif
        framework318(guest,false); framework318(guest,true);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW318Functions);
}
GA2_END_DISC_NS
