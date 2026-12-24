// Synthetic list, motion and movie cases for t324.
#include "w_t115_support.h"
#include "ga2/data_addr_n4_a.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t head=0x00900000u, node=0x00910000u, node2=0x00911000u;
constexpr uint32_t tex=0x00920000u, path=0x00930000u, set=0x00940000u;
constexpr uint32_t player=0x00941000u, entries=0x00942000u, words=0x00943000u;
constexpr uint32_t pools[]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
void string324(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void boot324(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
}
void list324(bool guest,bool open) {
    Env e; if(!e.ok) return;
    boot324(e);
    put32(head,head); put32(head+4u,head);
    put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    string324(path,"ship");
    string324(tex+0x34u,"ship");
    put32(kData_NodeList_7fb700,tex+0x1cu);
    put32(tex+0x1cu,kData_NodeList_7fb700);
    put16(tex+0x54u,640u); put16(tex+0x56u,480u);
    const uint32_t pool=pools[GA2_DISC];
    put32(pool+0xcu,2u); put32(pool+0x10u,node);
    put32(node,node2); put32(node2,0u);
    constexpr uint32_t assertion[]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
    put32(assertion[GA2_DISC],1u);
    auto add=[&](uint32_t key) {
        if(open) return invoke<&OpenGObj>(e,guest,kAddr_OpenGObj,gptr<void>(head),gptr<const char>(path),
                                         gptr<void>(tex),0ull,key);
        return invoke<&C00541>(e,guest,kAddr_C00541,gptr<void>(head),gptr<void>(path),
                               gptr<const char>(path),0ull,key,0u);
    };
    GA2T_CHECK(static_cast<uint32_t>(add(20u))==node);
    GA2T_CHECK(get32(head)==node && get32(head+4u)==node);
    GA2T_CHECK(get32(node)==head && get32(node+4u)==head && get32(node+12u)==20u);
    GA2T_CHECK(static_cast<uint32_t>(add(10u))==node2);
    GA2T_CHECK(get32(head)==node2 && get32(node2)==node && get32(node+4u)==node2);
    GA2T_CHECK(get32(head+4u)==node && get32(node2+12u)==10u);
    GA2T_CHECK(add(30u)==0u);
    GA2T_CHECK(get32(pool+0xcu)==0u && get32(head+4u)==node);
    GA2T_CHECK(!guest || e.preserved());
}
void motion324(bool guest,bool active) {
    Env e; if(!e.ok) return;
    boot324(e);
    const uint32_t list=head+0x34u;
    put32(head+4u,player); put32(head+8u,0x100u);
    put32(list,active?node:list); put32(list+4u,active?node:list);
    put32(node,list); put32(node+4u,list); put32(node+8u,set);
    string324(path,"walk"); string324(set+4u,"walk");
    put32(set+0x24u,entries); put32(set+0x28u,0u);
    const uint32_t r=static_cast<uint32_t>(invoke<&C04504>(e,guest,kAddr_C04504,gptr<void>(head),
        gptr<const char>(path),0ull,0ull,gptr<void>(words)));
    GA2T_CHECK(r==0u);
    if(active) GA2T_CHECK(get32(list)==node && get32(node+8u)==set);
    if(active) {
        put32(set+0x28u,1u);
        put16(entries+8u,2u); put16(entries+0xau,2u); put32(entries+0xcu,7u);
        const uint32_t started=static_cast<uint32_t>(invoke<&C04504>(e,guest,kAddr_C04504,
            gptr<void>(head),gptr<const char>(path),0ull,0ull,gptr<void>(words)));
        GA2T_CHECK(started==1u && get32(head+0x30u)==1u);
        GA2T_CHECK(get32(player+0x24u)==set && get16(player+0x2au)==2u);
        GA2T_CHECK(get32(head+0x20u)==7u);
    }
    GA2T_CHECK(!guest || e.preserved());
}
void movie324(bool guest) {
    Env e; if(!e.ok) return;
    boot324(e);
    string324(path,"/");
    put32(head+4u,player); put32(player,0x1234u);
    invoke<&C00467>(e,guest,kAddr_C00467,gptr<void>(head),gptr<const char>(path),640,480ull,0ull,0ull,0ull);
    GA2T_CHECK(get32(player)==0x1234u);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW324Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        list324(guest,false); list324(guest,true);
        motion324(guest,true);
        movie324(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW324Functions);
}
GA2_END_DISC_NS
