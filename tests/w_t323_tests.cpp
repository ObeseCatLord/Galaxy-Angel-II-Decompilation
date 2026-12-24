// Synthetic cache, particle, resource and model dispatch fixtures.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000u, node=0xa02000u, path=0xa03000u, heaps=0xa04000u,
                   heap=0xa05000u, reader=0xa06000u;
constexpr uint32_t keys[]{0x2e4ee8,0x3025b8,0x2e6b88,0x310d30,0x3039e8};
void text323(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); }
void boot323(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void cache323(bool guest,bool found) {
    Env env;
    if(!env.ok) return;
    boot323(env);
    std::memset(mem(heap),0,0x100);
    std::memset(mem(node),0,0xc0);
    text323(path,"bank"); text323(node,"bank");
    const uint32_t sentinel=heap+0x78, link=node+0x88;
    put32(heaps+4,heap);
    put32(sentinel,found?link:sentinel);
    put32(sentinel+4,found?link:sentinel);
    put32(link,sentinel); put32(link+4,sentinel);
    put32(node+0x90,0); put32(node+0x94,0);
    // A hit avoids any file request and exercises list movement and user data.
    if(found) {
        const auto result=invoke<&Game_RequestCacheEntry_C03248>(env,guest,kAddr_Game_RequestCacheEntry_C03248,
            gptr<uint32_t>(heaps),1,gptr<const char>(path),17ull,0ull,23u,29u);
        GA2T_CHECK(result==1 && get32(node+0x94)==17 && get32(node+0x90)==2);
        GA2T_CHECK(get32(sentinel)==link && get32(sentinel+4)==link);
        seedHeap(kData_Heap_Default_t157,0xb00000,0x4000);
        put32(node+0x80,4); put32(node+0x84,0); put32(node+0x94,0x1234);
        put32(node+0xc0,0x76543210);
        env.prepare();
        const auto copy=invoke<&Game_CopyCacheEntry_C03250>(env,guest,kAddr_Game_CopyCacheEntry_C03250,
            gptr<uint32_t>(heaps),1,gptr<const char>(path),0ull,gptr<void>(kData_Heap_Default_t157),1ull);
        GA2T_CHECK(copy!=0 && get32(static_cast<uint32_t>(copy))==0x76543210);
    }
    put32(sentinel,sentinel); put32(sentinel+4,sentinel);
    env.prepare();
    const auto missing=invoke<&Game_CopyCacheEntry_C03250>(env,guest,kAddr_Game_CopyCacheEntry_C03250,
        gptr<uint32_t>(heaps),1,gptr<const char>(path),0ull,gptr<void>(0),1ull);
    GA2T_CHECK(missing==0); // A missing entry with a nonzero user must not load.
    GA2T_CHECK(!guest || env.preserved());
}
void particle323(bool guest) {
    Env env;
    if(!env.ok) return;
    boot323(env);
    t44idx::setupLibc();
    t157test::seedStdio();
    const uint32_t k=keys[GA2_DISC];
    text323(k,"ACCEL"); text323(k+8,"COLOR%d"); text323(k+0x10,"COLOR%d_TIME");
    text323(k+0x20,"SIZE%d"); text323(k+0x28,"SIZE%d_TIME");
    text323(k+0x38,"K"); text323(k+0x40,"K_V_MIN"); text323(k+0x48,"LIFE");
    text323(k+0x50,"LIFE_BIAS"); text323(k+0x60,"INITVEL_MIN");
    text323(k+0x70,"INITVEL_MAX"); text323(k+0x80,"TEXTURE");
    t44idx::buildTable({{"fixture",{{"ACCEL","1,2,3"},{"COLOR0","255,128,0,255"},
        {"COLOR0_TIME","2"},{"SIZE0","4,5"},{"SIZE0_TIME","3"},{"K","2"},
        {"K_V_MIN","3"},{"LIFE","4"},{"LIFE_BIAS","5"},{"INITVEL_MIN","6"},
        {"INITVEL_MAX","9"},{"TEXTURE","dummy"}}}});
    // Reuse a resident texture node; no asset loading is required.
    const uint32_t head=kData_NodeList_7fb700;
    put32(head,node+0x1c); put32(node+0x1c,head);
    text323(node+0x34,"dummy"); put32(node+0x18,1);
    put32(t44idx::kReader+4,3); // selected section
    std::memset(mem(self),0,0xc0);
    (void)invoke<&Game_LoadParticleParameters_C03523>(env,guest,kAddr_Game_LoadParticleParameters_C03523,
        gptr<::ga2::types::CIdxRead>(t44idx::kReader),gptr<void>(self));
    GA2T_CHECK(get16(self+0x90)==1 && get16(self+0x92)==1);
    GA2T_CHECK(get32(self)==floatBitsOf(1.f) && get32(self+8)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x98)==floatBitsOf(9.f) && get32(self+0xa8)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0xac)==node && get32(node+0x18)==2);
    GA2T_CHECK(!guest || env.preserved());
}
void resource323(bool guest,uint64_t mode) {
    Env env;
    if(!env.ok) return;
    boot323(env);
    text323(path,"__t323_missing_fixture__.idx");
    std::memset(mem(self),0,0x160);
    (void)invoke<&Game_LoadResourceCache_C01808>(env,guest,kAddr_Game_LoadResourceCache_C01808,
        gptr<void>(self),gptr<const char>(path),mode);
    for(unsigned i=0;i<16;++i) GA2T_CHECK(get32(self+0xbc+0x78-i*8)==0xfffffffeu);
    GA2T_CHECK(get32(self+0xbc+0x80)==0 && get32(self+0xbc+0x84)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void model323(bool guest,uint32_t mode) {
    Env env;
    if(!env.ok) return;
    boot323(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t list=0x3c4;
#else
    constexpr uint32_t list=0x394;
#endif
    std::memset(mem(self),0,0x500);
    put32(self+0x170,mode);
    put32(self+list,node); put32(node,1); // skip an unrelated entry
    put32(node+4,node+0x40); put32(node+0x40,2);
    put32(node+8,node+0x80); put32(node+0x80,3);
    (void)invoke<&Game_CreateModelTasks_C01920>(env,guest,kAddr_Game_CreateModelTasks_C01920,
        gptr<void>(self),gptr<void>(0),gptr<uint32_t>(0),0);
    GA2T_CHECK(get32(self+0x170)==mode && get32(node+0x80)==3);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW323Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        cache323(guest,true);
        particle323(guest);
        resource323(guest,0); resource323(guest,1);
#if !GA2_FAMILY_IS(A)
        model323(guest,3); model323(guest,0);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW323Functions);
}
GA2_END_DISC_NS
