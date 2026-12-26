#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
uint32_t game422() { return load<uint32_t>(kData_Ptr_Game_t200); }
uint64_t signed422(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t slot422(int32_t index) { return Game_GetTableWord174(gptr<void>(game422()),index); }
bool live422(int32_t index)
{
    if (!slot422(index)) return false;
    if (!load<uint32_t>(slot422(index)+0x364u)) return false;
    return load<int32_t>(slot422(index)+0x1d0u)>0;
}
void matrix422(uint32_t self,uint32_t mode)
{
    const uint32_t model=load<uint32_t>(self+0x64u), owner=load<uint32_t>(self+0x68u);
    if (!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        store<float>(model+0x10u,scale); store<float>(model+0x24u,scale); store<float>(model+0x38u,scale);
        const float x=load<float>(owner+0x180u);
        store<uint32_t>(model+0x44u,0); store<float>(model+0x40u,x*scale);
        store<float>(model+0x48u,load<float>(owner+0x188u)*scale);
    } else {
        t35vu::multiplyRows(owner+0x710u,model+0x10u,model+0x10u,4);
        const uint32_t currentOwner=load<uint32_t>(self+0x68u), currentModel=load<uint32_t>(self+0x64u);
        for(unsigned i=0;i<3;++i) store<uint32_t>(currentModel+0x40u+4u*i,load<uint32_t>(currentOwner+0x180u+4u*i));
    }
}
int32_t countTargets422()
{
    int32_t count=0;
    for(int32_t index=1;index<6;++index)
        if(live422(index) && load<uint32_t>(slot422(index)+0x168u)!=3u) ++count;
    if (!load<uint32_t>(game422()+0x54cu))
        for(int32_t index=0x33;index<0x39;++index) if(live422(index)) ++count;
    return count;
}
void restoreTargets422(uint32_t self,int32_t first,int32_t last)
{
    for(int32_t index=first;index<last;++index) {
        if (!live422(index)) continue;
        const uint32_t target=slot422(index);
        store<uint32_t>(target+0x1d0u,load<uint32_t>(target+0x1ccu));
        (void)Game_CreateModelEffect_C02474(target,load<uint32_t>(load<uint32_t>(self+0x68u)+0x168u));
    }
}
}

// orig zettai 0x1b52c0, mugen-2 0x1b6d60; cluster C07085
// Advance the owner effect, restore eligible slots, and queue the completed task.
// UNVERIFIED: initial cloning and slot effect creation require original comparison.
void C07085(gptr<void> self,float dt)
{
    bool queue=false;
    {
        ::ga2::GuestFrame frame(0x50u);
        for(unsigned i=0;i<7;++i) w114::save(frame,8u*i,16u+i);
        w114::save(frame,0x38u,w114::kRa);
        auto *ctx=::ga2::g_env.ctx;
        store<float>(frame.addr()+0x40u,ctx->f[20]);
        struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{frame.addr()+0x40u};
        ctx->f[20]=dt;
        const uint32_t s=self.addr;
        if(load<uint32_t>(load<uint32_t>(s+0x68u)+0x160u)) store<float>(s+0x70u,load<float>(s+0x70u)+dt);
        if(load<float>(s+0x70u)<=2.f) return;
        if(!load<uint32_t>(s+0x64u)) {
            const uint32_t game=game422(), table=load<uint32_t>(game+0x5b4u);
            const uint32_t model=Common_CloneModel_C00641(gptr<void>(game+0x5c0u),gptr<void>(load<uint32_t>(table+0xa0u))).addr;
            store<uint32_t>(s+0x64u,model);
            matrix422(s,load<uint32_t>(s+0x78u));
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u)+4u)),0.f);
            Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u)+4u)),1u);
            if(countTargets422()) Game_ClaimCurrentSceneRecord_C06848(gptr<void>(load<uint32_t>(s+0x68u)),0x1cu);
            const uint32_t owner=load<uint32_t>(s+0x68u);
            store<uint32_t>(owner+0x1dcu,load<uint32_t>(owner+0x1dcu)-load<uint32_t>(game422()+0x56cu));
        }
        if(!load<uint32_t>(s+0x74u)) {
            Game_UpdateModelVoice_C06833(gptr<void>(0x22u),signed422(load<uint32_t>(s+0x68u)+0x180u));
            store<uint32_t>(s+0x74u,1);
        }
        t35vu::makeIdentity(load<uint32_t>(s+0x64u)+0x10u);
        const uint32_t mode=Game_GetWord448(gptr<void>(game422()));
        store<uint32_t>(s+0x78u,mode);
        matrix422(s,mode);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64u)),dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64u)));
        if(2.f<=load<float>(s+0x70u) && !load<uint32_t>(s+0x6cu)) {
            restoreTargets422(s,1,6);
            if(!load<uint32_t>(game422()+0x54cu)) restoreTargets422(s,0x33,0x39);
            store<uint32_t>(s+0x6cu,1);
        }
        if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u)+4u))) &&
           load<uint32_t>(s+0x6cu) && !load<uint32_t>(load<uint32_t>(s+0x68u)+0x24cu)) {
            store<uint32_t>(load<uint32_t>(s+0x68u)+0x338u,0);
            queue=true;
        }
    }
    if(queue) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
