#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "game/w_t199_object.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace salvo410 {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t busyOffset=0x398,animatorOffset=0x764;
constexpr uint32_t targetActive=0x3ec,targetHealth=0x208,targetKind=0x14;
#else
constexpr uint32_t busyOffset=0x378,animatorOffset=0x684;
constexpr uint32_t targetActive=0x3bc,targetHealth=0x204,targetKind=0x0a;
#endif
uint64_t signedWord(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
gptr<void> pointer(uint32_t address) { return gptr<void>(address); }
void liveRegister(unsigned index,uint32_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index],signedWord(value)); }
uint32_t animator(uint32_t owner) { return load<uint32_t>(owner+animatorOffset); }
uint32_t method(uint32_t object,uint32_t slot) { return load<uint32_t>(object)+slot; }
gptr<void> adjusted(uint32_t object,uint32_t entry) {
    return pointer(object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry))));
}
void setAnimation(uint32_t owner,uint64_t value) {
    const uint32_t object=animator(owner),entry=method(object,0x28);
    ::ga2::call<void(gptr<void>,uint64_t,gptr<void>)>(load<uint32_t>(entry+4),adjusted(object,entry),value,pointer(object));
}
uint64_t animationReady(uint32_t owner) {
    const uint32_t object=animator(owner),entry=method(object,0x38);
    return ::ga2::call<uint64_t(gptr<void>,gptr<void>)>(load<uint32_t>(entry+4),adjusted(object,entry),pointer(object));
}
uint32_t decrement(uint32_t address) {
    const uint32_t value=load<uint32_t>(address)-1u;
    store<uint32_t>(address,value);
    return value;
}
void retire(gptr<void> self) {
    const uint32_t owner=load<uint32_t>(self.addr+0x64);
    if(static_cast<int32_t>(decrement(kData_SpawnCounter_t199-8))<=0)
        store<uint32_t>(owner+busyOffset,0);
    if(!load<uint32_t>(kData_SpawnCounter_t199+8)) setAnimation(load<uint32_t>(self.addr+0x64),6);
    Common_QueueTreeOfWord30_C00090(self);
}
// Returns true when the entry gate or retirement path has completed the update.
bool processRetirement(gptr<void> self,float dt) {
    const uint32_t data=self.addr+0x60,owner=load<uint32_t>(data+4);
    if(!load<uint32_t>(owner+0x160)) return true;
    if(!load<uint32_t>(owner+busyOffset)) { retire(self); return true; }
    if(load<uint32_t>(data+0xcc)!=1) return false;
    const uint32_t invalid=load<uint32_t>(kData_SpawnWord_t199);
    liveRegister(19,kData_SpawnWord_t199); liveRegister(20,1);
    if(load<uint32_t>(data+0xe0)!=invalid) {
        liveRegister(17,kData_Ptr_HandleTable_t104);
        const auto table=t104::handleTable();
        Common_QueueTreeOfHandle_C00102(signedWord(table.addr),load<uint32_t>(data+0xe0));
        store<uint32_t>(data+0xe0,load<uint32_t>(kData_SpawnWord_t199));
    }
    const float timer=load<float>(data+0xd0)+dt;
    store<float>(data+0xd0,timer);
    if(2.f<timer) retire(self);
    return true;
}
// Wait for the shared pre-launch effect and the owner's animation to finish.
bool prepareSharedEffect(uint32_t data) {
    const uint32_t shared=kData_SpawnWord_t199+8;
    liveRegister(18,0x510000); liveRegister(19,0x510000); liveRegister(17,shared);
    const uint32_t invalid=load<uint32_t>(kData_SpawnWord_t199);
    if(load<uint32_t>(shared)==invalid) {
        const uint32_t sound=kData_SpawnCounter_t199+0x10;
        liveRegister(16,sound);
        if(!load<uint32_t>(sound)) {
            const uint32_t owner=load<uint32_t>(data+4);
            store<uint32_t>(sound,Game_AcquireSoundEntry_C01874(0x1b,signedWord(owner+0x190)));
        }
        if(animationReady(load<uint32_t>(data+4))!=0) return false;
        const uint32_t info=load<uint32_t>(data+0x10);
        const uint32_t visual=Game_NewIndexedCloneSprite_C02404(0x56,signedWord(load<uint32_t>(info+8)),1,0,0.f,0.f,0.f).addr;
        store<uint32_t>(shared,load<uint32_t>(visual+0x30));
        const uint32_t owner=load<uint32_t>(data+4);
        (void)Game_CreateVoiceObject_C01866(pointer(0x71),signedWord(owner+0x190),pointer(visual));
        const uint32_t soundHandle=load<uint32_t>(sound);
        if(soundHandle) { (void)Common_ReleaseBankSlot_C01875(signedWord(soundHandle)); store<uint32_t>(sound,0); }
        C01941(pointer(load<uint32_t>(data+4)),0x33);
        setAnimation(load<uint32_t>(data+4),5);
    }
    liveRegister(17,kData_Ptr_HandleTable_t104);
    const auto table=t104::handleTable();
    return HandleTable_GetValue(table,load<uint32_t>(shared))==0;
}
// Build a new projectile and its associated shot object when its handle is empty.
void launchProjectile(uint32_t data,uint32_t sp) {
    auto *ctx=::ga2::g_env.ctx;
    const float denominator=::ga2::floatFromBits(0x4effffff);
    const auto unsignedFloat=[](uint32_t value) {
        if(static_cast<int32_t>(value)>=0) return static_cast<float>(static_cast<int32_t>(value));
        return static_cast<float>(static_cast<int32_t>((value>>1)|(value&1u)))*2.f;
    };
    liveRegister(20,data+0x50);
    const float random=::ga2::fdivS(unsignedFloat(Rng_NextGlobal()),denominator);
    liveRegister(18,data+0x20);
    ctx->f[21]=denominator;
    const uint32_t info=load<uint32_t>(data+0x10);
    store<uint32_t>(data+0xc8,0);
    const float factor=random*::ga2::floatFromBits(0x3ecccccc)+::ga2::floatFromBits(0x3f199999);
    store<float>(data+0xc4,load<float>(info+0x24)*factor);
    ctx->f[20]=0.f;
    const uint32_t owner=load<uint32_t>(data+4),object=animator(owner),entry=method(object,0x78);
    const uint32_t matrix=static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>,gptr<void>)>(
        load<uint32_t>(entry+4),adjusted(object,entry),pointer(object)));
    liveRegister(19,matrix);
    (void)Game_RandomRotateMatrix_C02239(::ga2::floatFromBits(0x4016cbe2),0.f,pointer(data+0x20),pointer(matrix));
    liveRegister(16,sp+0x10); liveRegister(17,sp+0x50);
    for(uint32_t i=0;i<0x40;i+=0x10) ::ga2::store128(sp+0x10+i,::ga2::load128(data+0x20+i));
    ::ga2::vu0::sqc2(sp+0x40,::ga2::vu0::reg(0));
    ::ga2::vu0::sqc2(sp+0x80,::ga2::vu0::reg(0));
    const int32_t randomAngle=static_cast<int32_t>(Rng_NextGlobal());
    const float angle=::ga2::fdivS(static_cast<float>(randomAngle)*::ga2::floatFromBits(0x3fc90fd9),denominator);
    Axl_AxisAngleToQuat(gptr<float>(sp),gptr<float>(data+0x40),angle);
    Axl_QuatToMatrix(gptr<float>(sp+0x50),gptr<float>(sp));
    store<float>(sp+0x5c,0.f); store<float>(sp+0x6c,0.f); store<float>(sp+0x7c,0.f);
    t35vu::multiplyRows(sp+0x10,sp+0x50,data+0x20,4);
    liveRegister(19,matrix+0x30); liveRegister(16,data+0x50); liveRegister(17,data+0x60);
    ::ga2::store128(data+0x50,::ga2::load128(matrix+0x30));
    for(uint32_t i=0;i<0x40;i+=0x10) ::ga2::store128(data+0x60+i,::ga2::load128(data+0x20+i));
    const float scale=::ga2::fdivS(unsignedFloat(Rng_NextGlobal()),denominator);
    const uint32_t visual=Game_NewIndexedCloneSprite_C02404(0x44,signedWord(data+0x60),2,0,0.f,scale,0.f).addr;
    store<uint32_t>(data+0xe0,load<uint32_t>(visual+0x30));
    const uint32_t started=kData_SpawnCounter_t199+4;
    liveRegister(18,started);
    if(!load<uint32_t>(started)) {
        C01941(pointer(load<uint32_t>(data+4)),0x34);
        Game_UpdateVoiceReference_C01873(pointer(0x72),signedWord(data+0x50));
        store<uint32_t>(started,1);
    }
    store<float>(sp+0x90,10.f); store<uint32_t>(sp+0x94,0xf7);
    store<uint32_t>(sp+0x98,0xb1); store<uint32_t>(sp+0x9c,0xf6);
    store<uint32_t>(sp+0xa0,1); store<uint32_t>(sp+0xa4,1);
    store<uint32_t>(sp+0xa8,0x40); store<uint32_t>(sp+0xac,0x40);
    store<float>(sp+0xb0,::ga2::floatFromBits(0x3d4ccccc)); store<uint32_t>(sp+0xb4,1);
    store<uint32_t>(sp+0xb8,3); store<float>(sp+0xbc,3000.f);
    store<float>(sp+0xc0,50.f); store<uint32_t>(sp+0xc4,1);
    const uint32_t shot=C00059(0x270).addr;
    liveRegister(16,shot);
    Game_ConstructShotObject_C01900(pointer(shot),gptr<const void>(sp+0x90),signedWord(data+0x60),0);
    store<uint32_t>(data+0xdc,shot);
    Game_ResetMatrixBuffers(pointer(shot));
}
// Invalid or expired targets end this projectile without advancing its visual frame.
bool expireInvalidTarget(uint32_t data) {
    const uint32_t target=load<uint32_t>(data+8);
    if((load<uint32_t>(data+0xc)==0 && 16.f<load<float>(data+0x18)) || !target ||
       !load<uint32_t>(target+targetActive) || load<int32_t>(target+targetHealth)<=0) {
        (void)Game_NewScaledModelEffect_C02438(gptr<float>(data+0x50),0x57,1,0.5f,1.5f);
        (void)decrement(kData_SpawnCounter_t199);
        (void)decrement(kData_SpawnCounter_t199-4);
        store<uint32_t>(data+0xcc,1);
        return true;
    }
    return false;
}
// Apply the oscillating displacement before advancing the shot object's matrix.
void updateVisual(uint32_t data,uint32_t sp,float dt) {
    namespace vu=::ga2::vu0;
    const float wave=Axl_Sin(load<float>(data+0x18)*load<float>(data+0xa0));
    const float distance=wave*load<float>(data+0xa4);
    auto direction=vu::lqc2(data+0x20),factor=t35vu::mfc1Qmtc2(25,distance);
    direction=vu::mul<vu::XYZ>(direction,direction,vu::bc<vu::x>(factor));
    vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0x380,direction);
    auto position=vu::lqc2(data+0x90),offset=vu::lqc2(sp+0x380);
    position=vu::add<vu::XYZ>(position,position,offset);
    vu::set(4,position); vu::set(5,offset); vu::sqc2(data+0x90,position);
    Game_SetMatrixWithParent(pointer(load<uint32_t>(data+0xdc)),pointer(data+0x60),0.f);
    store<float>(data+0x18,load<float>(data+0x18)+dt);
}
// Steer toward the selected point and move the projectile along its local direction.
void advanceHoming(uint32_t data,uint32_t sp,float dt) {
    namespace vu=::ga2::vu0;
    const uint32_t targetPoint=sp+0x170,position=data+0x50,direction=data+0x40;
    liveRegister(16,direction);
    ::ga2::store128(sp+0x250,::ga2::load128(position));
    auto target=vu::lqc2(targetPoint),current=vu::lqc2(position);
    auto difference=vu::sub<vu::XYZ>(target,target,current);
    vu::set(4,difference); vu::set(5,current); vu::sqc2(sp+0x260,difference);
    const float directionLength=t213vu::length(direction);
    const float targetLength=t213vu::length(sp+0x260);
    float angle=0.f;
    if(0.f<directionLength && 0.f<targetLength) {
        auto a=vu::lqc2(direction),b=vu::lqc2(sp+0x260);
        a=vu::mul<vu::XYZ>(a,a,b);
        a=vu::add<vu::X>(a,a,vu::bc<vu::y>(a));
        a=vu::add<vu::X>(a,a,vu::bc<vu::z>(a));
        vu::set(4,a); vu::set(5,b);
        const float dot=::ga2::fdivS(vu::lane<vu::x>(a),directionLength*targetLength);
        const float clamped=!(dot<1.f)?1.f:dot< -1.f?-1.f:dot;
        angle=Libc_acosf_C05483(clamped);
    }
    const float rate=load<float>(data+0xc8)+dt*::ga2::floatFromBits(0x3f32b8c1);
    store<float>(data+0xc8,rate);
    const float step=rate*dt<angle?rate*dt:angle;
#if GA2_DISC_IS(EIGOU_1)
    liveRegister(22,data+0x20);
#else
    liveRegister(19,data+0x20);
#endif
    Game_TurnMatrixByStep_C03070(gptr<float>(data+0x20),gptr<float>(data+0x20),
                                gptr<float>(position),gptr<float>(targetPoint),step);
    ::ga2::store128(sp+0x270,::ga2::load128(direction));
    auto movement=vu::lqc2(sp+0x270),factor=t35vu::mfc1Qmtc2(25,load<float>(data+0xc4)*dt);
    movement=vu::mul<vu::XYZW>(movement,movement,vu::bc<vu::x>(factor));
    vu::set(4,movement); vu::set(5,factor); vu::sqc2(sp+0x270,movement);
    current=vu::lqc2(position); movement=vu::lqc2(sp+0x270);
    current=vu::add<vu::XYZ>(current,current,movement);
    vu::set(4,current); vu::set(5,movement); vu::sqc2(position,current);
    const uint32_t owner=load<uint32_t>(data+4);
    target=vu::lqc2(targetPoint); current=vu::lqc2(owner+0x190);
    difference=vu::sub<vu::XYZ>(vu::reg(5),target,current);
    auto squared=t35vu::squaredLength(difference,difference);
    vu::set(4,target); vu::set(5,squared); vu::setQ(vu::sqrt(vu::lane<vu::x>(squared)));
    const float scaleDistance=vu::q()*::ga2::floatFromBits(0x3e4ccccc);
    target=vu::lqc2(targetPoint); current=vu::lqc2(position);
    difference=vu::sub<vu::XYZ>(vu::reg(5),target,current);
    squared=t35vu::squaredLength(difference,difference);
    vu::set(4,target); vu::set(5,squared); vu::setQ(vu::sqrt(vu::lane<vu::x>(squared)));
    const float remaining=vu::q();
    if(remaining<scaleDistance && 0.f<scaleDistance && 0.f<remaining) {
        const float ratio=::ga2::fdivS(remaining,scaleDistance);
        store<float>(data+0xa4,ratio*100.f);
        store<float>(data+0xd4,(load<float>(data+0xd8)-1.f)*(1.f-ratio)+1.f);
    }
}
// Probe the segment from the previous position to the current position.
uint32_t probeMotion(uint32_t data,uint32_t sp) {
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[20]=0.f;
    ::ga2::store128(sp+0x280,::ga2::load128(sp+0x250));
    ::ga2::store128(sp+0x290,::ga2::load128(data+0x50));
    store<uint32_t>(sp+0x2a0,0);
    store<uint32_t>(sp+0x2a4,load<uint32_t>(load<uint32_t>(data+4)+0x168));
    store<uint32_t>(sp+0x2a8,0); store<float>(sp+0x2ac,0.f);
    store<uint32_t>(sp+0x2b0,0); store<uint32_t>(sp+0x2b4,1);
    store<uint32_t>(sp+0x2b8,1); store<uint32_t>(sp+0x2bc,0);
    store<uint32_t>(sp+0x2c0,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x2c4,0);
#endif
    Game_ProbeThenIntersect_C01693(pointer(load<uint32_t>(kData_GamePtr_t199)),pointer(sp+0x280));
    return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[2]));
}
void retireOnUnexpectedHit(uint32_t data) {
    (void)decrement(kData_SpawnCounter_t199);
    (void)decrement(kData_SpawnCounter_t199-4);
    (void)Game_NewScaledModelEffect_C02438(gptr<float>(data+0x50),0x57,1,0.5f,1.5f);
    store<float>(data+0x1c,0.f);
    store<uint32_t>(data+0xcc,1);
}
// Once the salvo's active count reaches zero, age the timer and probe the target area.
void updateDelayedImpact(uint32_t data,uint32_t sp,float dt) {
    if(load<int32_t>(kData_SpawnCounter_t199)>0) return;
    store<float>(data+0x1c,load<float>(data+0x1c)-dt);
    const uint32_t animationFlag=kData_SpawnCounter_t199+8;
    if(!load<uint32_t>(animationFlag)) {
        setAnimation(load<uint32_t>(data+4),6);
        store<uint32_t>(animationFlag,1);
    }
    if(!(load<float>(data+0x1c)<0.f)) return;
    const uint32_t remaining=kData_SpawnCounter_t199-4;
    if(load<int32_t>(remaining)>=9) {
        const float value=load<float>(data+0xd8);
        const float scale=value<1.f?1.f:value;
        (void)Game_NewScaledModelEffect_C02438(gptr<float>(data+0x50),0x57,1,scale,scale);
    }
    (void)decrement(remaining);
    const uint32_t soundFlag=kData_SpawnCounter_t199+0xc;
    if(!load<uint32_t>(soundFlag)) {
        Game_UpdateVoiceReference_C01873(pointer(0x74),signedWord(load<uint32_t>(data+8)+0x190));
        store<uint32_t>(soundFlag,1);
    }
    const uint32_t target=load<uint32_t>(data+8);
    ::ga2::store128(sp+0xd0,::ga2::load128(target+0x190));
    if(load<uint32_t>(target+0x16c)==targetKind)
        (void)Game_TransformByEntryMatrix_C02352(pointer(animator(target)),pointer(sp+0xd0),0);
    for(uint32_t axis=0;axis<3;++axis) {
        const float coordinate=load<float>(sp+0xd0+4*axis);
        store<float>(sp+0xe0+4*axis,coordinate-100.f);
        store<float>(sp+0xf0+4*axis,coordinate);
    }
    store<float>(sp+0xec,1.f); store<float>(sp+0xfc,1.f);
    const uint32_t info=load<uint32_t>(data+0x10);
    store<int32_t>(sp+0x100,load<int32_t>(info+0x20)/100);
    store<uint32_t>(sp+0x104,load<uint32_t>(load<uint32_t>(data+4)+0x168));
    store<uint32_t>(sp+0x108,0); store<uint32_t>(sp+0x10c,0);
    store<uint32_t>(sp+0x110,2); store<uint32_t>(sp+0x114,1); store<uint32_t>(sp+0x118,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x11c,1); store<uint32_t>(sp+0x120,0); store<uint32_t>(sp+0x124,0);
#else
    store<uint32_t>(sp+0x11c,0); store<uint32_t>(sp+0x120,0);
#endif
    const uint32_t game=load<uint32_t>(kData_GamePtr_t199);
    Game_ProbeThenIntersect_C01693(pointer(game),pointer(sp+0xe0));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(hit && load<uint32_t>(hit+0x16c)!=targetKind) {
#if GA2_DISC_IS(EIGOU_1)
        for(uint32_t i=0;i<5;++i) store<uint32_t>(sp+0x150+4*i,0);
#endif
        store<uint32_t>(sp+0x150,load<uint32_t>(hit+0x168));
        store<uint32_t>(sp+0x154,load<uint32_t>(sp+0x100));
        store<uint32_t>(sp+0x158,load<uint32_t>(sp+0x104));
        store<uint32_t>(sp+0x15c,load<uint32_t>(sp+0x108));
#if !GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp+0x160,0);
#endif
        Game_TransferSlotAmount_C01654(pointer(load<uint32_t>(kData_GamePtr_t199)),pointer(sp+0x150));
    }
    store<uint32_t>(data+0xcc,1);
}
// Resolve a point of a multi-part target, retaining the selected part index.
void selectTargetPoint(uint32_t data,uint32_t sp) {
    const uint32_t target=load<uint32_t>(data+8);
    liveRegister(18,sp+0x170);
    ::ga2::store128(sp+0x170,::ga2::load128(target+0x190));
    if(load<uint32_t>(target+0x16c)!=targetKind) return;
    const uint32_t list=animator(target);
    liveRegister(17,list);
    int32_t count=Game_CountWordsBetweenOffsets_C02351(pointer(list));
    int32_t index=load<int32_t>(data+0xc0);
    if(index>=count) {
#if GA2_DISC_IS(EIGOU_1)
        if(count<2) index=0;
        else {
            const int32_t random=static_cast<int32_t>(Common_RandomNext31());
            index=static_cast<int32_t>(w199::remainder(random,count-1,0x1d6fec,0x1d6fe8));
        }
#else
        const int32_t random=static_cast<int32_t>(Common_RandomNext31());
        count=Game_CountWordsBetweenOffsets_C02351(pointer(list));
        constexpr uint32_t trapPc=GA2_DISC_IS(MUGEN_1)?0x1cf920u:0x1d04b8u;
        index=static_cast<int32_t>(w199::remainder(random,static_cast<int32_t>(static_cast<uint32_t>(count)-1u),trapPc,trapPc-4));
#endif
        index=static_cast<int32_t>(Game_TransformByEntryMatrix_C02352(pointer(list),pointer(sp+0x170),index));
        store<int32_t>(data+0xc0,index);
    }
    (void)Game_TransformByEntryMatrix_C02352(pointer(list),pointer(sp+0x170),index);
}
uint32_t animationMatrix(uint32_t unit) {
    const uint32_t object=animator(unit),entry=method(object,0x78);
    return static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>,gptr<void>)>(
        load<uint32_t>(entry+4),adjusted(object,entry),pointer(object)));
}
void scaleFrame(uint32_t source,uint32_t matrix,uint32_t destination,float scale) {
    t35vu::makeIdentity(matrix);
    store<float>(matrix,scale); store<float>(matrix+0x14,scale); store<float>(matrix+0x28,scale);
    t35vu::multiplyRows(matrix,source,destination,4);
}
// Update the matrix for a projectile already attached to a moving unit.
void updateAttachedFrame(uint32_t data,uint32_t sp) {
    const uint32_t attached=load<uint32_t>(data+0xc);
    const uint32_t matrix=animationMatrix(attached);
    t35vu::multiplyRows(data+0xb0,matrix,data+0x50,1);
    for(uint32_t i=0;i<0x40;i+=0x10) {
        const __m128i row=::ga2::load128(data+0x20+i);
        ::ga2::store128(data+0x60+i,row); ::ga2::store128(sp+0x190+i,row);
    }
    ::ga2::vu0::sqc2(sp+0x1c0,::ga2::vu0::reg(0));
    ::ga2::vu0::sqc2(sp+0x200,::ga2::vu0::reg(0));
    Axl_AxisAngleToQuat(gptr<float>(sp+0x180),gptr<float>(data+0x20),::ga2::floatFromBits(0x3fc90fd9));
    Axl_QuatToMatrix(gptr<float>(sp+0x1d0),gptr<float>(sp+0x180));
    store<float>(sp+0x1dc,0.f); store<float>(sp+0x1ec,0.f); store<float>(sp+0x1fc,0.f);
    t35vu::multiplyRows(sp+0x190,sp+0x1d0,data+0x60,4);
    ::ga2::store128(data+0x90,::ga2::load128(data+0x50));
    scaleFrame(data+0x60,sp+0x210,data+0x60,load<float>(data+0xd8));
}
void updateFreeFrame(uint32_t data,uint32_t sp) {
    liveRegister(16,data+0x60);
    // The first quadword stays in t0. Axl_Sin reads the upper lanes after the scalar move.
    const auto first=::ga2::load128(data+0x20);
    ::ga2::setGpr128(8,first);
    ::ga2::store128(data+0x60,first);
    for(uint32_t i=0x10;i<0x40;i+=0x10) ::ga2::store128(data+0x60+i,::ga2::load128(data+0x20+i));
    scaleFrame(data+0x60,sp+0x340,data+0x60,load<float>(data+0xd4));
}
// Invert a rigid transform using its transposed rotation and translated origin.
void inverseRigid(uint32_t source,uint32_t destination) {
    namespace vu=::ga2::vu0;
    const __m128i row0=::ga2::load128(source),row1=::ga2::load128(source+0x10),row2=::ga2::load128(source+0x20);
    auto v4=vu::lqc2(source+0x30),v5=vu::move<vu::XYZW>(vu::reg(5),v4);
    v4=vu::sub<vu::XYZ>(v4,v4,v4);
    const auto v9=vu::move<vu::XYZW>(vu::reg(9),v4);
    const __m128i row3=vu::qmfc2(v4);
    const __m128i low01=_mm_unpacklo_epi32(row0,row1),high01=_mm_unpackhi_epi32(row0,row1);
    const __m128i low23=_mm_unpacklo_epi32(row2,row3),high23=_mm_unpackhi_epi32(row2,row3);
    const __m128i col0=_mm_unpacklo_epi64(low01,low23),col1=_mm_unpackhi_epi64(low01,low23),col2=_mm_unpacklo_epi64(high01,high23);
    const auto v6=vu::qmtc2(col0),v7=vu::qmtc2(col1),v8=vu::qmtc2(col2);
    auto acc=vu::mula<vu::XYZ>(vu::acc(),v6,vu::bc<vu::x>(v5));
    acc=vu::madda<vu::XYZ>(acc,v7,vu::bc<vu::y>(v5));
    v4=vu::madd<vu::XYZ>(v4,acc,v8,vu::bc<vu::z>(v5));
    v4=vu::sub<vu::XYZ>(v4,v9,v4);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::set(7,v7); vu::set(8,v8); vu::set(9,v9); vu::setAcc(acc);
    ::ga2::store128(destination,col0); ::ga2::store128(destination+0x10,col1);
    ::ga2::store128(destination+0x20,col2); vu::sqc2(destination+0x30,v4);
}
void attachHit(uint32_t data,uint32_t sp,uint32_t hit) {
    namespace vu=::ga2::vu0;
    auto current=vu::lqc2(sp+0x290),previous=vu::lqc2(sp+0x280);
    auto direction=vu::sub<vu::XYZ>(current,current,previous);
    vu::set(4,direction); vu::set(5,previous); vu::sqc2(sp+0x2f0,direction);
    t213vu::normalize(sp+0x2f0);
    t213vu::scale(sp+0x2f0,load<float>(sp+0x2e0),sp+0x2f0);
    previous=vu::lqc2(sp+0x280); direction=vu::lqc2(sp+0x2f0);
    current=vu::add<vu::XYZ>(previous,previous,direction);
    vu::set(4,current); vu::set(5,direction); vu::sqc2(data+0x50,current);
    store<uint32_t>(data+0xc,hit); (void)decrement(kData_SpawnCounter_t199);
    (void)Game_NewSlotSprite_C02970(6,0,load<float>(data+0x50),load<float>(data+0x54),load<float>(data+0x58));
    Game_UpdateVoiceReference_C01873(pointer(0x88),signedWord(data+0x50));
    const uint32_t random=Rng_NextGlobal();
    const float converted=static_cast<int32_t>(random)>=0?static_cast<float>(static_cast<int32_t>(random)):
        static_cast<float>(static_cast<int32_t>((random>>1)|(random&1u)))*2.f;
    store<float>(data+0x1c,::ga2::fdivS(converted,::ga2::floatFromBits(0x4effffff))*0.5f+1.f);
    inverseRigid(animationMatrix(load<uint32_t>(data+0xc)),sp+0x300);
    t35vu::multiplyRows(data+0x50,sp+0x300,data+0xb0,1);
}
struct SavedSalvoRegisters {
    uint32_t frame;
    ~SavedSalvoRegisters() {
        auto *ctx=::ga2::g_env.ctx;
        for(unsigned i=0;i<8;++i) ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(frame+0x390+8*i));
        ::ga2::abi::setScalarReg(ctx->r[30],load<uint64_t>(frame+0x3d0));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(frame+0x3d8));
        for(unsigned i=0;i<3;++i) ctx->f[20+i]=load<float>(frame+0x3e0+8*i);
    }
};
} // namespace salvo410

