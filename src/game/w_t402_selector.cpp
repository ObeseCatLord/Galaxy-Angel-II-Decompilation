#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t ownerSlots[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t keySlots[]={0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t blendSlots[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t sceneStatus[]={0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t stateOff=0x1b0,timerOff=0x1b4,keyOff=0x1bc,selectionOff=0x1ac;
constexpr uint32_t angleOff=0x198,progressOff=0x1a4,turnOff=0x1a8,indicesOff=0x100,rejectOff=0x160;
constexpr uint32_t tokenOff=0x950,textOff=0x96c,rotationObj=0x74,flipOff=0x1c8,toggleOff=0x118,entryOff=0x178,bitObj=0x6c;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t stateOff=0x1a0,timerOff=0x1a4,keyOff=0x1ac,selectionOff=0x19c;
constexpr uint32_t angleOff=0x188,progressOff=0x194,turnOff=0x198,indicesOff=0xf0,rejectOff=0x150;
constexpr uint32_t tokenOff=0xe4c,textOff=0xe68,rotationObj=0x70,flipOff=0x1b8,toggleOff=0x108,entryOff=0x168,bitObj=0x68;
#else
constexpr uint32_t stateOff=0x178,timerOff=0x17c,keyOff=0x184,selectionOff=0x174;
constexpr uint32_t angleOff=0x160,progressOff=0x16c,turnOff=0x170,indicesOff=0xe0,rejectOff=0x140;
constexpr uint32_t tokenOff=0xe1c,textOff=0xe34,rotationObj=0x5c;
#endif
struct SavedSelector402 {
    uint32_t address;
    ~SavedSelector402() { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[17],load<uint64_t>(address+8)); }
};
struct SavedFloats402 {
    uint32_t address;
    ~SavedFloats402() { for(unsigned i=0;i<3;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(address+8*i); }
};
gptr<void> p402(uint32_t p) { return gptr<void>(p); }
uint32_t scene402() {
    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    if(!scene) { scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(p402(scene)); store<uint32_t>(sceneSlots[GA2_DISC],scene); }
    return scene;
}
uint32_t owner402() { return load<uint32_t>(load<uint32_t>(ownerSlots[GA2_DISC])); }
uint32_t adjusted402(uint32_t root,uint32_t slot) {
    const uint32_t entry=load<uint32_t>(root+0x34)+slot;
    return root+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
}
uint32_t method402(uint32_t root,uint32_t slot) { return load<uint32_t>(load<uint32_t>(root+0x34)+slot+4); }
bool fading402() {
    if(Common_HasWord4(p402(load<uint32_t>(blendSlots[GA2_DISC])))) return true;
#if GA2_DISC_IS(ZETTAI)
    return Common_GetNotSignBit7840_C06707(p402(load<uint32_t>(bgmSlots[GA2_DISC])))!=0;
#else
    return Common_WordTailNonNegative(p402(load<uint32_t>(bgmSlots[GA2_DISC])))!=0;
#endif
}
}

// orig zettai 0x14b8e0, mugen-1 0x14ed18, mugen-2 0x14c148, eigou-1 0x150448, eigou-2 0x14f930; cluster C01282
void CAngelSelector_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    for(unsigned i=0;i<3;++i) store<float>(frame.addr()+0x30+8*i,::ga2::g_env.ctx->f[20+i]);
    SavedSelector402 savedSelector{frame.addr()};
    SavedFloats402 saved{frame.addr()+0x30};
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[17],::ga2::abi::toRaw(self));
    ::ga2::g_env.ctx->f[22]=dt;
    const uint32_t s=self.addr;
    auto word=[&](uint32_t off) { return load<uint32_t>(s+off); };
    auto put=[&](uint32_t off,uint32_t value) { store<uint32_t>(s+off,value); };
    auto manager=[&]() { return p402(word(0x48)); };
    auto object=[&](uint32_t off) { return p402(word(off)); };
