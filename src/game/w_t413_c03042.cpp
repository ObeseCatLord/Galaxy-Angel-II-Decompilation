// Advance the claw effect along its curve, resolve its impact, and select a new target.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t44.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace claw413 {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// Returns true when the target has been lost and the listing takes its exit.
uint32_t invalidTargetC03042(gptr<void> self,float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t ownerBusy=0x398, valid=0x3ec;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t ownerBusy=0x378, valid=0x3bc;
#else
    constexpr uint32_t ownerBusy=0x338, valid=0x364;
#endif
    const uint32_t s=self.addr;
    const float time=load<float>(s+0xac)+dt;
    const uint32_t owner=load<uint32_t>(s+0x48), target=load<uint32_t>(s+0x4c);
    store<uint32_t>(owner+ownerBusy,0); store<float>(s+0xac,time);
    if(target && load<uint32_t>(target+valid)) return 0;
    const uint32_t child=load<uint32_t>(s+0xb8);
    if(child) { Common_QueueTreeOfWord30_C00090(gptr<void>(child)); store<uint32_t>(s+0xb8,0); }
    Game_QueueTreeAt58AndClear_C03054(self);
    store<uint32_t>(s+0xa0,4); store<uint32_t>(s+0xac,0);
    ::ga2::store128(s+0xc0,::ga2::load128(s+0x90));
    return 1;
}
// Evaluate the first curve point and its forward direction in the original guest frame.
// scratch is the base of C03042's 0x2a0/0x2c0 guest frame.
float curveC03042(gptr<void> self,uint32_t scratch)
{
    namespace vu=::ga2::vu0;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t savedPointers=0x200, targetPosition=0x180;
#else
    constexpr uint32_t savedPointers=0x220, targetPosition=0x190;
#endif
    const uint32_t s=self.addr, target=load<uint32_t>(s+0x4c);
    store<uint32_t>(scratch+savedPointers,s+0xe0);
    ::ga2::store128(scratch,::ga2::load128(s+0xe0));
    store<uint32_t>(scratch+savedPointers+4,s+0xf0);
    ::ga2::store128(scratch+0x10,::ga2::load128(s+0xf0));
    store<uint32_t>(scratch+savedPointers+8,s+0xd0);
    auto position=vu::lqc2(target+targetPosition), offset=vu::lqc2(s+0xd0);
    auto control=vu::add<vu::XYZW>(position,position,offset);
    vu::set(4,control); vu::set(5,offset); vu::sqc2(scratch+0x20,control);
    ::ga2::store128(scratch+0x30,::ga2::load128(target+targetPosition));
    const float duration=load<float>(s+0xa8), elapsed=load<float>(s+0xac);
    float t=1.f-::ga2::fdivS(duration-elapsed,duration);
    if(1.f<t) t=1.f;
    Game_CubicBezierPoint_C03053(self,gptr<void>(scratch),gptr<void>(scratch+0x10),
        gptr<void>(scratch+0x20),gptr<void>(scratch+0x30),gptr<void>(scratch+0x40),t);
    const float next=t+::ga2::floatFromBits(0x3dcccccc);
    uint32_t forward=scratch+0x30;
    if(next<1.f) {
        Game_CubicBezierPoint_C03053(self,gptr<void>(scratch),gptr<void>(scratch+0x10),
            gptr<void>(scratch+0x20),gptr<void>(scratch+0x30),gptr<void>(scratch+0x50),next);
        forward=scratch+0x50;
    }
    auto a=vu::lqc2(forward), b=vu::lqc2(scratch+0x40);
    a=vu::sub<vu::XYZW>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(scratch+0x50,a);
    auto squared=t35vu::squaredLength(vu::reg(5),a), normal=vu::reg(6);
    normal=t35vu::normalise(a,squared,normal);
    vu::set(4,a); vu::set(5,squared); vu::set(6,normal); vu::sqc2(scratch+0x50,normal);
    return next;
}

