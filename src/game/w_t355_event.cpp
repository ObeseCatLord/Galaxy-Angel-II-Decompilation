// Scene material selection and event mode requests.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t scenes355[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handles355[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events355[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t materials355[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t slots355[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};

uint32_t scene355()
{
    const uint32_t slot=scenes355[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint32_t handles()
{
    const uint32_t slot=handles355[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if (!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
uint32_t event355()
{
    const uint32_t slot=events355[GA2_DISC];
    uint32_t event=load<uint32_t>(slot);
    if (!event) {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t size=0x138;
#elif GA2_FAMILY_IS(A)
        constexpr uint32_t size=0xf8;
#else
        constexpr uint32_t size=0x100;
#endif
        event=C00059(size).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(slot,event);
    }
    return event;
}

}

// orig zettai 0x1ebec8, mugen-1 0x204c88, mugen-2 0x1ed970, eigou-1 0x210c08, eigou-2 0x2058f0; cluster C03771
// Select a material using the packed scene words or a configured scene command.
uint32_t Game_SelectSceneMaterial_C03771(uint64_t a0,uint64_t a1,uint64_t a2,uint64_t mode,gptr<void> config)
{
    (void)a0; (void)a1; (void)a2;
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21); w114::save(frame,0x30,31);
    const uint32_t lowMode=static_cast<uint32_t>(mode);
    if (lowMode-2u>=2u) return 4;
    const uint32_t packed=(load<uint32_t>(config.addr)<<16) | load<uint32_t>(config.addr+4);
    if (mode==3) {
        const int32_t raw=load<int32_t>(config.addr+8);
        const uint32_t index=raw<0 ? static_cast<uint32_t>(raw) : static_cast<uint32_t>(raw)&0xffffu;
        const uint32_t detail=raw<0 ? 0u : (static_cast<uint32_t>(raw)>>16)&0xffu;
#if GA2_FAMILY_IS(A)
        if (index-1u>=5u) return 4;
#else
        if (index>=7u) return 4;
#endif
        auto sceneWords=[] {
            return Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene355()+0x1c)));
        };
#if GA2_FAMILY_IS(A)
        Game_SetWordAt(sceneWords(),0x15,index);
        Game_SetWordAt(sceneWords(),0x16,detail);
#else
        Game_SetWordAt(sceneWords(),0x19,index);
        if (static_cast<int32_t>(index)>0)
            Game_SetWordAt(sceneWords(),static_cast<int32_t>(index)+0x23,detail);
#endif
        (void)Game_SetMaterialName_C04057(gptr<void>(load<uint32_t>(materials355[GA2_DISC])),6,packed,0);
    } else {
        (void)Game_SetMaterialName_C04057(gptr<void>(load<uint32_t>(materials355[GA2_DISC])),5,packed,0);
    }
    return 3;
}

// orig zettai 0x1ee2e0, mugen-1 0x207310, mugen-2 0x1efd98, eigou-1 0x213630, eigou-2 0x208050; cluster C03811
// Ensure the galaxy scene exists.
uint32_t Game_EnsureGalaxyScene_C03811()
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    (void)scene355();
    return 0;
}

// orig zettai 0x1ef338, mugen-1 0x208408, mugen-2 0x1f0df0, eigou-1 0x2149a0, eigou-2 0x209168; cluster C03834
// Release the previous slot, resolve the event, and dispatch the cleared key.
uint64_t Game_DispatchSceneEvent_C03834(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    constexpr uint32_t keyOffset=GA2_DISC_IS(EIGOU_1)?0x10c:0xe8;
    const uint32_t key=load<uint32_t>(self.addr+keyOffset);
    if (key) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(slots355[GA2_DISC])),static_cast<int32_t>(key));
        store<uint32_t>(self.addr+keyOffset,0);
    }
    const uint32_t table=handles();
    const uint32_t event=event355();
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),5);
    const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
    Game_ClearActiveParticleSlots(gptr<void>(object));
    return Game_DispatchAndClearEventKey_C03722(self,0);
}

// orig zettai 0x1ef908, mugen-1 0x208a38, mugen-2 0x1f13c0, eigou-1 0x215060, eigou-2 0x209798; cluster C03847
// Request the configured resource through the event's fourth table entry.
uint32_t Game_RequestSceneEvent_C03847(uint64_t a0,uint64_t a1,uint64_t a2,uint64_t mode,gptr<void> config)
{
    (void)a0; (void)a1; (void)a2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    if (mode!=1) return 4;
    const int32_t id=load<int32_t>(config.addr);
    const uint32_t table=handles();
    const uint32_t event=event355();
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),4);
    const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
    Game_RequestAdvResource_C03545(gptr<void>(object),id);
    return 0;
}
GA2_END_DISC_NS
