// C03117 effect update: paused preview, launch, impact and lingering damage.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t104_singletons.h"
#include "game/w_t35_vu.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace impact413 {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;

// Returns true only when the listing exits through the paused state-one path.
// scratch points to +0x70 in the caller's 0x120-byte guest frame.
uint32_t pausedPreviewC03117(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr, owner=load<uint32_t>(s+0x68);
    if(load<uint32_t>(owner+0x160) || load<int32_t>(s+0xac)!=1) return 0;
    const uint32_t info=load<uint32_t>(s+0x70);
    if(load<uint32_t>(s+0xb4)) {
        const float distance=load<float>(s+0xa0)+load<float>(info+0x24)*dt;
        ::ga2::store128(scratch,::ga2::load128(owner+0x1a0));
        auto direction=vu::lqc2(scratch), scalar=t35vu::mfc1Qmtc2(25,distance);
        direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(scalar));
        vu::set(4,direction); vu::set(5,scalar); vu::sqc2(scratch,direction);
        const auto origin=vu::lqc2(load<uint32_t>(load<uint32_t>(s+0x70)+8)+0x30);
        direction=vu::add<vu::XYZW>(direction,direction,origin);
        vu::set(4,direction); vu::set(5,origin); vu::sqc2(scratch,direction);
        ::ga2::store128(s+0x80,::ga2::load128(scratch));
    } else {
        const float third=::ga2::fdivS(load<float>(s+0xa4),3.f)+::ga2::fdivS(dt,3.f);
        const float ratio=1.f<=third?1.f:third;
        auto origin=vu::lqc2(load<uint32_t>(info+8)+0x30), destination=vu::lqc2(load<uint32_t>(s+0x6c)+0x190);
        const auto scalar=t35vu::mfc1Qmtc2(25,ratio);
        destination=vu::sub<vu::XYZ>(destination,destination,origin);
        destination=vu::mul<vu::XYZ>(destination,destination,vu::bc<0>(scalar));
        origin=vu::add<vu::XYZ>(origin,origin,destination);
        vu::set(4,origin); vu::set(5,destination); vu::set(6,scalar); vu::sqc2(s+0x80,origin);
    }
    return 1;
}
// Initialize state zero after its referenced handle has stopped resolving.
// Returns zero when the handle remains active; the caller performs the common exit checks.
uint32_t startStateC03117(gptr<void> self)
{
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x10c)) {
        C01941(gptr<void>(load<uint32_t>(s+0x68)),0x33);
        store<uint32_t>(s+0x10c,0);
    }
    const auto table=t104::handleTable();
    if(HandleTable_GetValue(table,load<uint32_t>(s+0x100))) return 0;
    const uint32_t matrix=load<uint32_t>(load<uint32_t>(s+0x70)+8);
    const auto a=::ga2::load128(matrix), b=::ga2::load128(matrix+0x10);
    const auto c=::ga2::load128(matrix+0x20), d=::ga2::load128(matrix+0x30);
    ::ga2::store128(s+0xc0,a); ::ga2::store128(s+0xd0,b);
    ::ga2::store128(s+0xe0,c); ::ga2::store128(s+0xf0,d);
    ::ga2::store128(s+0x80,::ga2::load128(s+0xf0));
    if(load<uint32_t>(s+0x104)==load<uint32_t>(kData_Word_NullHandle_t228)) {
        const uint64_t matrixArg=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s+0xc0)));
        const auto sprite=Game_NewIndexedCloneSprite_C02404(0x4e,matrixArg,2,
            GA2_DISC_IS(EIGOU_1)?1u:0u,0.f,0.f,0.f);
        store<uint32_t>(s+0x104,load<uint32_t>(sprite.addr+0x30));
    }
    C01941(gptr<void>(load<uint32_t>(s+0x68)),0x34);
    const uint64_t position=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s+0x80)));
    Game_UpdateVoiceReference_C01873(gptr<void>(0x41),position);
    store<uint32_t>(s+0xac,1);
    return 1;
}

