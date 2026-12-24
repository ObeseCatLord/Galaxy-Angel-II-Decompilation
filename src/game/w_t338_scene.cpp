// Scene transitions and staff roll resource handling for t338.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneGlobal338[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint64_t signedWord338(uint32_t word) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
uint32_t scene338() {
    const uint32_t global=sceneGlobal338[GA2_DISC];
    uint32_t scene=load<uint32_t>(global);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(global,scene);
    }
    return scene;
}
void addSceneFlag338(uint32_t node,uint32_t aggregate,uint32_t mask) {
    store<uint32_t>(node,load<uint32_t>(node)|mask);
    store<uint32_t>(aggregate,load<uint32_t>(aggregate)|mask);
}
}

// orig zettai 0x141c20, mugen-1 0x143f48, mugen-2 0x142668, eigou-1 0x144f70, eigou-2 0x144b98; cluster C01125
// Find the next eligible scene entry and copy its transition parameters.
uint32_t Game_SelectSceneEntry_C01125(gptr<void> self, int32_t step)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23);
    w114::save(frame,0x40,30); w114::save(frame,0x48,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t rowOff=0x10c, columnOff=0x114, tableOff=0x11c, tableBias=0x34;
    constexpr uint32_t currentOff=0x118, destinationOff=0x120, sourceOff=0x11c, sourceBias=0x38, recordSize=336;
#else
    constexpr uint32_t rowOff=0xf8, columnOff=0x100, tableOff=0x108, tableBias=0x14;
    constexpr uint32_t currentOff=0x104, destinationOff=0x10c, sourceOff=0x108, sourceBias=0x68, recordSize=300;
#endif
    const uint32_t row=load<uint32_t>(self.addr+rowOff);
    const uint32_t column=load<uint32_t>(self.addr+columnOff);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t tableAddress=load<uint32_t>(self.addr+0x11c);
#else
    const uint32_t tableAddress=load<uint32_t>(self.addr+tableOff)+(load<uint32_t>(self.addr+0xf4)<<4);
#endif
    const uint32_t record=load<uint32_t>(tableAddress+tableBias)+(row*6u+column)*recordSize;
    if(load<int16_t>(record+6)<=0) return 0;
    const uint32_t scene=load<uint32_t>(scene338()+0x1c);
    int32_t index=static_cast<int32_t>(load<uint32_t>(self.addr+currentOff)+static_cast<uint32_t>(step));
    if(index<0 || index>=load<int16_t>(record+4)) return 0;
    for(;;) {
        const uint32_t key=load<uint32_t>(record+8+static_cast<uint32_t>(index)*4);
        if(Game_TestIndexedBit_C01572(gptr<void>(scene+(GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8)),signedWord338(key))) {
            const uint32_t destination=load<uint32_t>(self.addr+destinationOff);
            const uint32_t source=load<uint32_t>(self.addr+sourceOff)+sourceBias;
            (void)Libc_strcpy(gptr<char>(destination+0x24),gptr<const char>(record+(GA2_DISC_IS(EIGOU_1)?0x2cu:0x28u)+static_cast<uint32_t>(index)*0x20u));
            (void)Libc_strcpy(gptr<char>(destination+4),gptr<const char>(source));
            if(load<uint32_t>(destination)==2) {
                const uint32_t pending=load<uint32_t>(destination+0x44);
                if(pending) {
                    const uint32_t previous=load<uint32_t>(destination+0x48);
                    if(previous) Common_ReleasePoolNode_C00195(signedWord338(previous));
                    store<uint32_t>(destination+0x48,load<uint32_t>(destination+0x44));
                    store<uint32_t>(destination+0x5c,load<uint32_t>(destination+0x54));
                    store<uint32_t>(destination+0x60,load<uint32_t>(destination+0x58));
                    store<uint32_t>(destination+0x44,0);
                }
            }
            store<uint32_t>(destination,1);
            store<uint32_t>(self.addr+currentOff,static_cast<uint32_t>(index));
            return 1;
        }
        index=static_cast<int32_t>(static_cast<uint32_t>(index)+static_cast<uint32_t>(step));
        if(index<0 || index>=load<int16_t>(record+4)) return 0;
    }
}

