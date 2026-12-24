// Synthetic scene settings, map lookup and event particle cases for t336.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
using namespace ::t115test;
using ::ga2::gptr;
namespace {
constexpr uint32_t scene=0x900000, settings=0x920000, self=0x940000,
    audio=0x960000, blend=0x970000, blocks=0x980000, sentinel=0x981000;
constexpr uint32_t slots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t biases[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
constexpr uint32_t tables[]{0x2dff48,0x2fd1a8,0x2e1be8,0x30b788,0x2fe5d8};
constexpr uint32_t audioSlots[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
void setup336(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(slots[GA2_DISC],scene);
    put32(scene+0x1c,settings);
}
void settings336(bool guest) {
    Env env; if(!env.ok) return;
    setup336(env);
    for(uint32_t i=0;i<16;++i) *static_cast<uint8_t *>(mem(settings+biases[GA2_DISC]+i))=uint8_t(i+10);
    *static_cast<uint8_t *>(mem(settings+biases[GA2_DISC]+2))=0;
    invoke<&Game_CopyOmakeSceneSettings_C01057>(env,guest,kAddr_Game_CopyOmakeSceneSettings_C01057,gptr<void>(self));
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<8;++i) GA2T_CHECK(get32(self+0x130+4*i)==(i==2?1:i+10));
#else
    constexpr uint32_t offsets[]{0,1,9,10,8};
    for(uint32_t i=0;i<5;++i) GA2T_CHECK(get32(self+0xb0+4*i)==offsets[i]+10);
    invoke<&Game_CopyOmakeSceneSettings2_C01089>(env,guest,kAddr_Game_CopyOmakeSceneSettings2_C01089,gptr<void>(self));
    constexpr uint32_t second[]{1,2,4,5,6};
    for(uint32_t i=0;i<5;++i) GA2T_CHECK(get32(self+0xd8+4*i)==(i==1?1:second[i]+10));
    *static_cast<uint8_t *>(mem(settings+biases[GA2_DISC]+2))=0x80;
    invoke<&Game_CopyOmakeSceneSettings2_C01089>(env,guest,kAddr_Game_CopyOmakeSceneSettings2_C01089,gptr<void>(self));
    GA2T_CHECK(get32(self+0xdc)==0);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
void lookup336(bool guest) {
    Env env; if(!env.ok) return;
    setup336(env);
    for(uint32_t i=1;i<=6;++i) {
        put32(tables[GA2_DISC]+4*i,i);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t off=0x5c54;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t off=0x7324;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t off=0x5c5c;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t off=0x769c;
#else
        constexpr uint32_t off=0x7328;
#endif
        put32(settings+off+4*i,0x81000000u+i);
    }
    constexpr int32_t limit=GA2_FAMILY_IS(A)?5:6;
    for(int32_t n : {-1,0,1,limit,limit+1}) {
        const uint32_t result=static_cast<uint32_t>(invoke<&Game_GetSceneMapAttribute_C01721>(
            env,guest,kAddr_Game_GetSceneMapAttribute_C01721,uint64_t(0x12345678),n));
        const uint32_t expected=n>=1 && n<=limit ? 0x81000000u+uint32_t(n) : (GA2_FAMILY_IS(A)?3u:2u);
        GA2T_CHECK(result==expected);
        GA2T_CHECK(!guest || env.preserved());
    }
}
void particle336(bool guest) {
    Env env; if(!env.ok) return;
    setup336(env);
    constexpr uint32_t bitOff[]{0x134,0x1804,0x13c,0x1b3c,0x1808};
    for(uint32_t state : {0u,1u,2u,3u,0xffffffffu}) {
        setup336(env);
        put32(settings+bitOff[GA2_DISC],0xabu);
        put32(self+0x5c,state);
        put32(audioSlots[GA2_DISC],audio); put32(audioSlots[GA2_DISC]+4,blend);
        put32(blend,1); put32(blend+0xc,floatBitsOf(4.f)); put32(blend+0x10,floatBitsOf(1.f));
        invoke<&Game_EndEventParticle_C03675>(env,guest,kAddr_Game_EndEventParticle_C03675,gptr<void>(self),uint64_t(0));
        GA2T_CHECK(get32(settings+bitOff[GA2_DISC])==0xa9);
        GA2T_CHECK(get32(self+0x5c)==(state==1 || state==2 ? 3u : state));
        if(state==1 || state==2) {
            GA2T_CHECK(get32(blend)==2 && get32(blend+8)==0x80000000u);
            GA2T_CHECK(get32(blend+0xc)==floatBitsOf(2.f) && get32(blend+0x10)==floatBitsOf(1.5f));
        }
        GA2T_CHECK(!guest || env.preserved());
    }
    setup336(env);
    const gptr<void> pool(kData_Pool_CgNodes_t173);
    AxlFixedMemPool_Init(pool,blocks,0x100,0x40);
    const uint32_t first=AxlFixedMemPool_Alloc(pool).addr, second=AxlFixedMemPool_Alloc(pool).addr;
    // Two linked nodes of a type with no owned payload.
    put32(first,second); put32(first+4,sentinel); put32(first+8,9);
    put32(second,sentinel); put32(second+4,first); put32(second+8,9);
    put32(sentinel,first); put32(sentinel+4,second);
    put32(self+0x48,sentinel); put32(self+0x4c,first); put32(self+0x50,second); put32(self+0x5c,2);
    invoke<&Game_EndEventParticle_C03675>(env,guest,kAddr_Game_EndEventParticle_C03675,gptr<void>(self),uint64_t(1ull<<32));
    GA2T_CHECK(get32(self+0x4c)==0 && get32(self+0x50)==0 && get32(self+0x5c)==0);
    GA2T_CHECK(get32(sentinel)==sentinel && get32(sentinel+4)==sentinel);
    GA2T_CHECK(get32(kData_Pool_CgNodes_t173+0x10)==second);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW336Scene() {
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) { settings336(guest); lookup336(guest); particle336(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW336Scene);
}
GA2_END_DISC_NS