// Sample two points near the target and normalize their difference for the impact direction.
void arrivalDirectionC03042(gptr<void> self,uint32_t scratch)
{
    namespace vu=::ga2::vu0;
    store<uint32_t>(self.addr+0xac,0);
    Game_CubicBezierPoint_C03053(self,gptr<void>(scratch),gptr<void>(scratch+0x10),
        gptr<void>(scratch+0x20),gptr<void>(scratch+0x30),gptr<void>(scratch+0xb0),
        ::ga2::floatFromBits(0x3f733333));
    Game_CubicBezierPoint_C03053(self,gptr<void>(scratch),gptr<void>(scratch+0x10),
        gptr<void>(scratch+0x20),gptr<void>(scratch+0x30),gptr<void>(scratch+0xc0),
        ::ga2::floatFromBits(0x3f7d70a3));
    auto later=vu::lqc2(scratch+0xc0), earlier=vu::lqc2(scratch+0xb0);
    later=vu::sub<vu::XYZ>(later,later,earlier);
    vu::set(4,later); vu::set(5,earlier); vu::sqc2(scratch+0xd0,later);
    auto squared=t35vu::squaredLength(vu::reg(5),later), normal=vu::reg(6);
    normal=t35vu::normalise(later,squared,normal);
    vu::set(4,later); vu::set(5,squared); vu::set(6,normal); vu::sqc2(scratch+0xd0,normal);
}

// Resolve the hit at the current target and apply the selected claw impulse.
// Returns whether the stored damage exceeds the target's remaining health.
uint32_t impactC03042(gptr<void> self,uint32_t sp)
{
    const uint32_t s=self.addr;
    const bool right=load<uint32_t>(s+0xb0)!=0;
    const int32_t amount=load<int32_t>(s+0xb4);
    const uint32_t target=load<uint32_t>(s+0x4c);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t health=0x208, position=0x190, list=0x764, kind=0x14;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t health=0x204, position=0x190, list=0x684, kind=0x0a;
#else
    constexpr uint32_t health=0x1d0, position=0x180, list=0x624, kind=0;
#endif
    const bool overkill=load<int32_t>(target+health)<amount;
    if(!(0.f<static_cast<float>(amount))) return overkill;
#if GA2_FAMILY_IS(A)
    const uint32_t probe=sp+(right?0x170u:0xe0u), out=sp+(right?0x1d0u:0x140u);
    const uint32_t transfer=sp+(right?0x1e0u:0x150u);
    store<uint32_t>(probe+0x30,2);
    for(uint32_t off : {0x20u,0x24u,0x28u,0x2cu,0x34u,0x38u,0x3cu}) store<uint32_t>(probe+off,0);
    const bool bone=load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t200)+0x54c)==0;
#else
    const uint32_t probe=sp+(right?0x180u:0xe0u), out=sp+(right?0x1f0u:0x150u);
    const uint32_t transfer=sp+(right?0x200u:0x160u);
    store<uint32_t>(probe+0x2c,0); store<uint32_t>(probe+0x30,2); store<uint32_t>(probe+0x38,1);
    for(uint32_t off : {0x20u,0x24u,0x28u,0x34u,0x3cu,0x40u}) store<uint32_t>(probe+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(probe+0x44,0);
#endif
    const bool bone=load<uint32_t>(target+0x16c)==kind;
#endif
    if(bone) {
        (void)Game_TransformByEntryMatrix_C02352(gptr<void>(load<uint32_t>(target+list)),gptr<void>(out),0);
        const float x=load<float>(out), y=load<float>(out+4), z=load<float>(out+8);
        store<float>(probe+0x10,x); store<float>(probe+0x14,y);
        store<float>(probe,x-100.f); store<float>(probe+4,y-100.f); store<float>(probe+8,z-100.f);
        store<float>(probe+0x18,z); store<float>(probe+0x1c,1.f); store<float>(probe+0x0c,1.f);
    } else {
        for(unsigned axis=0;axis<3;++axis)
            store<float>(probe+4*axis,load<float>(target+position+4*axis)-100.f);
        store<float>(probe+0x0c,1.f);
        for(unsigned axis=0;axis<3;++axis)
            store<uint32_t>(probe+0x10+4*axis,load<uint32_t>(target+position+4*axis));
        store<float>(probe+0x1c,1.f);
    }
    store<int32_t>(probe+0x20,amount); store<uint32_t>(probe+0x28,0);
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
    store<uint32_t>(probe+0x24,load<uint32_t>(load<uint32_t>(s+0x48)+0x168));
    uint32_t hit;
#if GA2_FAMILY_IS(A)
    if(load<uint32_t>(game+0x54c)) hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(probe));
    else hit=Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(probe));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game),gptr<void>(probe));
    hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