// Probe the movement segment and enter the impact state on a hit or arrival.
// scratch is the start of the caller's guest frame.
uint32_t probeStateOneC03117(gptr<void> self,uint32_t scratch)
{
    const uint32_t s=self.addr;
    const uint32_t owner=load<uint32_t>(s+0x68);
#if GA2_DISC_IS(EIGOU_1)
    const int32_t strength=load<int32_t>(s+0xb0);
    store<int32_t>(scratch+0x20,strength/2);
    store<uint32_t>(scratch+0x28,0);
    store<uint32_t>(scratch+0x34,1);
    store<uint32_t>(scratch+0x24,load<uint32_t>(owner+0x168));
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t special=Game_FindRecordByWord170(gptr<void>(game),0x3d);
    if(special) {
        auto point=vu::lqc2(s+0x80), target=vu::lqc2(special+0x190);
        target=vu::sub<vu::XYZ>(target,point,target);
        target=t35vu::squaredLength(target,target);
        vu::set(4,point); vu::set(5,target);
        const float distance=vu::sqrt(vu::lane<vu::x>(target));
        vu::setQ(distance);
        t35vu::setGprLow(2,vu::bits(distance));
        ::ga2::g_env.ctx->f[20]=distance;
        if(distance<=Game_GetFloatByState16C(gptr<void>(special)))
            store<uint32_t>(scratch+0x3c,1);
    }
#else
    store<uint32_t>(scratch+0x20,0);
    store<uint32_t>(scratch+0x28,0);
    store<uint32_t>(scratch+0x24,load<uint32_t>(owner+0x168));
#endif
    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)),gptr<void>(scratch));
    uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit && 3.f<=load<float>(s+0xa4)) hit=load<uint32_t>(s+0x6c);
    if(!hit) return 0;
    const uint32_t handle=load<uint32_t>(s+0x104);
    if(handle!=load<uint32_t>(kData_Word_NullHandle_t228)) {
        const auto table=t104::handleTable();
        const uint64_t address=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(table.addr)));
        Common_QueueTreeOfHandle_C00102(address,load<uint32_t>(s+0x104));
        store<uint32_t>(s+0x104,load<uint32_t>(kData_Word_NullHandle_t228));
    }
    t35vu::makeIdentity(s+0xc0);
    ::ga2::store128(s+0xf0,::ga2::load128(s+0x80));
    const uint64_t matrix=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s+0xc0)));
    (void)Game_NewIndexedCloneSprite_C02404(0x4d,matrix,1,1,0.f,0.f,0.f);
    store<uint32_t>(s+0xac,2);
    return 1;
}

// Rebuild the effect model matrix shared by states two and three.
void updateModelC03117(gptr<void> self)
{
    const uint32_t s=self.addr;
    uint32_t model=load<uint32_t>(s+0x64);
    t35vu::makeIdentity(model+0x10);
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
    constexpr uint32_t modeOffset=GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u;
    const uint32_t mode=load<uint32_t>(game+modeOffset);
    store<uint32_t>(s+0xb8,mode);
    const uint32_t root=load<uint32_t>(kData_ObjPtr_2b6640);
    const uint32_t list=load<uint32_t>(root+0x0c);
    const uint32_t view=load<uint32_t>(list+4*load<uint32_t>(game+modeOffset));
    model=load<uint32_t>(s+0x64);
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t off : {0x10u,0x24u,0x38u})
            store<float>(model+off,load<float>(model+off)*scale);
        const float x=load<float>(s+0x80)*scale;
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,x);
        store<float>(model+0x48,load<float>(s+0x88)*scale);
        t35vu::multiplyRows(view+0x60,model+0x10,model+0x10,4);
    } else {
        const auto a=::ga2::load128(view+0x60), b=::ga2::load128(view+0x70);
        const auto c=::ga2::load128(view+0x80), d=::ga2::load128(view+0x90);
        ::ga2::store128(model+0x10,a); ::ga2::store128(model+0x20,b);
        ::ga2::store128(model+0x30,c); ::ga2::store128(model+0x40,d);
        for(unsigned i=0;i<3;++i) {
            const uint32_t value=load<uint32_t>(s+0x80+4*i);
            model=load<uint32_t>(s+0x64);
            store<uint32_t>(model+0x40+4*i,value);
        }
    }
}

// The impact state activates the model, places it, and starts its linger state.
void enterImpactC03117(gptr<void> self)
{
    const uint32_t s=self.addr;
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)),1);
    updateModelC03117(self);
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64)),0.f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
    const uint32_t position=load<uint32_t>(s+0x6c)+0x190;
    Game_UpdateVoiceReference_C01873(gptr<void>(0x42),
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(position))));
    store<uint32_t>(s+0xac,3);
    store<float>(s+0xa4,5.f);
}

// Length of a model basis vector, keeping the VU result available to callers.
float basisLengthC03117(uint32_t address)
{
    auto v=vu::lqc2(address);
    v=t35vu::squaredLength(v,v);
    vu::set(4,v);
    const float length=vu::sqrt(vu::lane<vu::x>(v));
    vu::setQ(length);
    t35vu::setGprLow(25,vu::bits(length));
    return length;
}

