#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
uint32_t game174() { return load<uint32_t>(games[GA2_DISC]); }
uint32_t probe174(uint32_t record,uint32_t sp)
{
    for(uint32_t off=0x20;off<=0x40;off+=4) store<uint32_t>(sp+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
    store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x38,1);
    ::ga2::store128(sp,::ga2::load128(record+0x10));
    ::ga2::store128(sp+0x10,::ga2::load128(record));
    const uint32_t params=load<uint32_t>(record+0x30),owner=load<uint32_t>(record+0x28);
    const bool alternate=load<uint32_t>(record+0x58)!=0;
    store<uint32_t>(sp+0x20,load<uint32_t>(params+(alternate?0xb4:0x20)));
    store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(params+(alternate?0xc0:0x30)));
    Game_ProbeThenIntersect_C01693(gptr<void>(game174()),gptr<void>(sp));
    return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
}
void hit174(uint32_t record,uint32_t sp,uint32_t hit)
{
    constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14:0x0a;
    if(load<uint32_t>(hit+0x16c)!=protectedKind) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x74+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game174()),gptr<void>(sp+0x70));
    }
    const uint32_t owner=load<uint32_t>(record+0x28);
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(record),load<uint32_t>(owner+0x170),gptr<void>(0),1,0.5f,1.5f);
    store<uint32_t>(record+0x50,1);
}
void move174(uint32_t self,uint32_t sp,float dt)
{
    uint32_t record=load<uint32_t>(self+0xb8);
    ::ga2::store128(record+0x10,::ga2::load128(record));
    ::ga2::store128(self+0xa0,vu::qmfc2(vu::reg(0)));
    (void)Libc_memset(gptr<void>(sp+0x90),0,0x10);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x90+4*i,load<uint32_t>(self+0x90+4*i));
    ShortB3_C03084(dt,gptr<void>(record),gptr<void>(sp+0x90));
    (void)Libc_memset(gptr<void>(sp+0xa0),0,0x10);
    Game_C03083(gptr<void>(sp+0xa0),gptr<void>(load<uint32_t>(self+0xb8)));
    Game_SetFlag54IfOutOfReach_C03080(gptr<void>(load<uint32_t>(self+0xb8)),gptr<void>(sp+0xa0));
    const float distance=t213vu::length(sp+0xa0);
    ::ga2::g_env.ctx->f[20]=distance;
    record=load<uint32_t>(self+0xb8);
    const float step=(load<float>(record+0x20)*4.f)*dt;
    // A negative timer forces a turn only while the target is in reach.
    const bool timedTurn = !load<uint32_t>(record+0x54) && load<float>(self+0xb4)<0.f;
    if(timedTurn || distance<step) {
        t213vu::normalize(sp+0xa0); t35vu::makeIdentity(sp+0xb0);
        auto heading=vu::lqc2(sp+0x90),basis=vu::lqc2(sp+0xa0);
        auto dot=vu::mul<vu::XYZ>(heading,heading,basis);
        dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
        vu::set(4,dot); vu::set(5,basis); ::ga2::setGpr128(25,vu::qmfc2(dot));
        (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0xb0),gptr<float>(sp+0x90),gptr<float>(sp+0xa0),::ga2::floatFromBits(0x40490fda));
        t35vu::multiplyRows(self+0x70,sp+0xb0,self+0x70,4);
        record=load<uint32_t>(self+0xb8);
        if((load<float>(record+0x20)*4.f)*dt<distance)
            (void)Game_RandomRotateMatrix_C02239(::ga2::floatFromBits(0x3f860a90),::ga2::floatFromBits(0x3e32b8c1),gptr<void>(self+0x70),gptr<void>(self+0x70));
        const uint32_t random=Rng_NextGlobal();
        float value;
        if(static_cast<int32_t>(random)<0) value=static_cast<float>((random>>1)|(random&1))*2.f;
        else value=static_cast<float>(static_cast<int32_t>(random));
        const float increment=dt*::ga2::fdivS(value*3.f,::ga2::floatFromBits(0x4effffff));
        store<float>(self+0xb4,load<float>(self+0xb4)+increment);
    }
    record=load<uint32_t>(self+0xb8);
    ::ga2::store128(self+0xa0,::ga2::load128(record));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(self+0xb0)),gptr<void>(self+0x70),0.f);
}
}
// orig mugen-1 0x1df5e8, eigou-1 0x1e70e8, eigou-2 0x1e0180; cluster C03174
// Advance the recorded shot, probe its path and retire it at impact or expiry.
// Live coverage is sampled. Hit and expiry paths still need dedicated cases.
void C03174(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x140);
    for(unsigned i=0;i<6;++i) w114::save(frame,0xf0+8*i,16+i);
    w114::save(frame,0x120,31);
    const uint32_t s=self.addr,sp=frame.addr(); auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x128,ctx->f[20]); store<float>(sp+0x130,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x128); c->f[21]=load<float>(sp+0x130);} } restore{sp};
    ctx->f[21]=dt;
    uint32_t record=load<uint32_t>(s+0xb8);
    if(!load<uint32_t>(load<uint32_t>(record+0x28)+0x160)) return;
    if(!load<uint32_t>(record+0x50)) {
        const uint32_t hit=probe174(record,sp);
        if(hit) hit174(load<uint32_t>(s+0xb8),sp,hit);
        record=load<uint32_t>(s+0xb8);
        if(!load<uint32_t>(record+0x50)) move174(s,sp,dt);
        else C03078(gptr<void>(record));
    } else C03078(gptr<void>(record));
    record=load<uint32_t>(s+0xb8);
    const uint32_t params=load<uint32_t>(record+0x30);
    const float limit=load<float>(params+(load<uint32_t>(record+0x58)?0xc4:0x34));
    if(limit<=load<float>(record+0x24)) {
        store<uint32_t>(record+0x50,1); C03079(gptr<void>(record));
    }
    record=load<uint32_t>(s+0xb8);
    store<float>(record+0x24,load<float>(record+0x24)+dt);
    store<float>(s+0xb4,load<float>(s+0xb4)-dt);
    if(load<uint32_t>(record+0x50)) Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
#endif
