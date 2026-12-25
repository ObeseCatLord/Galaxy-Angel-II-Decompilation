#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t415_shot_select.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t415.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
uint32_t game415() { return load<uint32_t>(kData_Ptr_Game_t200); }
uint64_t signed415(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void copy415(uint32_t out,uint32_t in) { ::ga2::store128(out,::ga2::load128(in)); }
void normal415(uint32_t address)
{
    auto v=vu::lqc2(address), length=t35vu::squaredLength(vu::reg(5),v), normalized=vu::reg(6);
    normalized=t35vu::normalise(v,length,normalized);
    vu::set(4,v); vu::set(5,length); vu::set(6,normalized); vu::sqc2(address,normalized);
}
float dot415(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first), b=vu::lqc2(second);
    a=vu::mul<vu::XYZ>(a,a,b); a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b); t35vu::setGprLow(25,vu::bits(vu::lane<vu::x>(a)));
    return vu::lane<vu::x>(a);
}
void scale415(uint32_t address,float factor)
{
    auto a=vu::lqc2(address), b=t35vu::mfc1Qmtc2(25,factor);
    a=vu::mul<vu::XYZ>(a,a,vu::bc<0>(b)); vu::set(4,a); vu::set(5,b); vu::sqc2(address,a);
}
void forward415(uint32_t matrix,uint32_t output)
{
    store<float>(output,0.f); store<float>(output+4,0.f); store<float>(output+8,1.f); store<float>(output+12,0.f);
    t35vu::multiplyRows(output,matrix,output,1);
}
void delta415(uint32_t out,uint32_t position,uint32_t target)
{
    for(unsigned i=0;i<3;++i) store<float>(out+4*i,load<float>(target+4*i)-load<float>(position+4*i));
    store<float>(out+12,1.f);
}
uint32_t handleTable415()
{
    uint32_t table=load<uint32_t>(kData_Ptr_HandleTable_t104);
    if (!table) {
        table=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kData_Ptr_HandleTable_t104,table);
    }
    return table;
}
void placeEffect415(uint32_t self,uint32_t point)
{
    const uint32_t handle=load<uint32_t>(self+0xa4u);
    if (handle!=load<uint32_t>(kData_Word_C06955_EmptyHandle_t415)) {
        const uint32_t table=handleTable415();
        const uint32_t object=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self+0xa4u));
        if (object) { Game_CopyQuadwordToMember70_C02448(gptr<void>(object),gptr<void>(point)); return; }
    }
    const uint32_t created=Game_CreateIndexedModelTask_C02445(gptr<void>(point),12).addr;
    store<uint32_t>(self+0xa4u,load<uint32_t>(created+0x30u));
}
void removeEffect415(uint32_t self)
{
    const uint32_t handle=load<uint32_t>(self+0xa4u);
    if (handle!=load<uint32_t>(kData_Word_C06955_EmptyHandle_t415)) {
        const uint32_t table=handleTable415();
        const uint32_t object=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self+0xa4u));
        if (object) Common_QueueTreeOfWord30_C00090(gptr<void>(object));
    }
}
void launch415(uint32_t self,uint32_t sp,uint32_t params,uint32_t selected)
{
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[21]=1.f;
    store<float>(self+0x88u,load<float>(params+0x14u)); store<uint32_t>(self+0x94u,1);
    const uint32_t matrix=load<uint32_t>(self+0x8cu);
    forward415(matrix,sp);
    const float random=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),::ga2::floatFromBits(0x4effffff));
    store<float>(self+0xa8u,random);
    if (selected || random<=load<float>(self+0x9cu)) {
        const uint32_t target=load<uint32_t>(load<uint32_t>(self+0x80u)+0x2fcu);
        if (target) {
            delta415(sp+0x10u,self+0x68u,target+0x180u);
            normal415(sp+0x10u);
            if (::ga2::floatFromBits(0x3f733333)<=dot415(sp,sp+0x10u)) {
                delta415(sp+0x10u,self+0x68u,target+0x180u);
                const float y=load<float>(sp+0x14u);
                store<float>(sp+0x14u,y>=0.f?y+0.5f:y-0.5f);
                normal415(sp+0x10u); copy415(sp,sp+0x10u); store<uint32_t>(self+0xa0u,1);
            }
        }
    }
    scale415(sp,load<float>(params+0xcu));
    for(unsigned i=0;i<3;++i) store<float>(self+0x74u+4*i,load<float>(sp+4*i)+load<float>(self+0x68u+4*i));
    (void)Game_CreateIndexedModelTask_C06979(0x36,gptr<void>(load<uint32_t>(self+0x8cu)),0.f);
    Game_QueueTreesOfKind9D_C01878(signed415(self));
    Game_UpdateModelVoice_C06833(gptr<void>(0x66u),signed415(load<uint32_t>(self+0x8cu)+0xc0u));
}
void calculatePath415(uint32_t self,uint32_t sp,uint32_t params,uint32_t selected)
{
    const uint32_t matrix=load<uint32_t>(self+0x8cu), owner=load<uint32_t>(self+0x80u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x68u+4*i,load<uint32_t>(matrix+0x30u+4*i));
    forward415(matrix,sp+0x20u);
    if (selected || load<float>(self+0xa8u)<=load<float>(self+0x9cu)) {
        const uint32_t target=load<uint32_t>(owner+0x2fcu);
        if (target) {
            delta415(sp+0x30u,self+0x68u,target+0x180u);
            auto v=vu::lqc2(sp+0x30u), length=t35vu::squaredLength(vu::reg(4),v);
            const float distance=vu::sqrt(vu::lane<vu::x>(length));
            vu::set(4,length); vu::setQ(distance); ::ga2::g_env.ctx->f[20]=distance;
            normal415(sp+0x30u);
            if (::ga2::floatFromBits(0x3f733333)<=dot415(sp+0x20u,sp+0x30u)) {
                scale415(sp+0x30u,load<float>(params+0xcu)); copy415(sp+0x20u,sp+0x30u);
                const float y=load<float>(sp+0x34u), oldY=load<float>(sp+0x24u);
                const float bias=::ga2::fdivS((1000.f-distance)*0.5f,500.f);
                if (0.f<=y) {
                    const uint64_t a=Libgcc_extendsfdf2(oldY), b=Libgcc_extendsfdf2(bias);
                    store<float>(sp+0x24u,Libgcc_truncdfsf2(Libgcc_adddf3(a,Libgcc_adddf3(b,0x3fe0000000000000ull))));
                } else store<float>(sp+0x24u,oldY-(bias+0.5f));
                normal415(sp+0x20u); store<uint32_t>(self+0xa0u,1);
            }
        }
    }
    scale415(sp+0x20u,load<float>(params+0xcu));
    for(unsigned i=0;i<3;++i) {
        const float position=load<float>(self+0x68u+4*i);
        const float end=position+load<float>(sp+0x20u+4*i);
        store<float>(sp+0x40u+4*i,position); store<float>(sp+0x50u+4*i,end);
        store<float>(self+0x74u+4*i,end);
    }
    store<float>(sp+0x4cu,1.f); store<float>(sp+0x5cu,1.f);
    for(uint32_t off=0x60;off<=0x7c;off+=4) store<uint32_t>(sp+off,0);
    store<uint32_t>(sp+0x70u,2);
    store<uint32_t>(sp+0x60u,load<uint32_t>(self+0x98u)?load<uint32_t>(params):0);
    store<uint32_t>(sp+0x64u,load<uint32_t>(owner+0x168u));
}
void hit415(uint32_t self,uint32_t sp,uint32_t hit,uint32_t selected)
{
    const uint32_t owner=load<uint32_t>(self+0x80u);
    if (load<uint32_t>(self+0x98u)) {
        store<uint32_t>(sp+0xa0u,load<uint32_t>(hit+0x168u));
        store<uint32_t>(sp+0xa4u,load<uint32_t>(sp+0x60u));
        store<uint32_t>(sp+0xa8u,load<uint32_t>(sp+0x64u)); store<uint32_t>(sp+0xb0u,1);
        Game_StepUnitEntry_C06808(gptr<void>(game415()),gptr<int32_t>(sp+0xa0u));
        if (load<uint32_t>(hit+0x364u) && load<int32_t>(hit+0x1d0u)>0) {
            const int32_t health=load<int32_t>(hit+0x1d0u);
            const int32_t maximum=load<int32_t>(hit+0x1ccu);
            const int32_t threshold=static_cast<int32_t>(static_cast<uint32_t>(maximum)*30u)/100;
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(hit),health<threshold?0xdu:0xcu);
        }
        const uint32_t currentOwner=load<uint32_t>(self+0x80u);
        if (currentOwner && load<uint32_t>(currentOwner+0x364u) && load<int32_t>(currentOwner+0x1d0u)>0)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(currentOwner),0x11u);
    }
    store<uint32_t>(self+0x98u,0);
    if (selected) {
        for(unsigned i=0;i<3;++i) {
            const uint32_t value=load<uint32_t>(sp+0x80u+4*i);
            store<uint32_t>(self+0x74u+4*i,value); store<uint32_t>(sp+0xc0u+4*i,value);
        }
        store<float>(sp+0xccu,1.f);
        auto p=vu::lqc2(sp+0xc0u), origin=vu::lqc2(load<uint32_t>(self+0x8cu)+0x30u);
        p=vu::sub<vu::XYZ>(p,p,origin); vu::set(4,p); vu::set(5,origin); vu::sqc2(sp+0xc0u,p);
        copy415(sp+0xd0u,sp+0xc0u); normal415(sp+0xd0u); scale415(sp+0xd0u,10.f);
        p=vu::lqc2(sp+0xc0u); auto n=vu::lqc2(sp+0xd0u);
        p=vu::sub<vu::XYZ>(p,p,n); vu::set(4,p); vu::set(5,n); vu::sqc2(sp+0xc0u,p);
        origin=vu::lqc2(load<uint32_t>(self+0x8cu)+0x30u);
        p=vu::add<vu::XYZ>(p,p,origin); vu::set(4,p); vu::set(5,origin); vu::sqc2(sp+0xc0u,p);
        placeEffect415(self,sp+0xc0u);
    } else {
        const float radius=Game_GetFloatByRange168(gptr<void>(hit))*load<float>(hit+0x7ecu);
        auto end=vu::lqc2(sp+0x50u), start=vu::lqc2(sp+0x40u);
        auto direction=vu::sub<vu::XYZW>(end,end,start);
        vu::set(4,direction); vu::set(5,start); vu::sqc2(sp+0xf0u,direction); normal415(sp+0xf0u);
        if (Common_RaySphereNearIntersection_C00070(radius,gptr<void>(sp+0xe0u),gptr<const void>(hit+0x180u),gptr<const void>(sp+0x40u),gptr<void>(sp+0xf0u))) {
            for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x74u+4*i,load<uint32_t>(sp+0xe0u+4*i));
            placeEffect415(self,sp+0xe0u);
        }
    }
    (void)owner;
}
}