// Apply the lingering model's radial probe to live game slots.
void damageAreaC03117(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr, model=load<uint32_t>(s+0x64);
    const int32_t count=load<int32_t>(load<uint32_t>(model)+8);
    uint32_t entry=load<uint32_t>(model+8);
    for(int32_t i=0;i<count;++i) {
        const uint32_t node=load<uint32_t>(entry+4);
        if(!load<uint32_t>(node+4)) {
            const float a=basisLengthC03117(node+0x30);
            const float b=basisLengthC03117(node+0x40);
            const float c=basisLengthC03117(node+0x50);
            store<float>(s+0x108,::ga2::fdivS((a+b)+c,3.f)*50.f);
        }
        entry=load<uint32_t>(entry+0x18);
    }
    const float timeRatio=::ga2::fdivS(load<float>(s+0xa4),5.f);
    const float strength=::ga2::fdivS(static_cast<float>(load<int32_t>(s+0xb0))*dt,5.f)*timeRatio;
    ::ga2::g_env.ctx->f[23]=strength;
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t lastOffset=0x308, activeOffset=0x3ec, healthOffset=0x208, skipKind=0x14;
#else
    constexpr uint32_t lastOffset=0x2b8, activeOffset=0x3bc, healthOffset=0x204, skipKind=0x0a;
#endif
    const int32_t last=load<int32_t>(game+lastOffset);
    if(last>=0) { ::ga2::g_env.ctx->f[20]=100.f; ::ga2::g_env.ctx->f[21]=1.f; }
    for(int32_t i=0;i<=last;++i) {
        const uint32_t currentGame=load<uint32_t>(kData_Ptr_Game_t200);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t unit=Game_GetTableWord174(gptr<void>(currentGame),i);
#else
        const uint32_t unit=Game_GetTableWord178(gptr<void>(currentGame),i);
#endif
        if(!unit || !load<uint32_t>(unit+activeOffset) || load<int32_t>(unit+healthOffset)<=0) continue;
        auto target=vu::lqc2(unit+0x190), center=vu::lqc2(s+0x80);
        center=vu::sub<vu::XYZ>(center,target,center);
        center=t35vu::squaredLength(center,center);
        vu::set(4,target); vu::set(5,center);
        const float distance=vu::sqrt(vu::lane<vu::x>(center));
        vu::setQ(distance);
        t35vu::setGprLow(2,vu::bits(distance));
        const float radius=load<float>(s+0x108);
        if(!(distance<radius)) continue;
        const float amount=strength*::ga2::fdivS(radius-distance,radius);
        const uint32_t owner=load<uint32_t>(s+0x68);
        const float first=load<float>(unit+0x190)-100.f;
        store<float>(scratch,first);
        const float second=load<float>(unit+0x194)-100.f;
        store<float>(scratch+4,second);
        store<int32_t>(scratch+0x20,::ga2::cvtWS(amount));
        const float third=load<float>(unit+0x198)-100.f;
        store<float>(scratch+0x0c,1.f);
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(scratch+0x34,1);
#endif
        store<uint32_t>(scratch+0x38,0);
        store<float>(scratch+8,third);
        store<uint32_t>(scratch+0x24,load<uint32_t>(owner+0x168));
        for(unsigned axis=0;axis<3;++axis)
            store<uint32_t>(scratch+0x10+4*axis,load<uint32_t>(unit+0x190+4*axis));
        store<float>(scratch+0x1c,1.f);
        Game_ProbeThenIntersect_C01693(gptr<void>(currentGame),gptr<void>(scratch));
        const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
        if(!hit || load<uint32_t>(hit+0x16c)==skipKind) continue;
#if GA2_DISC_IS(EIGOU_1)
        for(uint32_t off=0;off<0x14;off+=4) store<uint32_t>(scratch+0x90+off,0);
#endif
        store<uint32_t>(scratch+0x90,load<uint32_t>(hit+0x168));
        store<uint32_t>(scratch+0x94,load<uint32_t>(scratch+0x20));
        store<uint32_t>(scratch+0x98,load<uint32_t>(scratch+0x24));
        store<uint32_t>(scratch+0x9c,load<uint32_t>(scratch+0x28));
        store<uint32_t>(scratch+0xa0,0);
        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)),gptr<void>(scratch+0x90));
    }
}

// Complete one lingering frame; return one if the model requested removal.
uint32_t lingerC03117(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr;
    updateModelC03117(self);
    if(load<uint32_t>(load<uint32_t>(s+0x68)+0x160)) {
        damageAreaC03117(self,dt,scratch);
        float remaining=load<float>(s+0xa4)-dt;
        store<float>(s+0xa4,remaining);
        if(!(0.f<remaining)) remaining=0.f;
        store<float>(s+0xa4,remaining);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64)),dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
    }
    if(Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)))) return 0;
    store<uint32_t>(load<uint32_t>(s+0x68)+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u),0);
    Common_QueueTreeOfWord30_C00090(self);
    return 1;
}

