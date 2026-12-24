// t305: COCTrickFlyer state dispatch and transform update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include "ga2/vu0.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    namespace vu=::ga2::vu0;
    struct SavedF20
    {
        uint32_t bits;
        explicit SavedF20(uint32_t addr):bits(::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]))
        { store<uint32_t>(addr,bits); }
        ~SavedF20() { ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(bits); }
    };
    void normalize305(uint32_t addr)
    {
        using vu::bc;
        const vu::Vec v=vu::lqc2(addr);
        vu::set(4,v);
        vu::Vec t=vu::mul<vu::XYZ>(vu::reg(5),v,v);
        t=vu::add<vu::X>(t,t,bc<vu::y>(t));
        t=vu::add<vu::X>(t,t,bc<vu::z>(t));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(t)));
        t=vu::addq<vu::X>(t,vu::reg(0),vu::q());
        vu::set(5,t);
        vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)),vu::lane<vu::x>(t)));
        vu::Vec out=vu::sub<vu::XYZW>(vu::reg(6),vu::reg(0),vu::reg(0));
        out=vu::mulq<vu::XYZ>(out,v,vu::q());
        vu::set(6,out); vu::sqc2(addr,out);
    }
}

// orig zettai 0x177668, mugen-1 0x182308, mugen-2 0x179108, eigou-1 0x186228, eigou-2 0x182e28; cluster C02014
// Finish the shot, dispatch its state method, and update the transform unless the state forbids it.
void COCTrickFlyer_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    SavedF20 saved(frame.addr()+0x18);
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x48)==3) return;
    const uint32_t target=load<uint32_t>(s+0x54);
    if(!load<uint32_t>(target+0x160)) return;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_FinishOffsetShot_C06873(self);
#else
    Game_FinishLinkedShot_C02021(self);
#endif
    constexpr uint32_t tables[]{0x2cd0c0,0x2e9648,0x2cebe0,0x2f76f8,0x2ea6f8};
    const uint32_t row=tables[GA2_DISC]+8*load<uint32_t>(s+0x48);
    const int16_t index=load<int16_t>(row+2);
    int32_t adjustment=load<int16_t>(row);
    uint32_t fn;
    if(index<0) fn=load<uint32_t>(row+4);
    else
    {
        const int16_t member=load<int16_t>(row+4);
        const uint32_t p=load<uint32_t>(s+member);
        const uint64_t entry=load<uint64_t>(p+static_cast<int32_t>(index)*8-8);
        adjustment+=static_cast<int16_t>(entry);
        fn=static_cast<uint32_t>(entry>>32);
    }
    ::ga2::call<void(gptr<void>,float)>(fn,gptr<void>(s+adjustment),dt);
    const uint32_t state=load<uint32_t>(s+0x48);
    if(state==1 || state==3 || state==4) return;
    normalize305(s+0x70); normalize305(s+0x80); normalize305(s+0x90);
    store<uint32_t>(s+0x7c,0); store<uint32_t>(s+0x9c,0); store<uint32_t>(s+0x8c,0);
    Game_CopyMatrixAndUpdateModel_C02039(self,dt);
    Game_SetMatrixFromMember5C_C02042(self);
}
GA2_END_DISC_NS
