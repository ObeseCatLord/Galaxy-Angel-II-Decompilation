#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t listOffset=0x904u, listStride=0x64u, aliveOffset=0x3ecu, healthOffset=0x208u, radiusOffset=0x964u, unitKind=0x14u;
#else
constexpr uint32_t listOffset=0x804u, listStride=0x50u, aliveOffset=0x3bcu, healthOffset=0x204u, radiusOffset=0x85cu, unitKind=0x0au;
#endif
uint32_t game422() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
void inverse422(uint32_t source,uint32_t out)
{
    const __m128i a=::ga2::load128(source), b=::ga2::load128(source+0x10u), c=::ga2::load128(source+0x20u);
    auto v4=vu::lqc2(source+0x30u);
    const auto v5=vu::move<vu::XYZW>(vu::reg(5),v4);
    v4=vu::sub<vu::XYZ>(v4,v4,v4);
    const auto v9=vu::move<vu::XYZW>(vu::reg(9),v4);
    const __m128i zero=vu::qmfc2(v4), lo=_mm_unpacklo_epi32(a,b), hi=_mm_unpackhi_epi32(a,b);
    const __m128i lo2=_mm_unpacklo_epi32(c,zero), hi2=_mm_unpackhi_epi32(c,zero);
    const __m128i x=_mm_unpacklo_epi64(lo,lo2), y=_mm_unpackhi_epi64(lo,lo2), z=_mm_unpacklo_epi64(hi,hi2);
    const auto v6=vu::qmtc2(x), v7=vu::qmtc2(y), v8=vu::qmtc2(z);
    auto acc=vu::mula<vu::XYZ>(vu::acc(),v6,vu::bc<0>(v5));
    acc=vu::madda<vu::XYZ>(acc,v7,vu::bc<1>(v5));
    v4=vu::madd<vu::XYZ>(v4,acc,v8,vu::bc<2>(v5)); v4=vu::sub<vu::XYZ>(v4,v9,v4);
    ::ga2::store128(out,x); ::ga2::store128(out+0x10u,y); ::ga2::store128(out+0x20u,z); vu::sqc2(out+0x30u,v4);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::set(7,v7); vu::set(8,v8); vu::set(9,v9); vu::setAcc(acc);
    ::ga2::setGpr128(8,x); ::ga2::setGpr128(9,y); ::ga2::setGpr128(10,z); ::ga2::setGpr128(11,zero);
    ::ga2::setGpr128(12,lo); ::ga2::setGpr128(13,hi); ::ga2::setGpr128(14,lo2); ::ga2::setGpr128(15,hi2);
}
float unsignedFloat422(uint32_t value)
{
    if (!(value&0x80000000u)) return static_cast<float>(static_cast<int32_t>(value));
    return static_cast<float>(static_cast<int32_t>((value>>1u)|(value&1u)))*2.f;
}
void emit422(uint32_t target,uint32_t sp,float radius)
{
    t35vu::makeIdentity(sp+0x80u);
    (void)Rng_NextGlobal();
    (void)Game_RandomRotationRow2_C02242(gptr<void>(sp+0x70u),gptr<void>(sp+0x80u),::ga2::floatFromBits(0x40490fd9),0.f);
    const float random=::ga2::fdivS(unsignedFloat422(Rng_NextGlobal()),::ga2::floatFromBits(0x4effffff));
    const float factor=radius*(random*0.5f+0.5f);
    auto v=vu::lqc2(sp+0x70u), scale=t35vu::mfc1Qmtc2(25,factor);
    v=vu::mul<vu::XYZW>(v,v,vu::bc<0>(scale)); vu::set(4,v); vu::set(5,scale); vu::sqc2(sp+0x70u,v);
    const auto position=vu::lqc2(target+0x190u);
    v=vu::add<vu::XYZW>(v,v,position); vu::set(4,v); vu::set(5,position); vu::sqc2(sp+0x70u,v);
    (void)Game_NewScaledModelEffect_C02438(gptr<float>(sp+0x70u),7,1,3.f,9.f);
}
void probe422(uint32_t self,uint32_t sp,uint32_t target,uint32_t params)
{
    for(unsigned i=0;i<3;++i) {
        const float p=load<float>(target+0x190u+4u*i);
        store<float>(sp+0xc0u+4u*i,p-100.f); store<float>(sp+0xd0u+4u*i,p);
    }
    store<float>(sp+0xccu,1.f); store<float>(sp+0xdcu,1.f);
    for(uint32_t o=0xe0u;o<=0x100u;o+=4u) store<uint32_t>(sp+o,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x104u,0);
#endif
    store<uint32_t>(sp+0xe0u,load<uint32_t>(params+0xcu));
    store<uint32_t>(sp+0xe4u,load<uint32_t>(load<uint32_t>(self+0x80u)+0x168u));
    store<uint32_t>(sp+0xf0u,2); store<uint32_t>(sp+0xf8u,1);
    Game_ProbeThenIntersect_C01693(gptr<void>(game422()),gptr<void>(sp+0xc0u));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit) return;
    const uint32_t index=load<uint32_t>(target+0x168u);
    store<uint32_t>(load<uint32_t>(self+0x8cu)+4u*index,0);
    if(load<uint32_t>(hit+0x16cu)==unitKind) return;
