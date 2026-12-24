// Scene selection navigation.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include <limits>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x141988, mugen-1 0x143cb0, mugen-2 0x1423d0, eigou-1 0x144ce8, eigou-2 0x144900; cluster C01124
// Move within the selected entry or search the surrounding entries for an available record.
uint32_t C01124(gptr<void> self,int64_t step)
{
    ::ga2::GuestFrame frame(0x60);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    const uint32_t p=self.addr;
    constexpr uint32_t row=GA2_DISC_IS(EIGOU_1)?0x10c:0xf8;
    constexpr uint32_t col=GA2_DISC_IS(EIGOU_1)?0x114:0x100;
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0x118:0x104;
    constexpr uint32_t tableOffset=GA2_DISC_IS(EIGOU_1)?0x11c:0x108;
    constexpr uint32_t destination=GA2_DISC_IS(EIGOU_1)?0x120:0x10c;
    const uint32_t original=load<uint32_t>(p+row)*6u+load<uint32_t>(p+col);
    const uint32_t oldIndex=load<uint32_t>(p+selected);
    store<uint32_t>(frame.addr(),oldIndex);
    if(Game_SelectSceneEntry_C01125(self,static_cast<int32_t>(step))) return 1;
    const uint32_t table=load<uint32_t>(p+tableOffset)+(GA2_DISC_IS(EIGOU_1)?0x28:load<uint32_t>(p+0xf4)*16u+8u);
    const int32_t count=load<int32_t>(table);
    constexpr uint32_t firstBreak=GA2_DISC_IS(EIGOU_1)?0x78:0x84;
    constexpr uint32_t laterBreak=GA2_DISC_IS(EIGOU_1)?0x94:0xa4;
    const uint32_t records=load<uint32_t>(table+0xc);
    int32_t current=static_cast<int32_t>(original);
    uint32_t record;
    bool first=true;
    for(;;) {
        if(!count) {
            const uint32_t at=kAddr_C01124+(first?firstBreak:laterBreak);
            trap::breakAt(at,at-4);
        }
        const int32_t dividend=static_cast<int32_t>(static_cast<uint32_t>(current)+static_cast<uint32_t>(count)+static_cast<uint32_t>(step));
        current=count==0?dividend:(count==-1 && dividend==std::numeric_limits<int32_t>::min()?0:dividend%count);
        record=records+static_cast<uint32_t>(current)*(GA2_DISC_IS(EIGOU_1)?336u:300u);
        if((load<uint32_t>(record)!=1 && load<int16_t>(record+6)>0) || static_cast<uint32_t>(current)==original) break;
        first=false;
    }
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    const uint32_t sceneSlot=scenes[GA2_DISC];
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t flags=load<uint32_t>(scene+0x1c)+(GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8);
    const int32_t size=load<int16_t>(record+4);
    int32_t index=0;
    if(step>0) {
        for(int32_t i=0;i<size;++i) {
            const int32_t key=load<int32_t>(record+8+4u*static_cast<uint32_t>(i));
            if(Game_TestIndexedBit_C01572(gptr<void>(flags),static_cast<uint64_t>(static_cast<int64_t>(key)))) { index=i; break; }
        }
    } else {
        for(int32_t i=size-1;i>=0;--i) {
            const int32_t key=load<int32_t>(record+8+4u*static_cast<uint32_t>(i));
            if(Game_TestIndexedBit_C01572(gptr<void>(flags),static_cast<uint64_t>(static_cast<int64_t>(key)))) { index=i; break; }
        }
    }
    if(static_cast<uint32_t>(current)==original && static_cast<uint32_t>(index)==oldIndex) return 0;
    store<uint32_t>(p+row,static_cast<uint32_t>(current/6));
    store<uint32_t>(p+col,static_cast<uint32_t>(current%6));
    store<uint32_t>(p+selected,static_cast<uint32_t>(index));
    Game_UpdateSelectionReferences_C01128(self);
    const uint32_t target=load<uint32_t>(p+destination);
    const uint32_t source=load<uint32_t>(p+tableOffset);
    (void)Libc_strcpy(gptr<char>(target+0x24),gptr<const char>(record+static_cast<uint32_t>(index)*32u+(GA2_DISC_IS(EIGOU_1)?0x2c:0x28)));
    (void)Libc_strcpy(gptr<char>(target+4),gptr<const char>(source+(GA2_DISC_IS(EIGOU_1)?0x38:0x68)));
    if(load<uint32_t>(target)==2 && load<uint32_t>(target+0x44)) {
        const uint32_t previous=load<uint32_t>(target+0x48);
        if(previous) Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(previous))));
        store<uint32_t>(target+0x48,load<uint32_t>(target+0x44));
        store<uint32_t>(target+0x5c,load<uint32_t>(target+0x54));
        store<uint32_t>(target+0x60,load<uint32_t>(target+0x58));
        store<uint32_t>(target+0x44,0);
    }
    store<uint32_t>(target,1);
    return 1;
}
GA2_END_DISC_NS
