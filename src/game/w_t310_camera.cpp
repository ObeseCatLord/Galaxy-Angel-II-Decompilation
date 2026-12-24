// C02580: CMapViewCamera::vfn_2. The transition fields are common to all discs;
// the game system and its camera records move between releases.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sys250[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t fw250[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t mgr250=0x5c4u, pos250=0x190u;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t mgr250=0x524u, pos250=0x190u;
#else
constexpr uint32_t mgr250=0x514u, pos250=0x180u;
#endif
float bits250(uint32_t b) { return ::ga2::floatFromBits(b); }
uint32_t syscam250() { return load<uint32_t>(sys250[GA2_DISC]); }
uint32_t framework250()
{
    const uint32_t addr=fw250[GA2_DISC];
    uint32_t p=load<uint32_t>(addr);
    if (!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(addr,p);
    }
    return p;
}
int32_t key250(uint32_t elem,uint32_t sys,int32_t key)
{
    return Common_AnyChildVfn08ByIndex_C00360(gptr<void>(elem),Game_GetIndexIfWord71C(gptr<void>(sys),key));
}
uint32_t cameraIndex250()
{
    const uint32_t sys=syscam250();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord448(gptr<void>(sys));
#elif GA2_DISC_IS(EIGOU_1)
    return load<uint32_t>(sys+0x4f0u);
#else
    return load<uint32_t>(sys+0x450u);
#endif
}
float centred250(uint32_t elem,uint32_t sys,int32_t key,float dt)
{
    const uint32_t a=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(gptr<void>(elem),static_cast<uint64_t>(key)));
    const uint32_t b=Game_GetWord7A4ByIndex4To7(gptr<void>(sys),key);
    const uint32_t c=Game_GetWord7A4ByIndex4To7(gptr<void>(sys),key);
    const int32_t x=static_cast<int32_t>(a*b+((1u-c)<<7));
    const float v=Common_RampAroundCentre(x,0x28,0x10,bits250(0x3fbff62bu),bits250(0x416ff3b7u));
    return (v*dt);
}
float above250(uint32_t elem,uint32_t sys,int32_t key,float dt)
{
    const uint32_t a=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(gptr<void>(elem),static_cast<uint64_t>(key)));
    const uint32_t b=Game_GetWord7B4ByIndex10To13(gptr<void>(sys),key);
    const int32_t x=static_cast<int32_t>(a*b);
    const float v=x<0xff ? Common_RampAboveByte(x,0,0x10,bits250(0x40eff3b7u),bits250(0x426ff3b7u))
                          : bits250(0x42eff3b7u);
    return v*dt;
}
void move250(uint32_t self,float dt,::ga2::GuestFrame &frame)
{
    const uint32_t sys=syscam250(), dims=Game_FieldAddr500(gptr<void>(sys)).addr;
    const float eps=bits250(0x3a83126eu);
    const uint32_t sp=frame.addr();
    auto vec=[&](uint32_t p,float x,float z) {
        store<float>(p,x); store<float>(p+4u,0.f); store<float>(p+8u,z); store<float>(p+12u,1.f);
    };
    vec(sp+0x20u,(-load<float>(dims)*eps)*0.5f,(load<float>(dims+8u)*eps)*0.5f);
    Game_ProjectPointToScreen(gptr<void>(sys),gptr<float>(sp+0x20u),gptr<float>(sp));
    vec(sp+0x30u,(load<float>(dims)*eps)*0.5f,(-load<float>(dims+8u)*eps)*0.5f);
    Game_ProjectPointToScreen(gptr<void>(sys),gptr<float>(sp+0x30u),gptr<float>(sp+0x10u));
    const uint32_t elem=Common_ElementAddr50(gptr<void>(framework250()),0).addr;
    (void)Libc_memset(gptr<void>(sp+0x40u),0,0x10u);
    const float tan=Libc_tanf(Common_GetFloatA0(gptr<void>(self)));
    const float speed=((-load<float>(self+4u))*tan)*bits250(0x3ca3d70au);
    Common_SetWord4C(gptr<void>(elem),0u);
    float x;
    if (key250(elem,sys,3)) x=speed*(-0.25f);
    else if (key250(elem,sys,4)) x=speed*0.25f;
    else {
        Common_SetWord4C(gptr<void>(elem),1u);
        x=centred250(elem,sys,6,dt)*speed;
    }
    store<float>(sp+0x40u,load<float>(sp+0x40u)+x);
    Common_SetWord4C(gptr<void>(elem),0u);
    float z;
    if (key250(elem,sys,1)) z=speed*(-0.25f);
    else if (key250(elem,sys,2)) z=speed*0.25f;
    else {
        Common_SetWord4C(gptr<void>(elem),1u);
        z=centred250(elem,sys,7,dt)*speed;
    }
    store<float>(sp+0x48u,load<float>(sp+0x48u)-z);
    Common_SetWord4C(gptr<void>(elem),0u);
    Common_SetWord4C(gptr<void>(elem),1u);
    const float up=above250(elem,sys,0x11,dt);
    store<float>(sp+0x44u,load<float>(sp+0x44u)+up);
    const float down=above250(elem,sys,0x13,dt);
    const float y=load<float>(sp+0x44u)-down;
    store<float>(sp+0x44u,y);
    store<float>(self,load<float>(self)+load<float>(sp+0x40u));
    store<float>(self+4u,load<float>(self+4u)+y);
    store<float>(self+8u,load<float>(self+8u)+load<float>(sp+0x48u));
    const uint32_t mgr=load<uint32_t>(sys+mgr250);
    if (load<uint32_t>(mgr+0x24u)==1u && Game_GetWord20IfWord24(gptr<void>(mgr))) {
        const uint32_t target=Game_GetWord20IfWord24(gptr<void>(mgr));
        store<float>(self,load<float>(target+pos250)*eps);
        store<float>(self+8u,load<float>(target+pos250+8u)*eps);
    }
    const float bx=(load<float>(dims)*eps)*0.5f, bz=(load<float>(dims+8u)*eps)*0.5f;
    float px=load<float>(self), pz=load<float>(self+8u);
    if (bx<px) px=bx;
    if (px<-bx) px=-bx;
    if (bz<pz) pz=bz;
    if (pz<-bz) pz=-bz;
    store<float>(self,px); store<float>(self+8u,pz);
    if (load<float>(self+4u)<-2.f) store<float>(self+4u,-2.f);
    const float dx=load<float>(dims), dz=load<float>(dims+8u);
    const float extent=dx<dz?dz:dx;
    const float factor=-(((extent*eps)*0.5f+1.f)*bits250(0x3f8cccccu))*Libc_tanf(Common_GetFloatA0(gptr<void>(self)));
    if (load<float>(self+4u)<factor) store<float>(self+4u,factor);
}
void transition250(uint32_t self,float dt,bool tracked)
{
    const uint32_t timer=self+0x178u;
    float left=load<float>(timer)-dt;
    if (left<0.f) left=0.f;
    store<float>(timer,left);
    const float tx=tracked ? load<float>(load<uint32_t>(self+0x170u)+pos250)*bits250(0x3a83126eu)
                           : load<float>(self+0x180u);
    const float tz=tracked ? load<float>(load<uint32_t>(self+0x170u)+pos250+8u)*bits250(0x3a83126eu)
                           : load<float>(self+0x188u);
    const float dx=tx-load<float>(self+0x160u), dz=tz-load<float>(self+0x168u);
    const float length=std::sqrt(dx*dx+dz*dz);
    if (bits250(0x3c23d70au)<length && 0.f<left) {
        const float angle=::ga2::fdivS((load<float>(self+0x17cu)-left)*bits250(0x3fc90fdau),load<float>(self+0x17cu));
        const float v=Common_LookupTable1024(angle);
        const float scale=::ga2::fdivS(length-length*v,length);
        store<float>(self,dx*scale+load<float>(self+0x160u));
        store<float>(self+8u,dz*scale+load<float>(self+0x168u));
    } else {
        store<float>(self,tracked?tx:load<float>(self+0x160u));
        store<float>(self+8u,tracked?tz:load<float>(self+0x168u));
        store<uint32_t>(self+0x150u,load<uint32_t>(self+0x154u));
    }
}
}
// orig zettai 0x1a2428, mugen-1 0x1afec0, mugen-2 0x1a3ec8, eigou-1 0x1b5988, eigou-2 0x1b0a58; cluster C02580
void Game_UpdateMapViewCamera_C02580(float dt,gptr<void> self)
{
    ::ga2::GuestFrame frame(0xf0u);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x80u+8u*i,16u+i);
    w114::save(frame,0xc0u,31u);
    for (unsigned i=20;i<=23;++i)
        store<uint32_t>(frame.addr()+0xc8u+8u*(i-20u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[i]));
    if (load<uint32_t>(self.addr+0x174u)) {
        if (!cameraIndex250()) Common_ApplyViewObject_C00448(self);
        return;
    }
    const int32_t state=load<int32_t>(self.addr+0x150u);
    if (state==0) move250(self.addr,dt,frame);
    else if (state==1 || state==2) transition250(self.addr,dt,state==2);
    else if (state==3) {
        const uint32_t mgr=load<uint32_t>(syscam250()+mgr250);
        if (load<uint32_t>(mgr+0x24u)==1u && Game_GetWord20IfWord24(gptr<void>(mgr))) {
            const uint32_t target=Game_GetWord20IfWord24(gptr<void>(mgr));
            store<float>(self.addr,load<float>(target+pos250)*bits250(0x3a83126eu));
            store<float>(self.addr+8u,load<float>(target+pos250+8u)*bits250(0x3a83126eu));
        }
    }
    if (!cameraIndex250()) Common_ApplyViewObject_C00448(self);
}
GA2_END_DISC_NS
