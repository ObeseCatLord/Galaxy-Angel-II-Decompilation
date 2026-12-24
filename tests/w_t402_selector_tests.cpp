#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t selector=0x900000,owner=0x910000,root=0x920000,vt=0x930000;
constexpr uint32_t children=0x940000,hexagon=0x950000,timed=0x960000,scene=0x970000,data=0x980000;
constexpr uint32_t ownerSlots[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t blendSlots[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t sceneStatus[]={0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
constexpr uint32_t bgmTail[]={0x7840,0xab80,0x8380,0xd880,0xab80};
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t state=0x1b0,timer=0x1b4,turn=0x1a8,progress=0x1a4,angle=0x198,text=0x96c,event=7,done=8;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t state=0x1a0,timer=0x1a4,turn=0x198,progress=0x194,angle=0x188,text=0xe68,event=5,done=6;
#else
constexpr uint32_t state=0x178,timer=0x17c,turn=0x170,progress=0x16c,angle=0x160,text=0xe34,event=5,done=6;
#endif
void setupSelector402(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(ownerSlots[GA2_DISC],owner); put32(owner,root); put32(owner+0xc,children);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(selector+text,hexagon); put32(selector+text+4,timed); put32(hexagon+0x9c,floatBitsOf(1.f));
}
uint64_t callbackS1=0, childSavedS1=0;
uint32_t childSavedF20=0;
void captureSelector402(unsigned,R5900Context *ctx) {
    callbackS1=get(*ctx,17);
    childSavedS1=get64(kStack-0x80+8);
    childSavedF20=get32(kStack-0x80+0x20);
}
void selector402(bool guest) {
    Env env; if(!env.ok) return; setupSelector402(env);
    put32(selector+state,event); vtableSlot(root+0x34,vt,0x10,-8,stubAddress(0));
    callbackS1=0; stubs().effect=&captureSelector402;
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.25f);
    GA2T_CHECK(get32(selector+state)==done && get32(children+0x18)==0xffffffffu);
    GA2T_CHECK(stubs().seen.size()==1);
    GA2T_CHECK(callbackS1==selector && get(env.ctx,17)==pattern(17));
    if(stubs().seen.size()==1) {
        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0)==root-8);
        GA2T_CHECK(stubs().seen[0].a1==11 && stubs().seen[0].a2==0);
    }
    stubs().reset(); put32(children+0x18,123); put32(selector+state,done);
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.25f);
    GA2T_CHECK(get32(children+0x18)==123 && stubs().seen.empty());
    put32(selector+state,0xffffffffu);
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.25f);
    GA2T_CHECK(get32(children+0x18)==0xffffffffu && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void timer402(bool guest) {
    Env env; if(!env.ok) return; setupSelector402(env);
#if GA2_DISC_IS(EIGOU_1)
    put32(selector+state,3);
#else
    put32(selector+state,1);
#endif
    put32(selector+timer,floatBitsOf(0.4f));
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.2f);
    GA2T_CHECK(get32(selector+timer)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(children+0x18)==0xffffffffu);
    GA2T_CHECK(!guest || env.preserved());
}
void rotation402(bool guest,int32_t direction) {
    constexpr uint32_t child=0x990000, childTable=0x9a0000;
    Env env; if(!env.ok) return; setupSelector402(env);
#if GA2_DISC_IS(EIGOU_1)
    put32(selector+state,3);
#else
    put32(selector+state,1);
#endif
    put32(selector+timer,floatBitsOf(0.f));
    put32(selector+turn,static_cast<uint32_t>(direction));
    put32(selector+progress,floatBitsOf(0.2f));
    const float start=direction<0?2.f:1.f, end=direction<0?1.f:2.f;
    put32(selector+angle+4,floatBitsOf(start)); put32(selector+angle+8,floatBitsOf(end));
    put32(children,child); vtableSlot(child+0xc8,childTable,0x10,-8,stubAddress(0));
    callbackS1=0; childSavedS1=0; childSavedF20=0; stubs().effect=&captureSelector402;
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.03f);
    GA2T_CHECK(stubs().seen.size()==1 && childSavedS1==selector);
    if(stubs().seen.size()==1) {
        const float wrapped=1.f+floatOf(0x40c90fda);
        GA2T_CHECK(stubs().seen[0].f21==floatBitsOf(direction<0?wrapped:end));
#if GA2_FAMILY_IS(A)
        const float savedF20=direction>0?wrapped:start;
#else
        const float savedF20=0.f;
#endif
        GA2T_CHECK(childSavedF20==floatBitsOf(savedF20));
        GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.03f));
    }
    GA2T_CHECK(get(env.ctx,17)==pattern(17));
    GA2T_CHECK(floatBitsOf(env.ctx.f[20])==0x3f000014u && floatBitsOf(env.ctx.f[21])==0x3f000015u);
    GA2T_CHECK(!guest || env.preserved());
}
void bgm402(bool guest) {
    Env env; if(!env.ok) return; setupSelector402(env);
    constexpr uint32_t blend=0x9a0000,bgm=0x9b0000;
    put32(blendSlots[GA2_DISC],blend); put32(bgmSlots[GA2_DISC],bgm);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t fade=3,commit=4;
#else
    constexpr uint32_t fade=1,commit=2;
#endif
    put32(selector+state,fade); put32(selector+timer,floatBitsOf(-1.f));
    put32(bgm+bgmTail[GA2_DISC]+4,0);
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.2f);
    GA2T_CHECK(get32(selector+state)==commit && get32(blend)==2 && get32(blend+4)==1);
    GA2T_CHECK(get32(bgm+bgmTail[GA2_DISC]+0x24)==0xffffffffu);
    GA2T_CHECK(get32(bgm+bgmTail[GA2_DISC]+0x38)==1);
    GA2T_CHECK(get32(bgm+bgmTail[GA2_DISC]+0x40)==floatBitsOf(0.5f));
    put32(blend+4,0); put32(bgm+bgmTail[GA2_DISC],0);
    put32(data+sceneStatus[GA2_DISC],1);
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.2f);
    GA2T_CHECK(get32(selector+state)==commit);
    put32(bgm+bgmTail[GA2_DISC],0xffffffffu);
    invoke<&CAngelSelector_vfn_2>(env,guest,kAddr_CAngelSelector_vfn_2,gptr<void>(selector),0.2f);
    GA2T_CHECK(get32(selector+state)==event);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW402Selector() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { selector402(guest); timer402(guest); bgm402(guest); rotation402(guest,-1); rotation402(guest,1); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW402Selector);
}
GA2_END_DISC_NS
