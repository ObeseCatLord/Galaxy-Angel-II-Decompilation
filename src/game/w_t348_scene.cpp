// Scene condition evaluation and sound settings dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots348[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t sceneNode348()
{
    const uint32_t slot=sceneSlots348[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
uint32_t compare348(uint32_t value,uint32_t op,uint32_t other)
{
    const int32_t lhs=static_cast<int32_t>(value), rhs=static_cast<int32_t>(other);
    switch(op) {
    case 0: return value==other;
    case 1: return value!=other;
#if GA2_DISC_IS(EIGOU_1)
    case 2: return lhs>=rhs;
    case 3: return lhs<=rhs;
    case 4: return lhs>rhs;
    case 5: return lhs<rhs;
#else
    case 2: return lhs>rhs;
    case 3: return lhs<rhs;
    case 4: return lhs>=rhs;
    case 5: return lhs<=rhs;
#endif
    default: return 0;
    }
}

}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x13f568, eigou-1 0x13f178, eigou-2 0x140398; cluster C01041
// Copy the scene sound settings and dispatch the selected sound action.
void C01041(gptr<void> self)
{
    uint32_t settings=0,pad=0;
    uint32_t mode=0;
    bool applyTail=false,padTail=false;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17);
        w114::save(frame,0x10,18); w114::save(frame,0x18,31);
        const uint32_t scene=sceneNode348();
        constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0xae98:GA2_DISC_IS(EIGOU_2)?0x9d89:0x9d85;
        settings=scene+bias;
        store<uint8_t>(settings+1,load<uint8_t>(self.addr+0xd8));
        store<uint8_t>(settings+2,load<uint32_t>(self.addr+0xdc)==0);
        for(uint32_t i=0;i<3;++i)
            store<uint8_t>(settings+4+i,load<uint8_t>(self.addr+0xe0+4*i));
        mode=load<uint32_t>(self.addr+0xd4);
        if(mode>4) return;
        applyTail=mode==1 || mode==3 || mode==4;
        if(!applyTail) {
            Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
            if(mode==0 && load<uint8_t>(settings+1)) {
                padTail=true;
                constexpr uint32_t pads[]{0,0x2f0380,0,0x2fe480,0x2f1440};
                pad=load<uint32_t>(pads[GA2_DISC]);
                if(!pad) {
                    pad=C00059(0x20).addr;
                    Common_InitObjectWithTable1C(gptr<void>(pad));
                    store<uint32_t>(pads[GA2_DISC],pad);
                }
            } else if(mode==2) {
                constexpr uint32_t managers[]{0,0x2d2de0,0,0x2e0e60,0x2d3e60};
                const uint32_t slot=managers[GA2_DISC];
                const uint32_t previous=load<uint32_t>(self.addr+0xec);
                if(previous) {
                    Common_ActivateSlot(gptr<void>(load<uint32_t>(slot)),static_cast<int32_t>(previous));
                    store<uint32_t>(self.addr+0xec,0);
                }
                if(load<uint8_t>(settings+4)) {
                    const uint32_t result=Common_PlaySoundOnFreeStream_C00652(
                        gptr<void>(load<uint32_t>(slot)),0,GA2_DISC_IS(EIGOU_1)?0x1fff:0x3fff,0,0);
                    store<uint32_t>(self.addr+0xec,result);
                }
            }
        }
    }
    // These paths jump to the sound routines after restoring the guest frame.
    if(applyTail) Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
    else if(padTail) C00489(gptr<void>(pad),0xa0,0.5f);
}
#endif

// orig zettai 0x1ffe78, mugen-1 0x219518, mugen-2 0x201920, eigou-1 0x226118, eigou-2 0x21a588; cluster C04091
// Resolve each 32-byte condition record into its result word.
void C04091(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    const auto words=Game_AddressOf5C54(gptr<void>(sceneNode348()));
    uint32_t index=0;
    for(;;) {
        const uint32_t start=load<uint32_t>(self.addr+0x58);
        const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(
            load<uint32_t>(self.addr+0x5c)-start)>>5);
        if(index>=count) break;
        const uint32_t record=start+index*0x20;
        const int32_t kind=load<int32_t>(record+4);
        if(kind==0 || kind==1 || kind==2) {
            const int32_t key=load<int32_t>(record+0xc);
            uint32_t result=kind==2 ? static_cast<uint32_t>(Game_TestBit100(words,key))
                                    : Game_GetIndexedWord(words,key);
            if(kind==1) {
                const uint32_t list=load<uint32_t>(record+0x1c);
                const uint32_t first=load<uint32_t>(list+4);
                const uint32_t n=static_cast<uint32_t>(static_cast<int32_t>(
                    load<uint32_t>(list+8)-first)>>3);
                uint32_t j=0;
                while(j<n && load<uint32_t>(first+8*j)!=result) ++j;
                result=j<n?j:0xffffffffu;
            }
            store<uint32_t>(record+0x10,result);
        }
        ++index;
    }
}

