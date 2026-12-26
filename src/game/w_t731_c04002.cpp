#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C04002Config {
    uint32_t handlesSlot, eventSlot, interfaceSlot, effectSlot;
    uint32_t eventBytes, interfaceBytes;
};
#if GA2_DISC_IS(ZETTAI)
constexpr C04002Config k04002{0x2b64c0u,0x2d4814u,0x2d481cu,0x2cdb80u,0xf8u,0x48u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C04002Config k04002{0x2d29c0u,0x2f0e68u,0x2f0e60u,0x2ea1b0u,0x100u,0x48u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C04002Config k04002{0x2b7fc0u,0x2d6314u,0x2d631cu,0x2cf6a0u,0xf8u,0x48u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C04002Config k04002{0x2e0a40u,0x2feff8u,0x2feff0u,0x2f82b0u,0x138u,0x4cu};
#else
constexpr C04002Config k04002{0x2d3a40u,0x2f1f28u,0x2f1f20u,0x2eb260u,0x100u,0x48u};
#endif

uint32_t handles04002()
{
    uint32_t p=load<uint32_t>(k04002.handlesSlot);
    if(p==0u) {
        p=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(p));
        store<uint32_t>(k04002.handlesSlot,p);
    }
    return p;
}
uint32_t event04002()
{
    uint32_t p=load<uint32_t>(k04002.eventSlot);
    if(p==0u) {
        p=C00059(k04002.eventBytes).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(p));
        store<uint32_t>(k04002.eventSlot,p);
    }
    return p;
}
uint32_t interface04002()
{
    uint32_t p=load<uint32_t>(k04002.interfaceSlot);
    if(p==0u) {
        p=C00059(k04002.interfaceBytes).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(p));
        store<uint32_t>(k04002.interfaceSlot,p);
    }
    return p;
}
uint32_t eventObject04002(uint32_t table,uint32_t event,uint32_t index)
{
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord14(gptr<void>(event),index));
}
}

// orig zettai 0x1fb390, mugen-1 0x214940, mugen-2 0x1fce38, eigou-1 0x2212b8, eigou-2 0x2156a0; cluster C04002
// Release the selected list item's thumbnail, slots, sound, model, handles, and event-mode state.
void C04002(gptr<void> self,int64_t index)
{
    ::ga2::GuestFrame frame(0x50u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,i*8u,16u+i);
    w114::save(frame,0x40u,31u);
    if(index<0) return;
    const uint32_t list=load<uint32_t>(self.addr+4u);
    const uint32_t node=Common_ListNodeAt(gptr<void>(list),static_cast<uint32_t>(index)).addr;
    if(node==0u) return;

    const uint32_t handles=handles04002();
    const uint32_t event=event04002();
    Game_ReleaseThumbnailEntries_C04141(gptr<void>(eventObject04002(handles,event,3u)));
    Game_ReleaseFinishedSlots16_C03489(gptr<void>(eventObject04002(handles,event,2u)));
    Game_StopAllSounds_C03552(gptr<void>(eventObject04002(handles,event,4u)));
    Game_DeleteBgModelPair_C03400(gptr<void>(eventObject04002(handles,event,0u)));

    const uint32_t interface=interface04002();
    Game_SetBit9OfWord48(gptr<void>(HandleTable_GetValue(gptr<void>(handles),
        Game_GetTableWord4OrDefault(gptr<void>(interface),0u))),0);
    Game_ClearFloatsAndSetRaHandleNodePairs_C03733(gptr<void>(event));
    C04028(self.addr,gptr<void>(node),0u,0);
    Axl_ReleaseNodesFromIndex_C04525(list,static_cast<uint32_t>(index));
    store<uint32_t>(self.addr+0xcu,0u);

    const uint16_t type=load<uint16_t>(node+0xau);
    if(type==1u) {
        C04049(gptr<void>(load<uint32_t>(k04002.effectSlot)),1);
#if GA2_DISC_IS(EIGOU_1)
        Game_RefreshEventModeAndInterface_C03749(gptr<void>(event),0u);
#else
        Game_RefreshEventModeSlots_C07216(gptr<void>(event),0u);
#endif
    } else if(type==2u) {
        C04049(gptr<void>(load<uint32_t>(k04002.effectSlot)),1);
    } else if(type==3u) {
        C04049(gptr<void>(load<uint32_t>(k04002.effectSlot)),2);
    }
    Game_CheckListValueSum_C04006(self);
}
GA2_END_DISC_NS
