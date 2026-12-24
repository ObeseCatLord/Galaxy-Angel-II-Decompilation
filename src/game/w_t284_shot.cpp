// t284: update the placed shot and its model through the four original modes.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace v284=::ga2::vu0;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t mode284=0x7eb554u;
#else
constexpr uint32_t mode284=0x7ed1e4u;
#endif
void addxyz284(uint32_t dst, v284::Vec a, v284::Vec b)
{ v284::sqc2(dst,v284::add<v284::XYZ>(a,a,b)); }
v284::Vec transform694(uint32_t m,v284::Vec v)
{
    auto a=v284::lqc2(m), b=v284::lqc2(m+16u), c=v284::lqc2(m+32u), d=v284::lqc2(m+48u);
    auto acc=v284::mula<v284::XYZW>(v284::acc(),a,v284::bc<0>(v));
    acc=v284::madda<v284::XYZW>(acc,b,v284::bc<1>(v));
    acc=v284::madda<v284::XYZW>(acc,c,v284::bc<2>(v));
    auto out=v284::madd<v284::XYZW>(v284::reg(9),acc,d,v284::bc<3>(v));
    v284::set(4,a); v284::set(5,b); v284::set(6,c); v284::set(7,d); v284::set(8,v); v284::set(9,out); v284::setAcc(acc);
    return out;
}
float angle694(float angle,gptr<float> scratch)
{
    const float tau=6.28318500518798828125f, pi=3.141592502593994140625f;
    float a=Libc_modff(::ga2::fdivS(angle,tau),scratch)*tau;
    if(pi<a) a-=tau;
    else if(a<=-pi) a+=tau;
    return a;
}
}
// orig zettai 0x1870e8, mugen-2 0x188b88; cluster C06934
void Game_UpdatePlacedShot_C06934(float delta,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x120u);
    w114::save(frame,0xD0u,16u);
    w114::save(frame,0xD8u,17u);
    w114::save(frame,0xE0u,18u);
    w114::save(frame,0xE8u,19u);
    w114::save(frame,0xF0u,20u);
    w114::save(frame,0xF8u,21u);
    w114::save(frame,0x100u,22u); w114::save(frame,0x108u,w114::kRa);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x110u,ctx->f[20]); store<float>(frame.addr()+0x118u,ctx->f[21]);
    const uint32_t s=self.addr, d=s+0x60u, owner=load<uint32_t>(d+8u), sp=frame.addr();
    const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
    if(!load<uint32_t>(d+0x50u))
    {
        const uint32_t pool=load<uint32_t>(system+0x5b4u);
        const uint32_t model=Common_CloneModel_C00641(gptr<void>(system+0x5c0u),gptr<void>(load<uint32_t>(pool+0xb8u))).addr;
        store<uint32_t>(d+4u,model);
        const uint32_t anim=load<uint32_t>(model+4u);
        Axl_SetFloat_4(gptr<void>(anim),0.0f); Axl_SetWord_0(gptr<void>(anim),1u);
        store<uint32_t>(d+0x50u,1u);
    }
    else
    {
        const uint32_t model=load<uint32_t>(d+4u);
        EffectModelAnimUpdate(gptr<void>(model),delta); Common_UpdateObjectFrames(gptr<void>(model));
        const uint32_t anim=load<uint32_t>(model+4u);
        if(!Axl_GetBit0OfWord0(gptr<void>(anim)))
        { Axl_SetFloat_4(gptr<void>(anim),0.0f); Axl_SetWord_0(gptr<void>(anim),1u); }
    }
    const uint32_t mode=load<uint32_t>(mode284);
    const uint32_t index=load<uint32_t>(d+0x20u), model=load<uint32_t>(owner+0x984u+4u*index), pos=model+0xc0u;
    if(mode==0u)
    {
        const float tau=6.28318500518798828125f;
        ::ga2::store128(sp,::ga2::load128(d+0x10u));
        float angle=load<float>(d+0x5cu);
        if(Libc_sinf(angle694(angle,gptr<float>(sp+0x20u)))==0.0f && tau<=angle)
        { angle=0.0f; store<float>(d+0x5cu,angle); }
        const float wave=Libc_sinf(angle694(angle,gptr<float>(sp+0x20u)));
        auto v=v284::lqc2(d+0x60u); v=v284::mul<v284::XYZW>(v,v,v284::bc<0>(v284::qmtc2AfterMfc1(wave,25)));
        v284::sqc2(sp+0x10u,v);
        store<float>(d+0x5cu,angle+delta*3.141592502593994140625f);
        v=v284::add<v284::XYZW>(v,v,v284::lqc2(sp)); v284::sqc2(sp,v);
        v=transform694(owner+0x710u,v); v284::sqc2(sp,v);
        addxyz284(pos,v284::lqc2(owner+0x180u),v);
        ::ga2::store128(load<uint32_t>(d+4u)+0x40u,::ga2::load128(pos));
    }
    else if(mode==1u)
    {
        if(!load<uint32_t>(d+0x58u))
        {
            const uint32_t shot=C00059(0x240u).addr;
            const uint32_t params[]={0x41700000u,0x80u,0xffu,0x80u,1u,1u,0x10u,8u,0x3d4cccccu,0u,3u,0x447a0000u,0x42480000u};
            for(unsigned i=0;i<13;++i) store<uint32_t>(sp+0x30u+4u*i,params[i]);
            Game_ConstructShotObject_C01900(gptr<void>(shot),gptr<const void>(sp+0x30u),static_cast<uint64_t>(model+0x90u),0u);
            store<uint32_t>(d+0x54u,shot); Game_ResetMatrixBuffers(gptr<void>(shot));
            store<float>(shot+0x218u,1.0f); Game_SetMatrixWithParent(gptr<void>(shot),gptr<void>(model+0x90u),0.0f);
            store<uint32_t>(d+0x58u,1u);
        }
        ::ga2::store128(d+0x30u,::ga2::load128(pos));
        const bool special=load<uint32_t>(owner+0x168u)==load<uint32_t>(system+0x544u) && load<uint32_t>(owner+0xaacu);
        if(!special)
        {
            const float speed=load<float>(owner+0x1a8u);
            for(unsigned i=0;i<3;++i) store<float>(d+0x30u+4u*i,load<float>(d+0x30u+4u*i)+load<float>(owner+0x190u+4u*i)*speed*delta);
            ::ga2::store128(d+0x40u,::ga2::load128(load<uint32_t>(owner+0x2fcu)+0x180u));
        }
        float t=load<float>(d+0x24u);
        t=t<1.0f?t+::ga2::fdivS(delta,3.0f):1.0f; store<float>(d+0x24u,t);
        auto a=v284::lqc2(d+0x30u), b=v284::lqc2(d+0x40u);
        auto diff=v284::sub<v284::XYZ>(b,b,a);
        diff=v284::mul<v284::XYZ>(diff,diff,v284::bc<0>(v284::qmtc2AfterMfc1(t,25)));
        v284::sqc2(pos,v284::add<v284::XYZ>(a,a,diff));
        const uint32_t root=load<uint32_t>(owner+0x2fcu);
        if(!special)
        {
            auto off=v284::sub<v284::XYZW>(v284::reg(4),v284::lqc2(owner+0x180u),v284::lqc2(owner+0x320u));
            addxyz284(pos,v284::lqc2(pos),off);
        }
        if(load<float>(root+0x1a8u)!=0.0f)
        {
            auto off=v284::sub<v284::XYZ>(v284::reg(4),v284::lqc2(root+0x180u),v284::lqc2(root+0x320u));
            addxyz284(pos,v284::lqc2(pos),off);
        }
        if(load<uint32_t>(d+0x58u))
        {
            Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(d+0x54u)),gptr<void>(model+0x90u),0.0f);
        }
        if(!Game_FindLinkedNodeOfKind9D_C01879(static_cast<uint64_t>(s)).addr)
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x24u),static_cast<uint64_t>(pos),self);
        if(t==1.0f) { Game_QueueTreesOfKind9D_C01878(static_cast<uint64_t>(s)); store<uint32_t>(mode284,2u); }
    }
    else if(mode==2u)
    {
        if(load<uint32_t>(d+0x58u))
        { Common_QueueTreeOfWord30_C00090(gptr<void>(load<uint32_t>(d+0x54u))); store<uint32_t>(d+0x58u,0u); }
        ::ga2::store128(pos,::ga2::load128(load<uint32_t>(owner+0x2fcu)+0x180u));
    }
    else if(mode==3u)
    {
        auto v=transform694(owner+0x710u,v284::lqc2(d+0x10u));
        v=v284::add<v284::XYZ>(v,v,v284::lqc2(owner+0x180u));
        v284::sqc2(sp+0xa0u,v);
        const float k=load<float>(owner+0x1a8u)*delta;
        auto off=v284::lqc2(owner+0x190u);
        off=v284::mul<v284::XYZW>(off,off,v284::bc<0>(v284::qmtc2AfterMfc1(k,25)));
        off=v284::add<v284::XYZW>(off,v284::lqc2(pos),off);
        v284::sqc2(sp+0xb0u,off);
        float t=load<float>(d+0x24u);
        t=0.0f<t?t-::ga2::fdivS(delta,3.0f):0.0f; store<float>(d+0x24u,t);
        auto a=v284::lqc2(sp+0xa0u), b=v284::lqc2(sp+0xb0u);
        auto diff=v284::sub<v284::XYZ>(b,b,a);
        diff=v284::mul<v284::XYZ>(diff,diff,v284::bc<0>(v284::qmtc2AfterMfc1(t,25)));
        v284::sqc2(pos,v284::add<v284::XYZ>(a,a,diff));
        if(Game_FindLinkedNodeOfKind9D_C01879(static_cast<uint64_t>(s)).addr)
            Game_QueueTreesOfKind9D_C01878(static_cast<uint64_t>(s));
        if(t==0.0f) store<uint32_t>(mode284,0u);
    }

    Common_UpdateModelMotion_C00398(gptr<void>(model),load<uint32_t>(owner+0x160u)?delta:0.0f);
    if(!owner || !load<uint32_t>(owner+0x364u)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