// orig mugen-1 0x1ceff8, eigou-1 0x1d66a8, eigou-2 0x1cfb90; cluster C03071
// Update one projectile, its shared launch effect, target, and collision state.
void C03071(::ga2::gptr<void> self,float dt)
{
    using namespace salvo410;
    ::ga2::GuestFrame frame(0x400);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x390+8*i,16+i);
    w114::save(frame,0x3d0,30); w114::save(frame,0x3d8,31);
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<3;++i) store<float>(frame.addr()+0x3e0+8*i,ctx->f[20+i]);
    SavedSalvoRegisters saved{frame.addr()};
    const uint32_t data=self.addr+0x60,sp=frame.addr();
    ::ga2::abi::setScalarReg(ctx->r[18],::ga2::abi::toRaw(self));
    ::ga2::abi::setScalarReg(ctx->r[21],signedWord(data));
    ctx->f[22]=dt;
    if(processRetirement(self,dt)) return;
    if(!prepareSharedEffect(data)) return;
    liveRegister(20,data+0x50);
    if(load<uint32_t>(data+0xe0)==load<uint32_t>(kData_SpawnWord_t199)) launchProjectile(data,sp);
    if(expireInvalidTarget(data)) return;
    liveRegister(30,GA2_DISC_IS(EIGOU_1)?0x300000u:0x2f0000u);
    updateDelayedImpact(data,sp,dt);
    selectTargetPoint(data,sp);
    liveRegister(23,sp+0x250);
    if(load<uint32_t>(data+0xc)) {
        updateAttachedFrame(data,sp);
        store<float>(data+0x18,load<float>(data+0x18)+dt);
        return;
    } else {
        advanceHoming(data,sp,dt);
        const uint32_t hit=probeMotion(data,sp);
        if(hit) {
            if(hit!=load<uint32_t>(data+8)) retireOnUnexpectedHit(data);
            else if(Game_ProbeIfState_C02218(signedWord(hit),pointer(sp+0x280)) || load<uint32_t>(hit+0x16c)!=targetKind)
                attachHit(data,sp,hit);
        }
        updateFreeFrame(data,sp);
    }
    updateVisual(data,sp,dt);
}
GA2_END_DISC_NS
#endif