#if GA2_DISC_IS(EIGOU_1)
    const gptr<void> table=Game_AddressOf5C54(p402(load<uint32_t>(scene402()+0x1c)));
    constexpr uint32_t fadeState=3,commitState=4,cancelState=5,eventState=7,doneState=8;
#else
    constexpr uint32_t fadeState=1,commitState=2,cancelState=3,eventState=5,doneState=6;
#endif
    const uint32_t state=word(stateOff);
    if(state==0) {
#if GA2_DISC_IS(EIGOU_1)
        C01281(self);
#else
        C06763(self);
#endif
    }
#if GA2_DISC_IS(EIGOU_1)
    else if(state==1) {
        if(Game_TestVisibleOfSelectedRecord(object(0x1d0))) return;
        float timer=load<float>(s+timerOff);
        ::ga2::g_env.ctx->f[20]=0.f;
        if(timer<0.f) { Game_BeginCgSlotChange_C01530(object(0x1d0),0x29,1,1); timer=load<float>(s+timerOff); }
        if(timer>=0.f) { timer+=dt; store<float>(s+timerOff,timer); if(timer>=::ga2::floatFromBits(0x3e999999)) store<float>(s+timerOff,-1.f); }
    } else if(state==2) {
        put(timerOff,0); C01284(self,static_cast<int32_t>(word(selectionOff)));
        uint32_t selected=word(indicesOff+4*word(selectionOff));
        Game_SetWordAt(table,0x19,selected);
        if(selected==word(0x1c0)) {
            const int32_t index=static_cast<int32_t>(selected-1);
            Game_SetWordAt(table,index,Game_GetIndexedWord(table,index)+word(0x1c4));
        }
        for(int32_t i=0;i<load<int32_t>(s+0x194);++i)
            Game_SetWordAt(table,static_cast<int32_t>(word(indicesOff+4u*i)+0x23),word(toggleOff+4u*i));
        put(stateOff,3);
    }
#endif
    else if(state==fadeState) {
        float timer=load<float>(s+timerOff);
        if(timer<0.f) {
            const int32_t key=static_cast<int32_t>(word(keyOff));
            if(!key || !Common_IsSlotFlagSet(p402(load<uint32_t>(keySlots[GA2_DISC])),key)) {
                Common_SetBlendDefault(p402(load<uint32_t>(blendSlots[GA2_DISC])),2,0);
#if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(p402(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#else
                Common_BgmMgrStop_C00705(p402(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#endif
                put(stateOff,commitState);
            }
            timer=load<float>(s+timerOff);
        }
        if(timer>=0.f) { timer+=dt; store<float>(s+timerOff,timer); if(timer>=0.5f) store<float>(s+timerOff,-1.f); }
    } else if(state==commitState) {
        if(!fading402()) {
            uint32_t scene=scene402(), data=load<uint32_t>(scene+0x1c), selected=word(selectionOff);
            if(load<uint32_t>(data+sceneStatus[GA2_DISC]) || word(rejectOff+4*selected)) put(stateOff,eventState);
            else {
                const uint32_t token=word(tokenOff+4*word(indicesOff+4*selected));
                const uint32_t root=owner402();
                ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(method402(root,0x20),p402(adjusted402(root,0x20)),8,static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(token))));
                put(stateOff,GA2_DISC_IS(EIGOU_1)?6:4);
                scene=scene402(); data=load<uint32_t>(scene+0x1c);
                constexpr uint32_t base=GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8;
                Game_SetOrClearFlagBit_C01573(p402(data+base),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(token))),1);
            }
        }
    } else if(state==cancelState) {
        if(!fading402()) {
            uint32_t root=owner402();
            if(::ga2::call<uint64_t(gptr<void>,uint64_t)>(method402(root,0x38),p402(adjusted402(root,0x38)),1)) {
                root=owner402(); ::ga2::call<void(gptr<void>,uint64_t)>(method402(root,0x28),p402(adjusted402(root,0x28)),0);
            }
            put(stateOff,doneState);
        }
    } else if(state==eventState) {
        const uint32_t root=owner402();
        ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(method402(root,0x10),p402(adjusted402(root,0x10)),11,0);
        put(stateOff,doneState);
    } else if(state==doneState || state==(GA2_DISC_IS(EIGOU_1)?6u:4u)) return;

    const int32_t turn=load<int32_t>(s+turnOff);
    if(turn) {
        float progress=load<float>(s+progressOff)+::ga2::fdivS(dt,::ga2::floatFromBits(0x3e999999));
        store<float>(s+progressOff,progress); if(progress>1.f) progress=1.f; store<float>(s+progressOff,progress);
        float start=load<float>(s+angleOff+4),end=load<float>(s+angleOff+8);
        ::ga2::g_env.ctx->f[20]=start; ::ga2::g_env.ctx->f[21]=end;
        const float curve=Cg_SampleCurve(progress,6),tau=::ga2::floatFromBits(0x40c90fda);
        if(turn<0) { while(end<start) end+=tau; } else { while(start<end) start+=tau; }
        ::ga2::g_env.ctx->f[20]=start; ::ga2::g_env.ctx->f[21]=end;
        float angle=start*curve+end*(1.f-curve);
        while(angle<0.f) angle+=tau; while(tau<angle) angle-=tau;
        store<float>(s+angleOff,angle); if(load<float>(s+progressOff)>=1.f) put(turnOff,0);
    }
