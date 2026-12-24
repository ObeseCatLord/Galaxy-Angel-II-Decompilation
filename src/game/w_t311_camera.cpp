// t311: camera input, transition angles and view application.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t35.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t camRoot311[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t camBank311[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t camBuffer311[]{0x2b6590,0x2d2a90,0x2b8090,0x2e0b10,0x2d3b10};
    constexpr uint32_t camFormat311[][4]{
        {0x2e36a8,0x2e36b8,0x2e36d0,0x2e36e0},
        {0x300bc8,0x300bd8,0x300bf0,0x300c00},
        {0x2e5348,0x2e5358,0x2e5370,0x2e5380},
        {0x30f168,0x30f178,0x30f190,0x30f1a0},
        {0x301ff8,0x302008,0x302020,0x302030}};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t camChain311=0x5c4, camInput311=0xba8, camLink311=0x764;
    constexpr uint32_t camLogA311=0x354, camLogPtr311=0x360, camLogGuard311=0x3ec;
    constexpr uint32_t camLogC311=0x720, camLogD311=0x294;
    constexpr uint32_t camMin311=0x940, camMax311=0x944, camMode311=0x4f0;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t camChain311=0x524, camInput311=0xa9c, camLink311=0x684;
    constexpr uint32_t camLogA311=0x334, camLogPtr311=0x340, camLogGuard311=0x3bc;
    constexpr uint32_t camLogC311=0x648, camLogD311=0x288;
    constexpr uint32_t camMin311=0x850, camMax311=0x854, camMode311=0x450;
#else
    constexpr uint32_t camChain311=0x514, camInput311=0x60c, camLink311=0x624;
    constexpr uint32_t camLogA311=0x2f4, camLogPtr311=0x2fc, camLogGuard311=0x364;
    constexpr uint32_t camLogC311=0x5ec, camLogD311=0x24c;
    constexpr uint32_t camMin311=0x7e0, camMax311=0x7e4, camMode311=0x448;
#endif
    struct CameraFrame311
    {
        ::ga2::GuestFrame frame{0x80};
        CameraFrame311(float delta)
        {
            for(unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
            w114::save(frame,0x50,30); w114::save(frame,0x58,31);
            for(unsigned i=20;i<=22;++i)
                store<uint32_t>(frame.addr()+0x60+8*(i-20),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[i]));
            ::ga2::g_env.ctx->f[22]=delta;
        }
        ~CameraFrame311()
        {
            for(unsigned i=20;i<=22;++i)
                ::ga2::g_env.ctx->f[i]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x60+8*(i-20)));
        }
    };
    float camFloat311(uint32_t bits) { return ::ga2::floatFromBits(bits); }
    void camPrint311(unsigned index,uint32_t value)
    {
        Common_AppendFormattedText_C00291(gptr<void>(camBuffer311[GA2_DISC]),
            gptr<const char>(camFormat311[GA2_DISC][index]),value,0,0,0,0,0,0,0,0,0,0,0,0,0);
    }
}

