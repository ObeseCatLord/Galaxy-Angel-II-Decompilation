// Timed selection and panel slot updates.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_FAMILY_IS(A)
// orig zettai 0x14ea90, mugen-2 0x14f2f8; cluster C06764
// Update the saved selection after the timer passes one second.
void C06764(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    const uint32_t p=self.addr;
    const float elapsed=load<float>(p+0x90)+dt;
    store<float>(p+0x90,elapsed);
    if (!(1.f<elapsed)) return;
    (void)Common_C00842(10);
    const uint32_t value=Common_GetWord28IfState0(load<uint32_t>(p+4),gptr<void>(load<uint32_t>(p+0xe8)));
    const auto signedWord=[](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
    (void)Common_ReplaceReference_C00617(signedWord(load<uint32_t>(p+4)),signedWord(load<uint32_t>(p+0xf0)),signedWord(value));
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2d3be8:0x2d56e8;
    uint32_t scene=load<uint32_t>(slot);
    store<uint32_t>(p+0xa8,load<uint32_t>(p+0xa4));
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    constexpr uint32_t baseOffset=GA2_DISC_IS(ZETTAI)?4:12;
    const uint32_t base=load<uint32_t>(scene+0x1c)+baseOffset;
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    const uint32_t table=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c))).addr;
    uint32_t index=load<uint32_t>(p+0xac);
    store<uint32_t>(base+0x30+index*4,load<uint32_t>(p+0xa8));
    const uint32_t first=Game_GetIndexedWord(gptr<void>(table),0x15);
    index=load<uint32_t>(p+0xac);
    store<uint16_t>(base+0xb0+index*2,static_cast<uint16_t>(first));
    const uint32_t second=Game_GetIndexedWord(gptr<void>(table),0x16);
    index=load<uint32_t>(p+0xac);
    store<uint32_t>(p,5);
    store<uint32_t>(p+0xb8,1);
    store<uint16_t>(base+0xf0+index*2,static_cast<uint16_t>(second));
}

// orig zettai 0x1d78f8, mugen-2 0x1d93a0; cluster C07200
// Retire three panel slots, then apply the supplied six-byte records.
void C07200(gptr<void> self,gptr<void> records)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    for(uint32_t i=0;i<3;++i) Game_RetirePanelSlot_C03421(self,i,0);
    for(int32_t i=0;i<3;++i) {
        const uint32_t record=records.addr+6u*static_cast<uint32_t>(i);
        const int16_t type=load<int16_t>(record);
        if(type>=0) {
            const int16_t key=load<int16_t>(record+2);
            C07198(self,i,type,static_cast<uint64_t>(static_cast<int64_t>(key)),0,0);
        }
    }
    for(uint32_t i=0;i<3;++i) {
        const uint32_t record=records.addr+6*i;
        if(load<int16_t>(record)<0) continue;
        const uint32_t panel=load<uint32_t>(self.addr+0x50+8*i);
        (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(panel+4)),
            gptr<void>(load<uint32_t>(panel+0x18)),load<uint8_t>(record+4)+0x4b0u,0);
        if(load<uint8_t>(record+5)&1u)
            Game_SetBit1OfWord0AndTimer(gptr<void>(load<uint32_t>(panel+0x10)),1,1);
    }
}
#else
// orig mugen-1 0x13dfa0, eigou-1 0x13dbb0, eigou-2 0x13edd0; cluster C01029
// Copy configuration bytes to the scene, apply them, and optionally update the pad.
void C01029(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneSlot=0x2f01e8, padSlot=0x2f0380, settingsOffset=0x9d85;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sceneSlot=0x2fe2e8, padSlot=0x2fe480, settingsOffset=0xae98;
#else
    constexpr uint32_t sceneSlot=0x2f12a8, padSlot=0x2f1440, settingsOffset=0x9d89;
#endif
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t settings=load<uint32_t>(scene+0x1c)+settingsOffset;
    store<uint8_t>(settings,load<uint8_t>(self.addr+0xb0));
    store<uint8_t>(settings+1,load<uint8_t>(self.addr+0xb4));
    store<uint8_t>(settings+9,load<uint8_t>(self.addr+0xb8));
    store<uint8_t>(settings+10,load<uint8_t>(self.addr+0xbc));
    store<uint8_t>(settings+8,load<uint8_t>(self.addr+0xc0));
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
    if(load<uint32_t>(self.addr+0xac)!=1 || load<uint8_t>(settings+1)==0) return;
    uint32_t pad=load<uint32_t>(padSlot);
    if(!pad) {
        pad=C00059(0x20).addr;
        Common_InitObjectWithTable1C(gptr<void>(pad));
        store<uint32_t>(padSlot,pad);
    }
    C00489(gptr<void>(pad),0xa0,0.5f);
}
#endif
GA2_END_DISC_NS
