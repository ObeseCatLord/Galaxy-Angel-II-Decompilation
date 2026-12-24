// Scene singleton access and record totals.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
#if !GA2_FAMILY_IS(A)
constexpr uint32_t sceneSlot[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
#endif
constexpr uint32_t recordScene[]{0x2d3be8,0,0x2d56e8,0,0};

gptr<void> ensureScene(uint32_t slot)
{
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return gptr<void>(scene);
}


}

// orig mugen-1 0x140e00, eigou-1 0x140a10, eigou-2 0x141c30; cluster C01079
// Read six bytes from the scene's data block into consecutive words.
#if !GA2_FAMILY_IS(A)
void Game_ReadSceneDataWords_C01079(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x00,16);
    w114::save(frame,0x08,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
    const auto scene=ensureScene(sceneSlot[GA2_DISC]);
    constexpr uint32_t dataOffset[]{0,0x9d85,0,0xae98,0x9d89};
    const uint32_t data=load<uint32_t>(scene.addr+0x1c)+dataOffset[GA2_DISC];
    const uint32_t first=load<uint8_t>(data+2);
    store<uint32_t>(self.addr+0xfc,first==0 ? 1u : 0u);
    for(uint32_t i=1;i<6;++i)
        store<uint32_t>(self.addr+0xfc+4*i,load<uint8_t>(data+2+i));
}
#endif

// orig zettai 0x144ad0, mugen-2 0x1453f0; cluster C06745
// Copy the selected scene words and sum entries with either leading word set.
#if GA2_FAMILY_IS(A)
void Game_UpdateSceneWordTotal_C06745(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x00,16);
    w114::save(frame,0x08,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
    const auto scene=ensureScene(recordScene[GA2_DISC]);
    const uint32_t data=load<uint32_t>(scene.addr+0x1c)+(GA2_DISC_IS(ZETTAI)?4u:0xcu);
    store<uint32_t>(self.addr+0x5c,0);
    const int32_t count=load<int32_t>(self.addr+0x40);
    if(count<=0) return;
    const uint32_t entries=load<uint32_t>(self.addr+0x64);
    const uint32_t output=load<uint32_t>(self.addr+0x58);
    for(int32_t i=0;i<count;++i) {
        const uint32_t entry=entries+static_cast<uint32_t>(i)*0x9c;
        const uint32_t index=load<uint32_t>(entry+0x10);
        const uint32_t value=load<uint32_t>(data+index*4+0x30);
        store<uint32_t>(output+4+static_cast<uint32_t>(i)*0x7c,value);
        if(load<uint32_t>(entry) || load<uint32_t>(entry+4))
            store<uint32_t>(self.addr+0x5c,load<uint32_t>(self.addr+0x5c)+value);
    }
}
#endif

// orig mugen-1 0x147780, eigou-1 0x148628, eigou-2 0x1482c0; cluster C01145
// Copy paired scene words to the output records and accumulate active entries.
#if !GA2_FAMILY_IS(A)
void Game_UpdateSceneWordPairTotal_C01145(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x00,16);
    w114::save(frame,0x08,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
    const auto scene=ensureScene(sceneSlot[GA2_DISC]);
    constexpr uint32_t dataOffset[]{0,0x14,0,0xc,0x18};
    constexpr uint32_t indexSlot[]{0,0x2d93b4,0,0x2e7434,0x2da45c};
    const bool extended=GA2_DISC_IS(EIGOU_1);
    const uint32_t countOffset=extended?0xe0u:0xc0u;
    const uint32_t lowOffset=extended?0xfcu:0xdcu;
    const uint32_t highOffset=extended?0x100u:0xe0u;
    const uint32_t outputOffset=extended?0xf8u:0xd8u;
    const uint32_t entriesOffset=extended?0x108u:0xe8u;
    constexpr uint32_t outputStride=0x8cu;
    const uint32_t entryStride=extended?0xbcu:(GA2_DISC_IS(MUGEN_1)?0xa0u:0xb8u);
    const uint32_t indexOffset=extended?0x18u:0x14u;
    const uint32_t data=load<uint32_t>(scene.addr+0x1c)+dataOffset[GA2_DISC];
    store<uint32_t>(self.addr+lowOffset,0);
    store<uint32_t>(self.addr+highOffset,0);
    const int32_t count=load<int32_t>(self.addr+countOffset);
    if(count<=0) return;
    const uint32_t bank=load<uint32_t>(indexSlot[GA2_DISC])<<5;
    const uint32_t output=load<uint32_t>(self.addr+outputOffset);
    const uint32_t entries=load<uint32_t>(self.addr+entriesOffset);
    const uint32_t upper=extended?0x1830u:0x14f0u;
    const uint32_t lower=extended?0x1530u:0x11f0u;
    const uint32_t limit=extended?999999999u:100000000u;
    for(int32_t i=0;i<count;++i) {
        const uint32_t entry=entries+static_cast<uint32_t>(i)*entryStride;
        const uint32_t index=(bank+load<uint32_t>(entry+indexOffset))*4;
        const uint32_t high=load<uint32_t>(data+index+upper);
        const uint32_t low=load<uint32_t>(data+index+lower);
        const uint32_t dest=output+static_cast<uint32_t>(i)*outputStride;
        store<uint32_t>(dest+8,high);
        store<uint32_t>(dest+4,low);
        if(!load<uint32_t>(entry) && !load<uint32_t>(entry+4)) continue;
        const uint32_t sumLow=load<uint32_t>(self.addr+lowOffset)+low;
        const uint32_t oldHigh=load<uint32_t>(self.addr+highOffset);
        store<uint32_t>(self.addr+lowOffset,sumLow>limit?limit:sumLow);
        if(oldHigh!=0xffffffffu)
            store<uint32_t>(self.addr+highOffset,high==0xffffffffu?high:oldHigh+high);
    }
}
#endif

// orig zettai 0x1f7e08, mugen-1 0x2113a8, mugen-2 0x1f98b0, eigou-1 0x21da40, eigou-2 0x212108; cluster C03944
// Write the resolved handle's count and the caller's selected words to the scene.
void Game_SetSceneHandleWords_C03944(gptr<void> self,int64_t index)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x00,16);
    w114::save(frame,0x08,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,31);
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    const auto scene=ensureScene(scenes[GA2_DISC]);
    const auto dest=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene.addr+0x1c)));
    uint32_t table=load<uint32_t>(handles[GA2_DISC]);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(handles[GA2_DISC],table);
    }
    const uint32_t obj=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self.addr+0x24));
#if GA2_FAMILY_IS(A)
    constexpr int32_t countWord=0x17, selectionWord=0x18;
#else
    constexpr int32_t countWord=0x1b, selectionWord=0x1c;
#endif
    Game_SetWordAt(dest,countWord,load<uint32_t>(obj+0x60)+1u);
    if(index>=0) Game_SetWordAt(dest,selectionWord,static_cast<uint32_t>(index));
#if !GA2_FAMILY_IS(A)
    Game_SetWordAt(dest,0x1d,load<uint32_t>(self.addr+0x78));
#endif
}
GA2_END_DISC_NS
