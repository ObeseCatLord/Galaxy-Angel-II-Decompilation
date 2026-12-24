// Wave 75: path loading, event mode control and model collision records.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx308(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t fmt=0x2dd768, def=0x2dd760, pathfmt=0x2dda88, cache=0x2bcf08;
constexpr uint32_t handles=0x2b64c0, framework=0x2d3be4, pool=0x2cda08, va=0x2d5d58, vb=0x2d5d80, vc=0x2d5d98;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t fmt=0x2fa1d8, def=0x2fa1d0, pathfmt=0x2fa538, cache=0x2d9408;
constexpr uint32_t handles=0x2d29c0, framework=0x2f01e4, pool=0x2ea038, va=0x2f2570, vb=0x2f2598, vc=0x2f25b0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t fmt=0x2df318, def=0x2df310, pathfmt=0x2df638, cache=0x2bea08;
constexpr uint32_t handles=0x2b7fc0, framework=0x2d56e4, pool=0x2cf528, va=0x2d78a0, vb=0x2d78c8, vc=0x2d78e0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t fmt=0x308550, def=0x308548;
#else
constexpr uint32_t fmt=0x2fb4c8, def=0x2fb4c0, pathfmt=0x2fb830, cache=0x2da4b0;
constexpr uint32_t handles=0x2d3a40, framework=0x2f12a4, pool=0x2eb0e8, va=0x2f3630, vb=0x2f3658, vc=0x2f3670;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pathfmt=0x3088e8, cache=0x2e7488;
constexpr uint32_t handles=0x2e0a40, framework=0x2fe2e4, pool=0x2f8138, va=0x3007b0, vb=0x3007d8, vc=0x3007f0;
#endif
uint32_t framework308() {
    uint32_t p=load<uint32_t>(framework);
    if(!p) { p=C00059(200).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(framework,p); }
    return p;
}
}