// Advance the state-one position and form its start/end probe vectors.
// The caller continues with the per-disc probe and subsequent state transition.
void moveStateOneC03117(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr;
    ::ga2::store128(s+0x90,::ga2::load128(s+0x80));
    float elapsed=load<float>(s+0xa4)+dt;
    store<float>(s+0xa4,elapsed);
    if(!(elapsed<3.f)) elapsed=3.f;
    store<float>(s+0xa4,elapsed);
    const uint32_t info=load<uint32_t>(s+0x70);
    if(load<uint32_t>(s+0xb4)) {
        const float distance=load<float>(info+0x24)*elapsed;
        store<float>(s+0xa0,distance);
        ::ga2::store128(scratch+0x80,::ga2::load128(load<uint32_t>(s+0x68)+0x1a0));
        auto direction=vu::lqc2(scratch+0x80), scalar=t35vu::mfc1Qmtc2(25,load<float>(s+0xa0));
        direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(scalar));
        vu::set(4,direction); vu::set(5,scalar); vu::sqc2(scratch+0x80,direction);
        const auto origin=vu::lqc2(load<uint32_t>(load<uint32_t>(s+0x70)+8)+0x30);
        direction=vu::add<vu::XYZW>(direction,direction,origin);
        vu::set(4,direction); vu::set(5,origin); vu::sqc2(scratch+0x80,direction);
        ::ga2::store128(s+0x80,::ga2::load128(scratch+0x80));
    } else {
        float ratio=::ga2::fdivS(elapsed,3.f);
        if(1.f<=ratio) ratio=1.f;
        auto origin=vu::lqc2(load<uint32_t>(info+8)+0x30), destination=vu::lqc2(load<uint32_t>(s+0x6c)+0x190);
        const auto scalar=t35vu::mfc1Qmtc2(25,ratio);
        destination=vu::sub<vu::XYZ>(destination,destination,origin);
        destination=vu::mul<vu::XYZ>(destination,destination,vu::bc<0>(scalar));
        origin=vu::add<vu::XYZ>(origin,origin,destination);
        vu::set(4,origin); vu::set(5,destination); vu::set(6,scalar); vu::sqc2(s+0x80,origin);
    }
    ::ga2::store128(s+0xf0,::ga2::load128(s+0x80));
    store<float>(s+0xa8,load<float>(s+0xa8)+::ga2::floatFromBits(0x3f860a91));
    ::ga2::store128(scratch,::ga2::load128(s+0x90));
    ::ga2::store128(scratch+0x10,::ga2::load128(s+0x80));
}

}

// orig mugen-1 0x1d6038, eigou-1 0x1dd828, eigou-2 0x1d6bd0; cluster C03117
// Update the effect from its paused preview through movement and impact.
// UNVERIFIED: sprite allocation and damage transfers require integrated original comparison.
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
void C03117(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x120);
    const uint32_t sp=frame.addr(), s=self.addr;
    for(unsigned i=0;i<8;++i) w114::save(frame,0xb0+8*i,16+i);
    w114::save(frame,0xf0,31);
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<4;++i) store<float>(sp+0xf8+8*i,ctx->f[20+i]);
    struct Restore {
        uint32_t sp;
        ~Restore() { for(unsigned i=0;i<4;++i) ::ga2::g_env.ctx->f[20+i]=::ga2::load<float>(sp+0xf8+8*i); }
    } restore{sp};
    ctx->f[22]=dt;
    store<uint32_t>(sp+0x30,2);
    for(uint32_t off : {0x20u,0x24u,0x28u,0x2cu,0x34u,0x3cu,0x40u}) store<uint32_t>(sp+off,0);
    store<uint32_t>(sp+0x38,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
    if(impact413::pausedPreviewC03117(self,dt,sp+0x70)) return;
    switch(load<int32_t>(s+0xac)) {
    case 0:
        (void)impact413::startStateC03117(self);
        break;
    case 1:
        impact413::moveStateOneC03117(self,dt,sp);
        (void)impact413::probeStateOneC03117(self,sp);
        break;
    case 2:
        impact413::enterImpactC03117(self);
        break;
    case 3:
        if(impact413::lingerC03117(self,dt,sp)) return;
        break;
    default:
        break;
    }
    const uint32_t target=load<uint32_t>(s+0x6c), owner=load<uint32_t>(s+0x68);
    if(!target || !load<uint32_t>(owner+(GA2_DISC_IS(EIGOU_1)?0x3ecu:0x3bcu))) {
        store<uint32_t>(owner+(GA2_DISC_IS(EIGOU_1)?0x398u:0x378u),0);
        Common_QueueTreeOfWord30_C00090(self);
    }
}
#endif
GA2_END_DISC_NS