#endif
    if(hit) {
#if GA2_FAMILY_IS(A)
        (void)Common_CreateModelObjectByIndex_C06978(0x37,gptr<void>(s+0x60),load<uint32_t>(s+0x4c),0.f);
        const bool transferHit=load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t200)+0x54c)!=0;
#else
        (void)Game_NewIndexedCloneSprite_C02403(0x32,gptr<const void>(s+0x60),load<uint32_t>(s+0x4c),1,0,0.f,0.f,0.f);
        const bool transferHit=load<uint32_t>(hit+0x16c)!=kind;
#endif
        if(transferHit) {
#if GA2_DISC_IS(EIGOU_1)
            for(uint32_t off=0;off<0x14;off+=4) store<uint32_t>(transfer+off,0);
#endif
            store<uint32_t>(transfer,load<uint32_t>(hit+0x168));
            for(unsigned i=0;i<3;++i) store<uint32_t>(transfer+4+4*i,load<uint32_t>(probe+0x20+4*i));
            store<uint32_t>(transfer+0x10,0);
#if GA2_FAMILY_IS(A)
            Game_StepUnitEntry_C06808(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)),gptr<int32_t>(transfer));
#else
            Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)),gptr<void>(transfer));
#endif
        }
    }
    const float scale=overkill?0.125f:1.f;
    const float rotation=load<float>(right?kData_Param_CLAW_RIGHT_STRAIGHT_ROTATEPOW:kData_Param_CLAW_LEFT_HOOK_ROTATEPOW);
    const float blow=load<float>(right?kData_Param_CLAW_RIGHT_STRAIGHT_BLOWPOW:kData_Param_CLAW_LEFT_HOOK_BLOWPOW);
    const float pi=::ga2::floatFromBits(0x40490fda);
    const float r1=Game_C03052(), r2=Game_C03052(), r3=Game_C03052();
    const float half=(rotation*0.5f)*pi;
    const float x=(half-(r1*pi)*rotation)*scale;
    const float y=(half-(r2*pi)*rotation)*scale;
    const float z=(half-(r3*pi)*rotation)*scale;
    const float r4=Game_C03052();
    const float force=(r4*blow+blow)*scale;
    Game_SetScaledOffsetByDistance_C01936(x,y,z,force,gptr<void>(load<uint32_t>(s+0x4c)),gptr<const void>(sp+0xd0));
    return overkill;
}

uint32_t candidateC03042(int32_t index)
{
    const gptr<void> game(load<uint32_t>(kData_Ptr_Game_t200));
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
    return Game_GetTableWord174(game,index);
#else
    return Game_GetTableWord178(game,index);
#endif
}

uint32_t eligibleC03042(uint32_t owner,int32_t index)
{
#if GA2_FAMILY_IS(A)
    return Game_CheckRange168Transition(gptr<void>(owner),index)!=0;
#else
    return Game_IsSlotFlagA(gptr<void>(owner),index)!=0;
#endif
}

