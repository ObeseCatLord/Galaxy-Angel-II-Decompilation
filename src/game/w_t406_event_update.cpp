#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// The two scene/framework pointers are independent lazy singletons in C03594.
constexpr uint32_t frameworkSlots[] = {0x2d3be4, 0x2f01e4, 0x2d56e4, 0x2fe2e4, 0x2f12a4};
constexpr uint32_t sceneSlots[] = {0x2d3be8, 0x2f01e8, 0x2d56e8, 0x2fe2e8, 0x2f12a8};
constexpr uint32_t soundSlots[] = {0x2b68e0, 0x2d2de0, 0x2b83e0, 0x2e0e60, 0x2d3e60};

gptr<void> frameworkInput406()
{
    const uint32_t slot=frameworkSlots[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if (!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    return Common_ElementAddr50(gptr<void>(framework),0);
}

uint32_t sceneData406()
{
    const uint32_t slot=sceneSlots[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}

// Non-A discs use the scene byte to select either a constant one or the
// caller's word before entering the event state machine.
uint32_t inputMode406(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    (void)self;
    return 1;
#elif GA2_DISC_IS(EIGOU_1)
    return load<uint8_t>(sceneData406()+0xaea1)==1 ? 1u : load<uint32_t>(self.addr+0x6ac);
#elif GA2_DISC_IS(MUGEN_1)
    return load<uint8_t>(sceneData406()+0x9d8e)==1 ? 1u : load<uint32_t>(self.addr+0x684);
#else
    return load<uint8_t>(sceneData406()+0x9d92)==1 ? 1u : load<uint32_t>(self.addr+0x684);
#endif
}

gptr<void> eventObject406(uint32_t index)
{
    const auto handles=t104::handleTable();
    const auto event=t104::eventMode();
    const uint32_t handle=Game_GetTableWord14(event,index);
    return gptr<void>(HandleTable_GetValue(handles,handle));
}

gptr<void> interfaceObject406(uint32_t index)
{
    const auto handles=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,index);
    return gptr<void>(HandleTable_GetValue(handles,handle));
}
// State 1 starts sound and records the selected slot before advancing to 2.
void beginEvent406(gptr<void> self,uint32_t inputMode)
{
    const uint32_t object=self.addr;
    if (!(load<uint32_t>(object+0x48)&0x400u)) {
        const auto input=frameworkInput406();
        const bool pressed=Common_AnyChildVfn08ByIndex_C00360(input,0x10)!=0;
        const uint32_t scene=sceneData406();
        const int32_t sound=load<int32_t>(object+0x7c);
        const int32_t category=load<int32_t>(object+0x6c);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t settingsOffset=0xae98, handleOffset=0xb0, volumeDivisor=200, modeMask=7;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t settingsOffset=0x9d85, handleOffset=0x88, volumeDivisor=100, modeMask=3;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t settingsOffset=0x9d89, handleOffset=0x88, volumeDivisor=100, modeMask=3;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t settingsOffset=0x8b44, handleOffset=0x84, volumeDivisor=100, modeMask=3;
#else
        constexpr uint32_t settingsOffset=0x8b3c, handleOffset=0x84, volumeDivisor=100, modeMask=3;
#endif
        const uint32_t settings=scene+settingsOffset;
        const uint32_t mode=load<uint32_t>(object+0x78)&modeMask;
        const bool suppressed=pressed && (GA2_FAMILY_IS(A) || inputMode!=0);
        bool allowed=false;
        if (sound>=0 && !suppressed) {
#if GA2_FAMILY_IS(A)
            allowed=load<uint8_t>(settings+4)!=0 && (category!=0 || load<uint8_t>(settings+3)!=0);
#else
            allowed=Game_TestBytes4And3(gptr<void>(settings),category)!=0;
#endif
        }
        if (allowed) {
            const uint32_t volume=load<uint32_t>(object+0x80);
            const int32_t scaled=static_cast<int32_t>((volume<<14)-volume)/static_cast<int32_t>(volumeDivisor);
            const uint64_t pause=(mode-1u)<2u;
            const uint32_t handle=Common_PlaySoundOnFreeStream_C00652(
                gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])),sound,scaled,0,pause);
            store<uint32_t>(object+handleOffset,handle);
        }
#if GA2_DISC_IS(EIGOU_1)
        else {
            if (suppressed || !Game_TestBytes4And3(gptr<void>(settings),category))
                Common_RequestVoice_C00664(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])),0,4,0xf5c,0,0,1);
        }
