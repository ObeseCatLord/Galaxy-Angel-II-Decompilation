// Synthetic texture references and effect transitions.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t205.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, path=0xa02000, node=0xa04000, effect=0xa06000;
void prepare378(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void textures378(bool guest)
{
    Env env; if(!env.ok) return;
    prepare378(env);
    t44idx::setupLibc(); t157test::seedStdio();
    std::memcpy(mem(path),"fixture",8);
    const uint32_t head=kData_NodeList_7fb700;
    put32(head,node+0x1c); put32(node+0x1c,head);
    std::memcpy(mem(node+0x34),"fixture",8);
    put32(node+0x18,1);
    put32(self+0x64,0x12345678);
    invoke<&C02290>(env,guest,kAddr_C02290,gptr<void>(self),gptr<const char>(0));
    GA2T_CHECK(get32(self+0x64)==0x12345678);
    invoke<&C02290>(env,guest,kAddr_C02290,gptr<void>(self),gptr<const char>(path));
    GA2T_CHECK(get32(self+0x64)==node && get32(node+0x18)==2);
    invoke<&C02533>(env,guest,kAddr_C02533,gptr<void>(self),gptr<const char>(path));
    GA2T_CHECK(get32(self+0x170)==node && get32(node+0x18)==3);
    GA2T_CHECK(!guest || env.preserved());
}
void parserNumbers378(bool guest)
{
    Env env; if(!env.ok) return;
    prepare378(env);
    t44idx::setupLibc(); t157test::seedStdio();
#ifndef runNative
    strtodenv::seedDivisionTables();
#endif
    struct Case { const char *text; int64_t value; uint32_t consumed; };
    constexpr Case cases[]={{"0",0,1},{"-123x",-123,4},{"2147483647!",2147483647,10}};
    constexpr uint32_t end=0xa03000;
    for (const auto &c : cases) {
        env.prepare();
        std::memcpy(mem(path),c.text,std::strlen(c.text)+1);
        put32(end,0);
        const uint64_t result=invoke<&Libc_strtol>(env,guest,kAddr_Libc_strtol,
            gptr<const char>(path),gptr<gptr<const char>>(end),int64_t(10));
        GA2T_CHECK(result==static_cast<uint64_t>(c.value));
        GA2T_CHECK(get32(end)==path+c.consumed);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void chapters378(bool guest, bool empty = false)
{
    Env env; if(!env.ok) return;
    prepare378(env);
    t44idx::setupLibc(); t157test::seedStdio();
#ifndef runNative
    // The index parser calls strtol for # keys; its guest libgcc division
    // reads the per-disc bit-width tables, which an empty arena lacks.
    strtodenv::seedDivisionTables();
#endif
    constexpr uint32_t heap=0xb00000, header=0xa08000, entry=0xa09000, data=0xa0a000;
    constexpr uint32_t hooks[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};
    constexpr uint32_t prefixes[]{0x2d9670,0x2f5e80,0x2db1f0,0x304100,0x2f6f80};
    constexpr uint32_t bases[]{0x2e45a8,0x301c78,0x2e6248,0x3102e8,0x3030a8};
    const uint32_t base=bases[GA2_DISC];
    auto text=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    text(base,"BASE"); text(base+8,"CHAPTER_MAX"); text(base+0x18,"ROUTE_MAX");
    text(base+0x28,"EYECATCH_MAX"); text(base+0x38,"RMB_MAX"); text(base+0x40,"SLG_MAX");
    text(base+0x48,"CHAPTER%02d_%02d");
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000);
    put32(hooks[GA2_DISC],0); put32(kData_Word_TextFd_t205,0xffffffff);
    std::memset(mem(kData_NamedTables),0,0x140);
    put32(kData_NamedTables+4,header); put32(kData_NamedTables+8,entry);
    put32(kData_NamedTables+0xc,data); put32(kData_NamedTables+0x24,1);
    put32(header+4,1);
    text(path,"a"); text(path+0x100,"b"); text(data+0x1000,"ab");
    text(prefixes[GA2_DISC],"tag:");
    constexpr char contents[]="[BASE]\nCHAPTER_MAX=0\nROUTE_MAX=1\nEYECATCH_MAX=2\nRMB_MAX=1\nSLG_MAX=1\n"
        "[CHAPTER00_00]\n#0=E:hello\n#1=E:R\n#2=R:N\n#3=S:E\n";
    constexpr char emptyContents[]="[BASE]\nCHAPTER_MAX=0\nROUTE_MAX=1\nEYECATCH_MAX=0\nRMB_MAX=0\nSLG_MAX=0\n"
        "[CHAPTER00_00]\n#0=E:should_not_be_read\n";
    const char *fixture=empty ? emptyContents : contents;
    const uint32_t fixtureSize=empty ? sizeof(emptyContents)-1 : sizeof(contents)-1;
    std::memcpy(mem(data),fixture,fixtureSize+1);
    put32(entry,data+0x1000); put32(entry+4,0); put32(entry+8,fixtureSize); put32(entry+0xc,0);
    std::memset(mem(self),0,0x10);
    invoke<&C03260>(env,guest,kAddr_C03260,gptr<void>(self),gptr<const char>(path+0x100),gptr<const char>(path));
    const uint32_t record=get32(self+4);
    GA2T_CHECK(record!=0 && get32(self+8)==record+0x38);
    if(record && empty)
    {
        GA2T_CHECK(get32(record+0x10)==get32(record+0xc));
        GA2T_CHECK(get32(record+0x20)==get32(record+0x1c));
        GA2T_CHECK(get32(record+0x30)==get32(record+0x2c));
    }
    if(record && !empty)
    {
        const uint32_t e=get32(record+0xc), r=get32(record+0x1c), slg=get32(record+0x2c);
        GA2T_CHECK(e && r && slg);
        if(e && r && slg)
        {
            GA2T_CHECK(get32(e)==0 && std::strcmp(reinterpret_cast<const char *>(mem(e+4)),"hello")==0);
            GA2T_CHECK(get32(e+0x24)==1 && get32(e+0x28)==1);
            GA2T_CHECK(get32(r)==3 && get32(r+4)==1);
            GA2T_CHECK(get32(slg)==2 && get32(slg+4)==2);
        }
    }
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void effect378(bool guest, bool active)
{
    Env env; if(!env.ok) return;
    prepare378(env);
    put32(self+0x10,effect);
    put32(self+0xc,0x1234);
    put32(self+0x1c,0x12345678); put32(self+0x20,0x87654321);
    put32(effect,0);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t table=0x2ea008;
#else
    constexpr uint32_t table=0x2eb0b8;
#endif
    put32(table,0x41200000); put32(table+4,0x40e00000);
    auto run=[&](uint64_t key) {
        env.prepare();
        invoke<&C07313>(env,guest,kAddr_C07313,gptr<void>(self),uint64_t(0),key);
    };
    env.prepare();
    invoke<&C07313>(env,guest,kAddr_C07313,gptr<void>(self),uint64_t(1),uint64_t(0x1234));
    GA2T_CHECK(get32(self+0x2c)==0x40e00000);
    run(0x1234);
    GA2T_CHECK(get32(self+0x2c)==0x41200000 && get32(self+0x34)==0x3f800000);
    GA2T_CHECK(get32(self+0x50)==0x12345678 && get32(self+0x54)==0x87654321);
    run(0x21234);
    GA2T_CHECK(get32(self+0xc)==0x21234 && (get32(effect)&2u)!=0 && !(get32(effect)&0x10u));
    run(0x41234);
    GA2T_CHECK(get32(self+0xc)==0x41234 && !(get32(effect)&2u) && (get32(effect)&0x10u)!=0);
    run(0x1234);
    GA2T_CHECK(!(get32(effect)&0x12u) && get32(self+0xc)==0x1234);
    // An empty resource map makes replacement return no effect; the old one
    // is retained as the pending effect and its transition bit is cleared.
    constexpr uint32_t db=0xa08000;
    std::memset(mem(db),0,0x20);
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8,db+4);
    // Exercise an lw value with bit 31 set at the effect-factory call.
    // C03313 clears the timer only on a transition from active to inactive.
    put32(effect,0x80u | (active ? 1u : 0u));
    put32(self+8,0x80000000u); put32(effect+0xac,0xffffffff);
    run(0x5678);
    GA2T_CHECK(get32(self+0xc)==0x5678 && get32(self+0x10)==0 && get32(self+0x14)==effect);
    GA2T_CHECK(get32(effect)==0x80u);
    GA2T_CHECK(get32(effect+0xac)==(active ? 0u : 0xffffffffu));
    GA2T_CHECK(get32(self+0x40)==6 && get32(self+0x48)==0x3e999999);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW378Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        textures378(guest); parserNumbers378(guest); chapters378(guest); chapters378(guest, true);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        effect378(guest, false); effect378(guest, true);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW378Functions);
}
GA2_END_DISC_NS
