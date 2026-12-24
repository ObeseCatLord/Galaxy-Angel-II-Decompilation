// Scene transition and unit selection routines for t369.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
namespace {
float floatBits369(uint32_t bits)
{
    float value;
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}
}

// orig zettai 0x13b770, mugen-1 0x13c588, mugen-2 0x13c1d0, eigou-1 0x13c6f0, eigou-2 0x13d468; cluster C01011
// Advance the scene's visible part after the transition blend.
void C01011(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30);
    const uint32_t sp=frame.addr(), object=self.addr;
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
    store<float>(sp+0x20,::ga2::g_env.ctx->f[20]);
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t blendSlots[]{0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
    constexpr uint32_t audioSlots[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t state=0x6c, index=0x7c, busy=0x88, count=0x8c, voice=0x94;
    constexpr uint32_t clock=GA2_DISC_IS(MUGEN_2) ? 0x50u : 0x4cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x8c, clock=0x70, index=0xa0, busy=0xac, count=0xb0, voice=0xb8;
#else
    constexpr uint32_t state=0xa4, clock=0x88, index=0xb8, busy=0xc4, count=0xc8, voice=0xd0;
#endif
    const uint32_t slot=frameworkSlots[GA2_DISC];
    if(!load<uint32_t>(slot)) {
        const auto framework=C00059(0xc8);
        CFramework_Init_C00296(framework);
        store<uint32_t>(slot,framework.addr);
    }
    const auto part=Common_ElementAddr50(gptr<void>(load<uint32_t>(slot)),0);
    const int32_t phase=load<int32_t>(object+state);
    if(phase==0 || phase==2) {
        if(Common_HasWord4(gptr<void>(load<uint32_t>(blendSlots[GA2_DISC])))) return;
        if(phase==2) { Game_AdvanceVisiblePart_C01009(self); return; }
        if(load<uint32_t>(object+busy)==0 && load<int32_t>(object+count)>0) {
            const int32_t key=static_cast<int32_t>(Game_SelectSceneWord_C01010(self));
            if(key>=0) {
                const uint32_t sound=Common_PlaySoundOnFreeStream_C00652(
                    gptr<void>(load<uint32_t>(audioSlots[GA2_DISC])),key,GA2_DISC_IS(EIGOU_1) ? 0x1fff : 0x3fff,0,0);
                store<uint32_t>(object+voice,sound);
            }
        }
        store<uint32_t>(object+clock,0);
    } else if(phase==1) {
        const float elapsed=load<float>(object+clock)+dt;
        store<float>(object+clock,elapsed);
        bool dispatched=Common_DispatchKeyToObjects_C00361(part,5)!=0;
        if(!dispatched) dispatched=Common_DispatchKeyToObjects_C00361(part,10)!=0;
        if(!(2.0f<load<float>(object+clock)) && !dispatched) return;
        const uint32_t last=load<uint32_t>(object+index)-1u;
        const uint32_t color=load<uint32_t>(object+busy)==last ? 0x80000000u : 0x80e3e3e3u;
        Common_SetBlend(gptr<void>(load<uint32_t>(blendSlots[GA2_DISC])),2,color,0,0.5f);
        if(dispatched) {
            const uint32_t sound=load<uint32_t>(object+voice);
            if(sound) Common_ActivateSlot(gptr<void>(load<uint32_t>(audioSlots[GA2_DISC])),static_cast<int32_t>(sound));
        }
        store<uint32_t>(object+voice,0);
    } else return;
    store<uint32_t>(object+state,load<uint32_t>(object+state)+1u);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18b6b8; cluster C02112
// Advance the resource cache index on its timed boundary and update the voice reference.
void C02112(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20);
    const uint32_t sp=frame.addr(), object=self.addr;
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    store<float>(sp+0x18,::ga2::g_env.ctx->f[20]);
    if(!load<uint32_t>(object+0x160) || load<int32_t>(object+0x208)<=0 ||
       !load<uint32_t>(object+0x22c)) return;
    const int32_t end=load<int32_t>(object+0x224);
    const int32_t index=load<int32_t>(object+0x228);
    if(end<=index) {
        if(!load<uint32_t>(object+0xb50)) {
            Game_UpdateVoiceReference_C01873(gptr<void>(0x69),0);
            store<uint32_t>(object+0xb50,1);
            const uint32_t game=load<uint32_t>(0x2f7070);
            if(load<uint32_t>(object+0x168)!=load<uint32_t>(game+0x5fc) &&
               !load<uint32_t>(object+0x230)) C01941(self,0x1a);
        }
    } else if(load<uint32_t>(object+0xb50)) store<uint32_t>(object+0xb50,0);
    const uint32_t game=load<uint32_t>(0x2f7070);
    const float interval=load<float>(game+0x624);
    if(interval==load<float>(0x30cb48)) return;
    const int32_t current=load<int32_t>(object+0x228);
    const int32_t limitIndex=load<int32_t>(object+0x224);
    if(current<limitIndex || load<uint32_t>(object+0x354)==3) store<uint32_t>(object+0xb54,0);
    else store<float>(object+0xb54,load<float>(object+0xb54)+dt);
    if(interval<=load<float>(object+0xb54)) {
        store<uint32_t>(object+0xb54,0);
        store<uint32_t>(object+0x228,static_cast<uint32_t>(limitIndex/10)<<2);
    }
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x189628, eigou-1 0x18e7b8, eigou-2 0x18a148; cluster C02143
// Select an eligible nearby slot using the signed byte list and squared distance.
void C02143(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60);
    const uint32_t sp=frame.addr(), object=self.addr;
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    store<float>(sp+0x38,::ga2::g_env.ctx->f[20]);
    store<float>(sp+0x40,::ga2::g_env.ctx->f[21]);
    store<float>(sp+0x48,::ga2::g_env.ctx->f[22]);
    store<float>(sp+0x50,::ga2::g_env.ctx->f[23]);
    Game_ResetSwingAndStep(self,dt);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gameSlot=0x2f7070, phase=0x720, motion=0xd4c, link=0x368,
        target=0x360, state=0x354, timer=0x3f8, interval=0x3fc, quiet=0x2b0,
        cooldown=0x2b4, enabled=0x238, list=0x7d8, stride=0x64,
        active=0x3ec, health=0x208, special=0x3f4;
    const uint32_t game=load<uint32_t>(gameSlot);
    if(load<uint32_t>(object+0x168)==load<uint32_t>(game+0x5fc) && load<uint32_t>(object+motion)==9) {
        const uint32_t other=load<uint32_t>(object+0xc4c);
        if(other && load<uint32_t>(other+active)) return;
        store<uint32_t>(object+motion,0); store<float>(object+timer,1.f);
    }
    if(load<uint32_t>(object+0x368)!=0 && load<uint32_t>(object+0x368)!=object) {
        const uint32_t linked=load<uint32_t>(object+0x368);
        if(load<uint32_t>(linked+0x184) && load<uint32_t>(linked+active) && load<int32_t>(linked+health)>0) {
            store<uint32_t>(object+target,linked);
            store<uint32_t>(object+state,4);
            store<uint32_t>(object+0x364,linked);
            return;
        }
        store<uint32_t>(object+0x368,object);
    }
#else
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t gameSlot=0x2e8fbc;
#else
    constexpr uint32_t gameSlot=0x2ea06c;
#endif
    constexpr uint32_t timer=0x3c8, interval=0x3cc, quiet=0x2a0, cooldown=0x2a4,
        enabled=0x22c, list=0x714, stride=0x50, active=0x3bc, health=0x204,
        special=0x3c4, state=0x334;
    const uint32_t game=load<uint32_t>(gameSlot);
    if(load<uint32_t>(object+0x168)==load<uint32_t>(game+0x554) &&
       load<uint32_t>(object+0x648)==9) {
        const uint32_t linked=load<uint32_t>(object+0xc4c);
        if(linked && load<uint32_t>(linked+active)) return;
        store<uint32_t>(object+0x648,0); store<float>(object+timer,1.f);
    }
#endif
    if(!load<uint32_t>(object+enabled)) {
        if(!Game_IsWord16COneOrConst(self) && !Game_IsWord16CZeroOrLimit(self)) return;
        const float t=load<float>(object+cooldown)+dt;
        store<float>(object+cooldown,t);
        if(30.f<=t) { C01941(self,1); store<uint32_t>(object+cooldown,0); }
        return;
    }
    if(load<float>(object+interval)==0.f) Game_RandomizeFloatPair(self);
    const float limit=load<float>(object+interval), elapsed=load<float>(object+timer);
    if(!(limit<elapsed)) { store<float>(object+timer,elapsed+dt); return; }
    float maximum=floatBits369(0x501502f8u);
    const float range=load<float>(object+quiet);
    if(range!=0.f) maximum=range*range;
    store<uint32_t>(object+timer,0);
    float ordinary=maximum, alternate=maximum;
    int32_t ordinaryIndex=0, alternateIndex=0;
    uint32_t entry=game+load<uint32_t>(object+0x174)*stride+list;
    while(load<int8_t>(entry)>=0) {
        const int32_t index=load<int8_t>(entry);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t unit=Game_GetTableWord174(gptr<void>(game),index);
#else
        const uint32_t unit=Game_GetTableWord178(gptr<void>(game),index);
#endif
        if(unit && load<uint32_t>(unit+active) && load<int32_t>(unit+health)>0) {
            const vu::Vec position=vu::lqc2(object+0x190);
            vu::Vec distance=vu::lqc2(unit+0x190);
            distance=vu::sub<vu::XYZ>(distance,position,distance);
            distance=vu::mul<vu::XYZ>(distance,distance,distance);
            distance=vu::add<vu::X>(distance,distance,vu::bc<1>(distance));
            distance=vu::add<vu::X>(distance,distance,vu::bc<2>(distance));
            const float squared=vu::lane<0>(distance);
            vu::set(4,position); vu::set(5,distance);
            if(load<uint32_t>(unit+special) && squared<alternate) {
                alternate=squared; alternateIndex=index;
            } else if(squared<ordinary) {
                ordinary=squared; ordinaryIndex=index;
            }
        }
        ++entry;
    }
    const float threshold=maximum-1.f;
    if(ordinary<threshold && Game_IsSlotFlagA(self,ordinaryIndex)) {
        Game_StoreTableWordIfRecordActive(self,ordinaryIndex);
        store<uint32_t>(object+state,2); C01941(self,0x14); return;
    }
    if(alternate<threshold && Game_IsSlotFlagA(self,alternateIndex)) {
        Game_StoreTableWordIfRecordActive(self,alternateIndex);
        store<uint32_t>(object+state,2); C01941(self,0x14); return;
    }
    store<float>(object+timer,load<float>(object+timer)+dt);
}
#endif
GA2_END_DISC_NS