// orig zettai 0x2010b0, mugen-1 0x21a7d0, mugen-2 0x202b58, eigou-1 0x227418, eigou-2 0x21b840; cluster C04106
// Evaluate a condition tree, short circuiting conjunctions and disjunctions.
uint32_t C04106(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const int32_t kind=load<int32_t>(self.addr);
    if(kind==2) {
        if(!C04106(gptr<void>(load<uint32_t>(self.addr+4)))) return 0;
        return C04106(gptr<void>(load<uint32_t>(self.addr+8)))!=0;
    }
    if(kind==3) {
        if(C04106(gptr<void>(load<uint32_t>(self.addr+4)))) return 1;
        return C04106(gptr<void>(load<uint32_t>(self.addr+8)))!=0;
    }
    if(kind!=0 && kind!=1) return 0;
    const auto words=Game_AddressOf5C54(gptr<void>(sceneNode348()));
    const int32_t key=load<int32_t>(self.addr+4);
    const uint32_t value=kind==0?Game_GetIndexedWord(words,key):
        static_cast<uint32_t>(Game_TestBit100(words,key));
    return compare348(value,load<uint32_t>(self.addr+8),load<uint32_t>(self.addr+0xc));
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x140780, mugen-1 0x142a98, mugen-2 0x1411b8, eigou-2 0x1436f8; cluster C06737
// Count satisfied bits in each scene record and accumulate the six groups.
void C06737(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90);
    w114::save(frame,0x40,16); w114::save(frame,0x48,17);
    w114::save(frame,0x50,18); w114::save(frame,0x58,19);
    w114::save(frame,0x60,20); w114::save(frame,0x68,21);
    w114::save(frame,0x70,22); w114::save(frame,0x78,23);
    w114::save(frame,0x80,30); w114::save(frame,0x88,31);
    const uint32_t scene=sceneNode348();
#if GA2_DISC_IS(ZETTAI)
    const auto direct=gptr<void>(scene);
    const auto indexed=gptr<void>(scene);
#elif GA2_DISC_IS(EIGOU_2)
    const auto direct=gptr<void>(scene+0xc);
    const auto indexed=gptr<void>(scene+0xc);
#else
    const auto direct=gptr<void>(scene+8);
    const auto indexed=gptr<void>(scene+8);
#endif
    uint32_t matched=0, possible=0;
    for(uint32_t group=0;group<6;++group) {
        uint32_t groupMatched=0,groupPossible=0;
        const uint32_t groupOffset=group*0x10;
        const int32_t count=load<int32_t>(self.addr+groupOffset+8);
        for(int32_t i=0;i<count;++i) {
            const uint32_t record=load<uint32_t>(self.addr+groupOffset+0x14)+
                static_cast<uint32_t>(i)*0x12cu;
            uint32_t hits=0;
            const int16_t length=load<int16_t>(record+4);
            for(int32_t j=0;j<length;++j) {
                const int32_t bit=load<int32_t>(record+8+static_cast<uint32_t>(j)*4);
                const uint32_t set=load<uint32_t>(record)==1
                    ? Game_C01574(direct,static_cast<int64_t>(bit))
                    : Game_TestIndexedBit_C01572(indexed,static_cast<uint64_t>(static_cast<int64_t>(bit)));
                if(set) ++hits;
            }
            store<uint16_t>(record+6,static_cast<uint16_t>(hits));
            groupMatched+=hits;
            groupPossible+=static_cast<uint32_t>(static_cast<int32_t>(length));
        }
        store<uint32_t>(self.addr+groupOffset+0xc,groupMatched);
        store<uint32_t>(self.addr+groupOffset+0x10,groupPossible);
        matched+=groupMatched;
        possible+=groupPossible;
    }
    store<uint32_t>(self.addr+4,possible);
    store<uint32_t>(self.addr,matched);
}
#endif
GA2_END_DISC_NS
