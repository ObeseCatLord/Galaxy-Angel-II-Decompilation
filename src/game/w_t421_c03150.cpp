#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t mode421=0x4f0, table421=0x728, pools421=0x734, matrix421=0x870;
constexpr uint32_t alive421=0x3ec, health421=0x208, busy421=0x398, hold421=0x294;
constexpr uint32_t budget421=0x21c, cost421=0x628;
constexpr int32_t firstEnd421=14, secondStart421=0x3d, secondEnd421=0x43;
#else
constexpr uint32_t mode421=0x450, table421=0x664, pools421=0x670, matrix421=0x780;
constexpr uint32_t alive421=0x3bc, health421=0x204, busy421=0x378, hold421=0x288;
constexpr uint32_t budget421=0x210, cost421=0x57c;
constexpr int32_t firstEnd421=8, secondStart421=0x33, secondEnd421=0x39;
#endif
uint32_t game421() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint32_t lookup421(int32_t index) {
#if GA2_DISC_IS(EIGOU_1)
    return Game_GetTableWord174(gptr<void>(game421()),index);
#else
    return Game_GetTableWord178(gptr<void>(game421()),index);
#endif
}
uint64_t address421(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
void setLive421(unsigned reg,uint32_t n) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],address421(n)); }
// Visit the same two slot ranges used by the owner selection flags.
int32_t countTargets421(uint32_t owner) {
    int32_t count=0;
    for (int32_t index=1; index<firstEnd421; ++index) {
        if (Game_IsSlotFlagB(gptr<void>(owner),index) && lookup421(index) &&
            load<uint32_t>(lookup421(index)+alive421) && load<int32_t>(lookup421(index)+health421)>0 &&
            load<uint32_t>(lookup421(index)+0x170)!=3) ++count;
    }
    for (int32_t index=secondStart421; index<secondEnd421; ++index) {
        if (Game_IsSlotFlagB(gptr<void>(owner),index) && lookup421(index) &&
            load<uint32_t>(lookup421(index)+alive421) && load<int32_t>(lookup421(index)+health421)>0) ++count;
    }
    return count;
}
void restoreTargets421(uint32_t owner) {
    for (int pass=0; pass<2; ++pass) {
        const int32_t begin=pass?secondStart421:1, end=pass?secondEnd421:firstEnd421;
        for (int32_t index=begin; index<end; ++index) {
            if (!Game_IsSlotFlagB(gptr<void>(owner),index) || !lookup421(index) ||
                !load<uint32_t>(lookup421(index)+alive421) || load<int32_t>(lookup421(index)+health421)<=0) continue;
            const uint32_t target=lookup421(index);
            store<uint32_t>(target+health421,load<uint32_t>(target+0x200));
            (void)Game_CreateModelEffect_C02474(target,load<uint32_t>(owner+0x168));
        }
    }
}
void position421(uint32_t model,uint32_t owner,uint32_t mode) {
    if (!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        store<float>(model+0x10,scale); store<float>(model+0x24,scale); store<float>(model+0x38,scale);
        store<float>(model+0x40,load<float>(owner+0x190)*scale); store<uint32_t>(model+0x44,0);
        store<float>(model+0x48,load<float>(owner+0x198)*scale);
    } else {
        t35vu::multiplyRows(owner+matrix421,model+0x10,model+0x10,4);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(owner+0x190+4*i));
    }
}
}
// orig mugen-1 0x1dc490, eigou-1 0x1e3e68, eigou-2 0x1dd028; cluster C03150
// Advance the model effect and restore the selected live units.
// UNVERIFIED: allocation, slot effects, and nested register state await integrated comparison.
void C03150(gptr<void> self,float dt) {
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<7;++i) w114::save(frame,i*8,16+i);
    w114::save(frame,0x38,31);
    const uint32_t sp=frame.addr(), data=self.addr+0x60;
    auto *ctx=::ga2::g_env.ctx; store<float>(sp+0x40,ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<7;++i) ::ga2::abi::setScalarReg(c->r[16+i],load<uint64_t>(sp+8*i)); ::ga2::abi::setScalarReg(c->r[31],load<uint64_t>(sp+0x38)); c->f[20]=load<float>(sp+0x40);} } restore{sp};
    ctx->f[20]=dt; setLive421(18,data); setLive421(22,self.addr);
    uint32_t owner=load<uint32_t>(data+8);
    if(load<uint32_t>(owner+0x160)) store<float>(data+0x10,load<float>(data+0x10)+dt);
    if(load<float>(data+0x10)<=2.f) {
        if(load<uint32_t>(data+0x1c)) { C01941(gptr<void>(owner),0x36); store<uint32_t>(data+0x1c,0); }
        return;
    }
    uint32_t model=load<uint32_t>(data+4);
    if(!model) {
        const uint32_t game=game421(), descriptors=load<uint32_t>(game+table421);
        model=Common_CloneModel_C00641(gptr<void>(game+pools421),gptr<void>(load<uint32_t>(descriptors+0x8c))).addr;
        store<uint32_t>(data+4,model);
        position421(model,owner,load<uint32_t>(data+0x18));
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(data+4)+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data+4)+4)),1);
        C01941(gptr<void>(load<uint32_t>(data+8)),0x37);
        owner=load<uint32_t>(data+8);
        if(countTargets421(owner)) C01941(gptr<void>(load<uint32_t>(data+8)),0x1c);
        owner=load<uint32_t>(data+8);
        store<uint32_t>(owner+budget421,load<uint32_t>(owner+budget421)-load<uint32_t>(game421()+cost421));
    }
    if(!load<uint32_t>(data+0x14)) {
        owner=load<uint32_t>(data+8); Game_UpdateVoiceReference_C01873(gptr<void>(0x22),address421(owner+0x190));
        store<uint32_t>(data+0x14,1);
    }
    model=load<uint32_t>(data+4); t35vu::makeIdentity(model+0x10);
    const uint32_t mode=load<uint32_t>(game421()+mode421); store<uint32_t>(data+0x18,mode);
    position421(model,load<uint32_t>(data+8),mode);
    EffectModelAnimUpdate(gptr<void>(model),dt); Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(data+4)));
    if(load<float>(data+0x10)>=2.f && !load<uint32_t>(data+0xc)) {
        restoreTargets421(load<uint32_t>(data+8)); store<uint32_t>(data+0xc,1);
    }
    if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(data+4)+4))) && load<uint32_t>(data+0xc)) {
        owner=load<uint32_t>(data+8);
        if(!load<uint32_t>(owner+hold421)) { store<uint32_t>(owner+busy421,0); Common_QueueTreeOfWord30_C00090(self); }
    }
}
#endif
GA2_END_DISC_NS