// orig zettai 0x150f10, mugen-1 0x154b48, mugen-2 0x1517c0, eigou-1 0x156ac0, eigou-2 0x1557d8; cluster C01344
// Update the scene's status flags from the active transition and pending entries.
void Game_UpdateSceneFlags_C01344(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t sceneNode=load<uint32_t>(scene338()+0x1c);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t node=sceneNode+0xc;
    constexpr uint32_t stateOff=0x109c, aggregateOff=0x108c;
    if(load<int32_t>(self.addr+stateOff)!=3) return;
    const uint32_t aggregate=self.addr+aggregateOff;
    uint32_t flags=load<uint32_t>(node);
    if(!(flags&0x40)) {
        flags|=0x40;
        store<uint32_t>(node,flags);
        store<uint32_t>(aggregate,(load<uint32_t>(aggregate)|0x40u)&0x07ffffffu);
    }
    uint32_t packed=0x4000u;
    for(unsigned bit=0;bit<6;++bit) {
        if(!(flags&(1u<<bit))) continue;
        if(!(flags&packed)) {
            addSceneFlag338(node,aggregate,packed);
            break;
        }
        packed<<=1;
    }
    flags=load<uint32_t>(node);
    if((flags&0x400011u)==0x11u) addSceneFlag338(node,aggregate,0x400000);
    flags=load<uint32_t>(node);
    if((flags&0x800002u)==2u) addSceneFlag338(node,aggregate,0x800000);
    flags=load<uint32_t>(node);
    if((flags&0x1000028u)==0x28u) addSceneFlag338(node,aggregate,0x1000000);
    flags=load<uint32_t>(node);
    if((flags&0x2000004u)==4u) addSceneFlag338(node,aggregate,0x2000000);
    flags=load<uint32_t>(node);
    if((flags&0x400003fu)==0x3fu) addSceneFlag338(node,aggregate,0x4000000);
#else
#if GA2_FAMILY_IS(A)
    constexpr uint32_t stateOff=0xcf4, aggregateOff=0xce4, countOff=0xcdc, listOff=0xbdc;
    constexpr uint32_t first=0x20, second=0x40;
    const uint32_t flagWord=sceneNode+(GA2_DISC_IS(ZETTAI)?4:0xc);
#else
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t stateOff=0xe34, aggregateOff=0xe24, countOff=0xe1c, listOff=0xd18;
#else
    constexpr uint32_t stateOff=0xe30, aggregateOff=0xe20, countOff=0xe18, listOff=0xd18;
#endif
    constexpr uint32_t first=0x40, second=0x80;
    const uint32_t flagWord=sceneNode+(GA2_DISC_IS(EIGOU_2)?0x10:0xc);
#endif
    const int32_t active=GA2_DISC_IS(EIGOU_2)?4:3;
    uint32_t flags=load<uint32_t>(flagWord);
    if(!(flags&first) && load<int32_t>(self.addr+stateOff)==active) {
        store<uint32_t>(flagWord,flags|first);
        store<uint32_t>(self.addr+aggregateOff,load<uint32_t>(self.addr+aggregateOff)|first);
        flags=load<uint32_t>(flagWord);
    }
    if((flags&second) || load<int32_t>(self.addr+stateOff)!=active) return;
#if GA2_DISC_IS(EIGOU_2)
    // This edition only counts down the pending entries here.
    return;
#else
    const uint32_t low=flags&0x1f;
    bool occupied=false;
    const int32_t count=load<int32_t>(self.addr+countOff);
    const int32_t scanCount=GA2_FAMILY_IS(A) ? count : (count>1 ? count-1 : 0);
    for(int32_t i=0;i<scanCount;++i) {
        if(load<uint32_t>(self.addr+listOff+static_cast<uint32_t>(i)*0x24)) occupied=true;
    }
    if(low==0x1f || occupied) {
        store<uint32_t>(flagWord,flags|second);
        store<uint32_t>(self.addr+aggregateOff,load<uint32_t>(self.addr+aggregateOff)|second);
    }
#endif
#endif
}

// orig mugen-1 0x1f61c0, eigou-1 0x200610, eigou-2 0x1f6da0; cluster C03578
// Resolve the event interface handle and set its resource slot.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_SetEventResource_C03578(gptr<void> unused,uint32_t key,uint32_t word,uint64_t suffix)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    constexpr uint32_t tables[]{0,0x2d29c0,0,0x2e0a40,0x2d3a40};
    constexpr uint32_t modes[]{0,0x2f0e68,0,0x2feff8,0x2f1f28};
    const uint32_t tableGlobal=tables[GA2_DISC], modeGlobal=modes[GA2_DISC];
    uint32_t table=load<uint32_t>(tableGlobal);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(tableGlobal,table);
    }
    uint32_t mode=load<uint32_t>(modeGlobal);
    if(!mode) {
        mode=C00059(GA2_DISC_IS(EIGOU_1)?0x138:0x100).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(mode));
        store<uint32_t>(modeGlobal,mode);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(mode),1);
    const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
    Game_SetAdvResourceSlot_C03418(gptr<void>(object),GA2_DISC_IS(EIGOU_1)?5:3,key,word,suffix);
}
#endif

// orig zettai 0x206b68, mugen-1 0x220330, mugen-2 0x208618, eigou-1 0x22d008, eigou-2 0x2213a0; cluster C04205
// Process at most two staff roll requests, then clear the listed masks.
void Game_ProcessStaffRollRequests_C04205(gptr<void> self)
{
    constexpr uint32_t caches[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23);
#if GA2_FAMILY_IS(A)
    w114::save(frame,0x40,30); w114::save(frame,0x48,31);
#else
    w114::save(frame,0x40,31);
#endif
#else
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,31);
#endif
    int32_t index=static_cast<int32_t>(load<uint32_t>(self.addr+0x64)+1u);
    if(index>=load<int32_t>(self.addr+0x60)) return;
    const uint32_t cacheGlobal=caches[GA2_DISC];
    Game_ClearListedKeyOfTwo(gptr<void>(load<uint32_t>(cacheGlobal)));
    uint32_t requests=0;
    constexpr uint32_t entryStride=GA2_FAMILY_IS(A)?0x38u:0x40u;
    uint32_t entry=load<uint32_t>(self.addr+0x58)+static_cast<uint32_t>(index)*entryStride;
    while(index<load<int32_t>(self.addr+0x60)) {
        const int32_t state=load<int32_t>(entry);
        if(state==3 || state==1 || (GA2_DISC_IS(EIGOU_1) && state==9)) {
            if(Game_RequestStaffRollResource_C04204(self,static_cast<int32_t>(load<uint32_t>(entry+8)),0)) ++requests;
        } else if(state==8) {
            (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(cacheGlobal)),1,
                gptr<const char>(entry+8),0);
            ++requests;
        }
        if(requests>=2) break;
        index=static_cast<int32_t>(static_cast<uint32_t>(index)+1u);
#if GA2_FAMILY_IS(A)
        entry+=0x38u;
#else
        entry+=0x40u;
#endif
    }
    Game_ClearListedMask2OfTwo(gptr<void>(load<uint32_t>(cacheGlobal)));
}

GA2_END_DISC_NS