#if GA2_DISC_IS(EIGOU_1)
    for(unsigned i=0;i<5;++i) store<uint32_t>(sp+0x130u+4*i,0);
#endif
    store<uint32_t>(sp+0x130u,load<uint32_t>(hit+0x168u));
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x134u+4*i,load<uint32_t>(sp+0xe0u+4*i));
    store<uint32_t>(sp+0x140u,0);
    Game_TransferSlotAmount_C01654(gptr<void>(game422()),gptr<void>(sp+0x130u));
}
}

// orig mugen-1 0x1cd3a0, eigou-1 0x1d4a20, eigou-2 0x1cdf38; cluster C03063
// Transform a target list into local space and emit timed effects and probes.
// UNVERIFIED: effect creation and successful probe paths need original comparison.
void C03063(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x1f0u);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x160u+8u*i,16u+i);
    w114::save(frame,0x1a0u,30); w114::save(frame,0x1a8u,w114::kRa);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<7;++i) store<float>(sp+0x1b0u+8u*i,ctx->f[20u+i]);
    struct Restore { uint32_t sp; ~Restore(){ auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<7;++i) c->f[20u+i]=load<float>(sp+0x1b0u+8u*i); } } restore{sp};
    ctx->f[24]=dt; store<uint32_t>(sp+0x150u,s);
    const uint32_t params=load<uint32_t>(s+0x64u)+8u, matrix=load<uint32_t>(s+0x88u);
    ::ga2::store128(sp,::ga2::load128(matrix+0x20u));
    for(unsigned i=0;i<3;++i) store<uint32_t>(s+0x68u+4*i,load<uint32_t>(matrix+0x30u+4*i));
    store<float>(sp+0x10u,0.f); store<float>(sp+0x14u,0.f); store<float>(sp+0x18u,1.f); store<float>(sp+0x1cu,0.f);
    t35vu::multiplyRows(sp+0x10u,matrix,sp+0x10u,1);
    auto forward=vu::lqc2(sp+0x10u), scale=t35vu::mfc1Qmtc2(25,load<float>(params+4u));
    forward=vu::mul<vu::XYZ>(forward,forward,vu::bc<0>(scale)); vu::set(4,forward); vu::set(5,scale); vu::sqc2(sp+0x10u,forward);
    for(unsigned i=0;i<3;++i) store<float>(s+0x74u+4*i,load<float>(sp+0x10u+4*i)+load<float>(s+0x68u+4*i));
    const uint32_t owner=load<uint32_t>(s+0x80u);
    uint32_t cursor=game422()+listOffset+load<uint32_t>(owner+0x174u)*listStride;
    if(load<int8_t>(cursor)>=0) {
        ctx->f[23]=0.5f; ctx->f[25]=1.f; ctx->f[26]=::ga2::floatFromBits(0x4effffff); ctx->f[22]=100.f;
        do {
            const int32_t index=load<int8_t>(cursor);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t target=Game_GetTableWord174(gptr<void>(game422()),index);
#else
            const uint32_t target=Game_GetTableWord178(gptr<void>(game422()),index);
#endif
            if(target && load<uint32_t>(target+aliveOffset) && load<int32_t>(target+healthOffset)>0) {
                inverse422(load<uint32_t>(s+0x88u),sp+0x30u);
                t35vu::multiplyRows(target+0x190u,sp+0x30u,sp+0x20u,1);
                ctx->f[20]=0.f;
                if(0.f<load<float>(sp+0x28u)) {
                    store<float>(sp+0x28u,0.f);
                    const float radius=Game_GetFloatByState16C(gptr<void>(target))*load<float>(target+radiusOffset);
                    ctx->f[21]=radius;
                    auto v=vu::lqc2(sp+0x20u), len=t35vu::squaredLength(v,v);
                    const float distance=vu::sqrt(vu::lane<vu::x>(len)); vu::set(4,len); vu::setQ(distance);
                    const float limit=load<float>(params+0x1cu)*0.5f*::ga2::floatFromBits(0x3ecccccc)+radius;
                    if(distance<limit) {
                        uint32_t targetIndex=load<uint32_t>(target+0x168u);
                        uint32_t timers=load<uint32_t>(s+0x90u);
                        if(load<float>(timers+4u*targetIndex)<0.f) {
                            emit422(target,sp,radius);
                            targetIndex=load<uint32_t>(target+0x168u); timers=load<uint32_t>(s+0x90u);
                            store<float>(timers+4u*targetIndex,::ga2::floatFromBits(0x3d4ccccc));
                        }
                        targetIndex=load<uint32_t>(target+0x168u); timers=load<uint32_t>(s+0x90u);
                        const uint32_t flags=load<uint32_t>(s+0x8cu);
                        const uint32_t flag=load<uint32_t>(flags+4u*targetIndex);
                        store<float>(timers+4u*targetIndex,load<float>(timers+4u*targetIndex)-dt);
                        if(flag) probe422(s,sp,target,params);
                    }
                }
            }
            ++cursor;
        } while(load<int8_t>(cursor)>=0);
    }
    if(load<float>(s+0x84u)<=0.f) Common_QueueTreeOfWord30_C00090(self);
    store<float>(s+0x84u,load<float>(s+0x84u)-dt);
}
#endif
GA2_END_DISC_NS
