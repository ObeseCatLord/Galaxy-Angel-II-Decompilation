// Wave t287: menu dispatch and effect movement helpers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <cstdint>
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx287(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void save287(const ::ga2::GuestFrame &f, unsigned off, unsigned reg) { w114::save(f, off, reg); }
void saveFloat287(const ::ga2::GuestFrame &f, unsigned off, unsigned reg)
{
    store<float>(f.addr()+off, ::ga2::g_env.ctx->f[reg]);
}
#if GA2_FAMILY_IS(A)
constexpr uint32_t list287 = 0x340, flag287 = 0xa8, index287 = 0xa4, mask287 = 0xac;
#else
#if GA2_FAMILY_IS(C)
constexpr uint32_t list287 = 0x3c4;
#else
constexpr uint32_t list287 = 0x394;
#endif
constexpr uint32_t flag287 = 0x198, index287 = 0x194, mask287 = 0x19c;
#endif
}

// orig zettai 0x171568, mugen-1 0x17bed0, mugen-2 0x173008, eigou-1 0x17fd30, eigou-2 0x17c9f0; cluster C01938
// Create timed effects for the matching entries, stopping at the first type 2.
void Game_CreateTimedEffectsForList_C01938(gptr<void> self, gptr<void> source, float x, float y)
{
    ::ga2::GuestFrame f(0x60);
    for (unsigned i=0;i<5;++i) save287(f,8*i,w114::kS0+i);
    save287(f,0x28,w114::kRa);
    for (unsigned i=0;i<6;++i) store<float>(f.addr()+0x30+8*i,::ga2::g_env.ctx->f[20+i]);
    uint32_t p=load<uint32_t>(self.addr+list287);
    for (;;) {
        uint32_t entry=load<uint32_t>(p);
        uint32_t type=load<uint32_t>(entry);
        if(type==2) break;
        uint32_t code=load<uint32_t>(entry+4);
        if(code==9000 || code==9001)
            (void)Game_CreateTimedEffect_C02232(self,gptr<void>(entry),x+(code==9000?28.f:36.f),y+32.f,
                                                code==9000?160.f:480.f,480.f);
        p+=4;
    }
    (void)source;
}

// orig zettai 0x179c98, mugen-1 0x184990, mugen-2 0x17b738, eigou-1 0x1888b0, eigou-2 0x1854b0; cluster C02055
// Dispatch the indexed entry of the pointer array when it is in range and present.
void Game_EmitIndexedCollisionEffect_C02055(gptr<void> self, gptr<void> index)
{
    ::ga2::GuestFrame f(0x10); save287(f,0,w114::kRa);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t off=0x9b0;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t off=0xba0;
#else
    constexpr uint32_t off=0xaa0;
#endif
    uint32_t n=load<uint32_t>(index.addr)-400u;
    if(static_cast<int32_t>(n)<0) return;
    uint32_t begin=load<uint32_t>(self.addr+off+4);
    int32_t count=static_cast<int32_t>(load<uint32_t>(self.addr+off+8)-begin)>>2;
    if(n>=static_cast<uint32_t>(count)) return;
    uint32_t entry=load<uint32_t>(begin+4*n);
    if(entry) Game_EmitCollisionEffect_C02015(gptr<void>(entry),index);
}

// orig mugen-1 0x1a9498, eigou-1 0x1aea38, eigou-2 0x1aa020; cluster C02462
// Map the word to the effect tag before creating the model effect.
#if !GA2_FAMILY_IS(A)
gptr<void> Game_CreateMappedModelEffect_C02462(gptr<void> matrix, uint32_t word, gptr<void> parent, uint32_t tag,
                                               float min, float max)
{
    // The original restores the caller's stack before the tail call.
    {
        ::ga2::GuestFrame f(0x10);
        save287(f, 0, w114::kRa);
    }
    uint32_t mapped;
    switch(word) {
    case 1: mapped=0x1a; break; case 2: mapped=0x1b; break;
    case 3: mapped=0x1c; break; case 4: mapped=0x1d; break;
    case 5: mapped=0x3b; break; case 6: mapped=0x40; break;
    case 7: mapped=0x41; break; default: mapped=0x1e; break;
    }
    return Game_CreateRandomModelEffect_C02459(matrix,word,static_cast<int32_t>(mapped),parent,tag,min,max);
}
#endif

