#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t23.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t targetOffset=0x360, matrixOffset=0x870, modelsOffset=0xb64;
constexpr uint32_t modeOffset=0xb90, countOffset=0xb94, doneOffset=0xb98;
constexpr uint32_t activeOffset=0x3ec, radiusOffset=0x964, tableOffset=0x728, poolsOffset=0x734;
constexpr uint32_t protectedKind=0x14;
#else
constexpr uint32_t targetOffset=0x340, matrixOffset=0x780, modelsOffset=0xa64;
constexpr uint32_t modeOffset=0xa90, countOffset=0xa94, doneOffset=0xa98;
constexpr uint32_t activeOffset=0x3bc, radiusOffset=0x85c, tableOffset=0x664, poolsOffset=0x670;
constexpr uint32_t protectedKind=0x0a;
#endif
constexpr float tau=6.28318500518798828125f, pi=3.141592502593994140625f;
uint64_t sx403(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
void copyQuad403(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void copyMatrix403(uint32_t dst,uint32_t src) { for(uint32_t i=0;i<0x40;i+=0x10) copyQuad403(dst+i,src+i); }
uint32_t handles403()
{
    uint32_t table=load<uint32_t>(kData_Ptr_HandleTable_t104);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kData_Ptr_HandleTable_t104,table);
    }
    return table;
}
void vectorAdd403(uint32_t dst,uint32_t left,uint32_t right,bool all)
{
    const auto a=vu::lqc2(left), b=vu::lqc2(right);
    const auto result=all?vu::add<vu::XYZW>(a,a,b):vu::add<vu::XYZ>(a,a,b);
    vu::set(4,result); vu::set(5,b); vu::sqc2(dst,result);
}
void interpolate403(uint32_t dst,uint32_t start,uint32_t end,float amount)
{
    auto a=vu::lqc2(start), b=vu::lqc2(end);
    auto factor=t35vu::mfc1Qmtc2(25,amount);
    b=vu::sub<vu::XYZ>(b,b,a);
    b=vu::mul<vu::XYZ>(b,b,vu::bc<vu::x>(factor));
    a=vu::add<vu::XYZ>(a,a,b);
    vu::set(4,a); vu::set(5,b); vu::set(6,factor); vu::sqc2(dst,a);
}
void rotateOffset403(uint32_t matrix,uint32_t destination,float angle,float scale)
{
    t35vu::makeIdentity(matrix);
    sceVu0RotMatrixZ(gptr<float>(matrix),gptr<float>(matrix),angle);
    copyQuad403(destination,matrix+0x10);
    t213vu::scale(destination,scale,destination);
    store<float>(destination+8,15.0f);
}
float wrappedSin403(float angle,uint32_t scratch)
{
    float value=Libc_modff(::ga2::fdivS(angle,tau),gptr<float>(scratch))*tau;
    if(pi<value) value-=tau;
    else if(value<=-pi) value+=tau;
    return Libc_sinf(value);
}
float lengthBetween403(uint32_t a,uint32_t b)
{
    auto v4=vu::lqc2(a), v5=vu::lqc2(b);
    v5=vu::sub<vu::XYZ>(v5,v4,v5);
    v5=t35vu::squaredLength(v5,v5);
    vu::set(4,v4); vu::set(5,v5); vu::setQ(vu::sqrt(vu::lane<vu::x>(v5)));
    return vu::q();
}
void normalise403(uint32_t address)
{
    auto v4=vu::lqc2(address), v5=t35vu::squaredLength(vu::reg(5),v4), v6=vu::reg(6);
    v6=t35vu::normalise(v4,v5,v6);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::sqc2(address,v6);
}
void hitEffect403(uint32_t sp)
{
    auto direction=vu::lqc2(sp+0xe0), old=vu::lqc2(sp+0xa0);
    direction=vu::sub<vu::XYZW>(direction,direction,old);
    vu::set(4,direction); vu::set(5,old); vu::sqc2(sp+0x1f0,direction);
    if(!(0.0f<t213vu::length(sp+0x1f0))) return;
    (void)Libc_memset(gptr<void>(sp+0x200),0,0x10);
    store<float>(sp+0x204,-1.0f);
    copyQuad403(sp+0xd0,sp+0x1f0);
    t213vu::cross(sp+0x1f0,sp+0x200,sp+0xb0);
    t213vu::cross(sp+0xb0,sp+0xd0,sp+0xc0);
    normalise403(sp+0xb0); normalise403(sp+0xc0); normalise403(sp+0xd0);
    (void)Game_NewIndexedCloneSprite_C02403(0x49,gptr<const void>(sp+0xb0),0,1,1,0.f,0.f,0.f);
}
void checkCollision403(uint32_t owner,uint32_t target,uint32_t data,uint32_t sp)
{
    auto *ctx=::ga2::g_env.ctx;
    const float radius=Game_GetFloatByState16C(gptr<void>(target))*load<float>(target+radiusOffset);
    ctx->f[20]=radius;
    Game_ComputeObjectPoint(gptr<void>(target),gptr<void>(sp+0x150));
    if(radius<lengthBetween403(sp+0x150,sp+0xe0)) {
        store<uint32_t>(owner+doneOffset,0); return;
    }
    ctx->f[20]=0.0f;
    for(uint32_t off=0x180;off<=0x1a0;off+=4) store<uint32_t>(sp+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x1a4,0);
#endif
    store<uint32_t>(sp+0x190,2); store<uint32_t>(sp+0x194,1); store<uint32_t>(sp+0x198,1);
    copyQuad403(sp+0x160,sp+0xa0); copyQuad403(sp+0x170,sp+0xe0);
    store<uint32_t>(sp+0x180,0x5dc);
    store<uint32_t>(sp+0x184,load<uint32_t>(load<uint32_t>(data+0x10)+0x168));
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
    Game_ProbeThenIntersect_C01693(gptr<void>(game),gptr<void>(sp+0x160));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit || load<uint32_t>(data+0x14)==hit) { store<uint32_t>(owner+doneOffset,0); return; }
    const uint32_t kind=load<uint32_t>(hit+0x16c);
    store<uint32_t>(data+0x14,hit);
    if(kind!=protectedKind) {
        store<uint32_t>(sp+0x1d0,load<uint32_t>(hit+0x168));
        store<uint32_t>(sp+0x1d4,load<uint32_t>(sp+0x180));
        store<uint32_t>(sp+0x1d8,load<uint32_t>(sp+0x184));
        store<uint32_t>(sp+0x1dc,load<uint32_t>(sp+0x188));
        store<uint32_t>(sp+0x1e0,0);
        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)),gptr<void>(sp+0x1d0));
    }
    store<uint32_t>(data+0x14,hit);
    hitEffect403(sp);
    store<uint32_t>(owner+doneOffset,0);
}
}

