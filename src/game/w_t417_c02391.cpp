#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t24.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t targetOffset=0x360, aliveOffset=0x3ec, healthOffset=0x208, radiusOffset=0x964;
#else
constexpr uint32_t targetOffset=0x340, aliveOffset=0x3bc, healthOffset=0x204, radiusOffset=0x85c;
#endif
uint32_t game() { return load<uint32_t>(kData_Ptr_ModelOwner_t197); }
gptr<void> ptr(uint32_t address) { return gptr<void>(address); }
uint64_t signedPointer(uint32_t address) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address))); }
void quad(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void normalise(uint32_t address)
{
    auto v=vu::lqc2(address), length=t35vu::squaredLength(vu::reg(5),v), result=vu::reg(6);
    result=t35vu::normalise(v,length,result);
    vu::set(4,v); vu::set(5,length); vu::set(6,result); vu::sqc2(address,result);
}
float dot(uint32_t left,uint32_t right)
{
    auto a=vu::lqc2(left), b=vu::lqc2(right);
    a=vu::mul<vu::XYZ>(a,a,b); a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b); return vu::lane<vu::x>(a);
}
void forward(uint32_t matrix,uint32_t out)
{
    store<uint32_t>(out,0); store<uint32_t>(out+4,0); store<float>(out+8,1.f); store<uint32_t>(out+12,0);
    t213vu::transform(matrix,out,out,1);
}
void targetVector(uint32_t target,uint32_t self,uint32_t out)
{
    for(unsigned i=0;i<3;++i) store<float>(out+4*i,load<float>(target+0x190+4*i)-load<float>(self+0x6c+4*i));
    store<float>(out+12,1.f);
}
bool alive(uint32_t object) { return object && load<uint32_t>(object+aliveOffset) && load<int32_t>(object+healthOffset)>0; }
void updateMarker(uint32_t self,uint32_t point,bool special)
{
    const uint32_t handle=load<uint32_t>(self+0xac);
    const uint32_t invalid=load<uint32_t>(kData_Word_C02395);
    if(handle!=invalid) {
        const uint32_t existing=HandleTable_GetValue(t104::handleTable(),handle);
        if(existing) { Game_CopyQuadwordToMember70_C02448(ptr(existing),ptr(point)); return; }
    }
    const int64_t index=handle==invalid?(special?0x2f:0xb):(special?0xb:0x2f);
    const auto created=Game_CreateIndexedModelTask_C02445(ptr(point),index);
    store<uint32_t>(self+0xac,load<uint32_t>(created.addr+0x30));
}
void startShot(uint32_t self,uint32_t sp,uint32_t settings,bool special)
{
    const uint32_t matrix=load<uint32_t>(self+0x90);
    forward(matrix,sp);
    const int32_t random=static_cast<int32_t>(Common_RandomNext31());
    const float chance=::ga2::fdivS(static_cast<float>(random),::ga2::floatFromBits(0x4effffff));
    store<float>(self+0xb0,chance);
    if(special || chance<=load<float>(self+0xa0)) {
        const uint32_t target=load<uint32_t>(load<uint32_t>(self+0x84)+targetOffset);
        if(target) {
            targetVector(target,self,sp+0x10); normalise(sp+0x10);
            if(::ga2::floatFromBits(0x3f733333)<=dot(sp,sp+0x10)) {
                targetVector(target,self,sp+0x10);
                const float y=load<float>(sp+0x14);
                store<float>(sp+0x14,y+(0.f<=y?0.5f:-0.5f));
                normalise(sp+0x10); quad(sp,sp+0x10); store<uint32_t>(self+0xa4,1);
            }
        }
    }
    t213vu::scale(sp,load<float>(settings+0xc),sp);
    for(unsigned i=0;i<3;++i) store<float>(self+0x78+4*i,load<float>(sp+4*i)+load<float>(self+0x6c+4*i));
    const int32_t descriptor=Game_C02390(load<int32_t>(load<uint32_t>(self+0x68)+8));
    (void)Game_NewCloneSprite_C02401(ptr(static_cast<uint32_t>(descriptor)),signedPointer(load<uint32_t>(self+0x90)),1,0,0.f,0.f,0.f);
    Game_QueueTreesOfKind9D_C01878(signedPointer(self));
    Game_UpdateVoiceReference_C01873(ptr(0x68),signedPointer(load<uint32_t>(self+0x90)+0x30));
}
void aimShot(uint32_t self,uint32_t sp,uint32_t settings,bool special)
{
    const uint32_t matrix=load<uint32_t>(self+0x90);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x6c+4*i,load<uint32_t>(matrix+0x30+4*i));
    forward(matrix,sp+0x20);
    if(!(special || load<float>(self+0xb0)<=load<float>(self+0xa0))) return;
    const uint32_t target=load<uint32_t>(load<uint32_t>(self+0x84)+targetOffset);
    if(!target) return;
    targetVector(target,self,sp+0x30);
    const float distance=t213vu::length(sp+0x30);
    normalise(sp+0x30);
    if(!(::ga2::floatFromBits(0x3f733333)<=dot(sp+0x20,sp+0x30))) return;
    t213vu::scale(sp+0x30,load<float>(settings+0xc),sp+0x20);
    const float delta=::ga2::fdivS((1000.f-distance)*0.5f,500.f);
    const float current=load<float>(sp+0x24);
    if(0.f<=load<float>(sp+0x34)) {
        const uint64_t value=Libgcc_extendsfdf2(current), increment=Libgcc_extendsfdf2(delta);
        store<float>(sp+0x24,Libgcc_truncdfsf2(Libgcc_adddf3(value,Libgcc_adddf3(increment,0x3fe0000000000000ull))));
    } else store<float>(sp+0x24,current-(delta+0.5f));
    normalise(sp+0x20); store<uint32_t>(self+0xa4,1);
}
void hitReaction(uint32_t self,uint32_t hit,uint32_t sp)
{
    if(load<uint32_t>(self+0x9c)) {
        store<uint32_t>(sp+0xb0,load<uint32_t>(hit+0x168));
        store<uint32_t>(sp+0xb4,load<uint32_t>(sp+0x60)); store<uint32_t>(sp+0xb8,load<uint32_t>(sp+0x64));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp+0xbc,load<uint32_t>(sp+0x68));
#endif
        store<uint32_t>(sp+0xc0,1);
        Game_TransferSlotAmount_C01654(ptr(game()),ptr(sp+0xb0));
        if(alive(hit)) {
            const int32_t health=load<int32_t>(hit+healthOffset);
            const int32_t threshold=static_cast<int32_t>(load<uint32_t>(hit+0x200)*30u)/100;
            C01941(ptr(hit),health<threshold?0xd:0xc);
        }
        const uint32_t owner=load<uint32_t>(self+0x84);
        if(alive(owner)) C01941(ptr(owner),0x11);
    }
    store<uint32_t>(self+0x9c,0);
}
void hitMarker(uint32_t self,uint32_t hit,uint32_t sp,bool special)
{
    if(!special) {
        const float radius=Game_GetFloatByState16C(ptr(hit))*load<float>(hit+radiusOffset);
        auto end=vu::lqc2(sp+0x50), start=vu::lqc2(sp+0x40);
        end=vu::sub<vu::XYZW>(end,end,start); vu::set(4,end); vu::set(5,start); vu::sqc2(sp+0x100,end);
        normalise(sp+0x100);
        if(!Common_RaySphereNearIntersection_C00070(radius,ptr(sp+0xf0),gptr<const void>(hit+0x190),gptr<const void>(sp+0x40),ptr(sp+0x100))) return;
        for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x78+4*i,load<uint32_t>(sp+0xf0+4*i));
        updateMarker(self,sp+0xf0,false);
    } else {
        for(unsigned i=0;i<3;++i) {
            const uint32_t value=load<uint32_t>(sp+0x90+4*i);
            store<uint32_t>(self+0x78+4*i,value); store<uint32_t>(sp+0xd0+4*i,value);
        }
        store<float>(sp+0xdc,1.f);
        auto v=vu::lqc2(sp+0xd0), origin=vu::lqc2(load<uint32_t>(self+0x90)+0x30);
        v=vu::sub<vu::XYZ>(v,v,origin); vu::set(4,v); vu::set(5,origin); vu::sqc2(sp+0xd0,v);
        quad(sp+0xe0,sp+0xd0); normalise(sp+0xe0); t213vu::scale(sp+0xe0,10.f,sp+0xe0);
        v=vu::lqc2(sp+0xd0); auto length=vu::lqc2(sp+0xe0);
        v=vu::sub<vu::XYZ>(v,v,length); vu::set(4,v); vu::set(5,length); vu::sqc2(sp+0xd0,v);
        v=vu::lqc2(sp+0xd0); origin=vu::lqc2(load<uint32_t>(self+0x90)+0x30);
        v=vu::add<vu::XYZ>(v,v,origin); vu::set(4,v); vu::set(5,origin); vu::sqc2(sp+0xd0,v);
        updateMarker(self,sp+0xd0,true);
    }
}
}
// orig mugen-1 0x1a2e88, eigou-1 0x1a83e0, eigou-2 0x1a3a10; cluster C02391
// Update a beam's animation, aim, collision and impact marker.
// UNVERIFIED: allocation, model and collision paths require integrated original comparison.
void C02391(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x170);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x110+8*i,16+i);
    w114::save(frame,0x150,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x158,ctx->f[20]); store<float>(sp+0x160,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x158); c->f[21]=load<float>(sp+0x160); } } restore{sp};
    ctx->f[21]=dt;
    const bool special=Game_GetSlotResult(ptr(load<uint32_t>(s+0x84)))!=0;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t settings=load<uint32_t>(s+0x68)+(special?0x28:0xc);
