#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_FAMILY_IS(A)
constexpr uint32_t selectedOffset=0x544,busyOffset=0x338,targetOffset=0x2fc,healthOffset=0x1d0;
constexpr uint32_t blendFlagOffset=0x5f8,positionOffset=0x180,axisOffset=0x190,factorOffset=0xad8;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t selectedOffset=0x5fc,busyOffset=0x398,targetOffset=0x360,healthOffset=0x208;
constexpr uint32_t blendFlagOffset=0xb90,positionOffset=0x190,axisOffset=0x1a0,factorOffset=0xda8;
#else
constexpr uint32_t selectedOffset=0x554,busyOffset=0x378,targetOffset=0x340,healthOffset=0x204;
constexpr uint32_t blendFlagOffset=0xa84,positionOffset=0x190,axisOffset=0x1a0,factorOffset=0xca8;
#endif
uint64_t signed424(uint32_t p) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p))); }
uint32_t game424() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
float wrapped424(float angle,uint32_t temp)
{
    const float tau=::ga2::floatFromBits(0x40c90fda), pi=::ga2::floatFromBits(0x40490fda);
    float result=Libc_modff(::ga2::fdivS(angle,tau),gptr<float>(temp))*tau;
    if(pi<result) result-=tau; else if(result<=-pi) result+=tau;
    return result;
}
void add424(uint32_t destination,uint32_t left,uint32_t right)
{
    auto a=vu::lqc2(left), b=vu::lqc2(right);
    a=vu::add<vu::XYZW>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(destination,a);
}
void scale424(uint32_t destination,uint32_t source,float factor)
{
    auto v=vu::lqc2(source), scale=t35vu::mfc1Qmtc2(25,factor);
    v=vu::mul<vu::XYZW>(v,v,vu::bc<0>(scale)); vu::set(4,v); vu::set(5,scale); vu::sqc2(destination,v);
}
}
// orig zettai 0x1ac2f8, mugen-1 0x1bb9f0, mugen-2 0x1add98, eigou-1 0x1c1458, eigou-2 0x1bc588; cluster C02744
// Update the hyper-weapon camera and its look-at matrix.
// UNVERIFIED: scene transition and blending paths await integrated tests.
void CHyperWeaponCamera_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x150);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x100+8*i,16+i);
    w114::save(frame,0x140,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx; store<float>(sp+0x148,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{sp+0x148};
    ctx->f[20]=dt;
    uint32_t global=game424();
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
    const uint32_t unit=Game_GetTableWord174(gptr<void>(global),load<int32_t>(global+selectedOffset));
#else
    const uint32_t unit=Game_GetTableWord178(gptr<void>(global),load<int32_t>(global+selectedOffset));
#endif
#if !GA2_FAMILY_IS(A)
    Game_CopyFloatPair_C01998(gptr<void>(unit));
#endif
    if(load<uint32_t>(s+0x170)) {
        Game_UpdateSlotObjectsAndQueueTrees_C01669(signed424(game424()),0);
        const uint32_t alternate=load<uint32_t>(s+0x174);
#if GA2_FAMILY_IS(A)
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(unit),alternate?0x1c:0x1b);
        global=game424();
        if(static_cast<int32_t>(Game_GetSceneMapAttribute_C01721(signed424(global),load<int32_t>(unit+0x168)))>=4)
            (void)C02965(gptr<void>(load<uint32_t>(game424()+0x7c4)),0,signed424(unit),static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(7))));
        C06842(gptr<void>(unit),load<uint32_t>(s+0x174));
        store<uint32_t>(s+0x170,0);
#else
        C01941(gptr<void>(unit),alternate?0x1c:0x1b);
        C01921(gptr<void>(unit),load<uint32_t>(s+0x174));
        store<uint32_t>(s+0x170,0);
        global=game424();
        if(static_cast<int32_t>(Game_GetSceneMapAttribute_C01721(signed424(global),load<int32_t>(unit+0x168)))>=4) {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t queueOffset=0xe68;
#else
            constexpr uint32_t queueOffset=0xc7c;
#endif
            (void)C02965(gptr<void>(load<uint32_t>(game424()+queueOffset)),0,load<uint32_t>(s+0x174)?0x35:0x32,signed424(unit));
        }