// orig zettai 0x1aac60, mugen-1 0x1b8e30, mugen-2 0x1ac700, eigou-1 0x1be898, eigou-2 0x1b99c8; cluster C02707
void CCameraViewCamera_vfn_2(float delta,gptr<void> self)
{
    CameraFrame311 frame(delta);
    const uint32_t s=self.addr, globals=kData_Float_2cd5c0;
    constexpr float halfPi=1.57079625f, duration=0.199999988f;
    auto root=[] { return load<uint32_t>(camRoot311[GA2_DISC]); };
    auto sf=[&](uint32_t off,float v) { store<float>(s+off,v); };
    auto lf=[&](uint32_t off) { return load<float>(s+off); };
    uint32_t bank=load<uint32_t>(camBank311[GA2_DISC]);
    if(!bank) {
        bank=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(camBank311[GA2_DISC],bank);
    }
    auto children=Common_ElementAddr50(gptr<void>(bank),0);
#if !GA2_FAMILY_IS(A)
    const int32_t index=Game_GetIndexIfWord71C(gptr<void>(root()),0x23);
    if(Common_DispatchKeyToObjects_C00361(children,index)) {
        if(!Game_TestWord700Mask(gptr<void>(root()),2)) {
            if(!load<uint32_t>(s+0x184)) {
                store<uint32_t>(s+0x184,1); store<uint32_t>(s+0x190,0xffffffffu);
            } else {
                store<uint32_t>(s+0x184,0); Game_SetupCameraAngles_C02709(self);
            }
        }
    }
    if(load<uint32_t>(s+0x184)) {
        Game_StepCameraMode_C02721(delta,self);
        if(load<uint32_t>(kData_Word_7eb7ac)==1) {
            store<float>(globals+0xc,10000.0f); store<uint32_t>(globals+0x10,0);
            store<uint32_t>(s+0x184,0);
            store<uint32_t>(kData_Word_7eb7b0,1);
            Game_StoreAndClearWords_C03198(gptr<void>(load<uint32_t>(root()+0x160)),1);
            return;
        }
    }
#endif
    const uint32_t p=load<uint32_t>(load<uint32_t>(root()+camChain311)+0x28);
    auto ptrsEqual=[] { return load<uint32_t>(camBuffer311[GA2_DISC]+0x80)==
                               load<uint32_t>(camBuffer311[GA2_DISC]+0x84); };
    if(ptrsEqual()) camPrint311(0,load<uint32_t>(p+camLogA311));
    const uint32_t logLink=load<uint32_t>(p+camLogPtr311);
    if(logLink && load<uint32_t>(logLink+camLogGuard311) && ptrsEqual())
        camPrint311(1,load<uint32_t>(logLink+0x168));
    if(ptrsEqual()) camPrint311(2,load<uint32_t>(p+camLogC311));
    if(ptrsEqual()) camPrint311(3,load<uint32_t>(p+camLogD311));
    (void)Libc_memset(frame.frame.ptr<void>(0),0,16);
    float x=0,y=0;
    if(load<uint32_t>(kData_Word_7eb7b4)) {
        sf(0x160,load<float>(globals)*Common_LookupTable1024(load<float>(globals+8)));
        sf(0x164,load<float>(globals+4)*Common_LookupTable1024(load<float>(globals+8)));
        if(load<float>(globals+8)>=halfPi) {
            store<uint32_t>(globals+8,0); store<uint32_t>(kData_Word_7eb7b4,0);
        }
        store<float>(globals+8,load<float>(globals+8)+::ga2::fdivS(delta,0.399999976f));
    } else if(load<uint32_t>(root()+camInput311)) {
        ::ga2::g_env.ctx->f[21]=camFloat311(0x3df5b5f9);
        ::ga2::g_env.ctx->f[20]=camFloat311(0x3ff5b5f9);
        auto product=[&](int32_t key) {
            const uint32_t a=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(children,key));
            const uint32_t b=Game_GetWord7A4ByIndex4To7(gptr<void>(root()),key);
            const uint32_t c=Game_GetWord7A4ByIndex4To7(gptr<void>(root()),key);
            return static_cast<int32_t>(a*b+((1u-c)<<7));
        };
        x=Common_RampAroundCentre(product(5),0x28,0x10,camFloat311(0x3df5b5f9),camFloat311(0x3ff5b5f9))*delta;
        y=-Common_RampAroundCentre(product(4),0x28,0x10,camFloat311(0x3df5b5f9),camFloat311(0x3ff5b5f9))*delta;
        store<float>(frame.frame.addr(),x); store<float>(frame.frame.addr()+4,y);
    }
    ::ga2::g_env.ctx->f[20]=0.0f;
    if(x==0) {
        float angle=load<float>(globals+0x18);
        if(angle<0) { sf(0x16c,0); store<float>(globals+0x18,halfPi); }
        else {
            x=lf(0x16c)*Libc_sinf(angle);
            store<float>(globals+0x18,angle-::ga2::fdivS(delta*halfPi,duration));
        }
    } else { sf(0x16c,x); store<float>(globals+0x18,halfPi); }
    if(y==0) {
        float angle=load<float>(globals+0x14);
        if(angle<0) { sf(0x168,0); store<float>(globals+0x14,halfPi); }
        else {
            y=lf(0x168)*Libc_sinf(angle);
            store<float>(globals+0x14,angle-::ga2::fdivS(delta*halfPi,duration));
        }
    } else { sf(0x168,y); store<float>(globals+0x14,halfPi); }
    float horizontal=lf(0x164)+x;
    sf(0x164,horizontal);
    if(__builtin_fabsf(horizontal)>=halfPi)
        sf(0x164,(horizontal<0?-1.0f:1.0f)*camFloat311(0x40490fda)*0.5f);
    sf(0x160,lf(0x160)+y);
    if(load<uint32_t>(root()+camInput311)) {
        auto ramp=[&](int32_t key) {
            uint32_t a=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(children,key));
            uint32_t b=Game_GetWord7B4ByIndex10To13(gptr<void>(root()),key);
            int32_t n=static_cast<int32_t>(a*b);
            return n<255 ? Common_RampAboveByte(n,0,0x10,camFloat311(0x416ff3b7),camFloat311(0x4333f6c9))
                         : camFloat311(0x43b3f6c9);
        };
        sf(0x170,lf(0x170)+(ramp(0x11)*lf(0x158))*delta);
        sf(0x170,lf(0x170)-(ramp(0x13)*lf(0x158))*delta);
    }
    float z=lf(0x170), lo=load<float>(p+camMin311), hi=load<float>(p+camMax311);
    if(z<=lo) z=lo;
    else if(hi<z) z=hi;
    sf(0x170,z);
    const uint32_t link=load<uint32_t>(p+camLink311);
    float factor;