// orig zettai 0x13ff20, mugen-1 0x142228, mugen-2 0x140958, eigou-1 0x143480, eigou-2 0x142e88; cluster C01114
gptr<void> C01114(gptr<const char> path, gptr<const char> format, gptr<uint32_t> cursor)
{
    ::ga2::GuestFrame f(0x130);
    w114::save(f,0x108,17); w114::save(f,0x120,20); w114::save(f,0x118,19);
    w114::save(f,0x100,16); w114::save(f,0x110,18); w114::save(f,0x128,w114::kRa);
    uint32_t p=f.addr(), b=p+0x80;
    if(!Axl_SplitPathParts(path,gptr<char>(0),gptr<char>(0),gptr<char>(p),gptr<char>(0),gptr<char>(0),0x80))
        return gptr<void>(0);
    auto node=Axl_FindNodeByName(gptr<const char>(p));
    if(node.addr) { Axl_AddRef(node); return node; }
    (void)Libc_sprintf_C05663(gptr<char>(b),gptr<const char>(fmt),sx308(format.addr?format.addr:def),sx308(path.addr),
                              0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    int32_t size=C00153(gptr<const char>(b));
    if(size<0) return gptr<void>(0);
    uint32_t rounded=(static_cast<uint32_t>(size)+63u)&~63u;
    uint32_t dst=load<uint32_t>(cursor.addr);
    (void)Common_ReadPath_C00151(gptr<const char>(b),gptr<void>(dst),sx308(rounded));
    node=AxlTexCreateFromAGI(gptr<void>(dst),sx308(p),0,0);
    store<uint32_t>(cursor.addr,dst+rounded);
    return node;
}

// orig zettai 0x148970, mugen-1 0x14b808, mugen-2 0x1491d8, eigou-1 0x14cb50, eigou-2 0x14c390; cluster C01246
void C01246(uint64_t a, uint64_t b)
{
    ::ga2::GuestFrame f(0x110); w114::save(f,0x100,w114::kRa);
    (void)Libc_sprintf_C05663(gptr<char>(f.addr()),gptr<const char>(pathfmt),a,b,0,0,0,0,
                              0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)Common_SetCachedPath_C00227(gptr<uint32_t>(cache),gptr<const char>(f.addr()),gptr<void>(0),1,1);
}

// orig zettai 0x1d6a28, mugen-1 0x1ef048, mugen-2 0x1d84d0, eigou-1 0x1f9100, eigou-2 0x1efc28; cluster C03415
void C03415(gptr<void> self, uint32_t arg)
{
    ::ga2::GuestFrame f(0x20); for (unsigned i=0;i<3;++i) w114::save(f,8*i,16+i); w114::save(f,8*3,w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self,0x15,0);
    uint32_t o=self.addr;
    store<uint32_t>(o+8,va); store<uint32_t>(o+0x24,vc);
    store<uint32_t>(o+0x4c,arg); store<uint32_t>(o+0x2c,vb); store<uint32_t>(o+0x48,0);
    Game_ClearBlock50AndResetEntryPairs(self);
    uint32_t p=framework308();
    Axl_FixedMemPoolCreate(gptr<void>(pool),gptr<void>(p+0x2c),GA2_DISC_IS(EIGOU_1)?0x74:0x6c,0xc);
}

// orig zettai 0x1ebc60, mugen-1 0x204688, mugen-2 0x1ed708, eigou-1 0x210608, eigou-2 0x2052f0; cluster C03768
uint32_t C03768(gptr<void> self, uint64_t unused, uint64_t check, uint64_t value, gptr<uint32_t> arg)
{
    ::ga2::GuestFrame f(0x40); for (unsigned i=0;i<6;++i) w114::save(f,8*i,16+i); w114::save(f,8*6,w114::kRa);
    uint32_t table=load<uint32_t>(handles);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table)); store<uint32_t>(handles,table);
    }
    uint32_t object=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self.addr+0x18));
    if(!check) {
        uint32_t element=Common_ElementAddr50(gptr<void>(framework308()),0).addr;
        int32_t active=Common_AnyChildVfn08ByIndex_C00360(gptr<void>(element),16);
        uint32_t bits=active?0u:(value?load<uint32_t>(arg.addr):1u);
        Game_RetirePanelSlots_C03461(gptr<void>(object),bits);
    }
    (void)unused;
    return 0;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x212ed0; cluster C03798
uint32_t C03798(gptr<void> self, uint64_t unused, uint64_t check, uint64_t unused3, gptr<uint32_t> arg)
{
    ::ga2::GuestFrame f(0x20); for (unsigned i=0;i<3;++i) w114::save(f,8*i,16+i); w114::save(f,8*3,w114::kRa);
    uint32_t cg=self.addr+0x7c;
    if(!check) {
        float t=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(arg.addr+4))),1000.f);
        (void)Game_SetCgColorAndScale(gptr<void>(cg),load<uint32_t>(arg.addr),load<uint32_t>(arg.addr+8),t);
        return 1;
    }
    if(!Game_TestTwoCgFlags_C03738(gptr<void>(cg))) return 0;
    auto element=Common_ElementAddr50(gptr<void>(framework308()),0);
    if(!Common_DispatchKeyToObjects_C00361(element,5) &&
       !Common_AnyChildVfn08ByIndex_C00360(element,16)) return 1;
    (void)Game_StartCgAndResetTimer_C03739(gptr<void>(cg));
    (void)unused; (void)unused3;
    return 1;
}

