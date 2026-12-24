// Direction-gated effect updates for the three later discs.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_FAMILY_IS(A)
namespace {
namespace vu=::ga2::vu0;
float directionDot387(uint32_t owner,uint32_t config,uint32_t sp)
{
    const uint32_t target=load<uint32_t>(config+4);
    for(unsigned i=0;i<3;++i) {
        const float delta=load<float>(owner+0x190+4*i)-load<float>(target+0x30+4*i);
        store<float>(sp+4*i,delta); store<float>(sp+0x10+4*i,delta);
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    const auto normalize=[&](uint32_t addr) {
        auto vector=vu::lqc2(addr); vu::set(4,vector);
        auto sum=vu::mul<vu::XYZ>(vu::reg(5),vector,vector);
        sum=vu::add<vu::X>(sum,sum,vu::bc<1>(sum));
        sum=vu::add<vu::X>(sum,sum,vu::bc<2>(sum));
        const float root=vu::sqrt(vu::lane<0>(sum)); vu::setQ(root);
        sum=vu::addq<vu::X>(sum,vu::reg(0),root); vu::set(5,sum);
        vu::setQ(vu::div(vu::lane<3>(vu::reg(0)),vu::lane<0>(sum)));
        auto normal=vu::sub<vu::XYZW>(vu::reg(6),vu::reg(0),vu::reg(0));
        normal=vu::mulq<vu::XYZ>(normal,vector,vu::q()); vu::set(6,normal); vu::sqc2(addr,normal);
    };
    normalize(sp+0x10);
    const uint32_t source=(load<uint32_t>(config+4)+0x20)&~15u;
    for(unsigned i=0;i<4;++i) store<uint32_t>(sp+0x20+4*i,load<uint32_t>(source+4*i));
    store<float>(sp+0x2c,1.f);
    normalize(sp+0x20);
    auto a=vu::lqc2(sp+0x10), b=vu::lqc2(sp+0x20);
    vu::set(4,a); vu::set(5,b);
    auto dot=vu::mul<vu::XYZ>(a,a,b);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot));
    dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot)); vu::set(4,dot);
    return vu::lane<0>(dot);
}
}
#endif
// orig mugen-1 0x18b8c8, eigou-1 0x190f60, eigou-2 0x18c3e8; cluster C02160
void C02160(gptr<void> self,gptr<void> owner,gptr<void> config,gptr<void> source)
{
#if !GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x50);
    w114::save(f,0x30,16); w114::save(f,0x38,17); w114::save(f,0x40,31);
    const float dot=directionDot387(owner.addr,config.addr,f.addr());
    if(dot<0.75f) return;
    Game_CreateRandomPointVector_C02153(self,config,source);
    const int32_t random=static_cast<int32_t>(Common_RandomNext31());
    const float range=load<float>(source.addr+0x10);
    const float base=load<float>(source.addr+0xc);
    const float old=load<float>(config.addr+0x10);
    const float offset=::ga2::fdivS(range*static_cast<float>(random),::ga2::floatFromBits(0x4effffffu));
    store<float>(config.addr+0x10,old+(base+offset));
#else
    (void)self; (void)owner; (void)config; (void)source;
#endif
}
// orig mugen-1 0x18bbd0, eigou-1 0x191268, eigou-2 0x18c6f0; cluster C02162
void C02162(float value,float elapsed,gptr<void> self,gptr<void> owner,gptr<void> config,gptr<void> source)
{
#if !GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x50);
    w114::save(f,0x30,16); w114::save(f,0x38,17); w114::save(f,0x40,31);
    if(!(value<=load<float>(source.addr+0xc)) || !(load<float>(source.addr+0x10)<=value)) return;
    const float timer=load<float>(config.addr+0x10);
    if(!(timer<=0.f) || !load<uint32_t>(config.addr+4)) {
        store<float>(config.addr+0x10,timer-elapsed);
        return;
    }
    if(directionDot387(owner.addr,config.addr,f.addr())<0.75f) return;
    Game_CreateRandomPointModel_C02158(self,config,source);
    store<float>(config.addr+0x10,load<float>(config.addr+0x10)+load<float>(source.addr+8));
#else
    (void)value; (void)elapsed; (void)self; (void)owner; (void)config; (void)source;
#endif
}
GA2_END_DISC_NS