#if GA2_FAMILY_IS(A)
    const bool direct=Game_RangeBaseOfWord168(gptr<void>(p))==10;
#else
#if GA2_DISC_IS(EIGOU_1)
    const bool direct=load<uint32_t>(p+0x16c)==20;
#else
    const bool direct=load<uint32_t>(p+0x16c)==10;
#endif
#endif
    if(direct) factor=load<float>(link+0x30);
    else {
        const uint32_t entry=load<uint32_t>(link)+0xa8;
        const int16_t adjust=load<int16_t>(entry);
        const uint32_t result=static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>)>(
            load<uint32_t>(entry+4),gptr<void>(link+adjust)));
        factor=load<float>(load<uint32_t>(result+0x20)+0x24);
    }
    sf(0x15c,factor*lf(0x170)+load<float>(globals+0xc));
    float angle=load<float>(globals+0x10);
    if(!load<uint32_t>(kData_Word_7eb7ac)) {
        if(angle<halfPi) {
            angle+=::ga2::fdivS(delta*halfPi,duration);
            if(halfPi<=angle) angle=halfPi;
            store<float>(globals+0x10,angle);
            store<float>(globals+0xc,1.0f-Common_LookupTable1024(angle)*200.0f);
        }
    } else if(angle>0) {
        angle-=::ga2::fdivS(delta*halfPi,duration);
        if(angle<=0) { angle=0; store<uint32_t>(kData_Word_7eb7b0,1); }
        store<float>(globals+0x10,angle);
        store<float>(globals+0xc,1.0f-Common_LookupTable1024(angle)*200.0f);
    }
#if GA2_FAMILY_IS(A)
    if(Game_GetWord448(gptr<void>(root()))==3) Common_ApplyViewObject_C00448(self);
#else
    if(load<uint32_t>(root()+camMode311)==3) Common_ApplyViewObject_C00448(self);
#endif
}
GA2_END_DISC_NS
