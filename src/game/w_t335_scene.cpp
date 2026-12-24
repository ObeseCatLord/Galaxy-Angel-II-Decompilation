// Wave t335: event mode and scene record requests.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t galaxy335[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t event335[]{0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
uint64_t word335(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }

uint32_t galaxyScene335()
{
    const uint32_t slot=galaxy335[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
}

// orig zettai 0x1f8f60, mugen-1 0x212518, mugen-2 0x1faa08, eigou-1 0x21ec38, eigou-2 0x213278; cluster C03976
// Set the scene halfwords, then resolve and request the event mode resource.
void Game_RequestEventModeResource_C03976(gptr<const int16_t> values)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);
    const uint32_t scene=galaxyScene335();
    const uint32_t child=load<uint32_t>(scene+0x1cu);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t offset=0x134u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset=0x13cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset=0x1b3cu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset=0x1808u;
#else
    constexpr uint32_t offset=0x1804u;
#endif
    Game_SetHalves5C40And5C42(gptr<void>(child+offset),load<uint16_t>(values.addr),load<uint16_t>(values.addr+2u));
    const int16_t id=load<int16_t>(values.addr+4u);
#if GA2_DISC_IS(EIGOU_1)
    if(id<0) return;
#endif
    const uint32_t handlesSlot=kData_Ptr_HandleTables_t105;
    uint32_t handles=load<uint32_t>(handlesSlot);
    if(handles==0u) {
        handles=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handlesSlot,handles);
    }
    const uint32_t eventSlot=event335[GA2_DISC];
    uint32_t event=load<uint32_t>(eventSlot);
    if(event==0u) {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t size=0x138u;
#elif GA2_FAMILY_IS(A)
        constexpr uint32_t size=0xf8u;
#else
        constexpr uint32_t size=0x100u;
#endif
        event=C00059(size).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(eventSlot,event);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),4u);
    const uint32_t object=HandleTable_GetValue(gptr<void>(handles),handle);
    Game_RequestAdvResource_C03545(gptr<void>(object),id);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x164708, mugen-2 0x1661a8; cluster C06812
// Claim the selected scene record when the scene permits it, then save the supplied word.
void Game_ClaimSceneRecord_C06812(gptr<void> self,int64_t index,uint64_t value)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u);
    w114::save(frame,0x28u,21u);
    w114::save(frame,0x30u,31u);
    if(load<uint32_t>(self.addr+0x6f0u)==0u || index<0) return;
    const uint32_t scene=galaxyScene335();
    const uint32_t child=load<uint32_t>(scene+0x1cu);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t gate=0x8b40u, table=0x2dff48u;
#else
    constexpr uint32_t gate=0x8b48u, table=0x2e1be8u;
#endif
    if(load<uint8_t>(child+gate)==0u) return;
    const uint32_t slot=static_cast<uint32_t>(index);
    uint32_t selection=0u;
    if(slot-1u<5u) {
        const auto words=Game_AddressOf5C54(gptr<void>(child));
        const uint32_t key=load<uint32_t>(table+slot*4u);
        selection=Game_GetIndexedWord(words,static_cast<int32_t>(key));
    }
    (void)Game_ClaimPickedRecordNoExtras_C01819(word335(load<uint32_t>(kData_FindTablePtr)),
        static_cast<uint64_t>(index),word335(selection),value);
    store<uint32_t>(self.addr+0x670u+slot*4u,static_cast<uint32_t>(value));
}
#endif
GA2_END_DISC_NS
