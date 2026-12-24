// Synthetic target updates, material selection and timed dispatch.
#include "ga2gen.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t object=0x940000, target=0x950000, anchor=0x960000;
constexpr uint32_t scene=0x970000, words=0x980000, material=0x990000;
constexpr uint32_t handles=0x9a0000, slots=0x9b0000, generations=0x9c0000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t materials[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t handleGlobals[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
void boot362(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void targets362(bool guest) {
    Env env; if(!env.ok) return;
    boot362(env);
    constexpr uint32_t turns[]{0x2cd8e8,0x2e9ee8,0x2cf408,0x2f7fd8,0x2eaf98};
    constexpr uint32_t pos=GA2_FAMILY_IS(A)?0x180:0x190;
    constexpr uint32_t index=GA2_FAMILY_IS(A)?0x620:GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t timer=GA2_FAMILY_IS(A)?0x1e8:GA2_DISC_IS(EIGOU_1)?0x228:0x21c;
    constexpr uint32_t active=GA2_FAMILY_IS(A)?0x338:GA2_DISC_IS(EIGOU_1)?0x398:0x378;
    constexpr uint32_t list=GA2_FAMILY_IS(A)?0x9b0:GA2_DISC_IS(EIGOU_1)?0xba0:0xaa0;
    put32(turns[GA2_DISC],floatBitsOf(1.f)); put32(turns[GA2_DISC]+4,floatBitsOf(-1.f));
    put32(object+list,target); put32(object+list+4,anchor);
    put32(object+index,0xffffffffu);
    put32(target+0x48,scene); put32(anchor+0x48,scene+0x1000);
    put32(object+pos,floatBitsOf(2.f));
    put32(scene+pos+0x10,floatBitsOf(1.f)); put32(scene+0x1000+pos+0x10,floatBitsOf(1.f));
    put32(scene+timer,17); put32(scene+0x1000+timer,19);
    auto run=[&](float t) { invoke<&C02062>(env,guest,kAddr_C02062,t,gptr<void>(object),gptr<void>(object)); };
    run(-2.f);
    GA2T_CHECK(get32(scene+timer)==17 && get32(scene+0x1000+timer)==19);
    run(0.f);
    GA2T_CHECK(get32(target+0x4c)==object && get32(anchor+0x4c)==object);
    GA2T_CHECK(get32(scene+active)==1 && get32(scene+0x1000+active)==1);
    GA2T_CHECK(get32(scene+timer)==0 && get32(scene+0x1000+timer)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void material362(bool guest) {
    Env env; if(!env.ok) return;
    boot362(env);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,words);
    put32(materials[GA2_DISC],material);
    constexpr uint32_t index=GA2_FAMILY_IS(A)?20:24;
    constexpr uint32_t offset=GA2_DISC_IS(ZETTAI)?4:GA2_DISC_IS(EIGOU_2)?0x10:0xc;
    auto run=[&](uint64_t skip) { return invoke<&C03777>(env,guest,kAddr_C03777,0ull,0ull,skip); };
    put32(words+offset,0x80); put32(words+0x5c54,0); // initialize the selected table below
    constexpr uint32_t offsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    put32(words+offsets[GA2_DISC]+4*index,3);
    GA2T_CHECK(run(1)==3 && get32(material+0x54)==0 && get32(words+offset)==0x80);
    GA2T_CHECK(run(0)==3);
    GA2T_CHECK(get32(words+offset)==0x84 && get32(material+0x54)==8);
    put32(words+offsets[GA2_DISC]+4*index,0);
    GA2T_CHECK(run(0)==3 && get32(words+offset)==0x84);
    GA2T_CHECK(!guest || env.preserved());
}
void timed362(bool guest) {
    Env env; if(!env.ok) return;
    boot362(env);
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    put32(handleGlobals[GA2_DISC],handles);
    put32(handles+4,slots); put32(handles+8,slots+8);
    put32(handles+0x14,generations); put32(generations+4,1); put32(slots+4,target);
    put32(object+0x2c,0x10001); put32(target+0x70,floatBitsOf(1.f));
    put32(frameworks[GA2_DISC],scene); put32(scene+0x24,words);
    auto run=[&](uint64_t mode) {
        return invoke<&C03842>(env,guest,kAddr_C03842,gptr<void>(object),0ull,0ull,mode,gptr<int32_t>(material));
    };
    put32(material,1000);
    GA2T_CHECK(run(0)==4 && run(1)==0);
    put32(material,1500);
    GA2T_CHECK(run(1)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void effect362(bool guest) {
    Env env; if(!env.ok) return;
    boot362(env); seedDefaultHeap();
    constexpr uint32_t dbGlobals[]{0x2d4820,0,0x2d6320,0,0};
    put32(dbGlobals[GA2_DISC],words); put32(words+8,scene);
    // An empty resource tree returns no matching effect.
    auto run=[&](int64_t value,uint64_t apply) {
        invoke<&C07197>(env,guest,kAddr_C07197,gptr<void>(object),value,apply);
    };
    put32(object+0xc,7); put32(object+0x38,99);
    run(7,0); GA2T_CHECK(get32(object+0xc)==7);
    run(7,1); GA2T_CHECK(get32(object+0xc)==7);
    run(8,1); GA2T_CHECK(get32(object+0xc)==8 && get32(object+0x38)==99);
    const uint32_t pending=heapTake(0x100);
    GA2T_CHECK(pending!=0);
    if(pending) {
        put32(object+0x14,pending);
        run(9,1);
        GA2T_CHECK(get32(object+0x14)==0 && get32(object+0x10)==0);
        GA2T_CHECK(get32(object+0xc)==9 && get32(object+0x38)==99);
        run(10,0);
        GA2T_CHECK(get32(object+0xc)==10 && get32(object+0x38)==0 && get32(object+0x4c)==0x3f199999);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW362Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        targets362(guest); material362(guest); timed362(guest);
#if GA2_FAMILY_IS(A)
        effect362(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW362Functions);
}
GA2_END_DISC_NS
