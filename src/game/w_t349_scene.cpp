// Scene records, selection, and sound settings for t349.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlot349[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene349()
{
    const uint32_t slot=sceneSlot349[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint64_t signed349(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x13ecc8, eigou-1 0x13e8d8, eigou-2 0x13faf8; cluster C01036
// Copy the scene sound controls and apply the selected mode.
void C01036(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0xae98u:GA2_DISC_IS(MUGEN_1)?0x9d85u:0x9d89u;
    constexpr uint32_t soundSlot=GA2_DISC_IS(EIGOU_1)?0x2e0e60u:GA2_DISC_IS(MUGEN_1)?0x2d2de0u:0x2d3e60u;
    const uint32_t settings=load<uint32_t>(scene349()+0x1c)+bias;
    store<uint8_t>(settings+2,load<uint32_t>(self.addr+0xfc)==0?1:0);
    for (uint32_t i=0;i<5;++i)
        store<uint8_t>(settings+3+i,load<uint8_t>(self.addr+0x100+4*i));
    const uint32_t mode=load<uint32_t>(self.addr+0xf8);
    if (mode>=6 || mode==1) return;
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
    if (mode!=2) return;
    const uint32_t old=load<uint32_t>(self.addr+0x114);
    if (old) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(soundSlot)),static_cast<int32_t>(old));
        store<uint32_t>(self.addr+0x114,0);
    }
    if (load<uint8_t>(settings+4)) {
        const uint32_t handle=Common_PlaySoundOnFreeStream_C00652(
            gptr<void>(load<uint32_t>(soundSlot)),0,GA2_DISC_IS(EIGOU_1)?0x1fff:0x3fff,0,0);
        store<uint32_t>(self.addr+0x114,handle);
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x143ba0; cluster C01117
// Count enabled keys in each scene record and store both totals.
void C01117(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60);
    for (uint32_t i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    const uint32_t bits=load<uint32_t>(scene349()+0x1c)+8;
    int32_t totalKeys=0, enabledKeys=0;
    const int32_t count=load<int32_t>(self.addr+0x28);
    for (int32_t i=0;i<count;++i) {
        const uint32_t record=load<uint32_t>(self.addr+0x34)+static_cast<uint32_t>(i)*0x150u;
        int32_t enabled=0;
        for (int32_t key=0;key<load<int16_t>(record+4);++key) {
            const uint32_t index=load<uint32_t>(record+8+4u*static_cast<uint32_t>(key));
            const uint32_t found=load<uint32_t>(record)==1
                ? Game_C01574(gptr<void>(bits),static_cast<int32_t>(index))
                : Game_TestIndexedBit_C01572(gptr<void>(bits),signed349(index));
            if (found) ++enabled;
        }
        const int32_t keys=load<int16_t>(record+4);
        store<uint16_t>(record+6,static_cast<uint16_t>(enabled));
        totalKeys+=keys;
        enabledKeys+=enabled;
    }
    store<uint32_t>(self.addr+4,static_cast<uint32_t>(totalKeys));
    store<uint32_t>(self.addr+0x30,static_cast<uint32_t>(totalKeys));
    store<uint32_t>(self.addr,static_cast<uint32_t>(enabledKeys));
    store<uint32_t>(self.addr+0x2c,static_cast<uint32_t>(enabledKeys));
}
#endif

// orig zettai 0x144478, mugen-1 0x146ed0, mugen-2 0x144d98, eigou-1 0x147cd8, eigou-2 0x1479e8; cluster C01140
// Select the matching packed scene key before stepping the gauge.
void C01140(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    constexpr uint32_t stateOffset[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    constexpr uint32_t keyOffset[]{0x8b48,0x9d94,0x8b50,0xaea8,0x9d98};
    const uint32_t data=load<uint32_t>(scene349()+0x1c);
    const uint32_t state=load<uint32_t>(data+stateOffset[GA2_DISC]);
    if (state!=1 && state!=2) return;
    if (state==2) {
        constexpr uint32_t selected=GA2_FAMILY_IS(A)?0x3cu:GA2_DISC_IS(EIGOU_1)?0xdcu:0xbcu;
        store<uint32_t>(self.addr+selected,0);
    } else {
        constexpr uint32_t countOffset=GA2_FAMILY_IS(A)?0x40u:GA2_DISC_IS(EIGOU_1)?0xe0u:0xc0u;
        constexpr uint32_t listOffset=GA2_FAMILY_IS(A)?0x64u:GA2_DISC_IS(EIGOU_1)?0x108u:0xe8u;
        constexpr uint32_t selected=countOffset-4;
        // The index arithmetic differs even between the two B editions.
        constexpr uint32_t entryStride[]{0x9c,0xa0,0x9c,0xbc,0xb8};
        const uint32_t stride=entryStride[GA2_DISC];
        const uint32_t key=load<uint32_t>(data+keyOffset[GA2_DISC]);
        const uint32_t high=static_cast<uint32_t>(static_cast<int32_t>(key)>>16);
        const uint32_t low=key&0xffffu;
        const int32_t count=load<int32_t>(self.addr+countOffset);
        if (count>0) {
            const uint32_t list=load<uint32_t>(self.addr+listOffset);
            for (int32_t index=0;index<count;++index) {
                const uint32_t entry=list+static_cast<uint32_t>(index)*stride;
                if (load<uint32_t>(entry)==high && load<uint32_t>(entry+4)==low) {
                    store<uint32_t>(self.addr+selected,static_cast<uint32_t>(index));
                    break;
                }
            } // The exhausted branch leaves the previous selection intact.
        }
    }
    Game_StepGaugeTarget_C01215(self,1);
}

// orig zettai 0x200018, mugen-1 0x2196b8, mugen-2 0x201ac0, eigou-1 0x2262b8, eigou-2 0x21a728; cluster C04092
// Apply the scene command records in order, resolving indexed words when requested.
void C04092(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,31);
    const auto target=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene349()+0x1c)));
    uint32_t index=0;
    for (;;) {
        const uint32_t begin=load<uint32_t>(self.addr+0x58);
        const uint32_t end=load<uint32_t>(self.addr+0x5c);
        const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>5);
        if (index>=count) break;
        const uint32_t record=begin+index*0x20u;
        const uint32_t kind=load<uint32_t>(record+4);
        const uint32_t slot=load<uint32_t>(record+0xc);
        const uint32_t value=load<uint32_t>(record+0x10);
        if (kind==0) {
            Game_SetWordAt(target,static_cast<int32_t>(slot),value);
        } else if (kind==1 && static_cast<int32_t>(value)>=0) {
            const uint32_t table=load<uint32_t>(record+0x1c);
            const uint32_t first=load<uint32_t>(table+4);
            const uint32_t size=static_cast<uint32_t>(static_cast<int32_t>(load<uint32_t>(table+8)-first)>>3);
            const uint32_t word=value<size?load<uint32_t>(first+value*8u):0;
            Game_SetWordAt(target,static_cast<int32_t>(slot),word);
        } else if (kind==2) {
            Game_C01610(target,slot,signed349(value));
        }
        ++index;
    }
}
GA2_END_DISC_NS
