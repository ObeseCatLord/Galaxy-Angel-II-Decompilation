#include "ga2gen.h"
#include "game/w_t416_c07061_start.h"
#include "game/w_t35_vu.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t gameAddress=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
uint32_t game416() { return load<uint32_t>(gameAddress); }
void matrix416(uint32_t to,uint32_t from)
{
    const auto a=::ga2::load128(from),b=::ga2::load128(from+0x10);
    const auto c=::ga2::load128(from+0x20),d=::ga2::load128(from+0x30);
    ::ga2::store128(to,a); ::ga2::store128(to+0x10,b);
    ::ga2::store128(to+0x20,c); ::ga2::store128(to+0x30,d);
}
void animate416(uint32_t model,float dt)
{
    EffectModelAnimUpdate(gptr<void>(model),dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}
void start416(uint32_t self,float dt)
{
    const uint32_t owner=load<uint32_t>(self+0x70),info=load<uint32_t>(self+0x74);
    uint32_t model=load<uint32_t>(self+0x64);
    if(model) {
        matrix416(model+0x10,owner+0x710);
        for(uint32_t i=0;i<3;++i) store<uint32_t>(model+0x40+i*4,load<uint32_t>(owner+0x180+i*4));
    }
    matrix416(load<uint32_t>(self+0x68)+0x10,load<uint32_t>(info+8));
    for(uint32_t off:{0x64u,0x68u}) {
        model=load<uint32_t>(self+off);
        if(model) animate416(model,dt);
    }
    if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4))))
        store<uint32_t>(self+0xdc,1);
    if(load<uint32_t>(self+0x64) && !load<uint32_t>(self+0xfc)) {
        Game_UpdateModelVoice_C06833(gptr<void>(0x3f),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(owner+0x180))));
        store<uint32_t>(self+0xfc,1);
    }
    ::ga2::store128(self+0xc0,::ga2::load128(load<uint32_t>(info+8)+0x30));
}
void launch416(uint32_t self,uint32_t sp)
{
    const uint32_t model=load<uint32_t>(self+0x6c);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(model+4)),1);
    const uint32_t info=load<uint32_t>(self+0x74),type=load<uint32_t>(info+4);
    if(type==0x23f0 || type==0x23f1) {
        const uint32_t owner=load<uint32_t>(self+0x70),obj=load<uint32_t>(owner+0x624);
        const uint32_t slot=load<uint32_t>(obj)+0x28;
        const int32_t adjust=load<int16_t>(slot);
        (void)::ga2::call<uint64_t(gptr<void>,uint32_t,uint64_t,uint64_t)>(load<uint32_t>(slot+4),
            gptr<void>(obj+static_cast<uint32_t>(adjust)),type==0x23f0?4:5,obj,w114::reg(7));
    }
    const uint32_t flight=load<uint32_t>(self+0x68);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x60+4*i,load<uint32_t>(flight+0x30+4*i));
    auto direction=vu::lqc2(sp+0x60),factor=t35vu::mfc1Qmtc2(25,load<float>(info+0x20));
    direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(factor));
    vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0x60,direction);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xd0+4*i,load<uint32_t>(sp+0x60+4*i));
    matrix416(self+0x80,flight+0x10);
    const uint32_t owner=load<uint32_t>(self+0x70);
    Game_UpdateModelVoice_C06833(gptr<void>(0x40),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(owner+0x180))));
    store<uint32_t>(self+0x100,1); store<uint32_t>(self+0xdc,2);
}
void impact416(uint32_t self,uint32_t sp)
{
    const uint32_t info=load<uint32_t>(self+0x74),flight=load<uint32_t>(self+0x68),game=game416();
    for(uint32_t i=0;i<3;++i) {
        const float position=load<float>(self+0xc0+4*i),speed=load<float>(self+0xd0+4*i);
        store<float>(sp+4*i,position-speed*::ga2::g_env.ctx->f[20]);
        store<float>(sp+0x10+4*i,position);
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    store<uint32_t>(sp+0x20,load<uint32_t>(self+0xe0));
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x70)+0x168));
    store<uint32_t>(sp+0x28,0); store<uint32_t>(sp+0x34,1);
    const uint32_t hit=load<uint32_t>(game+0x54c)
        ?Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp))
        :Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    if(load<uint32_t>(game416()+0x54c)) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x74+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x80,0);
        Game_StepUnitEntry_C06808(gptr<void>(game416()),gptr<int32_t>(sp+0x70));
    }
    const uint32_t current=game416(),owner=load<uint32_t>(self+0x70);
    if(load<uint32_t>(owner+0x168)!=load<uint32_t>(current+0x544) || Game_GetWord448(gptr<void>(current))!=5) {
        (void)Game_CreateRotatedModels_C07070(gptr<void>(flight+0x10));
    } else {
        store<uint32_t>(sp+0x90,0); store<uint32_t>(sp+0x94,0);
        store<float>(sp+0x98,1.f); store<uint32_t>(sp+0x9c,0);
        const uint32_t basis=load<uint32_t>(info+8);
        t35vu::multiplyRows(sp+0x90,basis,sp+0x90,1);
        auto v=vu::lqc2(sp+0x90), factor=t35vu::mfc1Qmtc2(25,load<float>(sp+0x50));
        v=vu::mul<vu::XYZ>(v,v,vu::bc<0>(factor)); vu::set(4,v); vu::set(5,factor); vu::sqc2(sp+0x90,v);
        auto pos=vu::lqc2(basis+0xc0); v=vu::add<vu::XYZ>(pos,pos,v);
        vu::set(4,v); vu::set(5,vu::lqc2(sp+0x90)); vu::sqc2(sp+0x90,v);
        matrix416(sp+0xa0,flight+0x10); ::ga2::store128(flight+0x40,vu::qmfc2(vu::reg(0)));
        sceVu0TransMatrix(gptr<float>(flight+0x10),gptr<float>(flight+0x10),gptr<float>(sp+0x90));
        (void)Game_CreateRotatedModels_C07070(gptr<void>(sp+0xa0));
    }
    store<uint32_t>(self+0xdc,3);
}
}
// orig zettai 0x1b0e88, mugen-2 0x1b2928; cluster C07061
// Advance the model effect through startup, flight and completion.
// UNVERIFIED: collision and allocation branches require original comparison.
void C07061(float dt,gptr<void> task)
{
    ::ga2::GuestFrame frame(0x110);
    for(unsigned i=0;i<4;++i) w114::save(frame,0xe0+8*i,16+i);
    w114::save(frame,0x100,31);
    auto *ctx=::ga2::g_env.ctx; const uint32_t sp=frame.addr(),self=task.addr;
    store<float>(sp+0x108,ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(sp+0x108); } } restore{sp};
    ctx->f[20]=dt;
    for(uint32_t off=0x20;off<=0x3c;off+=4) store<uint32_t>(sp+off,0);
    store<uint32_t>(sp+0x30,2);
    if(!effect416::readyToUpdate(task,dt)) return;
    uint32_t state=load<uint32_t>(self+0xdc);
    switch(state) {
    case 0: start416(self,dt); break;
    case 1: launch416(self,sp); break;
    case 2: {
        const uint32_t model=load<uint32_t>(self+0x6c);
        matrix416(model+0x10,load<uint32_t>(load<uint32_t>(self+0x74)+8));
        animate416(model,dt);
        effect416::advanceFlight(task,dt,gptr<void>(game416()));
        impact416(self,sp);
        state=load<uint32_t>(self+0xdc);
        if(state!=3) {
            const uint32_t info=load<uint32_t>(self+0x74);
            const float elapsed=load<float>(self+0xf0)+load<float>(info+0x20)*dt;
            store<float>(self+0xf0,elapsed);
            if(load<float>(info+0x14)<=elapsed) store<uint32_t>(self+0xdc,4);
        }
        break;
    }
    case 3: {
        const uint32_t model=load<uint32_t>(self+0x6c);
        matrix416(model+0x10,load<uint32_t>(load<uint32_t>(self+0x74)+8));
        animate416(model,dt); break;
    }
    case 4: break;
    default: return;
    }
    state=load<uint32_t>(self+0xdc);
    const bool finish=state==4 ? !load<uint32_t>(self+0xe4) :
        state==3 && !load<uint32_t>(self+0xe4) &&
        !Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x6c)+4)));
    if(finish) {
        if(load<uint32_t>(self+0xf4)) store<uint32_t>(load<uint32_t>(self+0x70)+0x338,0);
        Common_QueueTreeOfWord30_C00090(task);
    }
}
GA2_END_DISC_NS
#endif