#if !GA2_FAMILY_IS(A)
    ::ga2::g_env.ctx->f[20]=0.f;
#endif
    (void)Cg_SetFloats54(0.f,0.f,load<float>(s+angleOff),manager(),object(rotationObj));
#if !GA2_FAMILY_IS(A)
    const float velocity=load<float>(s+flipOff+4);
    if(velocity!=0.f) {
        const float angle=load<float>(s+flipOff)+velocity; store<float>(s+flipOff,angle);
        if(angle>=::ga2::floatFromBits(0x3fc90fda)) {
            store<float>(s+flipOff+4,::ga2::floatFromBits(0xbea0d97b));
            const uint32_t offset=toggleOff+4*word(selectionOff);
            const int32_t next=static_cast<int32_t>(word(offset)+1u); put(offset,static_cast<uint32_t>(next%2));
#if GA2_DISC_IS(EIGOU_1)
            Game_RefreshEntryReference_C01279(self);
#else
            Game_LoadAxisScalesForSlot_C07287(self);
#endif
        } else if(angle<=0.f) { store<float>(s+flipOff+4,0.f); store<float>(s+flipOff,0.f); }
    }
#endif
    bool show=true;
    if(word(stateOff)!=0 || word(turnOff)!=0
#if !GA2_FAMILY_IS(A)
       || load<float>(s+flipOff)!=0.f
#endif
    ) {
        const bool visible=Cg_TestVisible(manager(),object(0x50))!=0;
#if GA2_DISC_IS(EIGOU_1)
        if(visible || load<int32_t>(s+stateOff)>0) { (void)Cg_SetVisible(manager(),object(0x50),0); show=false; }
#else
        if(visible) { (void)Cg_SetVisible(manager(),object(0x50),0); show=false; }
#endif
        else if(word(turnOff)!=0) show=false;
#if !GA2_FAMILY_IS(A)
        else if(load<float>(s+flipOff)!=0.f) show=false;
#endif
    }
    if(show && !Cg_TestVisible(manager(),object(0x50))) {
#if !GA2_FAMILY_IS(A)
        (void)Cg_SetBit30(manager(),object(bitObj),static_cast<int32_t>(word(entryOff+4*word(selectionOff))));
        (void)Cg_SetBit30(manager(),object(bitObj+4),static_cast<int32_t>(word(entryOff+4*word(selectionOff))));
#endif
        (void)Cg_Start(0.f,manager(),object(0x50),1);
    }
    Common_EndChildren_C00462(p402(load<uint32_t>(load<uint32_t>(ownerSlots[GA2_DISC])+0xc)),-1,dt);
    Game_StepHexagonMorph_C01270(object(textOff),dt);
    Game_UpdateTimedState_14a1e0(object(textOff+4),dt);
}
GA2_END_DISC_NS
