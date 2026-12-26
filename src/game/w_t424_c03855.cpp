#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t42.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
uint32_t infoManager424()
{
    uint32_t manager=load<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108);
    if(!manager) {
        manager=C00059(GA2_FAMILY_IS(A)?0x84u:0x88u).addr;
        Game_InitObject2D6308(gptr<void>(manager));
        store<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108,manager);
    }
    return manager;
}
void clampPosition424(uint32_t self)
{
    const float maxX=::ga2::floatFromBits(0x41cf3333), maxZ=::ga2::floatFromBits(0x411e6666);
    float x=load<float>(self+0x50), z=load<float>(self+0x58);
    if(!(x<maxX)) x=maxX; else if(x< -26.f) x=-26.f;
    if(!(z<maxZ)) z=maxZ; else if(z< -10.f) z=-10.f;
    store<float>(self+0x50,x); store<float>(self+0x58,z);
    const uint32_t neg=0u-load<uint32_t>(self+0x60);
    store<float>(self+0x54,static_cast<float>(static_cast<int32_t>(neg))*20.f);
}
void copyLinkedPosition424(uint32_t self)
{
    const uint32_t table=t104::handleTable().addr;
    const uint32_t handle=static_cast<uint32_t>(Game_GetWord_C03863(gptr<void>(self)));
    const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
    for(unsigned i=0;i<4;++i) store<uint64_t>(self+0x50+8*i,load<uint64_t>(object+0x50+8*i));
}
}
// orig zettai 0x1efc80, mugen-1 0x2090a8, mugen-2 0x1f1738, eigou-1 0x2156d0, eigou-2 0x209e08; cluster C03855
// Update the rambling pointer from its input children and linked position.
// UNVERIFIED: linked-handle changes and selection manager paths await integrated tests.
void AdvMode_CRamblingPointer_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x60);
    for(unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<5;++i) store<float>(frame.addr()+0x30+8*i,ctx->f[20+i]);
    struct Restore { uint32_t p; ~Restore(){ for(unsigned i=0;i<5;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(p+8*i); } } restore{frame.addr()+0x30};
    ctx->f[22]=dt;
    const uint32_t s=self.addr, input=load<uint32_t>(s+0x70);
    const uint32_t locked=Game_GetBit0OfWord48Dup(gptr<void>(load<uint32_t>(kData_Ptr_StateOwner_t104)));
    if(!locked && load<uint32_t>(s+0x78)) {
        float horizontal=0.f, vertical=0.f;
        ctx->f[23]=0.f; ctx->f[24]=0.f;
        if(Common_AnyChildSlot8_C00346(gptr<void>(input),0x1000)) horizontal=load<float>(s+0x74)*dt;
        else if(Common_AnyChildSlot8_C00346(gptr<void>(input),0x4000)) horizontal=-load<float>(s+0x74)*dt;
        if(Common_AnyChildSlot8_C00346(gptr<void>(input),0x8000)) vertical=-load<float>(s+0x74)*dt;
        else if(Common_AnyChildSlot8_C00346(gptr<void>(input),0x2000)) vertical=load<float>(s+0x74)*dt;
        ctx->f[23]=horizontal; ctx->f[24]=vertical; ctx->f[21]=8.f;
        const int32_t verticalAxis=static_cast<int32_t>(Common_BroadcastSlot40_C00353(gptr<void>(input),6));
        ctx->f[20]=40.f;
        vertical+=Common_RampAroundCentre(verticalAxis,0x28,0x10,8.f,40.f)*dt;
        ctx->f[24]=vertical;
        const int32_t horizontalAxis=static_cast<int32_t>(Common_BroadcastSlot40_C00353(gptr<void>(input),7));
        store<float>(s+0x50,load<float>(s+0x50)+vertical);
        horizontal+=-Common_RampAroundCentre(horizontalAxis,0x28,0x10,8.f,40.f)*dt;
        store<float>(s+0x58,load<float>(s+0x58)+horizontal);
        ctx->f[23]=horizontal;
        bool changed=vertical!=0.f || horizontal!=0.f;
        if(Common_AnyChildVfn10_C00347(gptr<void>(input),8)) {
            const uint32_t next=load<uint32_t>(s+0x60)+1u;
            if(static_cast<int32_t>(next)<4 && ((load<uint32_t>(s+0x7c)>>(next&31u))&1u)) {
                store<uint32_t>(s+0x60,next); changed=true; (void)Common_C00842(8);
            }
        } else if(Common_AnyChildVfn10_C00347(gptr<void>(input),2)) {
            const int32_t level=load<int32_t>(s+0x60);
            const uint32_t next=static_cast<uint32_t>(level)-1u;
            if(level>0 && ((load<uint32_t>(s+0x7c)>>(next&31u))&1u)) {
                store<uint32_t>(s+0x60,next); changed=true; (void)Common_C00842(8);
            }
        }
        const uint32_t handle=static_cast<uint32_t>(Game_GetWord_C03863(self));
        const uint32_t invalid=load<uint32_t>(kData_Word_C03854Source);
        if(handle!=invalid && changed) {
            Game_StoreWord88_C03862(self,invalid);
            const uint32_t root=load<uint32_t>(kData_Ptr_ModelSystem_t197);
            Game_SetWord_C03875(gptr<void>(load<uint32_t>(load<uint32_t>(root+0xc))),0);
        }
    }
    if(static_cast<uint32_t>(Game_GetWord_C03863(self))!=load<uint32_t>(kData_Word_C03854Source)) copyLinkedPosition424(s);
    else clampPosition424(s);
    if(!locked && load<uint32_t>(s+0x78) && Common_DispatchKeyToObjects_C00361(gptr<void>(input),5)) {
        (void)infoManager424();
        (void)ReturnConstant_C03968();
        const int32_t result=Game_FindHitRecordOfHandle_C03969(gptr<void>(infoManager424()));
        if(result>=0) (void)Game_ApplySceneEntry_C03943(gptr<void>(infoManager424()),result);
    }
}
GA2_END_DISC_NS
