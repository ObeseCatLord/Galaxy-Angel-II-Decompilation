#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t415_shot_select.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t24.h"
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
uint64_t signed415(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
void copy415(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void normalize415(uint32_t address)
{
    auto v=vu::lqc2(address), length=t35vu::squaredLength(vu::reg(5),v), result=vu::reg(6);
    result=t35vu::normalise(v,length,result);
    vu::set(4,v); vu::set(5,length); vu::set(6,result); vu::sqc2(address,result);
}
float dot415(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first), b=vu::lqc2(second);
    a=vu::mul<vu::XYZ>(a,a,b); a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b); t35vu::setGprLow(25,vu::bits(vu::lane<vu::x>(a)));
    return vu::lane<vu::x>(a);
}
void scale415(uint32_t p,float factor)
{
    auto v=vu::lqc2(p), scale=t35vu::mfc1Qmtc2(25,factor);
    v=vu::mul<vu::XYZ>(v,v,vu::bc<0>(scale)); vu::set(4,v); vu::set(5,scale); vu::sqc2(p,v);
}
void forward415(uint32_t matrix,uint32_t out)
{
    store<float>(out,0.f); store<float>(out+4u,0.f); store<float>(out+8u,1.f); store<float>(out+12u,0.f);
    t35vu::multiplyRows(out,matrix,out,1);
}
void delta415(uint32_t out,uint32_t position,uint32_t target)
{
    for(unsigned i=0;i<3;++i) store<float>(out+4u*i,load<float>(target+4u*i)-load<float>(position+4u*i));
    store<float>(out+12u,1.f);
}
uint32_t handleTable415()
{
    uint32_t table=load<uint32_t>(kData_Ptr_HandleTable_t104);
    if (!table) { table=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(gptr<void>(table)); store<uint32_t>(kData_Ptr_HandleTable_t104,table); }
    return table;
}
void place415(uint32_t self,uint32_t point,uint32_t emptyIndex,uint32_t staleIndex)
{
    const uint32_t initial=load<uint32_t>(self+0xacu);
    int64_t index=emptyIndex;
    if (initial!=load<uint32_t>(kData_Word_C02395)) {
        const uint32_t table=handleTable415();
        const uint32_t effect=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self+0xacu));
        if(effect) { Game_CopyQuadwordToMember70_C02448(gptr<void>(effect),gptr<void>(point)); return; }
        index=staleIndex;
    }
    const uint32_t effect=Game_CreateIndexedModelTask_C02445(gptr<void>(point),index).addr;
    store<uint32_t>(self+0xacu,load<uint32_t>(effect+0x30u));
}
void remove415(uint32_t self)
{
    if (load<uint32_t>(self+0xacu)!=load<uint32_t>(kData_Word_C02395)) {
        const uint32_t table=handleTable415();
        const uint32_t effect=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self+0xacu));
        if (effect) Common_QueueTreeOfWord30_C00090(gptr<void>(effect));
    }
}
void launch415(uint32_t self,uint32_t sp,uint32_t params,uint32_t selected)
{
    ::ga2::g_env.ctx->f[21]=1.f;
    store<float>(self+0x8cu,load<float>(params+0x14u)); store<uint32_t>(self+0x98u,1);
    forward415(load<uint32_t>(self+0x90u),sp);
    const float random=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),::ga2::floatFromBits(0x4effffff));
    store<float>(self+0xb0u,random);
    if (selected || random<=load<float>(self+0xa0u)) {
        const uint32_t target=load<uint32_t>(load<uint32_t>(self+0x84u)+0x2fcu);
        if(target) {
            delta415(sp+0x10u,self+0x6cu,target+0x180u); normalize415(sp+0x10u);
            if(::ga2::floatFromBits(0x3f733333)<=dot415(sp,sp+0x10u)) {
                delta415(sp+0x10u,self+0x6cu,target+0x180u);
                const float y=load<float>(sp+0x14u); store<float>(sp+0x14u,y>=0.f?y+0.5f:y-0.5f);
                normalize415(sp+0x10u); copy415(sp,sp+0x10u); store<uint32_t>(self+0xa4u,1);
            }
        }
    }
    scale415(sp,load<float>(params+0xcu));
    for(unsigned i=0;i<3;++i) store<float>(self+0x78u+4*i,load<float>(sp+4*i)+load<float>(self+0x6cu+4*i));
    (void)Game_CreateModelTask_C06976(gptr<void>(load<uint32_t>(kData_Word_SharedAnimB_t168)),gptr<void>(load<uint32_t>(self+0x90u)),0.f);
    Game_QueueTreesOfKind9D_C01878(signed415(self));
    Game_UpdateModelVoice_C06833(gptr<void>(0x68u),signed415(load<uint32_t>(self+0x90u)+0xc0u));
}
void probeParameters415(uint32_t self,uint32_t sp,uint32_t params,uint32_t selected)
{
    const uint32_t matrix=load<uint32_t>(self+0x90u), owner=load<uint32_t>(self+0x84u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x6cu+4*i,load<uint32_t>(matrix+0x30u+4*i));
    forward415(matrix,sp+0x20u);
    if(selected || load<float>(self+0xb0u)<=load<float>(self+0xa0u)) {
        const uint32_t target=load<uint32_t>(owner+0x2fcu);
        if(target) {
            delta415(sp+0x30u,self+0x6cu,target+0x180u);
            auto v=vu::lqc2(sp+0x30u), length=t35vu::squaredLength(vu::reg(4),v);
            const float distance=vu::sqrt(vu::lane<vu::x>(length));
            vu::set(4,length); vu::setQ(distance); ::ga2::g_env.ctx->f[20]=distance;
            normalize415(sp+0x30u);
            if(::ga2::floatFromBits(0x3f733333)<=dot415(sp+0x20u,sp+0x30u)) {
                scale415(sp+0x30u,load<float>(params+0xcu)); copy415(sp+0x20u,sp+0x30u);
                const float y=load<float>(sp+0x34u), oldY=load<float>(sp+0x24u);
                const float bias=::ga2::fdivS((1000.f-distance)*0.5f,500.f);
                if (0.f<=y) {
                    const uint64_t a=Libgcc_extendsfdf2(oldY), b=Libgcc_extendsfdf2(bias);
                    store<float>(sp+0x24u,Libgcc_truncdfsf2(Libgcc_adddf3(a,Libgcc_adddf3(b,0x3fe0000000000000ull))));
                } else store<float>(sp+0x24u,oldY-(bias+0.5f));
                normalize415(sp+0x20u); store<uint32_t>(self+0xa4u,1);
            }
        }
    }
    scale415(sp+0x20u,load<float>(params+0xcu));
    for(unsigned i=0;i<3;++i) {
        const float start=load<float>(self+0x6cu+4*i), end=start+load<float>(sp+0x20u+4*i);
        store<float>(self+0x78u+4*i,end); store<float>(sp+0x40u+4*i,start); store<float>(sp+0x50u+4*i,end);
    }
    store<float>(sp+0x4cu,1.f); store<float>(sp+0x5cu,1.f);
    for(uint32_t o=0x60u;o<=0x7cu;o+=4u) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x70u,2); store<uint32_t>(sp+0x60u,load<uint32_t>(params));
    store<uint32_t>(sp+0x64u,load<uint32_t>(owner+0x168u));
}
void impact415(uint32_t self,uint32_t sp,uint32_t target,uint32_t selected)
{
    if(load<uint32_t>(self+0x9cu)) {
        store<uint32_t>(sp+0xa0u,load<uint32_t>(target+0x168u));
        store<uint32_t>(sp+0xa4u,load<uint32_t>(sp+0x60u)); store<uint32_t>(sp+0xa8u,load<uint32_t>(sp+0x64u));
        store<uint32_t>(sp+0xb0u,1);
        Game_StepUnitEntry_C06808(gptr<void>(game415()),gptr<int32_t>(sp+0xa0u));
        if(load<uint32_t>(target+0x364u) && load<int32_t>(target+0x1d0u)>0) {
            const int32_t health=load<int32_t>(target+0x1d0u), maximum=load<int32_t>(target+0x1ccu);
            const int32_t threshold=static_cast<int32_t>(static_cast<uint32_t>(maximum)*30u)/100;
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(target),health<threshold?0xdu:0xcu);
        }
        const uint32_t owner=load<uint32_t>(self+0x84u);
        if(owner && load<uint32_t>(owner+0x364u) && load<int32_t>(owner+0x1d0u)>0)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11u);
    }
    store<uint32_t>(self+0x9cu,0);
    if(selected) {
        for(unsigned i=0;i<3;++i) {
            const uint32_t v=load<uint32_t>(sp+0x80u+4*i); store<uint32_t>(self+0x78u+4*i,v); store<uint32_t>(sp+0xc0u+4*i,v);
        }
        store<float>(sp+0xccu,1.f);
        auto p=vu::lqc2(sp+0xc0u), origin=vu::lqc2(load<uint32_t>(self+0x90u)+0x30u);
        p=vu::sub<vu::XYZ>(p,p,origin); vu::set(4,p); vu::set(5,origin); vu::sqc2(sp+0xc0u,p);
        copy415(sp+0xd0u,sp+0xc0u); normalize415(sp+0xd0u); scale415(sp+0xd0u,10.f);
        p=vu::lqc2(sp+0xc0u); auto d=vu::lqc2(sp+0xd0u);
        p=vu::sub<vu::XYZ>(p,p,d); vu::set(4,p); vu::set(5,d); vu::sqc2(sp+0xc0u,p);
        origin=vu::lqc2(load<uint32_t>(self+0x90u)+0x30u);
        p=vu::add<vu::XYZ>(p,p,origin); vu::set(4,p); vu::set(5,origin); vu::sqc2(sp+0xc0u,p);
        place415(self,sp+0xc0u,0x34u,0x0cu);
    } else {
        const float radius=Game_GetFloatByRange168(gptr<void>(target))*load<float>(target+0x7ecu);
        auto end=vu::lqc2(sp+0x50u), start=vu::lqc2(sp+0x40u);
        auto direction=vu::sub<vu::XYZW>(end,end,start);
        vu::set(4,direction); vu::set(5,start); vu::sqc2(sp+0xf0u,direction); normalize415(sp+0xf0u);
        if(Common_RaySphereNearIntersection_C00070(radius,gptr<void>(sp+0xe0u),gptr<const void>(target+0x180u),gptr<const void>(sp+0x40u),gptr<void>(sp+0xf0u))) {
            for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x78u+4*i,load<uint32_t>(sp+0xe0u+4*i));
            place415(self,sp+0xe0u,0x0cu,0x34u);
        }
    }
}
}

