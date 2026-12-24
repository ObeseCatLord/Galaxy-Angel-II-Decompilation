// t307: event framework, CG pair and panel operations.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t framework307[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t handles307[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t event307[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
    constexpr uint32_t eventSize307[]={0xf8u,0x100u,0xf8u,0x138u,0x100u};
    constexpr uint32_t scale307[]={0x2e5820u,0x302f20u,0x2e74c0u,0x311740u,0x3043a0u};
    constexpr uint32_t root307[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
    constexpr uint32_t system307[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
    constexpr uint32_t xy307[]={0x2cdb44u,0x2ea174u,0x2cf664u,0x2f8274u,0x2eb224u};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t fieldF307=0x114u, fadeOff307=0x8cu, dim307=0xbcu, width307=0xb8u;
#else
    constexpr uint32_t fieldF307=0xf0u, fadeOff307=0x88u;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t dim307=0xb8u, width307=0xb4u;
#else
    constexpr uint32_t dim307=0xbcu, width307=0xb8u;
#endif
#endif
    gptr<void> ptr307(uint32_t p) { return gptr<void>(p); }
    uint64_t sx307(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint32_t framework()
    {
        const uint32_t slot=framework307[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p) { p=C00059(0xc8u).addr; CFramework_Init_C00296(ptr307(p)); store<uint32_t>(slot,p); }
        return p;
    }
    uint32_t handles()
    {
        const uint32_t slot=handles307[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p) { p=C00059(0x144cu).addr; Common_InitRaHandleTables_C00077(ptr307(p)); store<uint32_t>(slot,p); }
        return p;
    }
    uint32_t eventMode()
    {
        const uint32_t slot=event307[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p) { p=C00059(eventSize307[GA2_DISC]).addr; AdvMode_CEventMode_CEventMode(ptr307(p)); store<uint32_t>(slot,p); }
        return p;
    }
    uint32_t eventChild()
    {
        const auto child=Common_ElementAddr50(ptr307(framework()),0);
        return static_cast<uint32_t>(Common_AnyChildVfn08ByIndex_C00360(child,0x10));
    }
    uint32_t eventValue()
    {
        const uint32_t h=handles();
        return HandleTable_GetValue(ptr307(h),Game_GetTableWord14(ptr307(eventMode()),0u));
    }
    struct FSave307
    {
        uint32_t bits[4];
        FSave307(const ::ga2::GuestFrame &f,uint32_t off,unsigned n)
        {
            auto *c=::ga2::g_env.ctx;
            for(unsigned i=0;i<n;++i) {
                std::memcpy(&bits[i],&c->f[20u+i],4);
                store<uint32_t>(f.addr()+off+8u*i,bits[i]);
            }
            count=n;
        }
        unsigned count;
        ~FSave307() { auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<count;++i) std::memcpy(&c->f[20u+i],&bits[i],4); }
    };
    void saveFloat307(const ::ga2::GuestFrame &f,uint32_t off,unsigned reg)
    {
        uint32_t bits;
        std::memcpy(&bits,&::ga2::g_env.ctx->f[reg],4);
        store<uint32_t>(f.addr()+off,bits);
    }
}

// orig zettai 0x1e7e80, mugen-1 0x200560, mugen-2 0x1e9928, eigou-1 0x20af08, eigou-2 0x201160; cluster C03721
// Dispatch the key at index 10 when the object's flag is set.
uint32_t Game_DispatchEventKey_C03721(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    const auto child=Common_ElementAddr50(ptr307(framework()),0);
    if(!load<uint32_t>(self.addr+fieldF307)) return 0u;
    return Common_DispatchKeyToObjects_C00361(child,0xau)!=0 ? 1u : 0u;
}

// orig zettai 0x1e7f10, mugen-1 0x2005f0, mugen-2 0x1e99b8, eigou-1 0x20af98, eigou-2 0x2011f0; cluster C03722
// Dispatch the keyed event and clear the flag on a successful dispatch.
uint64_t Game_DispatchAndClearEventKey_C03722(gptr<void> self,uint64_t mode)
{
    ::ga2::GuestFrame f(0x30u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,19u); w114::save(f,0x20u,31u);
    const auto child=Common_ElementAddr50(ptr307(framework()),0);
    if(load<uint32_t>(self.addr+fieldF307) && Common_DispatchKeyToObjects_C00361(child,0xau)) {
        Game_ClearWordF0(self);
        store<uint32_t>(self.addr+fieldF307+4u,1u);
        return 2u;
    }
    return mode;
}

// orig zettai 0x1ebb48, mugen-1 0x204570, mugen-2 0x1ed5f0, eigou-1 0x2104f0, eigou-2 0x2051d8; cluster C03767
// Retire a panel slot for the selected event handle.
uint32_t Game_RetireEventPanel_C03767(gptr<void> self,uint64_t unused,uint64_t flag,int64_t mode,
                                  gptr<void> config,uint64_t unused2,uint64_t skip)
{
    ::ga2::GuestFrame f(0x40u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,19u); w114::save(f,0x20u,20u); w114::save(f,0x28u,21u); w114::save(f,0x30u,31u);
    const uint32_t h=handles();
    const uint32_t value=HandleTable_GetValue(ptr307(h),load<uint32_t>(self.addr+0x18u));
    const auto child=Common_ElementAddr50(ptr307(framework()),0);
    if(flag) return 0u;
    if(mode<1) return 4u;
    const int32_t id=load<int32_t>(config.addr);
    if(id<0) return 4u;
    const bool dispatched=Common_AnyChildVfn08ByIndex_C00360(child,0x10)!=0;
    const uint32_t bits=dispatched?0u:mode==1?1u:load<uint32_t>(config.addr+4u);
    Game_RetirePanelSlotById_C03459(ptr307(value),static_cast<int32_t>(static_cast<uint32_t>(id)&0xffffu),bits);
    return 0u;
}

// orig zettai 0x1eddb8, mugen-1 0x206d80, mugen-2 0x1ef870, eigou-1 0x212fb8, eigou-2 0x2079e8; cluster C03799
// Start a timed CG fade, or query its completion.
uint32_t Game_EventCgFade_C03799(gptr<void> self,uint64_t unused,uint64_t flag,int64_t mode,
                                gptr<void> config,uint64_t unused2,int64_t bits)
{
    ::ga2::GuestFrame f(0x40u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,19u); w114::save(f,0x20u,20u); w114::save(f,0x28u,21u); w114::save(f,0x30u,31u); FSave307 fs(f,0x38u,1); saveFloat307(f,0x38u,20u);
    const auto cg=ptr307(self.addr+fadeOff307);
    if(flag) return Game_Word0CSetAndFloat18Below14(cg)!=0u;
    const uint32_t colour=load<uint32_t>(config.addr);
    if(mode<2) return 4u;
    const uint32_t key=mode==2?0x76cu:(load<uint32_t>(config.addr+8u)?4000u:0x76cu);
    float t=::ga2::fdivS(static_cast<float>(load<int32_t>(config.addr+4u)),1000.0f);
    ::ga2::g_env.ctx->f[20]=t;
    if(eventChild()) t=t*0.25f;
    ::ga2::g_env.ctx->f[20]=t;
    (void)Game_StartCgFadeTimed(t,cg,colour,key,bits);
    return 1u;
}

// orig zettai 0x1eaef8, mugen-1 0x203738, mugen-2 0x1ec9a0, eigou-1 0x20ef10, eigou-2 0x2043a0; cluster C03757
// Set the event CG pair from integer coordinates, or query the pair's step state.
uint32_t Game_EventCgPair_C03757(uint64_t unused0,uint64_t unused1,uint64_t flag,int64_t mode,gptr<void> config)
{
    ::ga2::GuestFrame f(0x50u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,19u); w114::save(f,0x20u,20u); w114::save(f,0x28u,21u); w114::save(f,0x30u,22u); w114::save(f,0x38u,31u); FSave307 fs(f,0x40u,1); saveFloat307(f,0x40u,20u);
    if(mode!=3) return 4u;
    if(!flag) {
        const int32_t x=load<int32_t>(config.addr), y=load<int32_t>(config.addr+4u);
        const uint64_t dbl=Libgcc_floatsidf(sx307(load<uint32_t>(config.addr+8u)));
        const float t=Libgcc_truncdfsf2(Libgcc_muldf3(dbl,load<uint64_t>(scale307[GA2_DISC])));
        ::ga2::g_env.ctx->f[20]=t;
        const float step=eventChild()?t*0.25f:t;
        ::ga2::g_env.ctx->f[20]=step;
        const uint32_t value=eventValue();
        Game_UpdateCgPairAndStep_C03387(ptr307(value),static_cast<float>(x),static_cast<float>(y),step);
    }
    return Game_IsSecondFloatLess_C03390(ptr307(eventValue()))!=0u;
}

// orig zettai 0x1f6cc0, mugen-1 0x2101b0, mugen-2 0x1f8778, eigou-1 0x21c7d8, eigou-2 0x210f10; cluster C03938
// Place the two CG objects using the framework dimensions and the copied quadword.
void Game_LayoutEventCgPair_C03938(gptr<void> self)
{
    ::ga2::GuestFrame f(0x60u); w114::save(f,0x10u,16u); w114::save(f,0x18u,17u);
    w114::save(f,0x20u,18u); w114::save(f,0x28u,19u); w114::save(f,0x30u,31u);
    FSave307 fs(f,0x38u,4);
    saveFloat307(f,0x38u,20u); saveFloat307(f,0x40u,21u);
    saveFloat307(f,0x48u,22u); saveFloat307(f,0x50u,23u);
    const uint32_t root=load<uint32_t>(root307[GA2_DISC]);
    const uint32_t obj=load<uint32_t>(load<uint32_t>(root+0xcu));
    Game_CopyQuadword110_C03878(ptr307(obj),ptr307(f.addr()));
    const uint32_t fw=framework();
    const float w=static_cast<float>(load<int32_t>(fw+width307));
    const float h=static_cast<float>(load<int32_t>(fw+dim307));
    const float sx=load<float>(xy307[GA2_DISC]), sy=load<float>(xy307[GA2_DISC]+4u);
    // The listing uses the width for f20/f22 and the height for f21/f23.
    float f20=sx*w, f21=sx*h, f22=sy*w, f23=sy*h;
    const float x=load<float>(f.addr())-(-26.0f);
    const float y=load<float>(f.addr()+8u)-(-10.0f);
    f21=f21-h; f23=f23-h;
    f20=f20-w; f22=f22-w;
    const float d21=::ga2::fdivS(f21*y,20.0f);
    const float d23=::ga2::fdivS(f23*y,20.0f);
    const float d20=::ga2::fdivS(f20*x,52.0f);
    const float d22=::ga2::fdivS(f22*x,52.0f);
    const float x0=f20*0.5f-d20;
    const float y0=-(f21*0.5f-d21);
    const float x1=f22*0.5f-d22;
    const float y1=-(f23*0.5f-d23);
    ::ga2::g_env.ctx->f[20]=x0; ::ga2::g_env.ctx->f[21]=y0;
    ::ga2::g_env.ctx->f[22]=x1; ::ga2::g_env.ctx->f[23]=y1;
    const uint32_t mgr=load<uint32_t>(self.addr+8u);
    uint32_t entry=load<uint32_t>(self.addr+0x6cu);
    (void)Cg_SetColor(ptr307(mgr),ptr307(entry),255u,255u,255u,128u);
    (void)Cg_SetFloats60(sx,sx,ptr307(mgr),ptr307(entry));
    (void)Cg_SetPosition(x0,y0,ptr307(mgr),ptr307(entry));
    entry=load<uint32_t>(self.addr+0x70u);
    (void)Cg_SetColor(ptr307(load<uint32_t>(self.addr+8u)),ptr307(entry),255u,255u,255u,128u);
    (void)Cg_SetFloats60(sy,sy,ptr307(load<uint32_t>(self.addr+8u)),ptr307(entry));
    (void)Cg_SetPosition(x1,y1,ptr307(load<uint32_t>(self.addr+8u)),ptr307(entry));
}

// orig zettai 0x201c40, mugen-1 0x21b330, mugen-2 0x2036e8, eigou-1 0x227fe8, eigou-2 0x21c3a0; cluster C04126
// Initialize the panel's list and pool, then clear its eight records.
void Game_InitEventPanelPool_C04126(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    const uint32_t p=self.addr;
    store<uint32_t>(p+0xccu,p+0xccu); store<uint32_t>(p+0xd0u,p+0xccu);
    const uint32_t fw=framework();
    Axl_FixedMemPoolCreate(ptr307(p+0xd4u),ptr307(fw+0x2cu),0x40,0x40);
    for(uint32_t off=0x40u,i=0;i<8u;++i,off+=0x10u) {
        store<uint32_t>(p+off+0xcu,0u);
        store<uint32_t>(p+off+0x10u,0xffffffffu);
        store<uint32_t>(p+off+0x18u,0u);
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x182e08, mugen-1 -, mugen-2 0x1848a8, eigou-1 -, eigou-2 -; cluster C06909
// Fill indexed colour entries using the disc's byte permutation and optional time phase.
void Game_FillIndexedColors_C06909(gptr<void> self,int32_t index,int32_t count,uint64_t flags)
{
    ::ga2::GuestFrame f(0x40u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,19u); w114::save(f,0x20u,20u); w114::save(f,0x28u,31u); FSave307 fs(f,0x30u,1); saveFloat307(f,0x30u,20u);
    const uint32_t table=GA2_DISC_IS(ZETTAI)?0x2e1448u:0x2e30e8u;
    const uint32_t out=load<uint32_t>(self.addr+0x938u+static_cast<uint32_t>(index)*4u);
    store<uint32_t>(out,0u);
    for(int32_t i=1;i<count;++i) store<uint32_t>(out+4u*load<uint8_t>(table+static_cast<uint32_t>(i)),0x80000060u);
    uint32_t colour=0x8016ffffu;
    if(flags&0x1000u) {
        const float t=load<float>(load<uint32_t>(system307[GA2_DISC])+0x170u);
        const float phase=::ga2::fdivS(t,load<float>(framework()+8u));
        uint32_t u=phase>=2147483648.0f ? static_cast<uint32_t>(::ga2::cvtWS(phase-2147483648.0f))|0x80000000u
                                      : static_cast<uint32_t>(::ga2::cvtWS(phase));
        const uint32_t a=((u+2u)%3u)&1u, b=(u%3u)&1u, c=((u+1u)%3u)&1u;
        uint32_t v0=a<<8, v1=b<<7;
        v0-=a; v1+=b; v0<<=9; v1<<=8; v0+=a; v0<<=7; v1-=b; v1|=v0;
        v0=(c<<7)+c; v0<<=8; v0-=c; v0<<=8;
        colour=v1|v0|0xff000000u;
    }
    for(int32_t i=count;i<0x100;++i)
        store<uint32_t>(out+4u*load<uint8_t>(table+static_cast<uint32_t>(i)),colour);
}
#endif
GA2_END_DISC_NS
