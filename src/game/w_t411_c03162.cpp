#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t ownerState=0xb90, ownerBusy=0x398, kind=0x14, listOffset=0x764;
constexpr uint32_t gameMode=0x4f0, modelTable=0x728, modelPools=0x734, axisOffset=0x870;
#else
constexpr uint32_t ownerState=0xa90, ownerBusy=0x378, kind=0x0a, listOffset=0x684;
constexpr uint32_t gameMode=0x450, modelTable=0x664, modelPools=0x670, axisOffset=0x780;
#endif
uint32_t game411() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint64_t signedAddress411(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
void copyQuad411(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void copyMatrix411(uint32_t dst,uint32_t src)
{
    const auto a=::ga2::load128(src), b=::ga2::load128(src+0x10);
    const auto c=::ga2::load128(src+0x20), d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b);
    ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
void voice411(uint32_t id,uint32_t position)
{
    Game_UpdateVoiceReference_C01873(gptr<void>(id),signedAddress411(position));
}
void transformModel411(uint32_t self,uint32_t scratch,float unitScale)
{
    const uint32_t model=load<uint32_t>(self+0x64), unit=load<uint32_t>(self+0x6c);
    t35vu::makeIdentity(model+0x10);
    const uint32_t game=game411(), mode=load<uint32_t>(game+gameMode);
    store<uint32_t>(self+0x7c,mode);
    const uint32_t root=load<uint32_t>(kData_Ptr_DrawRoot_t196);
    const uint32_t scene=load<uint32_t>(load<uint32_t>(root+0xc)+4*load<uint32_t>(game+gameMode));
    if(mode==0) {
        const float shrink=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t o : {0x10u,0x24u,0x38u}) store<float>(model+o,load<float>(model+o)*shrink);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(unit+0x190)*shrink);
        store<float>(model+0x48,load<float>(unit+0x198)*shrink);
        t35vu::multiplyRows(scene+0x60,model+0x10,model+0x10,4);
    } else {
        copyMatrix411(model+0x10,scene+0x60);
        t35vu::makeIdentity(scratch);
        for(uint32_t o : {0u,0x14u,0x28u}) store<float>(scratch+o,load<float>(scratch+o)*unitScale);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(unit+0x190+4*i));
        t35vu::multiplyRows(scratch,model+0x10,model+0x10,4);
    }
}
void updateAnimation411(uint32_t model,float dt)
{
    EffectModelAnimUpdate(gptr<void>(model),dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}
void startModel411(uint32_t self,uint32_t sp,float unitScale)
{
    ::ga2::g_env.ctx->f[21]=0.f;
    const uint32_t game=game411(), descriptors=load<uint32_t>(game+modelTable);
    const uint32_t model=Common_CloneModel_C00641(gptr<void>(game+modelPools),gptr<void>(load<uint32_t>(descriptors+0x50))).addr;
    store<uint32_t>(self+0x64,model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x64)+4)),1);
    voice411(0x73,load<uint32_t>(self+0x6c)+0x190);
    transformModel411(self,sp,unitScale);
    updateAnimation411(load<uint32_t>(self+0x64),0.f);
    store<uint32_t>(self+0x78,1);
}
void prepareDamage411(uint32_t self,uint32_t request)
{
    store<uint32_t>(request+0x20,0); store<uint32_t>(request+0x24,0); store<uint32_t>(request+0x28,0);
    store<uint32_t>(request+0x2c,0); store<uint32_t>(request+0x30,2); store<uint32_t>(request+0x34,0);
    store<uint32_t>(request+0x38,1); store<uint32_t>(request+0x3c,0); store<uint32_t>(request+0x40,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(request+0x44,0);
#endif
    const int32_t amount=load<int32_t>(load<uint32_t>(self+0x70)+0x20)/3;
    store<int32_t>(request+0x20,amount);
    store<uint32_t>(request+0x24,load<uint32_t>(load<uint32_t>(self+0x68)+0x168));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(request+0x34,1); store<uint32_t>(request+0x3c,1);
#endif
}
void damage411(uint32_t self,uint32_t request,uint32_t transfer)
{
    const uint32_t unit=load<uint32_t>(self+0x6c);
    if(load<uint32_t>(unit+0x16c)==kind) {
#if GA2_DISC_IS(EIGOU_1)
        if(!load<uint32_t>(unit+0x2cc) && load<uint32_t>(unit+0x170)!=0x3d) return;
#endif
        Game_ConsumeFirstPositiveNode_C02344(signedAddress411(load<uint32_t>(unit+listOffset)),gptr<void>(request));
        return;
    }
    for(unsigned i=0;i<3;++i) {
        const float p=load<float>(unit+0x190+4*i);
        store<float>(request+4*i,p-100.f); store<float>(request+0x10+4*i,p);
    }
    store<float>(request+0xc,1.f); store<float>(request+0x1c,1.f);
    const uint32_t hit=Game_FindSlotHitByProbe_C01652(gptr<void>(game411()),gptr<void>(request));
    if(!hit) return;
    store<uint32_t>(transfer,load<uint32_t>(hit+0x168));
    for(unsigned i=0;i<3;++i) store<uint32_t>(transfer+4+4*i,load<uint32_t>(request+0x20+4*i));
    store<uint32_t>(transfer+0x10,0);
    Game_TransferSlotAmount_C01654(gptr<void>(game411()),gptr<void>(transfer));
}
void burst411(uint32_t self,uint32_t sp,float scale)
{
    store<uint32_t>(self+0x8c,1);
    const int32_t count=::ga2::cvtWS(scale*32.f);
    const float radius=scale*200.f;
    ::ga2::g_env.ctx->f[20]=radius;
    if(count!=0) {
        ::ga2::g_env.ctx->f[21]=::ga2::floatFromBits(0x4effffff);
        uint32_t index=0;
        do {
            const uint32_t unit=load<uint32_t>(self+0x6c);
            copyQuad411(sp+0x240,unit+0x190);
            for(unsigned axis=0;axis<3;++axis) {
                copyQuad411(sp+0x230,load<uint32_t>(self+0x6c)+axisOffset+0x10*axis);
                const int32_t random=static_cast<int32_t>(Rng_NextGlobal());
                const float factor=::ga2::fdivS(radius*static_cast<float>(random),::ga2::floatFromBits(0x4effffff));
                auto vec=vu::lqc2(sp+0x230), multiplier=t35vu::mfc1Qmtc2(25,factor);
                vec=vu::mul<vu::XYZW>(vec,vec,vu::bc<0>(multiplier)); vu::set(4,vec); vu::set(5,multiplier); vu::sqc2(sp+0x230,vec);
                auto p=vu::lqc2(sp+0x240), delta=vu::lqc2(sp+0x230);
                p=vu::add<vu::XYZ>(p,p,delta); vu::set(4,p); vu::set(5,delta); vu::sqc2(sp+0x240,p);
            }
            ++index;
            (void)Game_NewScaledModelEffect_C02438(gptr<float>(sp+0x240),0x47,1,0.5f,1.5f);
        } while(index!=static_cast<uint32_t>(count));
    }
    voice411(0x8a,load<uint32_t>(self+0x6c)+0x190);
}
}