// orig zettai 0x194e70, mugen-2 0x196910; cluster C06967
// Update the model-linked shot, aim, probe and impact effects.
// UNVERIFIED: launch, aimed and impact paths need original comparison.
void C06967(gptr<void> self,float dt)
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
    const uint32_t params=t415::selectShotParameters(s,4,selected,state);
    if(state==0) {
        if(load<int32_t>(load<uint32_t>(s+0x88u)+0x8cu)<=0) { Common_QueueTreeOfWord30_C00090(self); return; }
        const uint32_t model=load<uint32_t>(s+0x64u), matrix=load<uint32_t>(s+0x90u);
        const auto a=::ga2::load128(matrix), b=::ga2::load128(matrix+0x10u), c=::ga2::load128(matrix+0x20u), d=::ga2::load128(matrix+0x30u);
        ::ga2::store128(model+0x10u,a); ::ga2::store128(model+0x20u,b); ::ga2::store128(model+0x30u,c); ::ga2::store128(model+0x40u,d);
        ctx->f[20]=0.f;
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64u)),::ga2::fdivS(dt*1.5f,load<float>(params+0x10u)));
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64u)));
        if(load<float>(s+0x8cu)<=0.f) { launch415(s,sp,params,selected); return; }
    } else if(state==1) {
        probeParameters415(s,sp,params,selected);
        const uint32_t hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game415()),gptr<void>(sp+0x40u));
        if(hit) impact415(s,sp,hit,selected);
        if(load<float>(s+0x8cu)<=0.f) {
            if(selected) remove415(s);
            Common_QueueTreeOfWord30_C00090(self);
        }
    }
    store<float>(s+0x8cu,load<float>(s+0x8cu)-ctx->f[21]);
}
#endif
GA2_END_DISC_NS
