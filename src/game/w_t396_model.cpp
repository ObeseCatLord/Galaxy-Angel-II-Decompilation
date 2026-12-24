// Enemy model update, rigid transforms and attachment state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;

// The model stores the inverse of its rigid transform alongside the motion
// object. Preserve the vector and integer registers touched by the inline VU
// operation, as well as the four output rows.
void inverse396(uint32_t destination,uint32_t source)
{
    const __m128i a=::ga2::load128(source), b=::ga2::load128(source+0x10), c=::ga2::load128(source+0x20);
    vu::Vec result=vu::lqc2(source+0x30);
    const vu::Vec translation=vu::move<vu::XYZW>(vu::reg(5),result);
    result=vu::sub<vu::XYZ>(result,result,result);
    const vu::Vec zero=vu::move<vu::XYZW>(vu::reg(9),result);
    const __m128i d=vu::qmfc2(result);
    const __m128i ab0=_mm_unpacklo_epi32(a,b), ab1=_mm_unpackhi_epi32(a,b);
    const __m128i cd0=_mm_unpacklo_epi32(c,d), cd1=_mm_unpackhi_epi32(c,d);
    const __m128i x=_mm_unpacklo_epi64(ab0,cd0), y=_mm_unpackhi_epi64(ab0,cd0), z=_mm_unpacklo_epi64(ab1,cd1);
    ::ga2::setGpr128(8,x); ::ga2::setGpr128(9,y); ::ga2::setGpr128(10,z); ::ga2::setGpr128(11,d);
    ::ga2::setGpr128(12,ab0); ::ga2::setGpr128(13,ab1); ::ga2::setGpr128(14,cd0); ::ga2::setGpr128(15,cd1);
    const vu::Vec vx=vu::qmtc2(x),vy=vu::qmtc2(y),vz=vu::qmtc2(z);
    vu::Vec acc=vu::mula<vu::XYZ>(vu::acc(),vx,vu::bc<vu::x>(translation));
    acc=vu::madda<vu::XYZ>(acc,vy,vu::bc<vu::y>(translation));
    result=vu::madd<vu::XYZ>(result,acc,vz,vu::bc<vu::z>(translation));
    result=vu::sub<vu::XYZ>(result,zero,result);
    vu::set(4,result); vu::set(5,translation); vu::set(6,vx); vu::set(7,vy); vu::set(8,vz); vu::set(9,zero); vu::setAcc(acc);
    ::ga2::store128(destination,x); ::ga2::store128(destination+0x10,y); ::ga2::store128(destination+0x20,z);
    vu::sqc2(destination+0x30,result);
}

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t resultSlot396=0x2cd36c;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t resultSlot396=0x2e98a4, gameSlot396=0x2e8fbc;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t resultSlot396=0x2cee8c;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t resultSlot396=0x2f7954, gameSlot396=0x2f7070;
#else
constexpr uint32_t resultSlot396=0x2ea954, gameSlot396=0x2ea06c;
#endif

#if !GA2_FAMILY_IS(A)
void ownerDeath396(uint32_t self)
{
    const uint32_t owner=load<uint32_t>(self+0x58);
    constexpr uint32_t health=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
    constexpr uint32_t alive=GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc;
    if(load<int32_t>(owner+health)>0 || load<uint32_t>(self+0x64)==0xffffffffu || !load<uint32_t>(self+0x68)) return;
    C01941(gptr<void>(owner),5);
    const int32_t index=load<int32_t>(self+0x64);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t target=Game_GetTableWord174(gptr<void>(load<uint32_t>(gameSlot396)),index);
#else
    const uint32_t target=Game_GetTableWord178(gptr<void>(load<uint32_t>(gameSlot396)),index);
#endif
    if(target && load<uint32_t>(target+alive) && load<int32_t>(target+health)>0)
        C01941(gptr<void>(target),11);
    store<uint32_t>(self+0x68,0);
}
#endif

void finishEffects396(uint32_t self,float dt,uint32_t frame)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t timer=0xbc, count=0x6c, first=0x70, links=0xa0, busy=0x68;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t timer=0xd8, count=0x70, first=0x74, links=0xb4, busy=0x6c;
#else
    constexpr uint32_t timer=0xc0, count=0x70, first=0x74, links=0xa4, busy=0x6c;
#endif
    const uint32_t begin=load<uint32_t>(self+8), end=load<uint32_t>(self+0xc);
    if(load<uint32_t>(self+0x5c)) {
        float left=load<float>(self+timer)-dt;
        store<float>(self+timer,left);
        if(left<0.0f) { left=0.0f; store<float>(self+timer,left); }
        if(left==0.0f) {
            const uint32_t primary=load<uint32_t>(begin);
            if(load<uint32_t>(primary+0x94)==1 && !load<uint32_t>(self+busy)) {
                store<uint32_t>(primary+0x98,1); store<uint32_t>(primary+0x94,2); store<uint32_t>(self+0x5c,0);
            } else {
                for(uint32_t entry=end-4;;entry-=4) {
                    const uint32_t child=load<uint32_t>(entry);
                    if(load<uint32_t>(child+0x94)==1) {
                        store<uint32_t>(child+0x98,1); store<uint32_t>(child+0x94,2); store<uint32_t>(self+0x5c,0);
                        break;
                    }
                    if(entry==begin) break;
                }
            }
        }
    }
    for(int32_t i=0;i<load<int32_t>(self+count);++i) {
        const uint32_t attachment=load<uint32_t>(self+first+4u*static_cast<uint32_t>(i));
#if !GA2_FAMILY_IS(A)
        if(!attachment) continue;
#endif
        const uint32_t child=load<uint32_t>(self+links+4u*static_cast<uint32_t>(i));
        const uint32_t state=load<uint32_t>(child+0x94);
        store<uint32_t>(frame,state);
#if GA2_FAMILY_IS(A)
        if(state!=0 && state!=1 && attachment) {
            (void)Game_SetTwoWordsOne_C01910(gptr<void>(attachment));
            store<uint32_t>(self+first+4u*static_cast<uint32_t>(i),0);
        }
#else
        if(state!=0 && state!=1) Game_ClearWord_C01911(gptr<void>(attachment));
        else (void)Game_SetWord268To1(gptr<void>(attachment));
#endif
    }
}
}

