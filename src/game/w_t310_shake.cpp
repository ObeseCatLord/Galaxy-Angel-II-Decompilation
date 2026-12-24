#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t fw310=0x2d3be4u, sys310=0x2cca6cu, root310=0x2b6640u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t fw310=0x2d56e4u, sys310=0x2ce58cu, root310=0x2b8140u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t fw310=0x2f01e4u, sys310=0x2e8fbcu, root310=0x2d2b40u, index310=0x450u, planes310=0x470u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t fw310=0x2fe2e4u, sys310=0x2f7070u, root310=0x2e0bc0u, index310=0x4f0u, planes310=0x510u;
#else
constexpr uint32_t fw310=0x2f12a4u, sys310=0x2ea06cu, root310=0x2d3bc0u, index310=0x450u, planes310=0x470u;
#endif
uint32_t fw()
{
    uint32_t p=load<uint32_t>(fw310);
    if (!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(fw310,p);
    }
    return p;
}
uint32_t index()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord448(gptr<void>(load<uint32_t>(sys310)));
#else
    return load<uint32_t>(load<uint32_t>(sys310)+index310);
#endif
}
uint32_t camera()
{
    const uint32_t root=load<uint32_t>(root310);
    return load<uint32_t>(load<uint32_t>(root+0xcu)+4u*index());
}
vu::Vec transform(uint32_t matrix, vu::Vec v)
{
    const vu::Vec a=vu::lqc2(matrix), b=vu::lqc2(matrix+0x10u),
                  c=vu::lqc2(matrix+0x20u), d=vu::lqc2(matrix+0x30u);
    auto acc=vu::mula<vu::XYZW>(vu::acc(),a,vu::bc<0>(v));
    acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(v));
    acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(v));
    vu::setAcc(acc);
    const auto result=vu::madd<vu::XYZW>(vu::reg(9),acc,d,vu::bc<3>(v));
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d); vu::set(8,v); vu::set(9,result);
    return result;
}
void saveShake(::ga2::GuestFrame &f)
{
    for (unsigned i=0;i<8;++i) w114::save(f,0x20u+8u*i,16u+i);
    w114::save(f,0x60u,31u);
    for (unsigned i=20;i<=24;++i)
        store<uint32_t>(f.addr()+0x68u+8u*(i-20u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[i]));
}
void shake(float dt, gptr<void> self, ::ga2::GuestFrame &f)
{
    const uint32_t s=self.addr+0x60u;
    const float period=load<float>(fw()+8u), elapsed=load<float>(s+0x50u);
    if (!(period<=elapsed)) {
        store<float>(s+0x50u,elapsed+dt);
        return;
    }
    const uint32_t cam=camera();
    if (!index()) {
        for (unsigned i=0;i<3;++i) {
            const uint32_t pos=s+4u+4u*i, prev=s+0x34u+4u*i;
            const float now=load<float>(cam+4u*i);
            store<float>(pos,load<float>(pos)-(now-load<float>(prev))*40.f);
            store<float>(prev,now);
        }
    }
    const float dx=load<float>(s+4u)-load<float>(cam),
                dy=load<float>(s+8u)-load<float>(cam+4u),
                dz=load<float>(s+12u)-load<float>(cam+8u);
    const float d2=(dx*dx+dy*dy)+dz*dz;
    store<float>(f.addr(),load<float>(s+4u));
    store<float>(f.addr()+4u,load<float>(s+8u));
    store<float>(f.addr()+8u,load<float>(s+12u));
    store<float>(f.addr()+12u,1.f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t planes=load<uint32_t>(sys310)+0x460u;
#else
    const uint32_t planes=load<uint32_t>(sys310)+planes310;
#endif
    if (640000.f<d2 || !Common_TestSixPlanes(gptr<float>(planes),gptr<float>(f.addr()),::ga2::floatFromBits(0x3c23d70au))) {
        constexpr float max=2147483520.f;
        const float x=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()))*640.f/max-320.f;
        const float y=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()))*480.f/max-240.f;
        const float z=load<float>(cam+0xbcu);
        const float r=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()))*400.f/max+400.f;
        const float len=std::sqrt((x*x+y*y)+z*z);
        const float scale=::ga2::fdivS(r,len);
        const uint32_t sp=f.addr();
        const auto v=_mm_set_ps(1.f,z*scale,y*scale,x*scale);
        const auto world=transform(cam+0x60u,v);
        float lanes[4]; _mm_storeu_ps(lanes,world);
        store<float>(s+4u,lanes[0]); store<float>(s+8u,lanes[1]); store<float>(s+12u,lanes[2]);
        store<float>(sp+0x10u,lanes[0]); store<float>(sp+0x14u,lanes[1]);
        store<float>(sp+0x18u,lanes[2]); store<float>(sp+0x1cu,1.f);
        const auto local=_mm_set_ps(1.f,lanes[2],lanes[1],lanes[0]);
        const auto projected=transform(camera()+0x20u,local);
        _mm_storeu_ps(lanes,projected);
        for (unsigned row=0;row<3;++row)
            for (unsigned col=0;col<3;++col) store<float>(s+0x10u+12u*row+4u*col,lanes[col]);
        store<int32_t>(s+0x44u,1);
    }
    const int32_t idx=load<int32_t>(s+0x40u);
    store<int32_t>(s+0x40u,static_cast<int32_t>(static_cast<uint32_t>(idx)+2u)%3);
    const int32_t n=load<int32_t>(s+0x44u);
    if (n<3) store<int32_t>(s+0x44u,n+1);
    const float remaining=load<float>(s+0x50u)-load<float>(fw()+8u);
    store<float>(s+0x50u,remaining);
    store<float>(s+0x4cu,1.f<=d2 ? (std::sqrt(d2)*0.5f)/100.f : 0.5f);
    store<float>(s+0x50u,remaining+dt);
}
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x197208, mugen-2 0x198ca8; cluster C06981
void Game_UpdateViewShake_C06981(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x90u);
    saveShake(f);
    shake(dt,self,f);
}
#else
// orig mugen-1 0x1a5298, eigou-1 0x1aa828, eigou-2 0x1a5e20; cluster C02406
void Game_UpdateViewShake_C02406(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x90u);
    saveShake(f);
    shake(dt,self,f);
}
#endif
GA2_END_DISC_NS
