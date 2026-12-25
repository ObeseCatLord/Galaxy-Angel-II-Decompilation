#include "ga2gen.h"
#include "game/w_t35_vu.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
constexpr uint32_t rootSlot=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;
uint32_t game97() { return load<uint32_t>(gameSlot); }
void copy97(uint32_t dst,uint32_t src)
{
    const auto a=::ga2::load128(src),b=::ga2::load128(src+0x10);
    const auto c=::ga2::load128(src+0x20),d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b);
    ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
void display97(uint32_t self,bool initial)
{
    const uint32_t game=game97();
    const uint32_t mode=Game_GetWord448(gptr<void>(game));
    store<uint32_t>(self+0x7c,mode);
    const uint32_t root=load<uint32_t>(rootSlot);
    const uint32_t secondMode=Game_GetWord448(gptr<void>(game97()));
    const uint32_t manager=load<uint32_t>(load<uint32_t>(root+0xc)+4*secondMode);
    const uint32_t model=load<uint32_t>(self+0x64),target=load<uint32_t>(self+0x6c);
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t offset:{0x10u,0x24u,0x38u}) store<float>(model+offset,load<float>(model+offset)*scale);
        store<float>(model+0x40,load<float>(target+0x180)*scale);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x48,load<float>(target+0x188)*scale);
        t35vu::multiplyRows(manager+0x60,model+0x10,model+0x10,4);
    } else {
        copy97(model+0x10,manager+0x60);
        for(uint32_t i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(target+0x180+4*i));
    }
    (void)initial;
}
void pulse97(uint32_t self,uint32_t scratch,uint32_t request,uint32_t flag,uint32_t voice)
{
    const uint32_t owner=load<uint32_t>(self+0x68),target=load<uint32_t>(self+0x6c);
    Game_UpdateModelVoice_C06833(gptr<void>(voice),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(target+0x180))));
    store<uint32_t>(self+flag,1);
    for(uint32_t off=0x20;off<=0x3c;off+=4) store<uint32_t>(scratch+off,0);
    store<uint32_t>(scratch+0x30,2);
    store<int32_t>(scratch+0x20,load<int32_t>(load<uint32_t>(self+0x70)+0x1c)/3);
    store<uint32_t>(scratch+0x24,load<uint32_t>(owner+0x168));
    const uint32_t game=game97();
    if(!load<uint32_t>(game+0x54c)) {
        Game_ConsumeFirstPositiveNode_C02344(load<uint32_t>(target+0x624),gptr<void>(scratch));
        return;
    }
    for(uint32_t i=0;i<3;++i) {
        const float p=load<float>(target+0x180+4*i);
        store<float>(scratch+4*i,p-100.f); store<float>(scratch+0x10+4*i,p);
    }
    store<float>(scratch+0xc,1.f); store<float>(scratch+0x1c,1.f);
    const uint32_t hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(scratch));
    if(hit) {
        store<uint32_t>(request,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(request+4+4*i,load<uint32_t>(scratch+0x20+4*i));
        store<uint32_t>(request+0x10,0);
        Game_StepUnitEntry_C06808(gptr<void>(game97()),gptr<int32_t>(request));
    }
}
}
// orig zettai 0x1b6c30, mugen-2 0x1b86d0; cluster C07097
// Update the counter effect and its three timed impacts.
// UNVERIFIED: clone and hit paths require integrated original comparison.
void C07097(float dt,gptr<void> task)
{
    ::ga2::GuestFrame frame(0x1c0);
    for(unsigned i=0;i<3;++i) w114::save(frame,0x190+8*i,16+i);
    w114::save(frame,0x1a8,31);
    auto *ctx=::ga2::g_env.ctx; const uint32_t sp=frame.addr(),self=task.addr;
    store<float>(sp+0x1b0,ctx->f[20]);
    struct Restore {uint32_t sp; ~Restore(){::ga2::g_env.ctx->f[20]=load<float>(sp+0x1b0);}} restore{sp};
    ctx->f[20]=dt;
    if(load<uint32_t>(self+0x78) && load<uint32_t>(self+0x74)==1 &&
       !Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x64)+4)))) {
        (void)Game_StoreGlobalWord_C06940(3);
        store<uint32_t>(load<uint32_t>(self+0x68)+0x338,0);
        Common_QueueTreeOfWord30_C00090(task); return;
    }
    const uint32_t stage=load<uint32_t>(self+0x74);
    if(!stage) {
        const int32_t value=Game_LoadGlobalWord_C06939(); store<int32_t>(sp,value);
        if(value==2) store<uint32_t>(self+0x74,1);
        else if(value!=1) (void)Game_StoreGlobalWord_C06940(1);
        return;
    }
    if(stage!=1) return;
    if(!load<uint32_t>(self+0x78)) {
        const uint32_t game=game97();
        const uint32_t table=load<uint32_t>(game+0x5b4);
        const uint32_t model=Common_CloneModel_C00641(gptr<void>(game+0x5c0),gptr<void>(load<uint32_t>(table+0x64))).addr;
        store<uint32_t>(self+0x64,model);
        ctx->f[20]=0.f;
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x64)+4)),1);
        t35vu::makeIdentity(model+0x10); display97(self,true);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(self+0x64)),0.f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self+0x64)));
        store<uint32_t>(self+0x78,1); return;
    }
    t35vu::makeIdentity(load<uint32_t>(self+0x64)+0x10); display97(self,false);
    if(load<uint32_t>(load<uint32_t>(self+0x68)+0x160)) {
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(self+0x64)),dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self+0x64)));
    }
    const float time=load<float>(load<uint32_t>(load<uint32_t>(self+0x64)+4)+4);
    if(!load<uint32_t>(self+0x80)) {
        if(::ga2::floatFromBits(0x40599999)<=time) pulse97(self,sp+0x10,sp+0x70,0x80,0x25);
        return;
    }
    if(!load<uint32_t>(self+0x84)) {
        if(::ga2::floatFromBits(0x408ccccc)<=time) pulse97(self,sp+0x90,sp+0xf0,0x84,0x25);
        return;
    }
    if(!load<uint32_t>(self+0x88) && ::ga2::floatFromBits(0x40accccc)<=time)
        pulse97(self,sp+0x110,sp+0x170,0x88,0x26);
}
GA2_END_DISC_NS
#endif
