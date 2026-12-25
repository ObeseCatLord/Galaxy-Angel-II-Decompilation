#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
uint64_t signed417(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
uint32_t game417() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
void copyQuad417(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void copyMatrix417(uint32_t dst,uint32_t src)
{
    const auto a=::ga2::load128(src), b=::ga2::load128(src+0x10), c=::ga2::load128(src+0x20), d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b); ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
void interpolate417(uint32_t self,float factor)
{
    if(1.f<=factor) factor=1.f;
    auto start=vu::lqc2(self+0xb0), end=vu::lqc2(load<uint32_t>(self+0x6c)+0x180);
    auto multiplier=t35vu::mfc1Qmtc2(25,factor);
    end=vu::sub<vu::XYZ>(end,end,start); end=vu::mul<vu::XYZ>(end,end,vu::bc<0>(multiplier));
    start=vu::add<vu::XYZ>(start,start,end);
    vu::set(4,start); vu::set(5,end); vu::set(6,multiplier); vu::sqc2(self+0x80,start);
}
void position417(uint32_t self,uint32_t sp,float amount)
{
    const uint32_t owner=load<uint32_t>(self+0x68);
    copyQuad417(sp,owner+0x190);
    auto direction=vu::lqc2(sp), factor=t35vu::mfc1Qmtc2(25,amount);
    direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(factor)); vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp,direction);
    direction=vu::lqc2(sp); const auto origin=vu::lqc2(owner+0x180);
    direction=vu::add<vu::XYZW>(direction,direction,origin); vu::set(4,direction); vu::set(5,origin); vu::sqc2(sp,direction);
    copyQuad417(self+0x80,sp);
}
void transform417(uint32_t self)
{
    const uint32_t model=load<uint32_t>(self+0x64);
    t35vu::makeIdentity(model+0x10);
    uint32_t mode=Game_GetWord448(gptr<void>(game417()));
    store<uint32_t>(self+0xe0,mode);
    const uint32_t root=load<uint32_t>(kData_Ptr_DrawRoot_t196);
    const uint32_t scenes=load<uint32_t>(root+0xc);
    const uint32_t current=Game_GetWord448(gptr<void>(game417()));
    const uint32_t scene=load<uint32_t>(scenes+4*current), target=load<uint32_t>(self+0x6c);
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t o : {0x10u,0x24u,0x38u}) store<float>(model+o,load<float>(model+o)*scale);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(target+0x180)*scale);
        store<float>(model+0x48,load<float>(target+0x188)*scale);
        t35vu::multiplyRows(scene+0x60,model+0x10,model+0x10,4);
    } else {
        copyMatrix417(model+0x10,scene+0x60);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(target+0x180+4*i));
    }
}
void initialiseProbe417(uint32_t sp)
{
    for(uint32_t o=0x20;o<=0x3c;o+=4) store<uint32_t>(sp+o,o==0x30?2u:0u);
}
void writeSegment417(uint32_t sp,uint32_t first,uint32_t last)
{
    for(unsigned i=0;i<3;++i) { store<uint32_t>(sp+4*i,load<uint32_t>(first+4*i)); store<uint32_t>(sp+0x10+4*i,load<uint32_t>(last+4*i)); }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
}
void moveAndProbe417(uint32_t self,uint32_t sp,float dt)
{
    copyQuad417(self+0x90,self+0x80);
    const float elapsed=load<float>(self+0xa4)+dt;
    store<float>(self+0xa4,elapsed);
    if(load<uint32_t>(self+0xdc)) {
        const float amount=load<float>(load<uint32_t>(self+0x70)+0x20)*elapsed;
        store<float>(self+0xa0,amount); position417(self,sp+0x70,amount);
    } else interpolate417(self,::ga2::fdivS(elapsed,5.f));
    store<float>(self+0xd0,load<float>(self+0xd0)+::ga2::floatFromBits(0x3f860a91));
    writeSegment417(sp,self+0x90,self+0x80);
    store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x68)+0x168)); store<uint32_t>(sp+0x28,0);
    uint32_t game=game417();
    const uint32_t hit=load<uint32_t>(game+0x54c) ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp))
                                                  : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    store<uint32_t>(sp+0x20,load<uint32_t>(self+0xd8));
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x68)+0x168)); store<uint32_t>(sp+0x28,0);
    store<uint32_t>(self+0xd4,1);
    const uint32_t target=load<uint32_t>(self+0x6c);
    game=game417();
    if(!load<uint32_t>(game+0x54c)) {
        Game_ConsumeFirstPositiveNode_C02344(signed417(load<uint32_t>(target+0x624)),gptr<void>(sp));
        return;
    }
    for(unsigned i=0;i<3;++i) {
        const float value=load<float>(target+0x180+4*i);
        store<float>(sp+4*i,value-100.f); store<float>(sp+0x10+4*i,value);
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    const uint32_t found=Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp));
    if(found) {
        store<uint32_t>(sp+0x80,load<uint32_t>(found+0x168));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x84+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x90,0);
        Game_StepUnitEntry_C06808(gptr<void>(game417()),gptr<int32_t>(sp+0x80));
    }
}
}

// orig zettai 0x1b9bb0, mugen-2 0x1bb650; cluster C07127
// Update the moving effect, probe its path, and animate it after a hit.
// UNVERIFIED: hit, allocation-dependent animation and voice paths await original comparison.
void C07127(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0xd0);
    w114::save(frame,0xa0,16); w114::save(frame,0xa8,17); w114::save(frame,0xb0,18); w114::save(frame,0xb8,31);
    auto *ctx=::ga2::g_env.ctx; const uint32_t sp=frame.addr(), s=self.addr;
    store<float>(sp+0xc0,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{sp+0xc0};
    ctx->f[20]=dt;
    initialiseProbe417(sp);
    const uint32_t owner=load<uint32_t>(s+0x68);
    int32_t state=load<int32_t>(s+0xd4);
    if(!load<uint32_t>(owner+0x160) && state==0) {
        if(load<uint32_t>(s+0xdc)) position417(s,sp+0x60,load<float>(s+0xa0)+load<float>(load<uint32_t>(s+0x70)+0x20)*dt);
        else interpolate417(s,::ga2::fdivS(load<float>(s+0xa4),5.f)+::ga2::fdivS(dt,5.f));
        return;
    }
    if(state==1) {
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)),1);
        transform417(s);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64)),0.f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
        Game_UpdateModelVoice_C06833(gptr<void>(0x42),signed417(load<uint32_t>(s+0x6c)+0x180));
        store<uint32_t>(s+0xd4,2);
    } else if(state==2) {
        transform417(s);
        if(load<uint32_t>(load<uint32_t>(s+0x68)+0x160)) {
            EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64)),dt);
            Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
        }
        if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)))) {
            store<uint32_t>(load<uint32_t>(s+0x68)+0x338,0);
            Common_QueueTreeOfWord30_C00090(self); return;
        }
    } else if(state==0) moveAndProbe417(s,sp,dt);
    const uint32_t target=load<uint32_t>(s+0x6c);
    if(!target || !load<uint32_t>(target+0x364)) {
        store<uint32_t>(load<uint32_t>(s+0x68)+0x338,0);
        Common_QueueTreeOfWord30_C00090(self);
    }
}
#endif
GA2_END_DISC_NS