// orig zettai 0x188038, mugen-2 0x189ad8; cluster C06938
// Transform the source height, create the indexed task and emit its budget effect.
#if GA2_FAMILY_IS(A)
void Game_CreateTransformedBudgetEffect_C06938(gptr<void> source, gptr<void> owner)
{
    namespace vu=::ga2::vu0;
    ::ga2::GuestFrame f(0x30);
    save287(f,0x10,w114::kS0); save287(f,0x18,w114::kS0+1);
    save287(f,0x20,w114::kS0+2); save287(f,0x28,w114::kRa);
    uint32_t sp=f.addr(), matrix=owner.addr+0x710;
    store<uint32_t>(sp,0); store<uint32_t>(sp+4,0);
    store<uint32_t>(sp+8,load<uint32_t>(source.addr+0x20)); // The fourth lane retains the guest stack word.
    auto a=vu::lqc2(matrix), b=vu::lqc2(matrix+16), c=vu::lqc2(matrix+32), d=vu::lqc2(matrix+48);
    auto v=vu::lqc2(sp);
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d); vu::set(8,v);
    auto acc=vu::mula<vu::XYZW>(a,a,vu::bc<0>(v));
    acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(v));
    acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(v));
    auto result=vu::madd<vu::XYZW>(v,acc,d,vu::bc<3>(v)); vu::setAcc(acc); vu::set(9,result);
    vu::sqc2(sp,result);
    int32_t index=static_cast<int32_t>(load<uint32_t>(source.addr+4)-9000u);
    (void)Game_CreateModelTask_C02454(owner.addr,static_cast<uint32_t>(index));
    uint32_t row=load<uint32_t>(owner.addr+0x984+4u*static_cast<uint32_t>(index));
    (void)Game_CreateBudgetEffect_C06930(owner,source.addr,load<float>(row+0xc0),load<float>(row+0xc4),
         load<float>(row+0xc8),load<float>(sp),load<float>(sp+4),load<float>(sp+8));
}
#endif
namespace {
uint64_t menuWord287(uint32_t x) { return sx287(x); }
// Step through the enabled entries in the direction selected by the child dispatch.
void rotate287(gptr<void> self, int32_t direction)
{
    uint32_t s=self.addr;
    int32_t old=load<int32_t>(s+index287), current=old;
    uint32_t count=load<uint32_t>(s+0x50), mask=load<uint32_t>(s+mask287);
    do {
        if(current<0) current=direction>0?0:static_cast<int32_t>(count-1);
        else if(direction>0) current=static_cast<int32_t>((static_cast<uint32_t>(current)+1u)%count);
        else current=static_cast<int32_t>((static_cast<uint32_t>(current)+count-1u)%count);
        store<int32_t>(s+index287,current);
    } while(!(mask & (1u << (static_cast<uint32_t>(current)&31u))) && current!=old);
    if(current!=old) {
        (void)Common_C00842(0);
#if GA2_FAMILY_IS(A)
        Game_UpdateGroupReferences_C06775(self);
#else
        Game_UpdateGroupReferences_C01474(self);
#endif
        (void)Game_CallCallbackWithWordArg_C01502(menuWord287(s),2);
    }
}
}

// orig zettai 0x156ff8, mugen-1 0x15cef8, mugen-2 0x158a90, eigou-1 0x15ef58, eigou-2 0x15d928; cluster C01475
// Advance the menu and dispatch the selected action.
void CSnapMenu_vfn_2(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x20);
#else
    ::ga2::GuestFrame f(0x30);
#endif
    uint32_t s=self.addr;
#if GA2_FAMILY_IS(A)
    save287(f,0,w114::kS0); save287(f,8,w114::kS0+1);
    save287(f,0x10,w114::kS0+2); save287(f,0x18,w114::kRa);
