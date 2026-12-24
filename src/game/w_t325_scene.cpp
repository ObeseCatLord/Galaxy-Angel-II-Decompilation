// t325: scene initialization from the indexed framework records.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t galaxy325[]{0x2d42e0,0x2f08e0,0x2d5de0,0x2fe9e0,0x2f19a0};
constexpr uint32_t singleton325[]{0x2d4308,0x2f0908,0x2d5e08,0x2fea08,0x2f19c8};
constexpr uint32_t reg325[]{0x2cf840,0x2ebe40,0x2d1340,0x2f9f40,0x2ecf00};
constexpr uint32_t path325[]{0x2dd178,0x2f9998,0x2ded18,0x307c18,0x2facc8};
constexpr uint32_t fw325[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t words325[]{0x2dd180,0x2f99a0,0x2ded20,0x307c20,0x2facd0};
constexpr uint32_t cacheA325[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t cacheB325[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
constexpr uint32_t cachePath325[]{0x2dd208,0x2f9a40,0x2deda8,0x307cc0,0x2fad70};
constexpr uint32_t cacheName325[]{0x2dd218,0x2f9a50,0x2dedb8,0x307cd0,0x2fad80};
constexpr uint32_t size325[]{0x8b60,0x9dbc,0x8b68,0xaed0,0x9dc0};
constexpr uint32_t bias325[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
constexpr uint32_t factory325[]{0x2d4338,0x2f0938,0x2d5e38,0x2fea38,0x2f19f8};
uint32_t framework325() {
    const uint32_t addr=fw325[GA2_DISC];
    uint32_t p=load<uint32_t>(addr);
    if(!p) {
        p=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(p));
        store<uint32_t>(addr,p);
    }
    return p;
}
}
// orig zettai 0x139e00, mugen-1 0x13a978, mugen-2 0x13a628, eigou-1 0x13aad8, eigou-2 0x13b690; cluster C00986
// Initialize the scene's framework records, caches, sound settings and factory.
void Game_InitGalaxyScene_C00986(gptr<void> self)
{
    const bool small=GA2_FAMILY_IS(A);
    const uint32_t count=small?0x22:0x27;
    ::ga2::GuestFrame f(small?0xc0:0xd0);
    const uint32_t saves=small?0x90:0xa0;
    for(unsigned i=0;i<5;++i) w114::save(f,saves+8*i,16+i);
    w114::save(f,saves+0x28,31);
    C00313(self);
    store<uint32_t>(self.addr+0x18,singleton325[GA2_DISC]);
    store<uint32_t>(self.addr+0x1c,0);
    store<uint32_t>(self.addr+0x14,galaxy325[GA2_DISC]);
    Axl_RegisterEntry_C04728(reg325[GA2_DISC]);
    Axl_RegisterEntry_C04728(reg325[GA2_DISC]+0x80);
    (void)C00182(gptr<const char>(path325[GA2_DISC]));
    const auto first=Common_ElementAddr50(gptr<void>(framework325()),0);
    const auto entry=Common_GetEntryAddress8(gptr<void>(framework325()),0);
    (void)Common_StoreInFirstFreeSlot16(first,entry.addr);
    const auto third=Common_ElementAddr50(gptr<void>(framework325()),0);
    Common_AllocateAndClearModelBytes_C00358(third,count);
    for(uint32_t i=0;i<count;++i) store<uint32_t>(f.addr()+4*i,load<uint32_t>(words325[GA2_DISC]+4*i));
    for(uint32_t i=0;i<count;++i) {
        const auto record=Common_ElementAddr50(gptr<void>(framework325()),0);
        Common_SetWordInArray48(record,static_cast<int32_t>(i),load<uint32_t>(f.addr()+4*i));
    }
    Common_InitFileCacheRecord();
    (void)Common_InitMc_C00958();
    const uint32_t scene=C00059(size325[GA2_DISC]).addr;
    Game_ClearFields1544(gptr<void>(scene));
    store<uint32_t>(self.addr+0x1c,scene);
    (void)C01545(gptr<void>(scene));
    C00685(gptr<void>(load<uint32_t>(cacheA325[GA2_DISC])),gptr<const char>(cachePath325[GA2_DISC]));
    (void)C00799(gptr<void>(load<uint32_t>(cacheB325[GA2_DISC])),0,gptr<const char>(cacheName325[GA2_DISC]),0,0);
    const auto settings=gptr<const uint8_t>(scene+bias325[GA2_DISC]);
#if GA2_FAMILY_IS(A)
    Game_ApplyDirectSoundSettings_C06783(settings);
#else
    Game_ApplySoundSettings_C01559(settings);
#endif
    const uint32_t factory=C00059(4).addr;
    store<uint32_t>(factory,factory325[GA2_DISC]);
    (void)Common_NewObjectAndInit_C00317(self,factory,1);
}
GA2_END_DISC_NS