// orig zettai 0x18eeb8, mugen-1 0x19c448, mugen-2 0x190958, eigou-1 0x1a1818, eigou-2 0x19cfd0; cluster C02334
// Advance the enemy model, its attached models, and effect states.
void CEnemyUnitModel_vfn_4(gptr<void> object,float dt)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<5;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x38,31);
    store<float>(frame.addr()+0x40,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0x48,::ga2::g_env.ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x40); ::ga2::g_env.ctx->f[21]=load<float>(sp+0x48); } } restore{frame.addr()};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t self=object.addr;
    store<uint32_t>(resultSlot396,Game_GetSlotResult(gptr<void>(load<uint32_t>(self+0x58))));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t owner=load<uint32_t>(self+0x58);
    if(owner && load<int32_t>(owner+0x208)>0 && load<int32_t>(owner+0x20c)>0) {
        const float amount=static_cast<float>(load<int32_t>(owner+0x20c))*dt;
        ::ga2::g_env.ctx->f[21]=amount;
        const int32_t increment=::ga2::cvtWS(amount);
        const uint32_t model=load<uint32_t>(self+0x14);
        const int32_t next=static_cast<int32_t>(load<uint32_t>(model+0x8c)+static_cast<uint32_t>(increment));
        const int32_t limit=static_cast<int32_t>(Game_GetWord90ViaLink14(object));
        store<int32_t>(model+0x8c,limit<next?static_cast<int32_t>(Game_GetWord90ViaLink14(object)):next);
        const float fraction=load<float>(owner+0x210)+amount-static_cast<float>(increment);
        store<float>(owner+0x210,fraction<0.0f?0.0f:fraction);
    }
#endif
    uint32_t model=load<uint32_t>(self+0x14);
    C02326(dt,gptr<void>(model));
    model=load<uint32_t>(self+0x14);
    CLODModel_vfn_4(gptr<void>(model+4),dt);
    model=load<uint32_t>(self+0x14);
    inverse396(model+0x40,load<uint32_t>(model+8)+0x90);
#if !GA2_FAMILY_IS(A)
    ownerDeath396(self);
#endif
    const uint32_t begin=load<uint32_t>(self+8);
    uint32_t cursor=begin==load<uint32_t>(self+0xc)?begin:begin+4;
    bool rotated=false;
    if(cursor!=load<uint32_t>(self+0xc)) ::ga2::g_env.ctx->f[21]=0.0f;
    while(cursor!=load<uint32_t>(self+0xc)) {
        uint32_t child=load<uint32_t>(cursor);
        const uint32_t source=load<uint32_t>(child+0x80);
        uint32_t motion=load<uint32_t>(child+8);
        for(uint32_t i=0;i<3;++i) store<uint32_t>(motion+0x70+4*i,load<uint32_t>(source+0x60+4*i));
        C02326(dt,gptr<void>(child));
        child=load<uint32_t>(cursor); motion=load<uint32_t>(child+8);
        const uint32_t matrix=motion+0x90;
        t35vu::makeIdentity(matrix);
        float angle=load<float>(motion+0x84);
        if(angle!=0.0f) { rotated=true; sceVu0RotMatrixY(gptr<float>(matrix),gptr<float>(matrix),angle); }
        child=load<uint32_t>(cursor); motion=load<uint32_t>(child+8);
        angle=load<float>(motion+0x80);
        if(angle!=0.0f) { rotated=true; sceVu0RotMatrixX(gptr<float>(motion+0x90),gptr<float>(motion+0x90),angle); }
        child=load<uint32_t>(cursor); motion=load<uint32_t>(child+8);
        angle=load<float>(motion+0x88);
        if(angle!=0.0f) { rotated=true; sceVu0RotMatrixZ(gptr<float>(motion+0x90),gptr<float>(motion+0x90),angle); }
        child=load<uint32_t>(cursor); motion=load<uint32_t>(child+8);
        if(rotated) {
            t35vu::multiplyRows(motion+0x90,source+0x30,motion+0x90,4);
            child=load<uint32_t>(cursor); motion=load<uint32_t>(child+8);
            model=load<uint32_t>(self+0x14);
            t35vu::multiplyRows(motion+0x90,load<uint32_t>(model+8)+0x90,motion+0x90,4);
        } else {
            model=load<uint32_t>(self+0x14);
            t35vu::multiplyRows(source+0x30,load<uint32_t>(model+8)+0x90,motion+0x90,4);
        }
        child=load<uint32_t>(cursor);
        CLODModel_vfn_4(gptr<void>(child+4),dt);
        child=load<uint32_t>(cursor);
        inverse396(child+0x40,load<uint32_t>(child+8)+0x90);
        child=load<uint32_t>(cursor); cursor+=4;
#if GA2_FAMILY_IS(A)
        C06944(gptr<void>(child));
#else
        C02327(gptr<void>(child));
#endif
    }
    finishEffects396(self,dt,frame.addr());
}
GA2_END_DISC_NS