// Find the nearest eligible unit after a lethal hit and prepare another curve.
uint32_t retargetC03042(gptr<void> self,uint32_t sp,uint32_t overkill)
{
    namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t active=0x3ec, health=0x208, position=0x190, count=100, saved=0x220;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t active=0x3bc, health=0x204, position=0x190, count=80, saved=0x220;
#else
    constexpr uint32_t active=0x364, health=0x1d0, position=0x180, count=80, saved=0x200;
#endif
    const uint32_t s=self.addr;
    uint32_t chosen=0;
    if(overkill) {
        float closest=load<float>(kData_Param_SPATTACK_RANGE_MAX);
        int32_t closestIndex=0;
        for(int32_t i=0;i<static_cast<int32_t>(count);++i) {
            if(!candidateC03042(i)) continue;
            if(!load<uint32_t>(candidateC03042(i)+active)) continue;
            if(load<int32_t>(candidateC03042(i)+health)<=0) continue;
            if(!eligibleC03042(load<uint32_t>(s+0x48),i)) continue;
            if(candidateC03042(i)==load<uint32_t>(s+0x4c)) continue;
            auto a=vu::lqc2(s+0x90), b=vu::lqc2(candidateC03042(i)+position);
            b=vu::sub<vu::XYZ>(b,a,b); b=t35vu::squaredLength(b,b);
            vu::set(4,a); vu::set(5,b);
            const float distance=vu::sqrt(vu::lane<vu::x>(b)); vu::setQ(distance);
            if(distance<closest) { closest=distance; closestIndex=i; }
        }
        if(closest<load<float>(kData_Param_SPATTACK_RANGE_MAX)-1.f &&
           eligibleC03042(load<uint32_t>(s+0x48),closestIndex))
            chosen=candidateC03042(closestIndex);
    }
    if(chosen) {
        store<uint32_t>(s+0xac,0); store<uint32_t>(s+0xa0,2); store<uint32_t>(s+0x4c,chosen);
#if GA2_FAMILY_IS(A)
        (void)Game_GetFloatByRange168(gptr<void>(chosen));
#else
        (void)Game_GetFloatByState16C(gptr<void>(chosen));
#endif
        const uint32_t first=load<uint32_t>(sp+saved);
        ::ga2::store128(first,::ga2::load128(s+0x90));
        auto point=vu::lqc2(chosen+position), current=vu::lqc2(s+0x90);
        current=vu::sub<vu::XYZ>(current,point,current);
        current=t35vu::squaredLength(current,current);
        vu::set(4,point); vu::set(5,current);
        const float distance=vu::sqrt(vu::lane<vu::x>(current)); vu::setQ(distance);
        const uint32_t second=load<uint32_t>(sp+saved+4);
        auto direction=vu::lqc2(sp+0xd0), multiplier=t35vu::mfc1Qmtc2(25,distance*0.5f);
        direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(multiplier));
        vu::set(4,direction); vu::set(5,multiplier); vu::sqc2(second,direction);
        auto start=vu::lqc2(first), offset=vu::lqc2(second);
        start=vu::add<vu::XYZW>(start,start,offset);
        vu::set(4,start); vu::set(5,offset); vu::sqc2(second,start);
        const uint32_t third=load<uint32_t>(sp+saved+8);
        auto from=vu::lqc2(second), initial=vu::lqc2(first);
        from=vu::sub<vu::XYZW>(from,from,initial);
        vu::set(4,from); vu::set(5,initial); vu::sqc2(third,from);
        const float range=load<float>(kData_Param_SPATTACK_RANGE_MAX);
        const float strength=static_cast<float>(load<int32_t>(s+0xb4));
        store<int32_t>(s+0xb4,::ga2::cvtWS(strength*::ga2::floatFromBits(0x3f4ccccc)));
        const float duration=::ga2::fdivS(::ga2::fdivS(distance,1000.f)*range,5000.f);
        store<float>(s+0xa8,duration);
    } else {
        store<uint32_t>(s+0xac,0);
        const float old=load<float>(s+0xa4);
        store<uint32_t>(s+0xa0,3);
        store<float>(s+0xa4,overkill ? old*0.5f : ::ga2::fdivS(old,50.f));
    }
    const uint32_t child=load<uint32_t>(s+0xb8);
    if(child) { Common_QueueTreeOfWord30_C00090(gptr<void>(child)); store<uint32_t>(s+0xb8,0); }
    if(!chosen) {
        Game_QueueTreeAt58AndClear_C03054(self);
        vu::sqc2(load<uint32_t>(sp+saved+8),vu::reg(0));
    }
    return chosen;
}

