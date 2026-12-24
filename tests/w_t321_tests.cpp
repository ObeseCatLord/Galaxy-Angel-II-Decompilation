// Synthetic scene, callback and aligned file fixtures for t321.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t86.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00a00000u, obj=0x00a10000u, vt=0x00a20000u,
    path=0x00a30000u, header=0x00a40000u, entry=0x00a50000u,
    data=0x00a60000u, node=0x00a70000u, bank=0x00a80000u, slot=0x00a90000u,
    heap=0x00b00000u;
constexpr uint32_t fw[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t fileSlot[]{0x2b68ecu,0x2d2decu,0x2b83ecu,0x2e0e6cu,0x2d3e6cu};
constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
void text321(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void setup321(Env &env) {
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(self),0,0xa0000u);
}
void scene321(bool guest) {
    Env env; if(!env.ok) return;
    setup321(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t word=0xacu;
#else
    constexpr uint32_t word=0xb0u;
#endif
    put32(fw[GA2_DISC],obj); put32(obj+word,1u);
    (void)invoke<&CScene_vfn_6>(env,guest,kAddr_CScene_vfn_6);
    GA2T_CHECK(get32(fw[GA2_DISC])==obj && get32(obj+word)==1u);
    put32(self+0x18u,node); put32(self+0x1cu,node);
    (void)invoke<&CSceneControl_vfn_9>(env,guest,kAddr_CSceneControl_vfn_9,gptr<void>(self),0.75f);
    GA2T_CHECK(stubs().seen.empty());
    put32(self+0x18u,node); put32(self+0x1cu,node+8u); put32(node,obj);
    vtableSlot(obj+4u,vt,0x10u,4,stubAddress(0));
    (void)invoke<&CSceneControl_vfn_9>(env,guest,kAddr_CSceneControl_vfn_9,gptr<void>(self),0.75f);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) {
        const auto &s=stubs().seen[0];
        GA2T_CHECK(static_cast<uint32_t>(s.a0)==obj+4u && static_cast<uint32_t>(s.a1)==obj);
        GA2T_CHECK(s.f12==floatBitsOf(0.75f));
    }
    put32(self+4u,7u); put32(self+0x18u,node+8u); put32(self+0x1cu,node+8u);
    (void)invoke<&CSceneControl_vfn_9>(env,guest,kAddr_CSceneControl_vfn_9,gptr<void>(self),0.f);
    GA2T_CHECK(get32(self+4u)==0u && stubs().seen.size()==1u);
    GA2T_CHECK(!guest || env.preserved());
}
// Exercise each dispatch slot with distinct object and table pointers.
void sceneStates321(bool guest) {
    Env env; if(!env.ok) return;
    setup321(env);
    put32(kData_Obj_PktState_t161+0x34u,0xffffffffu);
    put32(kData_Obj_DelayedRecords_t205+0xcu,0u);
    constexpr uint32_t dispatch=vt+0x200u, other=obj+0x100u, otherTable=vt+0x100u;
    put32(self+0x34u,dispatch);
    put16(dispatch+0x60u,static_cast<uint16_t>(-8)); put32(dispatch+0x64u,stubAddress(0));
    put16(dispatch+0x68u,12u); put32(dispatch+0x6cu,stubAddress(1));
    put32(self+0x18u,node); put32(self+0x1cu,node);
    put32(self+8u,0x12345678u); put32(self+0xcu,0x76543210u);
    auto run=[&](float dt) {
        (void)invoke<&CSceneControl_vfn_9>(env,guest,kAddr_CSceneControl_vfn_9,gptr<void>(self),dt);
    };
    put32(self+4u,2u); run(0.5f);
    GA2T_CHECK(get32(self+4u)==0u && stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
        const auto &c=stubs().seen[0];
        GA2T_CHECK(c.stub==1u && c.a0==sx(self+12u) && c.a1==0x12345678u && c.a2==2u && c.a3==0x76543210u);
    }
    stubs().reset();
    put32(self+4u,1u); run(0.25f);
    GA2T_CHECK(get32(self+4u)==0u && stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        GA2T_CHECK(stubs().seen[0].stub==0u && stubs().seen[0].a0==sx(self-8u));
        const auto &c=stubs().seen[1];
        GA2T_CHECK(c.stub==1u && c.a0==sx(self+12u) && c.a2==1u && c.a3==0x76543210u);
    }
    stubs().reset();
    vtableSlot(obj+4u,vt,0x38u,-4,stubAddress(2));
    vtableSlot(other+4u,otherTable,0x20u,8,stubAddress(3));
    put16(otherTable+0x10u,8u); put32(otherTable+0x14u,stubAddress(0));
    put32(node,obj); put32(node-8u,other);
    put32(self+0x18u,node-8u); put32(self+0x1cu,node+8u); put32(self+4u,3u);
    run(1.25f);
    GA2T_CHECK(get32(self+4u)==0u && get32(self+0x1cu)==node && stubs().seen.size()==3u);
    if(stubs().seen.size()==3u) {
        GA2T_CHECK(stubs().seen[0].stub==2u && stubs().seen[0].a0==sx(obj-4u) && stubs().seen[0].a1==3u);
        GA2T_CHECK(stubs().seen[1].stub==3u && stubs().seen[1].a0==sx(other+8u) && stubs().seen[1].a1==0x76543210u);
        GA2T_CHECK(stubs().seen[2].stub==0u && stubs().seen[2].a0==sx(other+8u) && stubs().seen[2].a1==other);
        GA2T_CHECK(stubs().seen[2].f12==floatBitsOf(1.25f));
    }
    GA2T_CHECK(!guest || env.preserved());
}
void callback321(bool guest) {
    Env env; if(!env.ok) return;
    setup321(env);
    put32(self,2u); put32(self+0xcu,1u); put32(self+0x10u,0u); put32(self+0x14u,node);
    (void)invoke<&C00790>(env,guest,kAddr_C00790,1ull,(uint64_t(35u)<<32)|self);
    GA2T_CHECK(get32(node+4u)==8u && get32(self+0x10u)==1u && get32(self)==3u);
    put32(self,2u); put32(self+0x10u,0u);
    (void)invoke<&C00790>(env,guest,kAddr_C00790,0ull,(uint64_t(1u)<<32)|self);
    GA2T_CHECK(get32(node+4u)==8u && get32(self)==3u);
    GA2T_CHECK(!guest || env.preserved());
}
void file321(bool guest) {
    Env env; if(!env.ok) return;
    setup321(env);
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
    put32(kData_PathTableBase,0u); put32(kData_FcacheEnabled_4e90e8,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Ptr_FileStream_t237,0u); put32(kData_GlobalObjectPtr,0u);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+12u,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); text321(path,"file");
    put32(entry,path); put32(entry+4u,0u); put32(entry+8u,12u); put32(entry+12u,0u);
    put32(data,0u); put32(data+4u,0x12345678u); put32(data+8u,3u);
    put32(fileSlot[GA2_DISC],0u);
    GA2T_CHECK(invoke<&C00675>(env,guest,kAddr_C00675,gptr<const char>(path))==1u);
    const uint32_t rec=get32(fileSlot[GA2_DISC]);
    GA2T_CHECK(rec!=0u);
    if(rec) {
        GA2T_CHECK(get32(rec)==0x12345678u && get32(rec+8u)==3u && get32(rec+12u)==16u);
        const uint32_t buf=get32(rec+4u);
        GA2T_CHECK(buf && (buf&63u)==0u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void bank321(bool guest) {
    Env env; if(!env.ok) return;
    setup321(env);
    (void)invoke<&C06719>(env,guest,kAddr_C06719,gptr<void>(self));
    GA2T_CHECK(*mem(self)==0u);
    // The decimal reentrancy block and free lists live at 0x900000 and 0x910000.
    // Keep scene/vector storage separate from those allocator nodes.
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    // The stdio buffer also uses 0x910000; place Bigint nodes in their own pool.
    strtodenv::seedFreeLists(t44idx::kReent,0x00b80000u);
    GA2T_CHECK(get32(kData_ReentVar)==t44idx::kReent);
    GA2T_CHECK(get32(t44idx::kReent+0x4cu)==0x00b80000u);
    const uint32_t decimal=strtodenv::leadingTable();
    GA2T_CHECK(get32(decimal)==kAddr_Libc_strtod_r+0x3f4u);
    GA2T_CHECK(get64(decimal+0x390u)==strtodenv::bits(1.0));
    GA2T_CHECK(get64(decimal+0x398u)==strtodenv::bits(10.0));
    GA2T_CHECK(get64(decimal+0x4a8u)==0x7ff0000000000000ull);
    for(uint32_t k=0;k<10u;++k) GA2T_CHECK(get32(0x00b80000u+4u*k)!=0u);
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
    put32(hook[GA2_DISC],0u); put32(kData_PathTableBase,0u); put32(kData_FcacheEnabled_4e90e8,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu); put32(kData_Ptr_FileStream_t237,0u);
    put32(kData_GlobalObjectPtr,0u); put32(kData_Flag1CC,0xffffffffu); put32(kData_Flag1D0,0xffffffffu);
    put32(kData_List_FreeLoads_t216,1u); put32(kData_List_FreeLoads_t216+4u,node+0x800u);
    put32(kData_List_FreeLoads_t216+8u,node+0x800u); put32(kData_List_DoneLoads_t216,0u);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+12u,data); put32(kData_NamedTables+0x24u,1u); put32(header+4u,1u);
    text321(self,"idx"); text321(path,"idx"); text321(prefix[GA2_DISC],"tag:");
    const uint32_t fmt=GA2_DISC_IS(ZETTAI)?0x2dc0a0u:0x2ddc20u;
    text321(fmt,"A%u"); text321(fmt+0x10u,"B%u");
    for(uint32_t i=0;i<4u;++i) {
        char key[8]={'F',static_cast<char>('0'+i),0};
        text321(fmt+0x18u+8u*i,key);
    }
    const char *keys[]{"I0","I1","I2","FL"};
    for(uint32_t i=0;i<4u;++i) text321(fmt+0x40u+8u*i,keys[i]);
    const char *contents="[A0]\nF0=1\nF1=2\nF2=3\nF3=4\n[B0]\nI0=0\nI1=0\nI2=0\nFL=1\n";
    std::memcpy(mem(data),contents,std::strlen(contents)+1u);
    put32(entry,path); put32(entry+4u,0u); put32(entry+8u,static_cast<uint32_t>(std::strlen(contents))); put32(entry+12u,0u);
    put32(self+0x84u,obj); put32(self+0x88u,obj); put32(self+0x8cu,obj+0x100u);
    put32(self+0x94u,node); put32(self+0x98u,node); put32(self+0x9cu,node+0x100u);
    put32(kData_Ptr_2badf0_t119,bank);
    constexpr uint32_t listObject=node+0x1000u;
    put32(bank+0x20u,listObject+4u); put32(listObject+4u,bank+0x20u);
    put32(listObject+0xcu,1u); vtableSlot(listObject,vt,0x30u,0,stubAddress(0));
    stubs().results[0]={1u};
    put32(bank+0x830u,1u); put32(bank+0x30u,slot); put32(slot+0x20u,1u);
    put32(slot+4u,bank+0x20u);
    vtableSlot(slot,vt+0x100u,0x38u,0,stubAddress(1));
    (void)invoke<&C06719>(env,guest,kAddr_C06719,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==2u);
    if(stubs().seen.size()==2u) {
        GA2T_CHECK(stubs().seen[0].stub==0u && stubs().seen[1].stub==1u);
        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[1].a1)==1u && static_cast<uint32_t>(stubs().seen[1].a2)==1u);
        const auto &call=stubs().seen[1];
        GA2T_CHECK(call.f12==floatBitsOf(1.f) && floatBitsOf(env.ctx.f[20])==0x3f000014u);
        GA2T_CHECK(get32(obj)==0x3f800000u && get32(obj+4u)==0x40000000u);
        GA2T_CHECK(get32(obj+8u)==0x40400000u && get32(obj+12u)==0x40800000u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW321Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
        scene321(guest); sceneStates321(guest); callback321(guest); file321(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW321Functions);
#if GA2_FAMILY_IS(A)
int runW321Bank() {
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) bank321(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW321Bank);
#endif
}
GA2_END_DISC_NS
