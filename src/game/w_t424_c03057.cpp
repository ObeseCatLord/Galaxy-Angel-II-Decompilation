#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t matrixOffset=0x870, descriptorOffset=0x728, poolOffset=0x734, modeOffset=0x4f0;
constexpr uint32_t costOffset=0x628, chargeOffset=0x21c, aliveOffset=0x3ec, healthOffset=0x208;
constexpr uint32_t firstEnd=0xe, secondBegin=0x3d, secondEnd=0x43, pendingOffset=0x294, busyOffset=0x398;
#else
constexpr uint32_t matrixOffset=0x780, descriptorOffset=0x664, poolOffset=0x670, modeOffset=0x450;
constexpr uint32_t costOffset=0x57c, chargeOffset=0x210, aliveOffset=0x3bc, healthOffset=0x204;
constexpr uint32_t firstEnd=8, secondBegin=0x33, secondEnd=0x39, pendingOffset=0x288, busyOffset=0x378;
#endif
uint32_t game() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
uint32_t slot(int32_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    return Game_GetTableWord174(gptr<void>(game()),index);
#else
    return Game_GetTableWord178(gptr<void>(game()),index);
#endif
}
void placeModel(uint32_t model,uint32_t owner,uint32_t mode)
{
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        store<float>(model+0x10,scale); store<float>(model+0x24,scale); store<float>(model+0x38,scale);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(owner+0x190)*scale);
        store<float>(model+0x48,load<float>(owner+0x198)*scale);
    } else {
        t35vu::multiplyRows(owner+matrixOffset,model+0x10,model+0x10,4);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(owner+0x190+4*i));
    }
}
void restoreSlots(uint32_t self,int32_t first,int32_t end)
{
    for(int32_t index=first;index<end;++index) {
        if(!Game_IsSlotFlagB(gptr<void>(load<uint32_t>(self+0x68)),index)) continue;
        if(!slot(index)) continue;
        if(!load<uint32_t>(slot(index)+aliveOffset)) continue;
        if(load<int32_t>(slot(index)+healthOffset)<=0) continue;
        const uint32_t target=slot(index), owner=load<uint32_t>(self+0x68);
        store<uint32_t>(target+healthOffset,load<uint32_t>(target+0x200));
        (void)Game_CreateModelEffect_C02474(target,load<uint32_t>(owner+0x168));
    }
}
}
// orig mugen-1 0x1cca60, eigou-1 0x1d40e0, eigou-2 0x1cd5f8; cluster C03057
// Advance the model and apply its slot effect once the delay has elapsed.
// UNVERIFIED: model creation, affected slots and queue paths await integrated tests.
void C03057(gptr<void> self,float dt)
{
    bool queue=false;
    {
        ::ga2::GuestFrame frame(0x40);
        for(unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x28,31);
        auto *ctx=::ga2::g_env.ctx; store<float>(frame.addr()+0x30,ctx->f[20]);
        struct Restore { uint32_t address; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(address); } } restore{frame.addr()+0x30};
        ctx->f[20]=dt;
        const uint32_t s=self.addr;
        uint32_t owner=load<uint32_t>(s+0x68);
        if(load<uint32_t>(owner+0x160)) store<float>(s+0x70,load<float>(s+0x70)+dt);
        if(!(2.f<load<float>(s+0x70))) return;
        uint32_t model=load<uint32_t>(s+0x64);
        if(!model) {
            const uint32_t global=game();
            model=Common_CloneModel_C00641(gptr<void>(global+poolOffset),gptr<void>(load<uint32_t>(load<uint32_t>(global+descriptorOffset)+0x8c))).addr;
            store<uint32_t>(s+0x64,model);
            placeModel(model,load<uint32_t>(s+0x68),load<uint32_t>(s+0x78));
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
            Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)),1);
            C01941(gptr<void>(load<uint32_t>(s+0x68)),0x1c);
            owner=load<uint32_t>(s+0x68);
            store<uint32_t>(owner+chargeOffset,load<uint32_t>(owner+chargeOffset)-load<uint32_t>(game()+costOffset));
        }
        if(!load<uint32_t>(s+0x74)) {
            Game_UpdateVoiceReference_C01873(gptr<void>(0x32),sx(owner+0x190));
            store<uint32_t>(s+0x74,1);
        }
        model=load<uint32_t>(s+0x64);
        t35vu::makeIdentity(model+0x10);
        const uint32_t mode=load<uint32_t>(game()+modeOffset);
        store<uint32_t>(s+0x78,mode);
        placeModel(load<uint32_t>(s+0x64),load<uint32_t>(s+0x68),mode);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s+0x64)),dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
        if(2.f<=load<float>(s+0x70) && !load<uint32_t>(s+0x6c)) {
            restoreSlots(s,1,firstEnd);
            restoreSlots(s,secondBegin,secondEnd);
            store<uint32_t>(s+0x6c,1);
        }
        model=load<uint32_t>(s+0x64);
        if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model+4))) && load<uint32_t>(s+0x6c)) {
            owner=load<uint32_t>(s+0x68);
            if(!load<uint32_t>(owner+pendingOffset)) { store<uint32_t>(owner+busyOffset,0); queue=true; }
        }
    }
    if(queue) Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
#endif
