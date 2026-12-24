// Event dispatch and selection of scene records.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t handles359[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events359[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t interfaces359[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t scenes359[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint64_t signed359(uint32_t word) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
uint32_t handlesTable359() {
    const uint32_t slot=handles359[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
uint32_t eventTarget359() {
    const uint32_t table=handlesTable359(), slot=events359[GA2_DISC];
    uint32_t event=load<uint32_t>(slot);
    if(!event) {
        event=C00059(GA2_DISC_IS(EIGOU_1)?0x138:GA2_FAMILY_IS(A)?0xf8:0x100).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(slot,event);
    }
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord14(gptr<void>(event),1));
}
uint32_t interfaceTarget359(uint32_t index) {
    const uint32_t table=handlesTable359(), slot=interfaces359[GA2_DISC];
    uint32_t manager=load<uint32_t>(slot);
    if(!manager) {
        manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(slot,manager);
    }
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),index));
}
uint32_t scene359() {
    const uint32_t slot=scenes359[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}

// orig zettai 0x1e9bb8, mugen-1 0x202398, mugen-2 0x1eb660, eigou-1 0x20d918, eigou-2 0x203000; cluster C03751
// Dispatch the pending pair, advance the counter and stop after the third step.
int32_t C03751(gptr<void> self) {
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    const uint32_t p=self.addr;
    constexpr uint32_t stateOffset=GA2_DISC_IS(EIGOU_1)?0xecu:0xc8u;
    if(load<int32_t>(p+stateOffset)>=0) {
        store<uint32_t>(p+stateOffset,0xffffffffu);
        return 0;
    }
    const uint32_t count=load<uint32_t>(p+0x40);
    const uint32_t category=static_cast<int32_t>(count)>0?3u:2u;
    if(load<int32_t>(p+0xb4)>=0) {
        const uint32_t target=eventTarget359();
        Game_SetAdvResourceSlot_C03419(gptr<void>(target),static_cast<int32_t>(load<uint32_t>(p+0xb0)),
            static_cast<int32_t>(load<uint32_t>(p+0xb4)),category);
    }
    const uint32_t target=interfaceTarget359(0);
    C03614(target,signed359(load<uint32_t>(p+0xb0)),signed359(load<uint32_t>(p+0xb8)),
        signed359(load<uint32_t>(p+0xb4)),category);
    const uint32_t next=load<uint32_t>(p+0x40)+1u;
    store<uint32_t>(p+0x40,next);
    return static_cast<int32_t>(next)<3?0:5;
}

// orig zettai 0x1e9d70, mugen-1 0x202550, mugen-2 0x1eb818, eigou-1 0x20dad0, eigou-2 0x2031b8; cluster C03752
// Dispatch the pending pair and the interface event without advancing the counter.
int32_t C03752(gptr<void> self) {
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    const uint32_t p=self.addr;
    const uint32_t category=load<int32_t>(p+0x40)>0?3u:2u;
    if(load<int32_t>(p+0xb4)>=0) {
        const uint32_t target=eventTarget359();
        Game_SetAdvResourceSlot_C03419(gptr<void>(target),static_cast<int32_t>(load<uint32_t>(p+0xb0)),
            static_cast<int32_t>(load<uint32_t>(p+0xb4)),category);
    }
    const uint32_t target=interfaceTarget359(0);
    Game_DispatchInterfaceEvent_C03616(gptr<void>(target),signed359(load<uint32_t>(p+0xb0)),
        static_cast<int32_t>(load<uint32_t>(p+0xb4)),category);
    return 5;
}

// orig zettai 0x1ec170, mugen-1 0x204f30, mugen-2 0x1edc18, eigou-1 0x210eb0, eigou-2 0x205b98; cluster C03773
// Rank scene entries by the combined words and return the requested entry or -1.
int32_t C03773(uint64_t unused0,uint64_t unused1,uint64_t unused2,uint64_t enabled,
               gptr<int32_t> index,gptr<int32_t> output) {
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x80);
    w114::save(frame,0x30,16);
    w114::save(frame,0x38,17);
    w114::save(frame,0x40,18);
    w114::save(frame,0x48,19);
    w114::save(frame,0x50,20);
    w114::save(frame,0x58,21);
    w114::save(frame,0x60,22);
    w114::save(frame,0x68,23);
    w114::save(frame,0x70,30); w114::save(frame,0x78,31);
    if(!enabled) return 4;
    const uint32_t requested=load<uint32_t>(index.addr)-1u;
    constexpr uint32_t limit=GA2_FAMILY_IS(A)?5u:6u;
    if(requested>=limit) return 4;
    const auto words=Game_AddressOf5C54(gptr<void>(scene359()));
    uint32_t eligible=0;
    for(uint32_t i=1;i<=limit;++i) {
        const uint32_t first=Game_GetIndexedWord(words,static_cast<int32_t>(i+(GA2_FAMILY_IS(A)?4:5)));
        const uint32_t second=Game_GetIndexedWord(words,static_cast<int32_t>(i+(GA2_FAMILY_IS(A)?9:11)));
        const uint32_t third=Game_GetIndexedWord(words,static_cast<int32_t>(i+(GA2_FAMILY_IS(A)?14:17)));
        store<uint32_t>(frame.addr()+8*(i-1),i);
        store<uint32_t>(frame.addr()+8*(i-1)+4,first*10u+third);
        if(static_cast<int32_t>(first)>=static_cast<int32_t>(second)) ++eligible;
    }
    if(!eligible) eligible=1;
    if(requested<eligible) {
        constexpr uint32_t comparators[]{0x1ee2d0,0x207300,0x1efd88,0x213620,0x208040};
        Libc_qsort(frame.addr(),limit,8,comparators[GA2_DISC]);
        store<uint32_t>(output.addr,load<uint32_t>(frame.addr()+8*requested));
    } else {
        store<uint32_t>(output.addr,0xffffffffu);
    }
    return 0;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x164818, mugen-2 0x1662b8; cluster C06813
// Claim the selected scene record and retain the two supplied values.
void C06813(gptr<void> self,int64_t first,uint64_t value,int64_t second,uint64_t key) {
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x10,16);
    w114::save(frame,0x18,17);
    w114::save(frame,0x20,18);
    w114::save(frame,0x28,19);
    w114::save(frame,0x30,20);
    w114::save(frame,0x38,21);
    w114::save(frame,0x40,22);
    w114::save(frame,0x48,23);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    store<uint32_t>(frame.addr(),static_cast<uint32_t>(value));
    if(!load<uint32_t>(self.addr+0x6f0) || first<0 || second<0) return;
    const uint32_t scene=scene359();
    constexpr uint32_t flag=GA2_DISC_IS(ZETTAI)?0x8b40u:0x8b48u;
    if(!load<uint8_t>(scene+flag)) return;
    uint32_t firstWord=0, secondWord=0;
    constexpr uint32_t selection=GA2_DISC_IS(ZETTAI)?0x2dff48u:0x2e1be8u;
    if(static_cast<uint32_t>(first)-1u<5) {
        const auto words=Game_AddressOf5C54(gptr<void>(scene359()));
        firstWord=Game_GetIndexedWord(words,load<int32_t>(selection+4u*static_cast<uint32_t>(first)));
    }
    if(static_cast<uint32_t>(second)-1u<5) {
        const auto words=Game_AddressOf5C54(gptr<void>(scene359()));
        secondWord=Game_GetIndexedWord(words,load<int32_t>(selection+4u*static_cast<uint32_t>(second)));
    }
    constexpr uint32_t globals[]{0x2cca70,0,0x2ce590,0,0};
    (void)Game_ClaimPickedRecordByKey_C01811(load<uint32_t>(globals[GA2_DISC]),signed359(static_cast<uint32_t>(first)),
        signed359(firstWord),static_cast<int32_t>(value),static_cast<uint32_t>(second),signed359(secondWord),key);
    store<uint32_t>(self.addr+0x670+4u*static_cast<uint32_t>(first),static_cast<uint32_t>(value));
    store<uint32_t>(self.addr+0x670+4u*static_cast<uint32_t>(second),static_cast<uint32_t>(key));
}
#endif
GA2_END_DISC_NS