#else
    const uint32_t settings=load<uint32_t>(s+0x68)+(special?0x24:0xc);
#endif
    const int32_t state=load<int32_t>(s+0x98);
    store<uint32_t>(s+0xa4,0); store<int32_t>(s+0x94,state);
    if(state==0) {
        if(load<int32_t>(load<uint32_t>(s+0x88)+0x8c)<=0) { Common_QueueTreeOfWord30_C00090(self); return; }
        const uint32_t model=load<uint32_t>(s+0x64), matrix=load<uint32_t>(s+0x90);
        for(uint32_t i=0;i<0x40;i+=0x10) quad(model+0x10+i,matrix+i);
        const uint32_t frames=Axl_C04898(ptr(load<uint32_t>(model+4)));
        const float framesFloat=static_cast<int32_t>(frames)<0 ? static_cast<float>((frames>>1)|(frames&1u))*2.f : static_cast<float>(static_cast<int32_t>(frames));
        const float step=::ga2::fdivS(dt*::ga2::fdivS(framesFloat,60.f),load<float>(settings+0x10));
        ctx->f[20]=0.f;
        EffectModelAnimUpdate(ptr(load<uint32_t>(s+0x64)),step);
        Common_UpdateObjectFrames(ptr(load<uint32_t>(s+0x64)));
        if(load<float>(s+0x8c)<=0.f) {
            store<uint32_t>(s+0x8c,load<uint32_t>(settings+0x14)); store<uint32_t>(s+0x98,1);
            ctx->f[21]=1.f;
            startShot(s,sp,settings,special);
            return;
        }
        store<float>(s+0x8c,load<float>(s+0x8c)-dt);
        return;
    }
    if(state==1) {
        aimShot(s,sp,settings,special);
        t213vu::scale(sp+0x20,load<float>(settings+0xc),sp+0x20);
        for(unsigned i=0;i<3;++i) {
            const float start=load<float>(s+0x6c+4*i), end=start+load<float>(sp+0x20+4*i);
            store<float>(sp+0x40+4*i,start); store<float>(sp+0x50+4*i,end); store<float>(s+0x78+4*i,end);
        }
        store<float>(sp+0x4c,1.f); store<float>(sp+0x5c,1.f);
        for(uint32_t off=0x60;off<=0x80;off+=4) store<uint32_t>(sp+off,0);
        store<uint32_t>(sp+0x60,load<uint32_t>(settings));
        store<uint32_t>(sp+0x64,load<uint32_t>(load<uint32_t>(s+0x84)+0x168));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp+0x68,load<uint32_t>(settings+0x18)); store<uint32_t>(sp+0x84,0);
#endif
        store<uint32_t>(sp+0x70,2); store<uint32_t>(sp+0x78,1);
        const uint32_t hit=Game_FindSlotHitByProbe_C01652(ptr(game()),ptr(sp+0x40));
        if(hit) { hitReaction(s,hit,sp); hitMarker(s,hit,sp,special); }
        if(load<float>(s+0x8c)<=0.f) {
            if(special) {
                const uint32_t handle=load<uint32_t>(s+0xac);
                if(handle!=load<uint32_t>(kData_Word_C02395)) {
                    const uint32_t marker=HandleTable_GetValue(t104::handleTable(),handle);
                    if(marker) Common_QueueTreeOfWord30_C00090(ptr(marker));
                }
            }
            Common_QueueTreeOfWord30_C00090(self);
        }
    }
    store<float>(s+0x8c,load<float>(s+0x8c)-dt);
}
GA2_END_DISC_NS
#endif