#else
    save287(f,0,w114::kS0); save287(f,8,w114::kS0+1);
    save287(f,0x10,w114::kS0+2); save287(f,0x18,w114::kRa);
    saveFloat287(f,0x20,20);
#endif
    if(!Game_IsWord48NonZero(self)) return;
    int32_t count=load<int32_t>(s+0x50);
    if(!count) return;
#if !GA2_FAMILY_IS(A)
    for(int32_t i=0;i<count;++i) {
        uint32_t pos=s+0x144+4u*static_cast<uint32_t>(i);
        if(load<float>(s+0x11c+4u*static_cast<uint32_t>(i))>=1.f) {
            float v=load<float>(pos)+dt;
            store<float>(pos,v);
            if(v>1.5f) store<float>(pos,v-1.5f);
        } else store<uint32_t>(pos,0);
    }
#endif
    if(!Game_GetBit1OfWordA8(self)) return;
    uint32_t group=load<uint32_t>(s+0x4c);
    if(!group) return;
    auto callback=[&](uint32_t arg){ (void)Game_CallCallbackWithWordArg_C01502(menuWord287(s),arg); };
#if GA2_FAMILY_IS(A)
    auto index=[](int32_t k){ return k; };
#else
    auto index=[&](int32_t k){ return Game_GetIndexIfWord3D0(self,k); };
#endif
    if(!Game_GetFlagBit0(self)) {
        if(Game_GetFlagBit2(self) && Common_DispatchKeyToObjects_C00361(gptr<void>(group),index(9)))
            Game_StartPostEffect_C01485(self);
        return;
    }
    if(!Game_AnyLowFlagBelowIndex(self)) {
        if(!Common_AnyChildVfn08ByIndex_C00360(gptr<void>(group),index(9))) {
            callback(1);
            if(Game_GetFlagBit2(self)) (void)Game_StartCgAndClearFlag_C01486(sx287(s));
        }
    } else {
        if(!Common_AnyChildVfn08ByIndex_C00360(gptr<void>(group),index(9))) {
            if(load<int32_t>(s+index287)<0) callback(1);
            else { callback(0); (void)Common_C00842(4); }
            if(Game_GetFlagBit2(self)) { (void)Game_StartCgAndClearFlag_C01486(sx287(s)); return; }
        }
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(group),index(1))) rotate287(self,-1);
        else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(group),index(2))) rotate287(self,1);
        int32_t selected=load<int32_t>(s+index287);
        if(selected>=0 && Common_DispatchKeyToObjects_C00361(gptr<void>(group),5)) {
            callback(3); (void)Common_C00842(4);
        }
    }
    if(Common_DispatchKeyToObjects_C00361(gptr<void>(group),index(6))) {
        callback(1);
        if(Game_GetFlagBit2(self)) (void)Game_StartCgAndClearFlag_C01486(sx287(s));
    }
}

namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kMove287=0x2cd038;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kMove287=0x2e95c0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kMove287=0x2ceb58;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kMove287=0x2f7670;
#else
constexpr uint32_t kMove287=0x2ea670;
#endif
}