#endif
        if (mode!=2
#if GA2_DISC_IS(EIGOU_1)
            && mode!=4
#endif
            && !(load<uint32_t>(object+0x78)&0x10u)) {
            const auto event=eventObject406(1);
            Game_SetSlotObjectState(event,load<int32_t>(object+0x6c),load<int32_t>(object+0x7c),
                                    load<uint32_t>(object+handleOffset));
        }
        store<uint32_t>(object+0x48,load<uint32_t>(object+0x48)|0x400u);
    }
    store<uint32_t>(object+0x4c,2);
}

// State 2 polls the text and input objects; a completed text enters state 3.
void advanceText406(gptr<void> self,gptr<void> input,uint32_t inputMode)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t textOffset=0x67c, timerOffset=0x678;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t textOffset=0x6a8, timerOffset=0x6a4;
#else
    constexpr uint32_t textOffset=0x680, timerOffset=0x67c;
#endif
    const uint32_t object=self.addr;
    const auto text=[&] { return gptr<void>(load<uint32_t>(object+textOffset)); };
    if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,8)) {
        Game_ResetTextEntries(text());
        store<uint32_t>(object+0x4c,3);
        Common_ActivateAllSlots(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])));
        uint32_t index=9;
#if GA2_DISC_IS(EIGOU_1)
        const auto words=Game_AddressOf5C54(gptr<void>(sceneData406()));
        if (Game_GetIndexedWord(words,0x33)!=0) index=10;
#endif
        Game_StartSlotAndNotify_C01517(interfaceObject406(index),1);
    } else if (Game_LastEntryHighByteIs80(text())) {
        store<uint32_t>(object+0x4c,3);
    } else if ((Common_DispatchKeyToObjects_C00361(input,5) ||
                Common_AnyChildVfn08ByIndex_C00360(input,0x10)) &&
               (GA2_FAMILY_IS(A) || inputMode!=0)) {
        Game_ResetTextEntries(text());
        store<uint32_t>(object+0x4c,3);
    } else if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0x11)) {
        Game_ResetTextEntries(text());
        store<uint32_t>(object+0x4c,3);
        if (Game_BeginHistoryTransition_C03645(interfaceObject406(5))) C03611(self);
    } else if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0xe)) {
        C03591(self,((load<uint32_t>(object+0x48)>>1)&1u)^1u);
    }
    if (load<uint32_t>(object+0x4c)==3) store<uint32_t>(object+timerOffset,0);
}

// Update the timer used for the state-3 automatic advance.
bool timerReady406(gptr<void> self,float dt)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t timerOffset=0x678, handleOffset=0x84;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t timerOffset=0x6a4, handleOffset=0xb0;
#else
    constexpr uint32_t timerOffset=0x67c, handleOffset=0x88;
#endif
    const uint32_t object=self.addr;
    if (!Game_GetBit8OfWord48(self) || Game_GetBit0OfWord48B(self)) return false;
    const int32_t id=load<int32_t>(object+handleOffset);
    float threshold=0.25f;
    if (id) {
#if GA2_FAMILY_IS(A)
        const int32_t kind=ShortD3_C06697(gptr<const void>(load<uint32_t>(soundSlots[GA2_DISC])),
            static_cast<uint64_t>(static_cast<int64_t>(id)));
#else
        const int32_t kind=Common_ClassifySlot(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])),id);
#endif
        if (static_cast<uint32_t>(kind)-1u<2u) return false;
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t previous=load<uint32_t>(object+0xac);
        const uint32_t key=(load<uint32_t>(object+0x74)<<16)|load<uint32_t>(object+0x6c);
        if (previous!=0xffffffffu && previous==key) threshold=0.75f;
#endif
    } else {
        const bool enabled=(load<uint32_t>(object+0x48)&2u)!=0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t previous=load<uint32_t>(object+0x84);
        const bool same=previous!=0xffffffffu && previous==load<uint32_t>(object+0x6c);
        threshold=enabled ? (same?1.5f:0.5f) : (same?1.25f:0.25f);
#else
        threshold=enabled?0.5f:0.25f;
#endif
    }
    const float elapsed=load<float>(object+timerOffset)+dt;
    store<float>(object+timerOffset,elapsed);
    return elapsed>=threshold;
}