// orig eigou-1 0x150010; cluster C01281
void C01281(gptr<void> self)
{
    ::ga2::GuestFrame f(0x30); for (unsigned i=0;i<4;++i) w114::save(f,8*i,16+i); w114::save(f,8*4,w114::kRa);
    store<float>(f.addr()+0x28,::ga2::g_env.ctx->f[20]);
    uint32_t o=self.addr;
    auto el=Common_ElementAddr50(gptr<void>(framework308()),0);
    auto word=[&](uint32_t n) { return load<uint32_t>(o+n); };
    auto put=[&](uint32_t n,uint32_t v) { store<uint32_t>(o+n,v); };
    auto idle=[&]() { return load<float>(o+0x1c8)==0.f; };
    auto angle=[&](int32_t index) {
        float tau=::ga2::floatFromBits(0x40c90fda);
        float a=::ga2::fdivS(static_cast<float>(-index)*tau,static_cast<float>(static_cast<int32_t>(word(0x194))));
        while(a<0.f) a+=tau;
        while(tau<a) a-=tau;
        return a;
    };
    if(Common_DispatchKeyToObjects_C00361(el,5) && idle()) {
        (void)Common_C00842(1);
        (void)Cg_SetBit30(gptr<void>(word(0x48)),gptr<void>(word(0x5c)),0);
        put(0x1cc,0);
        int32_t count=static_cast<int32_t>(word(0x194));
        if(count>0) {
            uint32_t target=word(0x100+4*word(0x1ac));
            for(int32_t i=0;i<count;++i) {
                if(word(0x100+4*i)==target) {
                    put(0x1ac,static_cast<uint32_t>(i)); put(0x1a8,0);
                    float a=angle(i);
                    store<float>(o+0x198,a); store<float>(o+0x19c,a); store<float>(o+0x1a0,a); store<float>(o+0x1a4,1.f);
                    break;
                }
            }
        }
        Game_SetupAxisScalesFromTables(self,1);
        put(0x1b4,0); put(0x1b0,1);
    } else {
        bool changed=false;
        if(word(0x190) && Common_DispatchKeyToObjects_C00361(el,6) && idle()) {
            (void)Common_C00842(5);
            Common_SetBlendDefault(gptr<void>(load<uint32_t>(0x2e0e74)),2,0);
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(0x2e0e70)),0.5f);
            put(0x1b0,5);
        } else {
            if(Common_AnyChildVfn20ByIndex_C00363(el,3) && idle()) {
                changed=true; (void)Common_C00842(0);
                put(0x1a8,1);
                int32_t n=static_cast<int32_t>(word(0x194));
                if(!n) __builtin_trap();
                put(0x1ac,static_cast<uint32_t>((static_cast<int32_t>(word(0x1ac))+n-1)%n));
            } else if(Common_AnyChildVfn20ByIndex_C00363(el,4) && idle()) {
                changed=true; (void)Common_C00842(0);
                int32_t n=static_cast<int32_t>(word(0x194));
                if(!n) __builtin_trap();
                put(0x1a8,static_cast<uint32_t>(-1));
                put(0x1ac,static_cast<uint32_t>((static_cast<int32_t>(word(0x1ac))+1)%n));
            }
            uint32_t index=word(0x1ac);
            if(!changed && word(0x178+4*index) && idle() &&
               (Common_DispatchKeyToObjects_C00361(el,1) || Common_DispatchKeyToObjects_C00361(el,2))) {
                (void)Common_C00842(0); store<uint32_t>(o+0x1cc,0x3ea0d97b);
            }
            if(changed) {
                float a=angle(static_cast<int32_t>(word(0x1ac)));
                store<float>(o+0x19c,a); store<float>(o+0x1a0,load<float>(o+0x198));
                put(0x1a4,0); Game_RefreshEntryReference_C01279(self);
            }
        }
    }
    ::ga2::g_env.ctx->f[20]=load<float>(f.addr()+0x28);
}
#endif