// orig mugen-1 0x1ddba8, eigou-1 0x1e5590, eigou-2 0x1de740; cluster C03162
// Advance the owner handshake and the timed counter-effect animation.
// UNVERIFIED: allocation, damage and burst paths require integrated original comparisons.
void C03162(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x290);
    for (unsigned i=0;i<5;++i) w114::save(frame,0x250+8*i,16+i);
    w114::save(frame,0x278,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x280,ctx->f[20]); store<float>(sp+0x288,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x280); c->f[21]=load<float>(sp+0x288); } } restore{sp};
    ctx->f[21]=dt;
    const float size=Game_GetFloatByState16C(gptr<void>(load<uint32_t>(s+0x6c)));
    const float unitScale=::ga2::fdivS(size,224.f);
    ctx->f[20]=unitScale;
    uint32_t initialized=load<uint32_t>(s+0x78), state=load<uint32_t>(s+0x74);
    if(initialized && state==1) {
        const uint32_t owner=load<uint32_t>(s+0x68), info=load<uint32_t>(load<uint32_t>(s+0x64)+4);
        if(load<float>(info+4)<=2.f && load<uint32_t>(owner+ownerState)==3) {
            store<uint32_t>(owner+ownerState,4); initialized=load<uint32_t>(s+0x78);
        }
        if(initialized && !Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)))) {
            store<uint32_t>(load<uint32_t>(s+0x68)+ownerBusy,0);
            Common_QueueTreeOfWord30_C00090(self); return;
        }
        state=load<uint32_t>(s+0x74);
    }
    if(state==0) {
        const uint32_t owner=load<uint32_t>(s+0x68), ownerMode=load<uint32_t>(owner+ownerState);
        if(ownerMode==1 && load<uint32_t>(s+0x90)) { C01941(gptr<void>(owner),0x33); store<uint32_t>(s+0x90,0); }
        else if(ownerMode==2 && load<uint32_t>(s+0x94)) { C01941(gptr<void>(owner),0x34); store<uint32_t>(s+0x94,0); }
        else if(ownerMode==3) {
            store<uint32_t>(s+0x74,1);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t n=load<uint32_t>(owner+0x170), game=game411();
            if(n-1u<15u) store<uint32_t>(game+0xb80,load<uint32_t>(game+0xb80)|(1u<<(n&31u)));
            if(load<uint32_t>(owner+0x168)==load<uint32_t>(game+0x5fc)) store<uint32_t>(game+0xb8c,0);
#endif
        } else if(ownerMode==0) store<uint32_t>(owner+ownerState,1);
        return;
    }
    if(state!=1) return;
    if(!load<uint32_t>(s+0x78)) { startModel411(s,sp,unitScale); return; }
    transformModel411(s,sp+0x40,unitScale);
    if(load<uint32_t>(load<uint32_t>(s+0x68)+0x160)) updateAnimation411(load<uint32_t>(s+0x64),dt);
    const float time=load<float>(load<uint32_t>(load<uint32_t>(s+0x64)+4)+4);
    if(!load<uint32_t>(s+0x80) && 4.f<=time) {
        voice411(0x25,load<uint32_t>(s+0x6c)+0x190); store<uint32_t>(s+0x80,1);
        prepareDamage411(s,sp+0x80); damage411(s,sp+0x80,sp+0xf0); return;
    }
    if(!load<uint32_t>(s+0x84) && ::ga2::floatFromBits(0x40aaaaaa)<=time) {
        voice411(0x25,load<uint32_t>(s+0x6c)+0x190); store<uint32_t>(s+0x84,1);
        prepareDamage411(s,sp+0x110); damage411(s,sp+0x110,sp+0x180); return;
    }
    if(!load<uint32_t>(s+0x88) && ::ga2::floatFromBits(0x40d55555)<=time) {
        voice411(0x26,load<uint32_t>(s+0x6c)+0x190); store<uint32_t>(s+0x88,1);
        prepareDamage411(s,sp+0x1a0); damage411(s,sp+0x1a0,sp+0x210); return;
    }
    if(!load<uint32_t>(s+0x8c) && ::ga2::floatFromBits(0x4102aaaa)<=time) burst411(s,sp,unitScale);
}
#endif
GA2_END_DISC_NS