// orig mugen-1 0x194088, eigou-1 0x199728, eigou-2 0x194be8; cluster C02244
// Update the orbiting shot, its outward and return paths, and its linked effects.
// UNVERIFIED: the mode and collision paths await the coordinator's synthetic comparisons.
void C02244(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x2a0);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x240+8*i,16+i);
    w114::save(frame,0x280,30); w114::save(frame,0x288,31);
    auto *ctx=::ga2::g_env.ctx;
    const uint32_t sp=frame.addr(), object=self.addr, data=object+0x60;
    store<float>(sp+0x290,ctx->f[20]); store<float>(sp+0x298,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x290); c->f[21]=load<float>(sp+0x298); } } restore{sp};
    ctx->f[21]=dt;
    store<uint32_t>(sp+0x230,object);
    const uint32_t owner=load<uint32_t>(data+0x10), ownerTable=owner+4;
    store<uint32_t>(sp+0x234,ownerTable);
    const uint32_t model=load<uint32_t>(owner+modelsOffset+4*load<uint32_t>(data+0x80));
    const uint32_t matrix=model+0x90, position=matrix+0x30;
    const uint32_t target=load<uint32_t>(owner+targetOffset);
    ctx->f[20]=load<float>(data+0x38);
    rotateOffset403(sp,data+0x20,load<float>(data+0x34),ctx->f[20]);
    if(!load<uint32_t>(data+0xb0)) {
        const uint32_t game=load<uint32_t>(kData_Ptr_Game_t200);
        const uint32_t descriptor=load<uint32_t>(load<uint32_t>(game+tableOffset)+0xa4);
        const uint32_t clone=Common_CloneModel_C00641(gptr<void>(game+poolsOffset),gptr<void>(descriptor)).addr;
        store<uint32_t>(data+4,clone);
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(clone+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data+4)+4)),2);
        store<uint32_t>(data+0xb0,1);
    } else {
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(data+4)),dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(data+4)));
    }
    uint32_t mode=load<uint32_t>(owner+modeOffset);
    if(mode==0 || mode==1) {
        copyQuad403(sp+0x40,data+0x20);
        float angle=load<float>(data+0xb8);
        ctx->f[20]=tau;
        if(wrappedSin403(angle,sp+0x60)==0.f && tau<=angle) { angle=0.f; store<float>(data+0xb8,angle); }
        const float wave=wrappedSin403(angle,sp+0x60);
        auto v=vu::lqc2(data+0xc0), factor=t35vu::mfc1Qmtc2(25,wave);
        v=vu::mul<vu::XYZW>(v,v,vu::bc<vu::x>(factor));
        vu::set(4,v); vu::set(5,factor); vu::sqc2(sp+0x50,v);
        store<float>(data+0xb8,angle+dt*pi);
        vectorAdd403(sp+0x40,sp+0x50,sp+0x40,true);
        t35vu::multiplyRows(sp+0x40,load<uint32_t>(data+0x10)+matrixOffset,sp+0x40,1);
        vectorAdd403(position,load<uint32_t>(data+0x10)+0x190,sp+0x40,false);
        store<float>(data+0x34,load<float>(data+0x30));
        store<float>(data+0x38,::ga2::floatFromBits(0x417fae14));
        copyQuad403(data+0x90,load<uint32_t>(data+0x10)+0x190);
        copyMatrix403(data+0x40,load<uint32_t>(data+0x10)+matrixOffset);
        vu::sqc2(data+0x70,vu::reg(0));
        store<uint32_t>(data+0x84,0);
        if(load<uint32_t>(owner+modeOffset)==1) {
            if(load<uint32_t>(data+0xc)==load<uint32_t>(kData_Word_C02249)) {
                const float amount=load<float>(data+0x84);
                const uint32_t effect=Game_NewIndexedCloneSprite_C02404(0x45,sx403(matrix),1,0,amount,amount,amount).addr;
                store<uint32_t>(data+0xc,load<uint32_t>(effect+0x30));
            }
            const uint32_t table=handles403();
            if(!HandleTable_GetValue(gptr<void>(table),load<uint32_t>(data+0xc))) {
                store<uint32_t>(data+0xc,load<uint32_t>(kData_Word_C02249));
                const uint32_t done=load<uint32_t>(owner+doneOffset);
                if(!(static_cast<int32_t>(done)<static_cast<int32_t>(load<uint32_t>(owner+countOffset)-1u)))
                    store<uint32_t>(owner+modeOffset,2);
                store<uint32_t>(owner+doneOffset,done+1u);
            }
        }
    } else if(mode==2) {
        copyMatrix403(sp+0x70,matrix);
        copyQuad403(data+0xa0,target+0x190);
        const float maxScale=::ga2::floatFromBits(0x42ffae14);
        ctx->f[20]=maxScale;
        store<float>(data+0x38,maxScale);
        const float nextSpin=load<float>(data+0x34)+dt*pi;
        store<float>(data+0x34,nextSpin);
        const float spin=Axl_WrapAngle(nextSpin);
        store<float>(data+0x34,spin);
        const float progress=load<float>(data+0x84);
        float scale=maxScale;
        if(::ga2::floatFromBits(0x3f4ccccc)<progress) scale=(1.f-progress)*maxScale*5.f;
        else if(progress<::ga2::floatFromBits(0x3dcccccc))
            scale=(progress*::ga2::floatFromBits(0x42dfb851))*10.f+::ga2::floatFromBits(0x417fae14);
        store<float>(data+0x38,scale); ctx->f[20]=scale;
        rotateOffset403(sp+0xf0,data+0x20,spin,scale);
        const float advanced=load<float>(data+0x84)+::ga2::fdivS(dt,1.5f);
        store<float>(data+0x84,advanced);
        const float t=1.f<advanced?1.f:advanced;
        store<float>(data+0x84,t);
        interpolate403(sp+0x130,data+0x90,data+0xa0,t);
        t35vu::multiplyRows(data+0x20,data+0x40,sp+0x140,1);
        vectorAdd403(sp+0x130,sp+0x130,sp+0x140,true);
        store<uint32_t>(sp+0x238,position);
        copyQuad403(position,sp+0x130);
        copyMatrix403(sp+0xb0,matrix);
        checkCollision403(owner,target,data,sp);
        if(!Game_FindLinkedNodeOfKind9D_C01879(sx403(object)).addr)
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x24),sx403(position),self);
        if(load<float>(data+0x84)==1.f) {
            Game_QueueTreesOfKind9D_C01878(sx403(object));
            store<uint32_t>(owner+modeOffset,3);
        }
    } else if(mode==3) {
        copyQuad403(position,data+0xa0);
        store<float>(data+0x34,load<float>(data+0x30));
        store<float>(data+0x38,::ga2::floatFromBits(0x417fae14));
        store<float>(data+0x84,1.f);
        store<uint32_t>(data+0xc,load<uint32_t>(kData_Word_C02249));
    } else if(mode==4) {
        copyQuad403(data+0x90,owner+0x190);
        const float decreased=load<float>(data+0x84)-::ga2::fdivS(dt,3.f);
        store<float>(data+0x84,decreased);
        const float t=decreased<0.f?0.f:decreased;
        store<float>(data+0x84,t);
        ctx->f[20]=1.f;
        const float eased=1.f-Axl_Sin((1.f-t)*::ga2::floatFromBits(0x3fc90fda));
        ctx->f[20]=eased;
        interpolate403(sp+0x210,data+0x90,data+0xa0,eased);
        t35vu::multiplyRows(data+0x20,load<uint32_t>(data+0x10)+matrixOffset,sp+0x220,1);
        vectorAdd403(sp+0x210,sp+0x210,sp+0x220,true);
        copyQuad403(position,sp+0x210);
        if(Game_FindLinkedNodeOfKind9D_C01879(sx403(object)).addr) Game_QueueTreesOfKind9D_C01878(sx403(object));
        if(load<float>(data+0x84)==0.f) store<uint32_t>(owner+modeOffset,0);
    }
    mode=load<uint32_t>(owner+modeOffset);
    if(mode==0 || mode==3) {
        const uint32_t visual=load<uint32_t>(data+0xb4);
        const float next=load<float>(visual+0x248)-dt*0.5f;
        store<float>(visual+0x248,next<0.f?0.f:next);
        store<float>(visual+0x24c,-1.f); store<uint32_t>(visual+0x250,0);
        const uint32_t handle=load<uint32_t>(data+8);
        if(handle!=load<uint32_t>(kData_Word_C02249)) {
            const uint32_t table=handles403();
            Common_QueueTreeOfHandle_C00102(sx403(table),load<uint32_t>(data+8));
            store<uint32_t>(data+8,load<uint32_t>(kData_Word_C02249));
        }
    } else {
        const uint32_t visual=load<uint32_t>(data+0xb4);
        store<float>(visual+0x250,1.f); store<float>(visual+0x248,1.f); store<float>(visual+0x24c,1.f);
        if(load<uint32_t>(data+8)==load<uint32_t>(kData_Word_C02249)) {
            const uint32_t effect=Game_NewIndexedCloneSprite_C02404(0x46,sx403(matrix),2,0,0.f,0.f,0.f).addr;
            store<uint32_t>(data+8,load<uint32_t>(effect+0x30));
        }
    }
    copyQuad403(load<uint32_t>(data+4)+0x40,position);
    const uint32_t currentOwner=load<uint32_t>(data+0x10);
    const float motionDt=load<uint32_t>(currentOwner+0x160)?dt:0.f;
    const uint32_t currentModel=load<uint32_t>(ownerTable+modelsOffset-4+4*load<uint32_t>(data+0x80));
    Common_UpdateModelMotion_C00398(gptr<void>(currentModel),motionDt);
    const uint32_t finalOwner=load<uint32_t>(data+0x10);
    if(!finalOwner || !load<uint32_t>(finalOwner+activeOffset)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
