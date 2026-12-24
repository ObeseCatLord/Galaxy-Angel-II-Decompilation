#pragma once
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace map399bc {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameSlot=0x2f7070, frameworkSlot=0x2fe2e4, sceneSlot=0x2e0bc0;
constexpr uint32_t selectedIndex=0x5fc, flagObject=0x5e0, sceneState=0x5dc, viewMode=0x4f0;
constexpr uint32_t alive=0x3ec, health=0x208, active=0x398, special=0xd74, pending=0xda0;
constexpr uint32_t lockState=0xb90, enabledA=0x76c, enabledB=0x790, power=0x21c;
constexpr uint32_t configNormal=0xe70, configSpecial=0xe74, configThird=0xe78;
#else
constexpr uint32_t gameSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
constexpr uint32_t frameworkSlot=GA2_DISC_IS(MUGEN_1)?0x2f01e4:0x2f12a4;
constexpr uint32_t sceneSlot=GA2_DISC_IS(MUGEN_1)?0x2d2b40:0x2d3bc0;
constexpr uint32_t selectedIndex=0x554, flagObject=0x540, sceneState=0x53c, viewMode=0x450;
constexpr uint32_t alive=0x3bc, health=0x204, active=0x378, special=0xc74, pending=0xca0;
constexpr uint32_t lockState=0xa84, enabledA=0x6a8, enabledB=0x6cc, power=0x210;
constexpr uint32_t configNormal=0xc84, configSpecial=0xc88, configThird=0xc8c;
#endif
inline gptr<void> ptr(uint32_t p) { return gptr<void>(p); }
inline uint32_t game() { return load<uint32_t>(gameSlot); }
inline uint32_t holder() { return load<uint32_t>(load<uint32_t>(load<uint32_t>(sceneSlot)+0xc)); }
inline uint32_t objectFlag() { return load<uint32_t>(game()+flagObject); }
inline uint32_t sceneControl() { return load<uint32_t>(game()+sceneState); }
inline float real(uint32_t address) { return load<float>(address); }
inline int64_t signedPointer(uint32_t p) { return static_cast<int64_t>(static_cast<int32_t>(p)); }
inline bool live(uint32_t p) { return p && load<uint32_t>(p+alive) && load<int32_t>(p+health)>0; }
inline uint32_t framework()
{
    uint32_t p=load<uint32_t>(frameworkSlot);
    if(!p) {
        p=C00059(0xc8).addr;
        CFramework_Init_C00296(ptr(p));
        store<uint32_t>(frameworkSlot,p);
    }
    return Common_ElementAddr50(ptr(p),0).addr;
}
inline int32_t input(uint32_t controls,int32_t key)
{
    const int32_t index=Game_GetIndexIfWord71C(ptr(game()),key);
    return Common_DispatchKeyToObjects_C00361(ptr(controls),index);
}
inline int32_t held(uint32_t controls,int32_t key)
{
    const int32_t index=Game_GetIndexIfWord71C(ptr(game()),key);
    return Common_DispatchKeyToObjectsSlot18_C00362(ptr(controls),index);
}
inline void toggleMapFlag()
{
    if(!Game_TestWord700Bit2(ptr(game()))) (void)Game_SetFlag4AndRunHandlers_C01711(ptr(game()));
    else (void)Game_ClearFlag4AndRunHandlers_C01712(ptr(game()));
}
inline uint32_t selected()
{
    const int32_t index=load<int32_t>(game()+selectedIndex);
    if(index<=0) return 0;
#if GA2_DISC_IS(EIGOU_1)
    return Game_GetTableWord174(ptr(game()),index);
#else
    return Game_GetTableWord178(ptr(game()),index);
#endif
}
inline void link(uint32_t unit,int32_t mode,uint32_t target)
{
#if GA2_DISC_IS(EIGOU_1)
    Game_SetSelectionLink_C02147(ptr(unit),mode,signedPointer(target),1,1);
#else
    Game_SetSelectionLink_C07299(ptr(unit),mode,signedPointer(target));
#endif
}
inline void start(uint32_t self,uint32_t target,uint32_t mode,float duration)
{
    (void)Game_BeginObjState24(ptr(self),target,mode,0,duration);
}
inline void voice(uint32_t id) { Game_UpdateVoiceReference_C01873(ptr(id),0); }
inline void clearSelectionState(uint32_t self)
{
    (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game()));
    store<uint32_t>(self+0xc,0);
}
inline void openSelection(uint32_t self,uint32_t target,uint32_t kind)
{
    start(self,target,kind,::ga2::floatFromBits(0x3e4cccccu));
    if(kind==3) (void)Game_SetWord94IfZero_C02324(ptr(sceneControl()),4);
    (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
    Game_SetFlagBit1(ptr(objectFlag()),0);
    if(kind==0) voice(0x3d);
    store<uint32_t>(self+0xc,kind==0?1u:3u);
}
inline void prepareMode(uint32_t self,uint32_t mode)
{
    Game_SetFlagBit1(ptr(objectFlag()),0);
    if(load<uint32_t>(self+0x38)==11) voice(0x39);
    store<uint32_t>(self+0x38,11);
    store<uint32_t>(self+0xc,mode);
    store<uint32_t>(self+0x34,11);
}
inline void initialState(uint32_t self,uint32_t selectedUnit)
{
    store<float>(self+0x3c,1.0f);
    Game_SetFlagBit1(ptr(objectFlag()),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(self+0x30))));
    if(load<uint32_t>(holder()+0x150)) return;
    if(load<uint32_t>(self+0x38)==11) Game_FindNearestEntryToCenter(ptr(self));
    const uint32_t controls=framework();
    if(input(controls,5) && !held(controls,9) && !Game_GetFlagBit0(ptr(objectFlag())) && load<uint32_t>(self+0x38)==11) {
        const uint32_t target=load<uint32_t>(self+0x28);
        if(!live(target)) return;
        if(load<uint32_t>(target+active)) { Game_StopVoiceIfEmpty_C02571(ptr(self)); return; }
        if(!Game_GetWord17CUnlessWord174(ptr(target))) return;
        openSelection(self,target,0);
        return;
    }
    if(input(controls,0x15) && !held(controls,9) && !Game_GetFlagBit0(ptr(objectFlag())) && load<uint32_t>(self+0x38)==11) {
        const uint32_t target=load<uint32_t>(self+0x28);
        if(!live(target)) return;
        if(load<uint32_t>(target+active)) { Game_StopVoiceIfEmpty_C02571(ptr(self)); return; }
        if(!Game_GetWord17CUnlessWord174(ptr(target))) return;
#if !GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t restrictions=GA2_DISC_IS(EIGOU_1)?0x17c:0x178;
        if(load<uint32_t>(target+restrictions)&0x40u) return;
#endif
        if(Game_GetWord8C(ptr(sceneControl()))!=2) return;
        openSelection(self,target,3);
        return;
    }
    if(input(controls,0x22) && !held(controls,9) && !Game_GetFlagBit0(ptr(objectFlag())) && load<uint32_t>(self+0x38)==11) {
        (void)Game_SetFlag8AndRunHandlers_C01709(ptr(game()));
        store<uint32_t>(self+0x28,0);
        voice(0x3d);
        store<uint32_t>(self+0xc,2);
        return;
    }
    if(Game_GetFlagBit0(ptr(objectFlag())) && load<uint32_t>(self+0x38)==11) {
        store<uint32_t>(self+0xc,4);
        return;
    }
    if(input(controls,0x16) || load<uint32_t>(self+0x38)==8) {
        if(!live(selectedUnit)) return;
        const bool isSpecial=load<uint32_t>(selectedUnit+special)!=0;
        if(!load<uint32_t>(game()+(isSpecial?configSpecial:configNormal))) return;
        prepareMode(self,isSpecial?10:8);
        return;
    }
    if(input(controls,0x17) || load<uint32_t>(self+0x38)==6) {
        if(!live(load<uint32_t>(self+0x28)) || !load<uint32_t>(game()+configThird)) return;
        prepareMode(self,6);
    }
}
inline void resetOne(uint32_t unit)
{
    const uint32_t position=load<uint32_t>(load<uint32_t>(load<uint32_t>(sceneSlot)+0xc)+4u*load<uint32_t>(game()+viewMode));
    const float x=real(position)*1000.0f, y=real(unit+0x194), z=real(position+8)*1000.0f;
#if GA2_DISC_IS(EIGOU_1)
    Game_ResetSceneObject_C02172(x,y,z,ptr(unit),1);
#else
    Game_ResetSceneStateWithVector_C07300(ptr(unit),1,x,y,z);
#endif
}
inline void selectGroupOrLocation(uint32_t target)
{
    bool valid=live(target);
#if GA2_DISC_IS(EIGOU_1)
    valid=valid && load<uint32_t>(target+0x184)!=0;
#endif
    if(valid) {
        const uint32_t index=load<uint32_t>(target+0x174);
        if(load<uint32_t>(game()+enabledA+4u*index))
            Game_LinkSlotsToTarget_C01656(ptr(game()),2,signedPointer(target));
        else if(load<uint32_t>(game()+enabledB+4u*index))
            Game_LinkSlotsToTarget_C01656(ptr(game()),3,signedPointer(target));
    } else {
        const uint32_t position=load<uint32_t>(load<uint32_t>(load<uint32_t>(sceneSlot)+0xc)+4u*load<uint32_t>(game()+viewMode));
        Game_ResetEligibleSceneObjects_C01696(game(),1,real(position)*1000.0f,real(position+8)*1000.0f);
    }
}
inline void chooseDestination(uint32_t self,uint32_t controls)
{
    const uint32_t map=holder();
    if(!Game_HitTestGridCellOfWord510(ptr(game()),real(map),real(map+8))) return;
    const uint32_t unit=load<uint32_t>(self+0x28);
    if(live(unit) && load<uint32_t>(self+8)!=2) {
        if(load<uint32_t>(unit+active)) { voice(0x38); clearSelectionState(self); return; }
        start(self,unit,0,::ga2::floatFromBits(0x3e4cccccu));
        const uint32_t destination=load<uint32_t>(self+0x2c);
        bool valid=live(destination);
#if GA2_DISC_IS(EIGOU_1)
        valid=valid && load<uint32_t>(destination+0x184)!=0;
#endif
        const uint32_t selectedUnit=load<uint32_t>(self+0x28);
        if(valid) {
            const int32_t index=load<int32_t>(destination+0x168);
            if(index==load<int32_t>(selectedUnit+0x168)) {
                link(selectedUnit,0,destination);
                C01942(ptr(load<uint32_t>(self+0x28)),0x31);
            } else if(Game_IsSlotFlagA(ptr(selectedUnit),index) && load<int32_t>(load<uint32_t>(self+0x28)+power)>0) {
                link(load<uint32_t>(self+0x28),2,load<uint32_t>(self+0x2c));
                C01925(ptr(load<uint32_t>(self+0x28)));
            } else if(Game_IsSlotFlagB(ptr(load<uint32_t>(self+0x28)),load<int32_t>(load<uint32_t>(self+0x2c)+0x168))) {
                link(load<uint32_t>(self+0x28),3,load<uint32_t>(self+0x2c));
                C01942(ptr(load<uint32_t>(self+0x28)),0);
            }
        } else {
            resetOne(selectedUnit);
            C01942(ptr(load<uint32_t>(self+0x28)),0);
        }
    } else selectGroupOrLocation(load<uint32_t>(self+0x2c));
    voice(0x3e);
    clearSelectionState(self);
    (void)controls;
}
inline void selecting(uint32_t self)
{
    store<float>(self+0x3c,1.0f);
    Game_SetFlagBit1(ptr(objectFlag()),0);
    Game_FindNearestEntryToCenterB(ptr(self));
    const uint32_t target=load<uint32_t>(self+0x28);
    if(target && !live(target)) { clearSelectionState(self); return; }
    const uint32_t controls=framework();
    if(input(controls,5)) { chooseDestination(self,controls); return; }
    if(input(controls,6)) {
        const uint32_t unit=load<uint32_t>(self+0x28);
        if(live(unit)) start(self,unit,0,::ga2::floatFromBits(0x3e4cccccu));
        voice(0x62);
        clearSelectionState(self);
    }
}
inline void alternateSelection(uint32_t self)
{
    store<float>(self+0x3c,1.0f);
    Game_SetFlagBit1(ptr(objectFlag()),Game_GetWord8C(ptr(sceneControl()))==5?static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(self+0x30))):0);
    if(live(load<uint32_t>(self+0x28))) {
        const uint32_t controls=framework();
        if((input(controls,0x15) || input(controls,6)) && Game_GetWord8C(ptr(sceneControl()))==5) {
            Game_ClearWord_C02586(ptr(holder()));
            (void)Game_SetWord94IfZero_C02324(ptr(sceneControl()),3);
            clearSelectionState(self);
            return;
        }
    }
    if(Game_GetFlagBit0(ptr(objectFlag()))) {
        (void)Game_SetWord94IfZero_C02324(ptr(sceneControl()),3);
        (void)Game_ClearFlag8AndRunHandlers_C01710(ptr(game()));
        store<uint32_t>(self+0xc,4);
    }
}
inline void beginFade(uint32_t self,uint32_t target,uint32_t next)
{
    Game_SetFlagBit1(ptr(objectFlag()),0);
    ::ga2::g_env.ctx->f[21]=0.0f;
    start(self,target,0,::ga2::floatFromBits(0x3dccccccu));
    const uint32_t map=holder();
    const float scaled=real(map+4)*::ga2::floatFromBits(0x3f4cccccu)+0.0f;
    store<float>(map+4,scaled);
    const float current=C02577(ptr(load<uint32_t>(self+0x10)));
    const float amount=current-::ga2::fdivS(::ga2::g_env.ctx->f[20],::ga2::floatFromBits(0x3e4cccccu));
    ::ga2::g_env.ctx->f[20]=amount;
    (void)Game_StoreFloatToObjectD4_C02576(ptr(load<uint32_t>(self+0x10)),amount);
    store<float>(self+0x3c,amount);
    if(C02577(ptr(load<uint32_t>(self+0x10)))<0.0f) {
        (void)Game_StoreFloatToObjectD4_C02576(ptr(load<uint32_t>(self+0x10)),0.0f);
        store<float>(self+0x3c,0.0f);
        Game_SetWordMember_C01697(ptr(game()),next);
    }
}
}