namespace {
struct Model308 { uint32_t init, release, draw, count, vtA, vtB, vtC, drawVt, root, system, indexRoot, indexOff, frameworkWord; };
#if GA2_DISC_IS(ZETTAI)
constexpr Model308 model={0x197208,0x197e80,0x197698,0x2cceb8,0x2d4e90,0x2d4eb8,0x2d4ed0,0x2d3f28,0x2b6640,0x2cca6c,0,0,0x2d3be4};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Model308 model={0x198ca8,0x199920,0x199138,0x2be9b8,0x2d69d8,0x2d6a00,0x2d6a18,0x2d5a28,0x2b8140,0x2ce58c,0,0,0x2d56e4};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Model308 model={0x1a5298,0x1a5ee8,0x1a5718,0x2d93b8,0x2f1588,0x2f15b0,0x2f15c8,0x2f0528,0x2d2b40,0,0x2e8fbc,0x450,0x2f01e4};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Model308 model={0x1aa828,0x1ab488,0x1aaca8,0x2e7438,0x2ff718,0x2ff740,0x2ff758,0x2fe628,0x2e0bc0,0,0x2f7070,0x4f0,0x2fe2e4};
#else
constexpr Model308 model={0x1a5e20,0x1a6a70,0x1a62a0,0x2da460,0x2f2648,0x2f2670,0x2f2688,0x2f15e8,0x2d3bc0,0,0x2ea06c,0x450,0x2f12a4};
#endif
    gptr<void> makeModel308(uint32_t owner)
    {
        ::ga2::GuestFrame f(0x50);
        for (unsigned i=0;i<6;++i) w114::save(f,8*i,16+i);
        w114::save(f,0x30,w114::kRa);
        store<float>(f.addr()+0x38,::ga2::g_env.ctx->f[20]);
        store<float>(f.addr()+0x40,::ga2::g_env.ctx->f[21]);
        uint32_t o=C00059(0x160).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(o),0x96,sx308(model.init),0);
        uint32_t count=load<uint32_t>(model.count);
        store<uint32_t>(o+8,model.vtA); store<uint32_t>(o+0x2c,model.vtB);
        store<uint32_t>(o+0x24,model.vtC); store<uint32_t>(model.count,count+1);
        store<uint32_t>(o+0x50,model.release);
        uint32_t r=C00059(0x28).addr;
        store<uint32_t>(r,3);
        for (uint32_t off : {4u,8u,0xcu,0x10u,0x14u,0x18u,0x20u,0x24u}) store<uint32_t>(r+off,0);
        store<uint32_t>(r+0x1c,model.drawVt); store<uint32_t>(o+0x60,r);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(model.root)+4)),r);
        r=load<uint32_t>(o+0x60);
        store<uint32_t>(r+0x18,1); store<uint32_t>(r+0x20,model.draw);
        store<uint32_t>(r+0x24,o); store<uint32_t>(r+0x10,1); store<uint32_t>(r+0x14,0);
        for (uint32_t i=0;i<3;++i) {
            float n=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
            float v=::ga2::fdivS(n*800.f,::ga2::floatFromBits(0x4effffff))-800.f;
            store<float>(o+0x64+4*i,v);
        }
        store<uint32_t>(o+0xa8,owner); store<float>(o+0xac,0.5f);
        store<uint32_t>(o+0xa0,0); store<uint32_t>(o+0xa4,0);
        uint32_t p=load<uint32_t>(model.frameworkWord);
        if(!p) {
            p=C00059(200).addr; CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(model.frameworkWord,p);
        }
        store<float>(o+0xb0,load<float>(p+8)*0.f);
        uint32_t table,index;
    #if GA2_FAMILY_IS(A)
        table=load<uint32_t>(load<uint32_t>(model.root)+0xc);
        index=Game_GetWord448(gptr<void>(load<uint32_t>(model.system)));
    #else
        index=load<uint32_t>(load<uint32_t>(model.indexRoot)+model.indexOff);
        table=load<uint32_t>(load<uint32_t>(model.root)+0xc);
    #endif
        uint32_t vec=load<uint32_t>(table+4*index);
        for (uint32_t i=0;i<3;++i) store<uint32_t>(o+0x94+4*i,load<uint32_t>(vec+4*i));
        ::ga2::g_env.ctx->f[21]=load<float>(f.addr()+0x40);
        ::ga2::g_env.ctx->f[20]=load<float>(f.addr()+0x38);
        return gptr<void>(o);
    }
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a5ca8, eigou-1 0x1ab248, eigou-2 0x1a6830; cluster C02408
gptr<void> C02408(uint32_t owner) { return makeModel308(owner); }
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x197c40, mugen-2 0x1996e0; cluster C06983
gptr<void> C06983(uint32_t owner) { return makeModel308(owner); }
#endif
GA2_END_DISC_NS
