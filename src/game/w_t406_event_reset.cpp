#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t soundSlots[]={0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
gptr<void> eventObjectReset406(uint32_t index)
{
    const auto handles=t104::handleTable();
    const auto event=t104::eventMode();
    const uint32_t handle=Game_GetTableWord14(event,index);
    return gptr<void>(HandleTable_GetValue(handles,handle));
}
gptr<void> interfaceObjectReset406(uint32_t index)
{
    const auto handles=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,index);
    return gptr<void>(HandleTable_GetValue(handles,handle));
}
}

// orig zettai 0x1e6f08, mugen-1 0x1ff5e8, mugen-2 0x1e89b0, eigou-1 0x209f50, eigou-2 0x2001e8; cluster C03709
// Stop the event's audio and release its active scene and interface entries.
void C03709(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40);
    for (uint32_t i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#else
    Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#endif
    auto handles=t104::handleTable();
    auto object=gptr<void>(HandleTable_GetValue(handles,load<uint32_t>(self.addr+0x18)));
    Game_RetirePanelSlots_C03461(object,0);
    handles=t104::handleTable();
    object=gptr<void>(HandleTable_GetValue(handles,load<uint32_t>(self.addr+0x14)));
    C03393(object,0);
    Game_ReleaseEffectNode_C03396(object);
    Game_DeleteBgModelPair_C03400(object);
    handles=t104::handleTable();
    object=gptr<void>(HandleTable_GetValue(handles,load<uint32_t>(self.addr+0x2c)));
    Game_ReleaseMembers_C04221(object);
    Game_ReleaseFinishedSlots16_C03489(eventObjectReset406(2));
    Game_StopAllSounds_C03552(eventObjectReset406(4));
    Game_SetRateOrClear1C08OfFour(eventObjectReset406(5),0.f);
    Game_ReleaseThumbnailEntries_C04141(eventObjectReset406(3));
    Game_ClearFloatsAndSetRaHandleNodePairs_C03733(self);
#if GA2_DISC_IS(EIGOU_1)
    (void)Game_HideCgAndSetFloatC100(gptr<void>(self.addr+0x7c));
    (void)Game_HideCgAndClearMode(gptr<void>(self.addr+0x8c));
    constexpr uint32_t soundOffset=0x10c;
    store<uint32_t>(self.addr+0xec,0xffffffffu);
    store<uint32_t>(self.addr+0x134,0xbf800000u);
#else
    (void)Game_HideCgAndSetFloatC100(gptr<void>(self.addr+0x78));
    (void)Game_HideCgAndClearMode(gptr<void>(self.addr+0x88));
    constexpr uint32_t soundOffset=0xe8;
    store<uint32_t>(self.addr+0xc8,0xffffffffu);
#endif
#if !GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0x30,0xbf800000u);
#endif
    store<uint32_t>(self.addr+0xb0,0xffffffffu);
    store<uint32_t>(self.addr+0xb8,0);
    store<uint32_t>(self.addr+0xb4,0);
    store<uint32_t>(self.addr+0xc0,0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0xc8,0);
#endif
    store<uint32_t>(self.addr+0xbc,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0x30,0xbf800000u);
    store<uint32_t>(self.addr+0x120,0);
    store<uint32_t>(self.addr+0x124,0);
    store<uint32_t>(self.addr+0x128,0xbf800000u);
    store<uint32_t>(self.addr+0x12c,0);
#endif
    const int32_t sound=load<int32_t>(self.addr+soundOffset);
    if (sound) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(soundSlots[GA2_DISC])),sound);
        store<uint32_t>(self.addr+soundOffset,0);
    }
    Game_SetBit0OfWord48_C03626(interfaceObjectReset406(0),0);
    Game_SetBit9OfWord48(interfaceObjectReset406(0),0);
    C03609(interfaceObjectReset406(0),1,1);
    Game_StopOrStartInterfaceCg_C03646(interfaceObjectReset406(5),1);
}
GA2_END_DISC_NS
