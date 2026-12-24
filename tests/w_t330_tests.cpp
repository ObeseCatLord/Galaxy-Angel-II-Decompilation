// Synthetic event command and resource request cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t11.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, fw=0x902000u, child=0x903000u, entries=0x904000u,
    obj=0x905000u, vt=0x906000u, ht=0x907000u, slots=0x908000u, gens=0x909000u,
    ev=0x90a000u, node=0x90b000u, cfg=0x90c000u;
constexpr uint32_t fwSlots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t htSlots[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t evSlots[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t mgrSlots[]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t keyOff=0x10cu, slotBase=0xd0u, idOff=8u, flagOff=0u;
#else
constexpr uint32_t keyOff=0xe8u, slotBase=0xa0u, idOff=0x10u, flagOff=8u;
#endif
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(fwSlots[GA2_DISC],fw); put32(fw+0x24u,child);
    put32(child+0x48u,entries); put32(child+0x4cu,1u);
    put32(htSlots[GA2_DISC],ht); put32(ht+4u,slots); put32(ht+8u,slots+4u);
    put32(ht+0x14u,gens); put32(slots,node); put32(gens,1u);
    put32(evSlots[GA2_DISC],ev); put32(ev+0x28u,0x10000u);
    put32(mgrSlots[GA2_DISC],obj);
}
void timed(bool guest) {
    Env env; if(!env.ok) return; boot(env);
    auto run=[&](uint64_t flag,int64_t count) {
        return invoke<&C03794>(env,guest,kAddr_C03794,gptr<void>(self),uint64_t(0),
                               flag,count,gptr<int32_t>(cfg));
    };
    put32(cfg,1500u); put32(cfg+4u,1u);
    GA2T_CHECK(run(0,0)==4u); GA2T_CHECK(run(0,3)==4u);
    GA2T_CHECK(get32(self+0x30u)==0u);
    GA2T_CHECK(run(0,2)==1u); GA2T_CHECK(floatOf(get32(self+0x30u))==1.5f);
    GA2T_CHECK(run(1,0)==1u);
    put32(self+0x30u,floatBitsOf(0.f)); GA2T_CHECK(run(1,0)==0u);
    put32(cfg,static_cast<uint32_t>(-500)); put32(entries+0x40u,0u);
    GA2T_CHECK(run(0,1)==1u); GA2T_CHECK(floatOf(get32(self+0x30u))==-0.5f);
    GA2T_CHECK(run(1,0)==0u);
    put32(cfg,2000u); put32(entries+0x40u,1u);
    put32(child,obj); put32(obj,vt); put16(vt+8u,0u); put32(vt+12u,stubAddress(0));
    stubs().results[0]={1,0};
    GA2T_CHECK(run(0,1)==1u); GA2T_CHECK(floatOf(get32(self+0x30u))==0.5f);
    GA2T_CHECK(run(0,2)==1u); GA2T_CHECK(floatOf(get32(self+0x30u))==2.f);
    GA2T_CHECK(stubs().served[0]==1u);
    put32(cfg+4u,0u); GA2T_CHECK(run(0,2)==1u);
    GA2T_CHECK(floatOf(get32(self+0x30u))==2.f && stubs().served[0]==2u);
    // A successful key dispatch clears the event flag and marks completion.
    constexpr uint32_t flagOff=GA2_DISC_IS(EIGOU_1)?0x114u:0xf0u;
    put32(self+flagOff,1u); put32(entries+0x28u,0x12345678u);
    put16(vt+0x10u,0u); put32(vt+0x14u,stubAddress(1));
    stubs().results[1]={1};
    GA2T_CHECK(run(1,0)==2u);
    GA2T_CHECK(get32(self+flagOff)==0u && get32(self+flagOff+4u)==1u);
    GA2T_CHECK(stubs().served[1]==1u);
    if(!stubs().seen.empty()) { GA2T_CHECK(stubs().seen.back().a0==obj && stubs().seen.back().a1==0x12345678u); }
    GA2T_CHECK(!guest || env.preserved());
}
void slot(bool guest) {
    Env env; if(!env.ok) return; boot(env);
    auto run=[&] { return invoke<&C03833>(env,guest,kAddr_C03833,gptr<void>(self)); };
    GA2T_CHECK(run()==0u);
    put32(self+keyOff,1u);
    put32(obj+slotBase+0x48u+idOff,1u); put32(obj+slotBase+0x48u+flagOff,1u);
    GA2T_CHECK(run()==1u);
    put32(self+keyOff,0u); put32(node+0x5cu,1u);
    GA2T_CHECK(run()==1u);
    put32(node+0x5cu,0u); GA2T_CHECK(run()==0u);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void str(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void resource(bool guest,bool alternate) {
    Env env; if(!env.ok) return; boot(env);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    constexpr uint32_t db=GA2_DISC_IS(ZETTAI)?0x2d4820u:0x2d6320u;
    constexpr uint32_t fmt=GA2_DISC_IS(ZETTAI)?0x2e5090u:0x2e6d30u;
    constexpr uint32_t cache=GA2_DISC_IS(ZETTAI)?0x2cd9a8u:0x2cf4c8u;
    constexpr uint32_t data=GA2_DISC_IS(ZETTAI)?0x2e43f0u:0x2e6090u;
    const uint32_t header=cfg, map=entries, table=child, item=vt, heap=ht, cached=node;
    put32(db,0x90d000u); put32(0x90d008u,header); put32(header+4u,map);
    put32(map+0x10u,alternate?900u:7u); put32(map+0x14u,table);
    put32(table+0x154u,item); put32(table+0x158u,item+0x2cu);
    put32(item,12u); str(item+4u,"foo");
    put32(kData_Word_2cda28,alternate?1u:0u);
    put32(cache,0x90e000u); put32(0x90e000u,heap); put32(heap+0x78u,cached+0x88u); put32(heap+0x7cu,cached+0x88u);
    put32(cached+0x88u,heap+0x78u); put32(cached+0x8cu,heap+0x78u);
    str(cached,"prefoo"); str(data,"pre"); str(fmt,"%s%s");
    invoke<&C07209>(env,guest,kAddr_C07209,gptr<void>(0),uint64_t(7),
                     alternate?112:12,uint64_t(1));
    GA2T_CHECK(get32(cached+0x94u)==1u);
    GA2T_CHECK(get32(heap+0x7cu)==cached+0x88u);
    // A missing map value and an empty selected string must leave the cache untouched.
    put32(map+0x14u,0u);
    invoke<&C07209>(env,guest,kAddr_C07209,gptr<void>(0),uint64_t(7),
                     alternate?112:12,uint64_t(2));
    GA2T_CHECK(get32(cached+0x94u)==1u);
    put32(map+0x14u,table); str(item+4u,"");
    invoke<&C07209>(env,guest,kAddr_C07209,gptr<void>(0),uint64_t(7),
                     alternate?112:12,uint64_t(2));
    GA2T_CHECK(get32(cached+0x94u)==1u);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW330Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        timed(guest); slot(guest);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        resource(guest,false); resource(guest,true);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW330Functions);
}
GA2_END_DISC_NS