#endif
    }
    if(!load<uint32_t>(unit+busyOffset)) {
        if(!load<uint32_t>(s+0x178)) { Game_SnapshotBlendStart_C02746(self); store<uint32_t>(s+0x178,1); }
        global=game424();
        if(load<uint32_t>(global+blendFlagOffset)) {
            const float elapsed=load<float>(s+0x1b8)+dt; store<float>(s+0x1b8,elapsed);
            if(1.f<=elapsed) { store<float>(s+0x1b8,1.f); Game_UpdateSlotObjectsAndQueueTrees_C01669(signed424(global),1); }
        }
        const uint32_t target=load<uint32_t>(unit+targetOffset);
        if(load<int32_t>(target+healthOffset)<=0) Game_BlendCgPositions_C02748(self);
        else Game_BlendCgStepToward_C02747(self);
    }
    t35vu::makeIdentity(sp); t35vu::makeIdentity(sp+0x40); t35vu::makeIdentity(sp+0x80);
    ctx->f[20]=::ga2::floatFromBits(0x40c90fda);
    Axl_QuatIdentity(gptr<float>(sp+0xc0));
    Game_CopyQuadFromObjectVfn_C02177(gptr<void>(unit),gptr<void>(sp+0xd0));
    const float angle1=wrapped424(load<float>(s+0x150),sp+0xe0);
    Axl_AxisAngleToQuat(gptr<float>(sp+0xc0),gptr<float>(sp+0xd0),angle1);
    Axl_QuatToMatrix(gptr<float>(sp+0x40),gptr<float>(sp+0xc0));
    Game_CopyQuadFromChildVfn78_C02176(gptr<void>(unit),gptr<void>(sp+0xd0));
    const float angle2=wrapped424(load<float>(s+0x154),sp+0xe0);
    Axl_AxisAngleToQuat(gptr<float>(sp+0xc0),gptr<float>(sp+0xd0),angle2);
    Axl_QuatToMatrix(gptr<float>(sp+0x80),gptr<float>(sp+0xc0));
    t35vu::multiplyRows(sp+0x80,sp+0x40,sp,4);
    Game_CopyQuadFromObjectVfn_C02177(gptr<void>(unit),gptr<void>(sp+0xf0));
    t213vu::transform(sp,sp+0xf0,sp+0xf0,1);
    scale424(s,unit+axisOffset,-load<float>(s+0x15c));
    add424(s,s,s+0x1a0);
    t213vu::transform(sp,s,s,1);
    add424(s,s,unit+positionOffset);
    if(!load<uint32_t>(s+0x178)) {
        auto v=vu::lqc2(load<uint32_t>(unit+targetOffset)+positionOffset), origin=vu::lqc2(unit+positionOffset);
        v=vu::sub<vu::XYZ>(v,v,origin); vu::set(4,v); vu::set(5,origin); vu::sqc2(s+0x160,v);
        scale424(s+0x160,s+0x160,load<float>(unit+factorOffset));
        add424(s+0x160,s+0x160,unit+positionOffset);
    }
    Game_LookAtMatrixShifted_C02752(signed424(s),gptr<void>(s+0x20),gptr<const void>(s),gptr<const void>(s+0x160),gptr<const void>(sp+0xf0));
#if GA2_FAMILY_IS(A)
    if(Game_GetWord448(gptr<void>(game424()))==5) Common_ApplyViewObject_C00448(self);
#elif GA2_DISC_IS(EIGOU_1)
    if(load<uint32_t>(game424()+0x4f0)==5) Common_ApplyViewObject_C00448(self);
#else
    if(load<uint32_t>(game424()+0x450)==5) Common_ApplyViewObject_C00448(self);
#endif
}
GA2_END_DISC_NS
