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
constexpr uint32_t special421=0x14;
#else
constexpr uint32_t special421=0x0a;
#endif
uint64_t signed421(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
void live421(unsigned r,uint32_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r],signed421(v)); }
uint32_t game421() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint32_t record421(uint32_t data) { return load<uint32_t>(data+0x5c); }
uint32_t probe421(uint32_t data,uint32_t sp) {
    const uint32_t rec=record421(data), owner=load<uint32_t>(rec+0x28), info=load<uint32_t>(rec+0x30);
    for(unsigned i=0;i<3;++i) {
        store<uint32_t>(sp+4*i,load<uint32_t>(rec+0x10+4*i));
        store<uint32_t>(sp+0x10+4*i,load<uint32_t>(rec+4*i));
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    store<uint32_t>(sp+0x20,load<uint32_t>(info+(load<uint32_t>(rec+0x58)?0xb4:0x20)));
    store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(info+(load<uint32_t>(rec+0x58)?0xc0:0x30)));
    store<uint32_t>(sp+0x2c,0); store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x34,0);
    store<uint32_t>(sp+0x38,1); store<uint32_t>(sp+0x3c,0); store<uint32_t>(sp+0x40,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
    live421(17,kData_Ptr_GameSystem_t196);
    Game_ProbeThenIntersect_C01693(gptr<void>(game421()),gptr<void>(sp));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if (!hit) return 0;
    if(load<uint32_t>(hit+0x16c)!=special421) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        store<uint32_t>(sp+0x74,load<uint32_t>(sp+0x20));
        store<uint32_t>(sp+0x78,load<uint32_t>(sp+0x24));
        store<uint32_t>(sp+0x7c,load<uint32_t>(sp+0x28));
        store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game421()),gptr<void>(sp+0x70));
    }
    const uint32_t current=record421(data), ownerNow=load<uint32_t>(current+0x28);
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(current),load<uint32_t>(ownerNow+0x170),gptr<void>(0),1,0.5f,1.5f);
    store<uint32_t>(record421(data)+0x50,1);
    return hit;
}
void setPosition421(uint32_t data) {
    const uint32_t rec=record421(data),model=load<uint32_t>(data+4);
    for(unsigned i=0;i<3;++i) {
        const uint32_t value=load<uint32_t>(rec+4*i);
        store<uint32_t>(model+0x40+4*i,value); store<uint32_t>(data+0x40+4*i,value);
    }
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
    const float threshold=load<uint32_t>(rec+0x58)?::ga2::floatFromBits(0x3e4ccccc):0.5f;
    if(load<float>(data+0x54)<threshold) {
        store<float>(data+0x54,load<float>(data+0x54)+dt);
        setPosition421(data); return;
    }
    (void)Libc_memset(gptr<void>(sp+0xa0),0,0x10);
    t35vu::makeIdentity(sp+0xb0);
    rec=record421(data);
    uint32_t destination=sp+0xa0;
    if(!load<uint32_t>(data+0x58)) {
        const uint32_t info=load<uint32_t>(rec+0x30),matrix=load<uint32_t>(info+8);
        for(unsigned i=0;i<3;++i) store<uint32_t>(destination+4*i,load<uint32_t>(matrix+0x20+4*i));
        const int32_t rate=load<int32_t>(info+(load<uint32_t>(rec+0x58)?0xc8:0x98));
        const float step=static_cast<float>(rate)*::ga2::floatFromBits(0x3c8efa34)*dt;
        const int32_t result=Common_BuildAlignRotation_C00067(gptr<float>(sp+0xb0),gptr<float>(sp+0x90),gptr<float>(destination),step);
        store<uint32_t>(data+0x58,result==0?1u:0u);
    } else {
        destination=sp+0xf0; (void)Libc_memset(gptr<void>(destination),0,0x10);
        Game_C03083(gptr<void>(destination),gptr<void>(rec));
        Game_SetFlag54IfOutOfReach_C03080(gptr<void>(rec),gptr<void>(destination));
        rec=record421(data);
        if(load<uint32_t>(rec+0x54)) { setPosition421(data); return; }
        t213vu::normalize(destination);
        auto from=vu::lqc2(sp+0x90),to=vu::lqc2(destination);
        auto dot=vu::mul<vu::XYZ>(from,from,to);
        dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
        vu::set(4,dot); vu::set(5,to);
        float cosine=vu::lane<vu::x>(dot);
        if(cosine < -1.f) cosine=-1.f; else if(!(cosine < 1.f)) cosine=1.f;
        const float angle=Libc_acosf_C05483(cosine);
        Game_StepFloat20WithLimits_C03077(dt,angle,gptr<void>(record421(data)));
        rec=record421(data);
        const uint32_t info=load<uint32_t>(rec+0x30);
        const int32_t rate=load<int32_t>(info+(load<uint32_t>(rec+0x58)?0xc8:0x98));
        const float step=static_cast<float>(rate)*::ga2::floatFromBits(0x3c8efa34)*dt;
        (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0xb0),gptr<float>(sp+0x90),gptr<float>(destination),step);
    }
    const uint32_t model=load<uint32_t>(data+4);
    t35vu::multiplyRows(model+0x10,sp+0xb0,model+0x10,4);
    t35vu::multiplyRows(data+0x10,sp+0xb0,data+0x10,4);
    setPosition421(data);
}
}
// orig mugen-1 0x1d7200, eigou-1 0x1deab8, eigou-2 0x1d7d98; cluster C03123
// Update a recorded shot's collision, steering and lifetime.
// UNVERIFIED: collision, steering and callback register state need integrated comparison.
void C03123(gptr<void> self,float dt) {
    ::ga2::GuestFrame frame(0x140); for(unsigned i=0;i<5;++i) w114::save(frame,0x100+8*i,16+i); w114::save(frame,0x128,31);
    const uint32_t sp=frame.addr(),data=self.addr+0x60; auto *ctx=::ga2::g_env.ctx; store<float>(sp+0x130,ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<5;++i) ::ga2::abi::setScalarReg(c->r[16+i],load<uint64_t>(sp+0x100+8*i)); ::ga2::abi::setScalarReg(c->r[31],load<uint64_t>(sp+0x128)); c->f[20]=load<float>(sp+0x130);} } restore{sp};
    ctx->f[20]=dt; live421(16,data); live421(20,self.addr);
    uint32_t rec=record421(data),owner=load<uint32_t>(rec+0x28);
    if(!load<uint32_t>(owner+0x160)) return;
    if(!load<uint32_t>(rec+0x50)) (void)probe421(data,sp);
    rec=record421(data);
    if(!load<uint32_t>(rec+0x50)) move421(data,sp,dt);
    else C03078(gptr<void>(rec));
    rec=record421(data);
    const uint32_t info=load<uint32_t>(rec+0x30);
    const float limit=load<float>(info+(load<uint32_t>(rec+0x58)?0xc4:0x34));
    if(limit<=load<float>(rec+0x24)) { store<uint32_t>(rec+0x50,1); C03079(gptr<void>(rec)); }
    rec=record421(data); store<float>(rec+0x24,load<float>(rec+0x24)+dt);
    if(load<uint32_t>(rec+0x50)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
