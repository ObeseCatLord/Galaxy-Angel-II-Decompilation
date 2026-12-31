#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t64.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

// orig zettai 0x1c8cd0, mugen-2 0x1ca770; cluster C07177
// Update the model position from its transform, probe for a hit, and age the queued effect.
void C07177(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0xD0u);
    w114::save(frame,0xA0u,16u); w114::save(frame,0xA8u,17u);
    w114::save(frame,0xB0u,18u); w114::save(frame,0xB8u,31u);
    const uint32_t sp=frame.addr(), s=self.addr;
    store<float>(sp+0xC0u,::ga2::g_env.ctx->f[20]);
    struct RestoreF20 { uint32_t sp; ~RestoreF20(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0xC0u); } } restore{sp};
    ::ga2::g_env.ctx->f[20]=dt;

    const uint32_t model=load<uint32_t>(s+0x64u);
    const uint32_t transform=load<uint32_t>(s+0x88u);
    ::ga2::setGpr128(25u,::ga2::load128(transform+0x20u));
    ::ga2::store128(sp,::ga2::gpr128(25u));
    const uint32_t matrix=load<uint32_t>(s+0x88u);
    const float modelX=load<float>(matrix+0x30u), modelY=load<float>(matrix+0x34u), modelZ=load<float>(matrix+0x38u);
    ::ga2::g_env.ctx->f[0]=modelZ; ::ga2::g_env.ctx->f[1]=modelY;
    store<float>(s+0x68u,modelX); store<float>(s+0x6cu,modelY); store<float>(s+0x70u,modelZ);
    store<uint32_t>(sp+0x10u,0u); store<uint32_t>(sp+0x14u,0u);
    store<float>(sp+0x18u,1.f); store<uint32_t>(sp+0x1cu,0u);

    auto vf4=vu::lqc2(matrix+0x00u), vf5=vu::lqc2(matrix+0x10u);
    auto vf6=vu::lqc2(matrix+0x20u), vf7=vu::lqc2(matrix+0x30u);
    auto vf8=vu::lqc2(sp+0x10u);
    auto acc=vu::mula<vu::XYZW>(vu::acc(),vf4,vu::bc<vu::x>(vf8));
    acc=vu::madda<vu::XYZW>(acc,vf5,vu::bc<vu::y>(vf8));
    acc=vu::madda<vu::XYZW>(acc,vf6,vu::bc<vu::z>(vf8));
    auto vf9=vu::madd<vu::XYZW>(vu::reg(9),acc,vf7,vu::bc<vu::w>(vf8));
    vu::setAcc(acc); vu::set(4,vf4); vu::set(5,vf5); vu::set(6,vf6); vu::set(7,vf7); vu::set(8,vf8); vu::set(9,vf9);
    vu::sqc2(sp+0x10u,vf9);
    const float scale=load<float>(model+0x0cu);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[25],::ga2::bitsOfFloat(scale));
    ::ga2::g_env.ctx->f[0]=scale;
    vf4=vu::lqc2(sp+0x10u);
    vf5=vu::qmtc2AfterMfc1(scale,25u);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vu::bc<vu::x>(vf5));
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(sp+0x10u,vf4);

    const float x=load<float>(s+0x68u), y=load<float>(s+0x6cu), z=load<float>(s+0x70u);
    const float px=load<float>(sp+0x10u)+x, py=load<float>(sp+0x14u)+y, pz=load<float>(sp+0x18u)+z;
    store<float>(sp+0x20u,x); store<float>(sp+0x24u,y); store<float>(sp+0x28u,z);
    store<float>(sp+0x2cu,1.f); store<float>(sp+0x30u,px); store<float>(sp+0x34u,py);
    store<float>(sp+0x38u,pz); store<float>(sp+0x3cu,1.f);
    ::ga2::g_env.ctx->f[0]=px; ::ga2::g_env.ctx->f[1]=py; ::ga2::g_env.ctx->f[2]=pz; ::ga2::g_env.ctx->f[6]=1.f;
    ::ga2::g_env.ctx->f[3]=y; ::ga2::g_env.ctx->f[4]=z; ::ga2::g_env.ctx->f[5]=x; ::ga2::g_env.ctx->f[6]=1.f;
    const uint32_t owner=load<uint32_t>(s+0x8cu);
    // Retain the endpoint on the effect before dispatching the probe.
    store<float>(s+0x74u,px); store<float>(s+0x78u,py); store<float>(s+0x7cu,pz);
    store<uint32_t>(sp+0x40u,owner?load<uint32_t>(model+0x0cu):0u);
    store<uint32_t>(sp+0x44u,load<uint32_t>(load<uint32_t>(s+0x80u)+0x168u));
    store<uint32_t>(sp+0x48u,0u); store<uint32_t>(sp+0x4cu,0u);
    store<uint32_t>(sp+0x50u,2u); store<uint32_t>(sp+0x54u,0u);
    store<uint32_t>(sp+0x58u,0u); store<uint32_t>(sp+0x5cu,0u);

    const uint32_t game=load<uint32_t>(kData_Holder_t64);
    const uint32_t mode=load<uint32_t>(game+0x54cu);
    const uint32_t hit=mode ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp+0x20u))
                            : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp+0x20u));
    // UNVERIFIED: hit handling (including C06808) and expired-entry cleanup require a real slot hit / C00090 fixture.
    if(hit!=0u) {
        if(owner!=0u && load<uint32_t>(game+0x54cu)!=0u) {
            store<uint32_t>(sp+0x80u,load<uint32_t>(hit+0x168u));
            store<uint32_t>(sp+0x84u,load<uint32_t>(sp+0x40u));
            store<uint32_t>(sp+0x88u,load<uint32_t>(sp+0x44u));
            store<uint32_t>(sp+0x8cu,load<uint32_t>(sp+0x48u));
            store<uint32_t>(sp+0x90u,0u);
            Game_StepUnitEntry_C06808(gptr<void>(game),gptr<int32_t>(sp+0x80u));
        }
        store<uint32_t>(s+0x8cu,0u);
    }
    float timer=load<float>(s+0x84u);
    ::ga2::g_env.ctx->f[1]=timer; ::ga2::g_env.ctx->f[0]=0.f;
    if(timer<=0.f) {
        Common_QueueTreeOfWord30_C00090(self);
        timer=load<float>(s+0x84u);
    }
    ::ga2::g_env.ctx->f[0]=timer-dt;
    store<float>(s+0x84u,timer-dt);
}
GA2_END_DISC_NS
#endif