// Original C02559: mugen-1 0x1ae8e0, eigou-1 0x1b4370, eigou-2 0x1af468.
inline void updateMap399(::ga2::gptr<void> self,float dt)
{
    using namespace map399bc;
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<7;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x38,31);
    store<float>(frame.addr()+0x40,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0x48,::ga2::g_env.ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x40); ::ga2::g_env.ctx->f[21]=load<float>(sp+0x48); } } restore{frame.addr()};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t object=self.addr;
    if(load<uint32_t>(object+4)) return;
    const uint32_t controls=framework();
    if(input(controls,7)) toggleMapFlag();
    const uint32_t unit=selected();
    if(unit) {
        bool clear=load<uint32_t>(game()+lockState)!=0;
        if(!clear) {
            const uint32_t state=Game_GetWord2F4(ptr(unit));
            clear=state!=2 && Game_GetWord2F4(ptr(unit))!=5;
        }
        if(clear && load<uint32_t>(unit+pending)) store<uint32_t>(unit+pending,0);
    }
    const uint32_t state=load<uint32_t>(object+0xc);
    store<uint32_t>(object+8,state);
    switch(state) {
    case 0: initialState(object,unit); break;
    case 1: case 2: selecting(object); break;
    case 3: alternateSelection(object); break;
    case 4:
        store<float>(object+0x3c,1.0f);
        Game_FindNearestEntryToCenter(ptr(object));
        if(!Game_GetFlagBit0(ptr(objectFlag()))) store<uint32_t>(object+0xc,0);
        else (void)Game_StoreReturnValue_C02585(ptr(holder()));
        break;
    case 5: (void)Game_StepFadeOut_C02563(self,static_cast<uint64_t>(signedPointer(load<uint32_t>(object+0x28)))); break;
    case 6: beginFade(object,load<uint32_t>(object+0x28),3); break;
    case 7: if(unit) (void)Game_StepFadeOut_C02563(self,static_cast<uint64_t>(signedPointer(unit))); break;
    case 8: case 10:
        if(unit) {
            Game_SetFlagBit1(ptr(objectFlag()),0);
            store<uint32_t>(object+0x28,unit);
            // beginFade repeats the flag call in state 6; this path has already made it.
            ::ga2::g_env.ctx->f[21]=0.0f;
            start(object,unit,0,::ga2::floatFromBits(0x3dccccccu));
            const uint32_t map=holder();
            store<float>(map+4,real(map+4)*::ga2::floatFromBits(0x3f4cccccu)+0.0f);
            const float value=C02577(ptr(load<uint32_t>(object+0x10)));
            const float next=value-::ga2::fdivS(::ga2::g_env.ctx->f[20],::ga2::floatFromBits(0x3e4cccccu));
            ::ga2::g_env.ctx->f[20]=next;
            (void)Game_StoreFloatToObjectD4_C02576(ptr(load<uint32_t>(object+0x10)),next);
            store<float>(object+0x3c,next);
            if(C02577(ptr(load<uint32_t>(object+0x10)))<0.0f) {
                (void)Game_StoreFloatToObjectD4_C02576(ptr(load<uint32_t>(object+0x10)),0.0f);
                store<float>(object+0x3c,0.0f);
                Game_SetWordMember_C01697(ptr(game()),load<uint32_t>(unit+special)?2:1);
            }
        }
        break;
    case 9: if(unit) (void)Game_StepFadeOut_C02563(self,static_cast<uint64_t>(signedPointer(unit))); break;
    default: break;
    }
    C01660(ptr(game()));
}
GA2_END_DISC_NS
#endif
