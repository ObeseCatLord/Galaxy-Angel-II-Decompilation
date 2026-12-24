// Launch-state operations of the effect record update C03099.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "common/w_t114_frame.h"
#include "game/w_t410_effect_tail.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace effect410 {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t gameSlots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t modeOffset=GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u;
inline void copyMatrix(uint32_t dst,uint32_t src)
{
    const __m128i a=::ga2::load128(src),b=::ga2::load128(src+0x10);
    const __m128i c=::ga2::load128(src+0x20),d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b);
    ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
// State zero: advance the scale and angle, transition to state one at 1.0,
// and update the record and model matrices. scratch is the caller's 0x4a0 frame.
inline void launchState(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr, data=s+0x60, record=load<uint32_t>(data+0xe0);
    float progress=load<float>(data+8)+dt;
    store<float>(data+8,progress);
    if(!(progress<1.f)) progress=1.f;
    store<float>(data+8,progress);
    const float tau=::ga2::floatFromBits(0x40c90fda),pi=::ga2::floatFromBits(0x40490fda);
    float angle=load<float>(data+0xa0)+dt*::ga2::floatFromBits(0x43945a5c);
    store<float>(data+0xa0,angle);
    angle=Libc_modff(::ga2::fdivS(angle,tau),gptr<float>(scratch+0x70))*tau;
    if(pi<angle) angle-=tau;
    else if(angle<=-pi) angle+=tau;
    store<float>(data+0xa0,angle);
    uint32_t matrix=load<uint32_t>(load<uint32_t>(record+0x30)+8);
    copyMatrix(scratch+0x80,matrix);
    if(1.f<=load<float>(data+8)) {
        (void)Libc_memset(gptr<void>(scratch+0xc0),0,0x10);
        store<float>(scratch+0xc8,1.f);
        t35vu::makeIdentity(scratch+0xd0);
        sceVu0RotMatrixY(gptr<float>(scratch+0xd0),gptr<float>(scratch+0xd0),::ga2::floatFromBits(0x3f490fda));
        matrix=load<uint32_t>(load<uint32_t>(load<uint32_t>(data+0xe0)+0x30)+8);
        t35vu::multiplyRows(scratch+0xd0,matrix,scratch+0xd0,4);
        t35vu::multiplyRows(scratch+0xc0,scratch+0xd0,scratch+0xc0,1);
        ::ga2::store128(data+0x10,::ga2::load128(scratch+0xc0));
        store<uint32_t>(data+0xa4,1);
        matrix=load<uint32_t>(load<uint32_t>(load<uint32_t>(data+0xe0)+0x30)+8);
        copyMatrix(data+0x20,matrix);
        vu::sqc2(data+0x50,vu::reg(0));
    }
    Axl_QuatIdentity(gptr<float>(scratch+0x110));
    t35vu::makeIdentity(scratch+0x120);
    store<uint32_t>(scratch+0x160,load<uint32_t>(scratch+0x90));
    store<uint32_t>(scratch+0x164,load<uint32_t>(scratch+0x94));
    store<uint32_t>(scratch+0x168,load<uint32_t>(scratch+0x98));
    Axl_AxisAngleToQuat(gptr<float>(scratch+0x110),gptr<float>(scratch+0x160),load<float>(data+0xa0));
    Axl_QuatToMatrix(gptr<float>(scratch+0x120),gptr<float>(scratch+0x110));
    t35vu::makeIdentity(scratch+0x170);
    const float scale=load<float>(data+8);
    store<float>(scratch+0x170,scale); store<float>(scratch+0x184,scale); store<float>(scratch+0x198,scale);
    t35vu::multiplyRows(scratch+0x120,scratch+0x170,scratch+0x120,4);
    t35vu::multiplyRows(scratch+0x80,scratch+0x120,data+0x60,4);
    matrix=load<uint32_t>(load<uint32_t>(load<uint32_t>(data+0xe0)+0x30)+8);
    ::ga2::store128(data+0x90,::ga2::load128(matrix+0x30));
    ::ga2::store128(load<uint32_t>(data+0xe0),::ga2::load128(data+0x90));
    const uint32_t game=load<uint32_t>(gameSlots[GA2_DISC]);
    const uint32_t mode=load<uint32_t>(game+modeOffset);
    store<uint32_t>(data+0xb4,mode);
    const uint32_t model=load<uint32_t>(data+4);
    if(mode) copyMatrix(model+0x10,data+0x60);
    else {
        t35vu::makeIdentity(model+0x10);
        const float factor=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t off:{0x10u,0x24u,0x38u}) store<float>(model+off,load<float>(model+off)*factor);
        t35vu::multiplyRows(model+0x10,data+0x60,model+0x10,4);
        const uint32_t current=load<uint32_t>(data+0xe0);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(current)*factor);
        store<float>(model+0x48,load<float>(current+8)*factor);
    }
}
// The state-two attachment call retains the attachment in a1 and forwards
// the remaining argument registers as they stand at that call site.
inline uint32_t attachmentMatrix(uint32_t attachment)
{
    const uint32_t slot=load<uint32_t>(attachment)+0x78;
    const int32_t adjustment=load<int16_t>(slot);
    const uint64_t a2=w114::reg(6),a3=w114::reg(7);
    const int64_t a1=static_cast<int64_t>(static_cast<int32_t>(attachment));
    return static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>,int64_t,uint64_t,uint64_t)>(
        load<uint32_t>(slot+4),gptr<void>(attachment+static_cast<uint32_t>(adjustment)),a1,a2,a3));
}
inline void normalizeBasisRow(uint32_t address)
{
    const auto source=vu::lqc2(address);
    auto squared=t35vu::squaredLength(vu::reg(5),source);
    auto result=vu::reg(6);
    t35vu::normalise(source,squared,result);
    vu::set(4,source); vu::set(5,squared); vu::set(6,result);
    vu::sqc2(address,result);
}
// State two follows two attachment vectors and updates the displayed model.
inline void attachedState(gptr<void> self,float dt,uint32_t scratch)
{
    const uint32_t s=self.addr,data=s+0x60;
    const float elapsed=load<float>(data+0xa8)+dt;
    store<float>(data+0xa8,elapsed);
    if(2.f<=elapsed) store<uint32_t>(data+0xa4,3);
    uint32_t record=load<uint32_t>(data+0xe0);
    uint32_t target=load<uint32_t>(record+0x2c);
    constexpr uint32_t attachmentOffset=GA2_DISC_IS(EIGOU_1)?0x764u:0x684u;
    uint32_t matrix=attachmentMatrix(load<uint32_t>(target+attachmentOffset));
    t35vu::multiplyRows(s+0x120,matrix,record,1);
    record=load<uint32_t>(data+0xe0);
    target=load<uint32_t>(record+0x2c);
    matrix=attachmentMatrix(load<uint32_t>(target+attachmentOffset));
    t35vu::multiplyRows(s+0x130,matrix,s+0x70,1);
    if(0.f<t213vu::length(s+0x70)) {
        ::ga2::store128(s+0xe0,::ga2::load128(s+0x70));
        t213vu::cross(s+0x70,s+0xd0,s+0xc0);
        t213vu::cross(s+0xc0,s+0xe0,s+0xd0);
        normalizeBasisRow(s+0xc0); normalizeBasisRow(s+0xd0); normalizeBasisRow(s+0xe0);
    }
    ::ga2::store128(s+0xf0,::ga2::load128(load<uint32_t>(data+0xe0)));
    t35vu::makeIdentity(scratch+0x3e0);
    const float scale=load<float>(data+0xc);
    store<float>(scratch+0x3e0,scale); store<float>(scratch+0x3f4,scale); store<float>(scratch+0x408,scale);
    t35vu::multiplyRows(scratch+0x3e0,s+0xc0,s+0xc0,4);
    const uint32_t model=load<uint32_t>(data+4);
    if(load<uint32_t>(data+0xb4)) copyMatrix(model+0x10,s+0xc0);
    else {
        t35vu::makeIdentity(model+0x10);
        const float factor=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t off:{0x10u,0x24u,0x38u}) store<float>(model+off,load<float>(model+off)*factor);
        t35vu::multiplyRows(model+0x10,s+0xc0,model+0x10,4);
        record=load<uint32_t>(data+0xe0);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(record)*factor);
        store<float>(model+0x48,load<float>(record+8)*factor);
    }
}
inline void displayTrackingMatrix(uint32_t self)
{
    const uint32_t data=self+0x60, model=load<uint32_t>(data+4);
    const uint32_t mode=load<uint32_t>(load<uint32_t>(gameSlots[GA2_DISC])+modeOffset);
    store<uint32_t>(data+0xb4,mode);
    if(mode) { copyMatrix(model+0x10,data+0x60); return; }
    t35vu::makeIdentity(model+0x10);
    const float factor=::ga2::floatFromBits(0x3a83126e);
    for(uint32_t off:{0x10u,0x24u,0x38u}) store<float>(model+off,load<float>(model+off)*factor);
    t35vu::multiplyRows(model+0x10,data+0x60,model+0x10,4);
    const uint32_t record=load<uint32_t>(data+0xe0);
    store<uint32_t>(model+0x44,0);
    store<float>(model+0x40,load<float>(record)*factor);
    store<float>(model+0x48,load<float>(record+8)*factor);
}
inline void inverseAttachment(uint32_t matrix,uint32_t out)
{
    const __m128i a=::ga2::load128(matrix),b=::ga2::load128(matrix+0x10),c=::ga2::load128(matrix+0x20);
    auto v4=vu::lqc2(matrix+0x30);
    const auto v5=vu::move<vu::XYZW>(vu::reg(5),v4);
    v4=vu::sub<vu::XYZ>(v4,v4,v4);
    const auto v9=vu::move<vu::XYZW>(vu::reg(9),v4);
    const __m128i zero=vu::qmfc2(v4),lo=_mm_unpacklo_epi32(a,b),hi=_mm_unpackhi_epi32(a,b);
    const __m128i lo2=_mm_unpacklo_epi32(c,zero),hi2=_mm_unpackhi_epi32(c,zero);
    const __m128i x=_mm_unpacklo_epi64(lo,lo2),y=_mm_unpackhi_epi64(lo,lo2),z=_mm_unpacklo_epi64(hi,hi2);
    const auto v6=vu::qmtc2(x),v7=vu::qmtc2(y),v8=vu::qmtc2(z);
    auto acc=vu::mula<vu::XYZ>(vu::acc(),v6,vu::bc<0>(v5));
    acc=vu::madda<vu::XYZ>(acc,v7,vu::bc<1>(v5));
    v4=vu::madd<vu::XYZ>(v4,acc,v8,vu::bc<2>(v5));
    v4=vu::sub<vu::XYZ>(v4,v9,v4);
    ::ga2::store128(out,x); ::ga2::store128(out+0x10,y); ::ga2::store128(out+0x20,z); vu::sqc2(out+0x30,v4);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::set(7,v7); vu::set(8,v8); vu::set(9,v9); vu::setAcc(acc);
    ::ga2::setGpr128(8,x); ::ga2::setGpr128(9,y); ::ga2::setGpr128(10,z); ::ga2::setGpr128(11,zero);
    ::ga2::setGpr128(12,lo); ::ga2::setGpr128(13,hi); ::ga2::setGpr128(14,lo2); ::ga2::setGpr128(15,hi2);
}
inline uint32_t probe(uint32_t scratch)
{
    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),gptr<void>(scratch));
    return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
}
inline void transfer(uint32_t hit,uint32_t scratch,uint32_t request)
{
    store<uint32_t>(request,load<uint32_t>(hit+0x168));
    store<uint32_t>(request+4,load<uint32_t>(scratch+0x20));
    store<uint32_t>(request+8,load<uint32_t>(scratch+0x24));
    store<uint32_t>(request+12,load<uint32_t>(scratch+0x28));
    store<uint32_t>(request+16,0);
    Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),gptr<void>(request));
}
// State one advances the moving effect, probes its path and attaches on hit.
inline void trackingState(gptr<void> self,float dt,uint32_t sp)
{
    const uint32_t s=self.addr,data=s+0x60;
    uint32_t record=load<uint32_t>(data+0xe0);
    if(!load<uint32_t>(data+0xb8)) {
        const uint32_t values[]{0x41200000,0xeb,0x7d,0x99,1,1,0x10,0x10,0x3d4ccccc,0,3,0x44960000,0x41000000,1};
        for(uint32_t i=0;i<14;++i) store<uint32_t>(sp+0x1b0+4*i,values[i]);
        t35vu::makeIdentity(sp+0x1f0); copyMatrix(sp+0x1f0,data+0x20);
        sceVu0TransMatrix(gptr<float>(sp+0x1f0),gptr<float>(sp+0x1f0),gptr<float>(record));
        const uint32_t shot=C00059(0x270).addr;
        Game_ConstructShotObject_C01900(gptr<void>(shot),gptr<const void>(sp+0x1b0),sp+0x1f0,0);
        store<uint32_t>(data+0xb8,shot); Game_ResetMatrixBuffers(gptr<void>(shot));
        Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data+0xb8)),gptr<void>(sp+0x1f0),0.f);
    }
    record=load<uint32_t>(data+0xe0);
    ::ga2::store128(record+0x10,::ga2::load128(record));
    ShortB3_C03084(dt,gptr<void>(record),gptr<void>(data+0x10));
    Game_C03083(gptr<void>(sp+0x230),gptr<void>(load<uint32_t>(data+0xe0)));
    record=load<uint32_t>(data+0xe0);
    const uint32_t from=load<uint32_t>(record+0x28),to=load<uint32_t>(record+0x2c);
    auto v4=vu::lqc2(to+0x190),v5=vu::lqc2(from+0x190);
    v5=vu::sub<vu::XYZ>(v5,v4,v5); v5=t35vu::squaredLength(v5,v5);
    vu::set(4,v4); vu::set(5,v5); vu::setQ(vu::sqrt(vu::lane<0>(v5)));
    t35vu::setGprLow(2,vu::bits(vu::q()));
    const float limit=vu::q()*::ga2::floatFromBits(0x3f4ccccc);
    const float distance=t213vu::length(sp+0x230);
    if(distance<limit && 0.f<limit && 0.f<distance)
        store<float>(data+8,(load<float>(data+0xc)-1.f)*(1.f-::ga2::fdivS(distance,limit))+1.f);
    const float tau=::ga2::floatFromBits(0x40c90fda),pi=::ga2::floatFromBits(0x40490fda);
    float angle=load<float>(data+0xa0)+dt*::ga2::floatFromBits(0x43945a5c);
    store<float>(data+0xa0,angle); ::ga2::g_env.ctx->f[20]=tau;
    angle=Libc_modff(::ga2::fdivS(angle,tau),gptr<float>(sp+0x70))*tau;
    if(pi<angle) angle-=tau; else if(angle<=-pi) angle+=tau;
    store<float>(data+0xa0,angle);
    Axl_QuatIdentity(gptr<float>(sp+0x240)); t35vu::makeIdentity(sp+0x250);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x290+4*i,load<uint32_t>(data+0x30+4*i));
    Axl_AxisAngleToQuat(gptr<float>(sp+0x240),gptr<float>(sp+0x290),angle);
    Axl_QuatToMatrix(gptr<float>(sp+0x250),gptr<float>(sp+0x240));
    t35vu::multiplyRows(data+0x20,sp+0x250,data+0x60,4);
    ::ga2::store128(data+0x90,::ga2::load128(load<uint32_t>(data+0xe0)));
    t35vu::makeIdentity(sp+0x2a0);
    const float scale=load<float>(data+8);
    store<float>(sp+0x2a0,scale); store<float>(sp+0x2b4,scale); store<float>(sp+0x2c8,scale);
    t35vu::multiplyRows(sp+0x2a0,data+0x60,data+0x60,4);
    displayTrackingMatrix(s);
    if(load<uint32_t>(data+0xb8)) {
        t35vu::makeIdentity(sp+0x2e0); copyMatrix(sp+0x2e0,data+0x20);
        sceVu0TransMatrix(gptr<float>(sp+0x2e0),gptr<float>(sp+0x2e0),gptr<float>(load<uint32_t>(data+0xe0)));
        Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data+0xb8)),gptr<void>(sp+0x2e0),0.f);
    }
    record=load<uint32_t>(data+0xe0);
    for(uint32_t i=0;i<3;++i) { store<uint32_t>(sp+4*i,load<uint32_t>(record+0x10+4*i)); store<uint32_t>(sp+0x10+4*i,load<uint32_t>(record+4*i)); }
    store<uint32_t>(sp+0xc,0x3f800000); store<uint32_t>(sp+0x1c,0x3f800000);
    store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x28,0); store<uint32_t>(sp+0x30,0);
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(record+0x28)+0x168));
    uint32_t hit=probe(sp);
    constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14u:0xau;
    if(hit && (load<uint32_t>(hit+0x16c)!=protectedKind || Game_ProbeIfState_C02218(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(hit))),gptr<void>(sp))==1)) {
        record=load<uint32_t>(data+0xe0);
        const uint32_t params=load<uint32_t>(record+0x30); const bool alternate=load<uint32_t>(record+0x58)!=0;
        store<int32_t>(sp+0x20,load<int32_t>(params+(alternate?0xb4u:0x20u))/5);
        store<int32_t>(sp+0x28,load<int32_t>(params+(alternate?0xc0u:0x30u))/5);
        store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(record+0x28)+0x168));
        hit=probe(sp);
        if(hit) {
            if(load<uint32_t>(hit+0x16c)!=protectedKind) transfer(hit,sp,sp+0x320);
            auto a=vu::lqc2(sp+0x10),b=vu::lqc2(sp);
            a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(sp+0x340,a);
            normalizeBasisRow(sp+0x340);
            a=vu::lqc2(sp+0x340); const auto factor=t35vu::mfc1Qmtc2(25,load<float>(sp+0x60)-8.f);
            a=vu::mul<vu::XYZ>(a,a,vu::bc<0>(factor)); vu::set(4,a); vu::set(5,factor); vu::sqc2(sp+0x340,a);
            a=vu::lqc2(sp); b=vu::lqc2(sp+0x340); a=vu::add<vu::XYZ>(a,a,b);
            vu::set(4,a); vu::set(5,b); vu::sqc2(load<uint32_t>(data+0xe0),a);
            constexpr uint32_t offset=GA2_DISC_IS(EIGOU_1)?0x764u:0x684u;
            const uint32_t inverseSource=attachmentMatrix(load<uint32_t>(hit+offset));
            inverseAttachment(inverseSource,sp+0x350);
            t35vu::multiplyRows(load<uint32_t>(data+0xe0),sp+0x350,data+0xc0,1);
            t35vu::multiplyRows(data+0x10,sp+0x350,data+0xd0,1);
            store<uint32_t>(data+0xa4,2); record=load<uint32_t>(data+0xe0); store<uint32_t>(record+0x2c,hit);
            (void)Game_NewSlotSprite_C02970(7,0,load<float>(record),load<float>(record+4),load<float>(record+8));
            if(load<uint32_t>(data+0xb8)) { (void)Game_SetTwoWordsOne_C01910(gptr<void>(load<uint32_t>(data+0xb8))); store<uint32_t>(data+0xb8,0); }
            return;
        }
    }
    (void)Libc_memset(gptr<void>(sp+0x390),0,0x10);
    Game_C03083(gptr<void>(sp+0x390),gptr<void>(load<uint32_t>(data+0xe0)));
    Game_SetFlag54IfOutOfReach_C03080(gptr<void>(load<uint32_t>(data+0xe0)),gptr<void>(sp+0x390));
    record=load<uint32_t>(data+0xe0);
    if(!load<uint32_t>(record+0x54)) {
        normalizeBasisRow(sp+0x390);
        auto direction=vu::lqc2(data+0x10),desired=vu::lqc2(sp+0x390);
        direction=vu::mul<vu::XYZ>(direction,direction,desired);
        direction=vu::add<vu::X>(direction,direction,vu::bc<1>(direction));
        direction=vu::add<vu::X>(direction,direction,vu::bc<2>(direction));
        vu::set(4,direction); vu::set(5,desired); ::ga2::setGpr128(25,vu::qmfc2(direction));
        const float dot=vu::lane<0>(direction); float bounded=1.f;
        if(dot<1.f) bounded=dot< -1.f?-1.f:dot;
        const float theta=Libc_acosf_C05483(bounded);
        Game_StepFloat20WithLimits_C03077(dt,theta,gptr<void>(record));
        t35vu::makeIdentity(sp+0x3a0);
        record=load<uint32_t>(data+0xe0);
        const uint32_t params=load<uint32_t>(record+0x30);
        const int32_t rate=load<int32_t>(params+(load<uint32_t>(record+0x58)?0xc8u:0x98u));
        const float turn=static_cast<float>(rate)*::ga2::floatFromBits(0x3c8efa34)*dt;
        (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x3a0),gptr<float>(data+0x10),gptr<float>(sp+0x390),turn);
        t35vu::multiplyRows(data+0x10,sp+0x3a0,data+0x10,1);
    }
}
// State three resolves the attached target and retires this effect after a probe.
inline void impactState(gptr<void> self,uint32_t scratch)
{
    const uint32_t data=self.addr+0x60;
    uint32_t record=load<uint32_t>(data+0xe0);
    const uint32_t target=load<uint32_t>(record+0x2c);
    const uint32_t origin=load<uint32_t>(record+0x28);
    for(uint32_t i=0;i<3;++i) {
        store<uint32_t>(scratch+4*i,load<uint32_t>(target+0x190+4*i));
        store<uint32_t>(scratch+0x10+4*i,load<uint32_t>(record+4*i));
    }
    store<uint32_t>(scratch+0xc,0x3f800000);
    store<uint32_t>(scratch+0x1c,0x3f800000);
    const uint32_t parameters=load<uint32_t>(record+0x30);
    const bool alternate=load<uint32_t>(record+0x58)!=0;
    const int32_t amount=static_cast<int32_t>(load<uint32_t>(parameters+(alternate?0xb4u:0x20u))<<3)/10;
    const int32_t secondary=static_cast<int32_t>(load<uint32_t>(parameters+(alternate?0xc0u:0x30u))<<3)/10;
    store<int32_t>(scratch+0x20,amount);
    store<uint32_t>(scratch+0x24,load<uint32_t>(origin+0x168));
    store<int32_t>(scratch+0x28,secondary);
    const uint32_t attachment=load<uint32_t>(target+(GA2_DISC_IS(EIGOU_1)?0x764u:0x684u));
    const uint32_t slot=load<uint32_t>(attachment)+0x78;
    const int32_t adjustment=load<int16_t>(slot);
    const uint64_t matrix=::ga2::call<uint64_t(gptr<void>,int64_t,gptr<void>,gptr<void>)>(
        load<uint32_t>(slot+4),gptr<void>(attachment+static_cast<uint32_t>(adjustment)),
        static_cast<int64_t>(secondary),gptr<void>(attachment),gptr<void>(origin));
    t35vu::multiplyRows(data+0xc0,static_cast<uint32_t>(matrix),record,1);
    record=load<uint32_t>(data+0xe0);
    ::ga2::store128(data+0x90,::ga2::load128(record));
    const uint32_t currentTarget=load<uint32_t>(record+0x2c);
    auto first=vu::lqc2(record),second=vu::lqc2(currentTarget+0x190);
    first=vu::sub<vu::XYZW>(first,first,second);
    vu::set(4,first); vu::set(5,second); vu::sqc2(scratch+0x420,first);
    const uint32_t game=load<uint32_t>(gameSlots[GA2_DISC]);
    float scale=load<float>(data+0xc)*0.5f;
    if(load<uint32_t>(game+modeOffset)==2) scale*=::ga2::floatFromBits(0x3e999999);
    ::ga2::g_env.ctx->f[20]=scale;
    if(!load<uint32_t>(data+0xac)) {
        (void)Game_CreateModelObject_C03108(load<uint32_t>(record+0x2c),gptr<void>(scratch+0x420),scale);
        store<uint32_t>(data+0xac,1);
        (void)Game_NewScaledModelEffect_C02438(gptr<float>(load<uint32_t>(data+0xe0)),0x5e,1,scale,scale);
    }
    if(!load<uint32_t>(data+0xb0)) {
        record=load<uint32_t>(data+0xe0);
        (void)Game_CreateModelObject_C03113(load<uint32_t>(record+0x2c),gptr<void>(scratch+0x420));
        store<uint32_t>(data+0xb0,1);
    }
    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),gptr<void>(scratch));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(hit) {
        constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14u:0xau;
        if(load<uint32_t>(hit+0x16c)!=protectedKind) {
            store<uint32_t>(scratch+0x430,load<uint32_t>(hit+0x168));
            store<uint32_t>(scratch+0x434,load<uint32_t>(scratch+0x20));
            store<uint32_t>(scratch+0x438,load<uint32_t>(scratch+0x24));
            store<uint32_t>(scratch+0x43c,load<uint32_t>(scratch+0x28));
            store<uint32_t>(scratch+0x440,0);
            Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),gptr<void>(scratch+0x430));
        }
        C03078(gptr<void>(load<uint32_t>(data+0xe0)));
    }
    Common_QueueTreeOfWord30_C00090(self);
}
}
// orig mugen-1 0x1d3aa8, eigou-1 0x1db270, eigou-2 0x1d4640; cluster C03099
// Update the effect record and its linked model through the four states.
// UNVERIFIED: state transitions and collision paths await original comparisons.
void C03099(float dt,::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x4a0);
    w114::save(frame,0x450,16); w114::save(frame,0x458,17);
    w114::save(frame,0x460,18); w114::save(frame,0x468,19);
    w114::save(frame,0x470,20); w114::save(frame,0x478,21); w114::save(frame,0x480,31);
    auto *ctx=::ga2::g_env.ctx;
    const uint32_t sp=frame.addr(),data=self.addr+0x60;
    ::ga2::store<float>(sp+0x488,ctx->f[20]); ::ga2::store<float>(sp+0x490,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=::ga2::load<float>(sp+0x488); c->f[21]=::ga2::load<float>(sp+0x490); } } restore{sp};
    ctx->f[20]=0.f; ctx->f[21]=dt;
    for(uint32_t off:{0x20u,0x24u,0x28u,0x2cu,0x34u,0x3cu,0x40u}) ::ga2::store<uint32_t>(sp+off,0);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(sp+0x44,0);
#endif
    ::ga2::store<uint32_t>(sp+0x30,2); ::ga2::store<uint32_t>(sp+0x38,1);
    t35vu::makeIdentity(::ga2::load<uint32_t>(data+4)+0x10);
    const int32_t state=::ga2::load<int32_t>(data+0xa4);
    ::ga2::abi::setScalarReg(ctx->r[7],static_cast<int64_t>(state));
    switch(state) {
    case 0: effect410::launchState(self,dt,sp); break;
    case 1: effect410::trackingState(self,dt,sp); break;
    case 2: effect410::attachedState(self,dt,sp); break;
    case 3: effect410::impactState(self,sp); return;
    default: break;
    }
    effect410::finishFrame(self,dt);
}
GA2_END_DISC_NS
#endif