// orig zettai 0x1911d0, mugen-2 0x192c70; cluster C06955
// Update the position-linked shot and its probe and model effects.
// UNVERIFIED: aimed, hit and handle-allocation paths need original comparison.
void C06955(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x150u);
    for(unsigned i=0;i<7;++i) w114::save(frame,0x100u+8u*i,16u+i);
    w114::save(frame,0x138u,w114::kRa);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x140u,ctx->f[20]); store<float>(sp+0x148u,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x140u); c->f[21]=load<float>(sp+0x148u); } } restore{sp};
    ctx->f[21]=dt;
    uint32_t selected=0,state=0;
    const uint32_t params=t415::selectShotParameters(s,0,selected,state);
    if (state==0) {
        const uint32_t matrix=load<uint32_t>(s+0x8cu), link=load<uint32_t>(s+0x84u);
        for(unsigned i=0;i<3;++i) store<uint32_t>(s+0x68u+4*i,load<uint32_t>(matrix+0x30u+4*i));
        if (load<int32_t>(link+0x8cu)<=0) { Common_QueueTreeOfWord30_C00090(self); return; }
        ctx->f[20]=0.f;
        if (load<float>(s+0x88u)<=0.f) { launch415(s,sp,params,selected); return; }
    } else if (state==1) {
        calculatePath415(s,sp,params,selected);
        const uint32_t hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game415()),gptr<void>(sp+0x40u));
        if (hit) hit415(s,sp,hit,selected);
        if (load<float>(s+0x88u)<=0.f) {
            if (selected) removeEffect415(s);
            Common_QueueTreeOfWord30_C00090(self);
        }
    }
    store<float>(s+0x88u,load<float>(s+0x88u)-ctx->f[21]);
}
#endif
GA2_END_DISC_NS
