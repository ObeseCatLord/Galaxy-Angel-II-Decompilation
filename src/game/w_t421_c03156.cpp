#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t special421=0x14,mode421=0x4f0;
#else
constexpr uint32_t special421=0x0a,mode421=0x450;
#endif
uint64_t signed421(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
void live421(unsigned r,uint32_t n) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r],signed421(n)); }
uint32_t record421(uint32_t data) { return load<uint32_t>(data+0x5c); }
uint32_t game421() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
void collision421(uint32_t data,uint32_t sp) {
    const uint32_t rec=record421(data),owner=load<uint32_t>(rec+0x28),info=load<uint32_t>(rec+0x30);
    for(unsigned i=0;i<3;++i) { store<uint32_t>(sp+4*i,load<uint32_t>(rec+0x10+4*i)); store<uint32_t>(sp+0x10+4*i,load<uint32_t>(rec+4*i)); }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    store<uint32_t>(sp+0x20,load<uint32_t>(info+(load<uint32_t>(rec+0x58)?0xb4:0x20)));
    store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(info+(load<uint32_t>(rec+0x58)?0xc0:0x30)));
    store<uint32_t>(sp+0x2c,0); store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x34,0);
    store<uint32_t>(sp+0x38,1); store<uint32_t>(sp+0x3c,0); store<uint32_t>(sp+0x40,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
    live421(18,0x2f0000); live421(16,kData_Ptr_GameSystem_t196);
    Game_ProbeThenIntersect_C01693(gptr<void>(game421()),gptr<void>(sp));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit) return;
    if(load<uint32_t>(hit+0x16c)!=special421) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168)); store<uint32_t>(sp+0x74,load<uint32_t>(sp+0x20));
        store<uint32_t>(sp+0x78,load<uint32_t>(sp+0x24)); store<uint32_t>(sp+0x7c,load<uint32_t>(sp+0x28)); store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game421()),gptr<void>(sp+0x70));
    }
    const uint32_t current=record421(data),unit=load<uint32_t>(current+0x28);
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(current),load<uint32_t>(unit+0x170),gptr<void>(0),1,0.5f,1.5f);
    store<uint32_t>(record421(data)+0x50,1);
}
void setPosition421(uint32_t data) {
    const uint32_t rec=record421(data);
    for(unsigned i=0;i<3;++i) store<uint32_t>(data+0x40+4*i,load<uint32_t>(rec+4*i));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data+0x50)),gptr<void>(data+0x10),0.f);
}
void move421(uint32_t data,uint32_t sp,float dt) {
    uint32_t rec=record421(data);
    ::ga2::store128(rec+0x10,::ga2::load128(rec));
    for(unsigned i=0;i<3;++i) store<uint32_t>(data+0x40+4*i,0);
    (void)Libc_memset(gptr<void>(sp+0x90),0,0x10);
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x90+4*i,load<uint32_t>(data+0x30+4*i));
    ShortB3_C03084(dt,gptr<void>(rec),gptr<void>(sp+0x90));
    rec=record421(data);
    (void)Libc_memset(gptr<void>(sp+0xa0),0,0x10);
    Game_C03083(gptr<void>(sp+0xa0),gptr<void>(rec));
    Game_SetFlag54IfOutOfReach_C03080(gptr<void>(rec),gptr<void>(sp+0xa0));
    rec=record421(data);
    if(load<uint32_t>(rec+0x54)) { setPosition421(data); return; }
    const uint32_t mode=load<uint32_t>(game421()+mode421);
    const float threshold=mode==2?::ga2::floatFromBits(0x3c23d70a): ::ga2::floatFromBits(0x3dcccccc);
    const float timer=load<float>(data+0x54);
    if(timer<threshold) { store<float>(data+0x54,timer+dt); setPosition421(data); return; }
    store<uint32_t>(data+0x54,0); t35vu::makeIdentity(sp+0xb0);
    t213vu::normalize(sp+0xa0);
    auto from=vu::lqc2(sp+0x90),to=vu::lqc2(sp+0xa0);
    auto dot=vu::mul<vu::XYZ>(from,from,to);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot); vu::set(5,to);
    float cosine=vu::lane<vu::x>(dot);
    if(cosine < -1.f) cosine=-1.f; else if(!(cosine < 1.f)) cosine=1.f;
    ::ga2::g_env.ctx->f[20]=cosine;
    const float angle=Libc_acosf_C05483(cosine);
    Game_StepFloat20WithLimits_C03077(dt,angle,gptr<void>(record421(data)));
    rec=record421(data); const uint32_t info=load<uint32_t>(rec+0x30);
    const int32_t rate=load<int32_t>(info+(load<uint32_t>(rec+0x58)?0xc8:0x98));
    const float turn=static_cast<float>(rate)*::ga2::floatFromBits(0x3c8efa34);
    ::ga2::g_env.ctx->f[21]=turn;
    uint32_t destination=sp+0xa0;
    if(!(cosine<=Libc_cosf(::ga2::floatFromBits(0x3f490fda)))) {
        int32_t choice;
        do { choice=static_cast<int32_t>(Common_RandomNext31())%4+1; } while(choice==load<int32_t>(data+0x58));
        store<int32_t>(data+0x58,choice); destination=sp+0xf0;
        (void)Libc_memset(gptr<void>(destination),0,0x10);
        const uint32_t source=data+(choice<=2?0x20:0x10);
        for(unsigned i=0;i<3;++i) {
            float value=load<float>(source+4*i);
            if(choice==1 || choice==3) value=-value;
            store<float>(destination+4*i,value);
        }
    }
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0xb0),gptr<float>(sp+0x90),gptr<float>(destination),turn*dt);
    t35vu::multiplyRows(data+0x10,sp+0xb0,data+0x10,4);
    setPosition421(data);
}
}
// orig mugen-1 0x1dcf08, eigou-1 0x1e48e0, eigou-2 0x1ddaa0; cluster C03156
// Advance a recorded shot, steer its direction and process collision and expiry.
// UNVERIFIED: collision, steering, random direction and nested register state require integrated comparison.
void C03156(gptr<void> self,float dt) {
    ::ga2::GuestFrame frame(0x150); for(unsigned i=0;i<6;++i) w114::save(frame,0x100+8*i,16+i); w114::save(frame,0x130,31);
    const uint32_t sp=frame.addr(),data=self.addr+0x60; auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<3;++i) store<float>(sp+0x138+8*i,ctx->f[20+i]);
    struct Restore { uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<6;++i) ::ga2::abi::setScalarReg(c->r[16+i],load<uint64_t>(sp+0x100+8*i)); ::ga2::abi::setScalarReg(c->r[31],load<uint64_t>(sp+0x130)); for(unsigned i=0;i<3;++i)c->f[20+i]=load<float>(sp+0x138+8*i);} } restore{sp};
    ctx->f[22]=dt; live421(17,data); live421(21,self.addr);
    uint32_t rec=record421(data),owner=load<uint32_t>(rec+0x28);
    if(!load<uint32_t>(owner+0x160)) return;
    if(!load<uint32_t>(rec+0x50)) collision421(data,sp);
    rec=record421(data);
    if(!load<uint32_t>(rec+0x50)) move421(data,sp,dt); else C03078(gptr<void>(rec));
    rec=record421(data); const uint32_t info=load<uint32_t>(rec+0x30);
    const float limit=load<float>(info+(load<uint32_t>(rec+0x58)?0xc4:0x34));
    if(limit<=load<float>(rec+0x24)) { store<uint32_t>(rec+0x50,1); C03079(gptr<void>(rec)); }
    rec=record421(data); store<float>(rec+0x24,load<float>(rec+0x24)+dt);
    if(load<uint32_t>(rec+0x50)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
