#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C04047Config {
    uint32_t sceneSlot, historySlot, eventSlot, effectSlot;
    uint32_t eventBytes, stateOffset, sceneRecordOffset, pairOffset;
};
#if GA2_DISC_IS(ZETTAI)
constexpr C04047Config k04047{0x2d3be8u,0x2d4818u,0x2d4814u,0x2cdb80u,0xf8u,0x5074u,0x134u,0x5c40u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C04047Config k04047{0x2f01e8u,0x2f0e6cu,0x2f0e68u,0x2ea1b0u,0x100u,0x6744u,0x1804u,0x5c40u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C04047Config k04047{0x2d56e8u,0x2d6318u,0x2d6314u,0x2cf6a0u,0xf8u,0x507cu,0x13cu,0x5c40u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C04047Config k04047{0x2fe2e8u,0x2feffcu,0x2feff8u,0x2f82b0u,0x138u,0x6a7cu,0x1b3cu,0x5c80u};
#else
constexpr C04047Config k04047{0x2f12a8u,0x2f1f2cu,0x2f1f28u,0x2eb260u,0x100u,0x6748u,0x1808u,0x5c40u};
#endif

uint32_t sceneData04047()
{
    uint32_t scene=load<uint32_t>(k04047.sceneSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(k04047.sceneSlot,scene);
    }
    return load<uint32_t>(scene+0x1cu);
}
uint32_t history04047()
{
    uint32_t history=load<uint32_t>(k04047.historySlot);
    if(history==0u) {
        history=C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(k04047.historySlot,history);
    }
    return history;
}
uint32_t eventMode04047()
{
    uint32_t event=load<uint32_t>(k04047.eventSlot);
    if(event==0u) {
        event=C00059(k04047.eventBytes).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(k04047.eventSlot,event);
    }
    return event;
}
int64_t signedWord04047(uint32_t value)
{
    return static_cast<int64_t>(static_cast<int32_t>(value));
}
}

// orig zettai 0x1fd9e0, mugen-1 0x217160, mugen-2 0x1ff488, eigou-1 0x223c10, eigou-2 0x217fd0; cluster C04047
// Read the post-effect state and route event-mode transitions, scene post effects, or the supplied record pair.
uint32_t C04047(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,16u);
    w114::save(frame,0x18u,17u);
    w114::save(frame,0x20u,18u);
    w114::save(frame,0x28u,19u);
    w114::save(frame,0x30u,31u);
    const uint32_t sp=frame.addr();
    const uint32_t active=Game_CopyPostEffectGlobals(gptr<void>(sp),gptr<void>(sp+4u));
    if(active==0u) return 0u;
    if(active!=1u) {
        C04048(self,signedWord04047(load<uint32_t>(sp)),signedWord04047(load<uint32_t>(sp+4u)));
        return 1u;
    }

    C04045(self);
    const uint32_t data=sceneData04047();
    const uint32_t state=C03996(gptr<void>(data+k04047.stateOffset));
    if(state==2u) {
        C04049(self,1);
        Game_DispatchRamblingRenderAction_C04027(gptr<void>(history04047()),1u);
        return 1u;
    }
    if(state==1u) {
        C04049(self,1);
        Game_DispatchRamblingRenderAction_C04027(gptr<void>(history04047()),0u);
        const uint32_t event=eventMode04047();
#if GA2_DISC_IS(EIGOU_1)
        Game_RefreshEventModeAndInterface_C03749(gptr<void>(event),0u);
#else
        Game_RefreshEventModeSlots_C07216(gptr<void>(event),0u);
#endif
        return 1u;
    }
    if(state==3u) {
        C04049(self,2);
        Game_DispatchRamblingRenderAction_C04027(gptr<void>(history04047()),2u);
        return 1u;
    }
    if(state==13u) {
        const uint32_t record=data+k04047.sceneRecordOffset;
        const int64_t first=load<int16_t>(record+k04047.pairOffset);
        const int64_t second=load<int16_t>(record+k04047.pairOffset+2u);
        C04045(self);
        (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(k04047.effectSlot)),0,first,second);
        return 1u;
    }
    return 1u;
}
GA2_END_DISC_NS