// Align the moving model to the sampled curve, then apply its signed roll.
// Returns one when the arrival-processing portion of the listing is reached.
uint32_t orientC03042(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr;
    t35vu::makeIdentity(scratch+0x70);
    ::ga2::store128(scratch+0x60,::ga2::load128(s+0x80));
    (void)Common_BuildAlignRotation_C00067(gptr<float>(scratch+0x70),gptr<float>(scratch+0x60),
        gptr<float>(scratch+0x50),::ga2::floatFromBits(0x3f490fda));
    t35vu::multiplyRows(scratch+0x70,s+0x60,s+0x60,4);
    float roll=dt*::ga2::floatFromBits(0x41c90fda);
    if(!load<uint32_t>(s+0xb0)) roll=-roll;
    sceVu0RotMatrixZ(gptr<float>(scratch+0x70),gptr<float>(scratch+0x70),roll);
    t35vu::multiplyRows(s+0x60,scratch+0x70,s+0x60,4);
    ::ga2::store128(s+0x90,::ga2::load128(scratch+0x40));
    const float elapsed=load<float>(s+0xac);
    return ::ga2::floatFromBits(0x3d4ccccc)<elapsed && load<float>(s+0xa8)<=elapsed;
}

}

// orig zettai 0x1c6b00, mugen-1 0x1cb1a0, mugen-2 0x1c85a0, eigou-1 0x1d2800, eigou-2 0x1cbd38; cluster C03042
// UNVERIFIED: impact and retargeting paths require integrated original comparisons.
void C03042(::ga2::gptr<void> self,float dt)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t saved=0x210, floats=0x260;
    ::ga2::GuestFrame frame(0x2a0);
#else
    constexpr uint32_t saved=0x230, floats=0x280;
    ::ga2::GuestFrame frame(0x2c0);
#endif
    const uint32_t sp=frame.addr();
    for (unsigned i=0;i<8;++i) w114::save(frame,saved+8*i,16+i);
    w114::save(frame,saved+0x40,30); w114::save(frame,saved+0x48,31);
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<7;++i) ::ga2::store<float>(sp+floats+8*i,ctx->f[20+i]);
    // The busy flag can overlap a save slot. Reload the frame on every exit.
    struct Restore {
        uint32_t start;
        ~Restore()
        {
            auto *ctx=::ga2::g_env.ctx;
            for(unsigned i=0;i<8;++i)
                ::ga2::abi::setScalarReg(ctx->r[16+i],::ga2::load<uint64_t>(start+8*i));
            ::ga2::abi::setScalarReg(ctx->r[30],::ga2::load<uint64_t>(start+0x40));
            ::ga2::abi::setScalarReg(ctx->r[31],::ga2::load<uint64_t>(start+0x48));
            for(unsigned i=0;i<7;++i) ctx->f[20+i]=::ga2::load<float>(start+0x50+8*i);
        }
    } restore{sp+saved};
    ctx->f[22]=dt;
    if(claw413::invalidTargetC03042(self,dt)) return;
    (void)claw413::curveC03042(self,sp);
    if(!claw413::orientC03042(self,dt,sp)) return;
    claw413::arrivalDirectionC03042(self,sp);
    const uint32_t overkill=claw413::impactC03042(self,sp);
    (void)claw413::retargetC03042(self,sp,overkill);
}
GA2_END_DISC_NS