// orig zettai 0x177f48, mugen-1 0x182c10, mugen-2 0x1799e8, eigou-1 0x186b30, eigou-2 0x183730; cluster C02019
// Move towards the followed object and update the collision effect.
void Game_UpdateMovingEffect_C02019(gptr<void> self, float dt)
{
    namespace vu=::ga2::vu0;
    ::ga2::GuestFrame f(0x90);
    save287(f,0x50,w114::kS0); save287(f,0x58,w114::kS0+1);
    save287(f,0x60,w114::kS0+2); save287(f,0x68,w114::kS0+3);
    save287(f,0x70,w114::kS0+4);
    save287(f,0x78,w114::kRa);
    saveFloat287(f,0x80,20);
    saveFloat287(f,0x88,21);
    uint32_t s=self.addr, target=C02026(self).addr;
    auto constant=[](int off){ return load<float>(kMove287+off); };
    float elapsed=load<float>(s+0xfc)+dt;
    store<float>(s+0xfc,elapsed);
    if(constant(0)<=elapsed || !target) { Game_RerollOffsetsFromRow_C02024(self); return; }
#if GA2_FAMILY_IS(A)
    uint32_t place=target+0x180;
#else
    uint32_t place=target+0x190;
#endif
    uint32_t sp=f.addr();
    auto goal=[&](){
        auto a=vu::lqc2(place), b=vu::lqc2(s+0xe0);
        auto v=vu::add<vu::XYZ>(a,a,b); vu::sqc2(sp,v); return v;
    };
    auto desired=goal();
    auto length=[](vu::Vec v){
        auto q=vu::mul<vu::XYZ>(v,v,v);
        q=vu::add<vu::X>(q,q,vu::bc<1>(q));
        q=vu::add<vu::X>(q,q,vu::bc<2>(q));
        return vu::sqrt(vu::lane<0>(q));
    };
    auto pos=vu::lqc2(s+0xa0);
    auto delta=vu::sub<vu::XYZ>(desired,desired,pos);
    float distance=length(delta);
    float timer=load<float>(s+0xf8)+dt; store<float>(s+0xf8,timer);
    if(constant(0x20)<=timer || distance<constant(0x1c)) {
        store<uint32_t>(s+0xf8,0);
        C02022(self); desired=goal(); // The branch delay slot supplies the moving effect in a0.
    }
#if GA2_FAMILY_IS(A)
    float speed=Game_GetFloatByRange168(gptr<void>(target))*constant(0x24);
#else
    float speed=Game_GetFloatByState16C(gptr<void>(target))*constant(0x24);
#endif
    if(constant(0x28)>=speed) speed=constant(0x28);
    pos=vu::lqc2(s+0xa0);
    delta=vu::sub<vu::XYZ>(desired,desired,pos);
    vu::sqc2(sp+0x20,delta);
    uint32_t random=Axl_NextRandomFromGlobalState();
    float unit=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(random)),std::bit_cast<float>(uint32_t(0x4effffff)));
    unit=::ga2::fdivS(unit*0.5f+1.f,speed);
    auto scale=vu::qmtc2(_mm_cvtsi32_si128(static_cast<int32_t>(std::bit_cast<uint32_t>(unit))));
    delta=vu::mul<vu::XYZ>(delta,delta,vu::bc<0>(scale));
    vu::sqc2(sp+0x10,delta);
    auto reverse=vu::sub<vu::XYZ>(pos,pos,desired);
    vu::sqc2(sp+0x30,reverse);
    distance=length(reverse);
    float factor=::ga2::fdivS(speed*speed,distance*distance*distance);
    scale=vu::qmtc2(_mm_cvtsi32_si128(static_cast<int32_t>(std::bit_cast<uint32_t>(factor))));
    reverse=vu::mul<vu::XYZ>(reverse,reverse,vu::bc<0>(scale));
    desired=vu::lqc2(sp+0x10);
    desired=vu::add<vu::XYZW>(desired,desired,reverse); vu::sqc2(sp+0x10,desired);
    float norm=length(desired);
    scale=vu::qmtc2(_mm_cvtsi32_si128(static_cast<int32_t>(std::bit_cast<uint32_t>(::ga2::fdivS(1.f,norm)))));
    desired=vu::mul<vu::XYZ>(desired,desired,vu::bc<0>(scale)); vu::sqc2(sp+0x10,desired);
    Game_SteerAndAdvance_C02037(self,gptr<float>(sp+0x10),dt,constant(0x14),constant(0x10),
                                constant(8),constant(-0x30),constant(-0x30),constant(0x18));
    auto turn=vu::sub<vu::XYZ>(vu::lqc2(place),vu::lqc2(place),vu::lqc2(s+0xa0));
    vu::sqc2(sp+0x40,turn);
    Game_TurnBasisTowards_C02038(self,gptr<float>(sp+0x40),dt,constant(0x18));
    Game_UpdateCollisionEffect_C02023(self,dt);
}
GA2_END_DISC_NS