// Finish a completed line after the input and timer checks.
void finishText406(gptr<void> self)
{
    const uint32_t object=self.addr;
    store<uint32_t>(object+0x4c,0);
    store<uint32_t>(object+0x48,load<uint32_t>(object+0x48)|0x20u);
    Game_ReleaseSlot84(self);
    const auto event=eventObject406(1);
    Game_ResetSlotObjectByKey(event,load<int32_t>(object+0x6c));
    Game_ReleaseFlaggedSlots_C04142(eventObject406(3));
    C03592(self,0,0);
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t markOffset=0x6b0;
#else
    constexpr uint32_t markOffset=0x688;
#endif
    const uint32_t data=sceneData406();
    const int32_t mark=load<int32_t>(object+markOffset);
    if (mark>=0) (void)Game_SetBitInWordArray(gptr<void>(data+(GA2_DISC_IS(EIGOU_2)?0xc:8)),static_cast<uint32_t>(mark),1);
#endif
}

void advanceFinished406(gptr<void> self,gptr<void> input,uint32_t inputMode,float dt)
{
    constexpr uint32_t objects[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
    if (Game_GetBit0OfWord48Dup(gptr<void>(load<uint32_t>(objects[GA2_DISC])))) return;
    const bool ready=timerReady406(self,dt);
    if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,8)) {
        Common_ActivateAllSlots(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])));
        uint32_t index=9;
#if GA2_DISC_IS(EIGOU_1)
        if (Game_GetIndexedWord(Game_AddressOf5C54(gptr<void>(sceneData406())),0x33)!=0) index=10;
#endif
        Game_StartSlotAndNotify_C01517(interfaceObject406(index),1);
    } else if ((Common_AnyChildVfn08ByIndex_C00360(input,0x10) &&
                (GA2_FAMILY_IS(A) || inputMode!=0)) ||
               Common_DispatchKeyToObjects_C00361(input,5) || ready) {
        finishText406(self);
    } else if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0x11)) {
        if (Game_BeginHistoryTransition_C03645(interfaceObject406(5))) C03611(self);
    } else if (!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0xe)) {
        C03591(self,((load<uint32_t>(self.addr+0x48)>>1)&1u)^1u);
    }
}
}

// orig zettai 0x1df198, mugen-1 0x1f7660, mugen-2 0x1e0c40, eigou-1 0x201ab0, eigou-2 0x1f8240; cluster C03594
// Advance the interface's text, input, and sound state.
void C03594(float dt,gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t frameSize=0x40, savedCount=6, raOffset=0x30, floatOffset=0x38;
    constexpr uint32_t textOffset=0x67c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t frameSize=0x50, savedCount=8, raOffset=0x40, floatOffset=0x48;
    constexpr uint32_t textOffset=0x6a8;
#else
    constexpr uint32_t frameSize=0x50, savedCount=8, raOffset=0x40, floatOffset=0x48;
    constexpr uint32_t textOffset=0x680;
#endif
    ::ga2::GuestFrame frame(frameSize);
    for (uint32_t i=0;i<savedCount;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,raOffset,31);
    store<float>(frame.addr()+floatOffset,::ga2::g_env.ctx->f[20]);
    struct RestoreFloat { uint32_t addr; ~RestoreFloat() { ::ga2::g_env.ctx->f[20]=load<float>(addr); } } restore{frame.addr()+floatOffset};
    ::ga2::g_env.ctx->f[20]=dt;
    const gptr<void> input=frameworkInput406();
    const uint32_t inputMode=inputMode406(self);
    const uint32_t initial=load<uint32_t>(self.addr+0x4c);
    if (initial==1) {
        bool start=!Game_GetBit0OfWord48B(self) && (load<uint32_t>(self.addr+0x48)&2u);
        if (!start) start=Game_IsWord1A8SetAndFloat1A4Negative(interfaceObject406(4))!=0;
        if (start) beginEvent406(self,inputMode);
        if (load<uint32_t>(self.addr+0x4c)==2) advanceText406(self,input,inputMode);
    } else if (initial==2) {
        advanceText406(self,input,inputMode);
    } else if (initial==3) {
        advanceFinished406(self,input,inputMode,dt);
    }
    const uint32_t state=load<uint32_t>(self.addr+0x4c);
#if GA2_DISC_IS(EIGOU_1)
    bool update=state==3;
    if (state==2) {
        const int32_t id=load<int32_t>(self.addr+0xb0);
        update=Common_ClassifySlot(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])),id)!=1;
    }
#else
    const bool update=(state-2u)<2u;
#endif
    if (update) Game_StepStagedFade(dt,gptr<void>(load<uint32_t>(self.addr+textOffset)));
}
GA2_END_DISC_NS
