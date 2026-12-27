// orig zettai 0x1f56c8, mugen-1 0x20eb08, mugen-2 0x1f7180, eigou-1 0x21b130, eigou-2 0x20f868; cluster C03929
// Construct and connect the rambling render task, its camera, route records, and resource objects.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e5c70u,0x303370u,0x2e7910u,0x311bb0u,0x3047f0u};
constexpr uint32_t kKey[5]={0x2e5c80u,0x303380u,0x2e7920u,0x311bc0u,0x304800u};
constexpr uint32_t kSecondSection[5]={0x2e5c98u,0x303398u,0x2e7938u,0x311bd8u,0x304818u};
constexpr uint32_t kDelegateV8[5]={0x2d62b0u,0x2f2ac8u,0x2d7df8u,0x300d08u,0x2f3b88u};
constexpr uint32_t kDelegateV24[5]={0x2d62f0u,0x2f2b08u,0x2d7e38u,0x300d48u,0x2f3bc8u};
constexpr uint32_t kDelegateV2c[5]={0x2d62d8u,0x2f2af0u,0x2d7e20u,0x300d30u,0x2f3bb0u};
constexpr uint32_t kDelegateData0[5]={0x2e5c88u,0x303388u,0x2e7928u,0x311bc8u,0x304808u};
constexpr uint32_t kDelegateData1[5]={0x2e5c90u,0x303390u,0x2e7930u,0x311bd0u,0x304810u};
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kFrameworkManager[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
}
// Listing uses a0/a1/a2 as self, the word stored at +0xc, and the list pointer stored at +8.
uint32_t C03929(gptr<void> self,uint32_t value,gptr<void> list)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame,0x20u,w114::kS0); w114::save(frame,0x28u,w114::kS1);
    w114::save(frame,0x30u,w114::kS2); w114::save(frame,0x38u,w114::kS3);
    w114::save(frame,0x40u,w114::kS4); w114::save(frame,0x48u,w114::kS5);
    w114::save(frame,0x50u,22u); w114::save(frame,0x58u,23u); w114::save(frame,0x60u,w114::kRa);
    store<uint32_t>(self.addr+0x0cu,value); store<uint32_t>(self.addr+8u,list.addr);
    uint32_t db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(!db){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    uint32_t reader=Game_GetWord150(gptr<void>(db));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSection[GA2_DISC]));
    const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    for(int32_t i=0;i<2;i++){
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),i,gptr<const char>(0u));
        store<uint32_t>(self.addr+0x6cu+4u*static_cast<uint32_t>(i),C00581(gptr<void>(load<uint32_t>(self.addr+8u)),path,suffix,1u,0u).addr);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    uint32_t delegate0=C00059(0x54u).addr;
    store<uint64_t>(frame.addr()+0u,load<uint64_t>(kDelegateData0[GA2_DISC]));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(delegate0),0x0cu,0u);
    store<uint32_t>(delegate0+8u,kDelegateV8[GA2_DISC]);store<uint32_t>(delegate0+0x24u,kDelegateV24[GA2_DISC]);store<uint32_t>(delegate0+0x2cu,kDelegateV2c[GA2_DISC]);store<uint32_t>(delegate0+0x48u,self.addr);
    store<uint64_t>(delegate0+0x4cu,load<uint64_t>(frame.addr()+0u));
    uint32_t delegate1=C00059(0x54u).addr;
    store<uint64_t>(frame.addr()+16u,load<uint64_t>(kDelegateData1[GA2_DISC]));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(delegate1),0xfeu,0u);
    store<uint32_t>(delegate1+8u,kDelegateV8[GA2_DISC]);store<uint32_t>(delegate1+0x24u,kDelegateV24[GA2_DISC]);store<uint32_t>(delegate1+0x2cu,kDelegateV2c[GA2_DISC]);store<uint32_t>(delegate1+0x48u,self.addr);
    store<uint64_t>(delegate1+0x4cu,load<uint64_t>(frame.addr()+16u));
    store<uint32_t>(self.addr+0x1cu,load<uint32_t>(delegate0+0x30u));store<uint32_t>(self.addr+0x20u,load<uint32_t>(delegate1+0x30u));store<uint32_t>(self.addr+0x74u,0xffffffffu);
    db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(!db){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    reader=Game_GetWord150(gptr<void>(db));(void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSecondSection[GA2_DISC]));
    const auto route0=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),0,gptr<const char>(0u));
    const auto route1=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),1,gptr<const char>(0u));
    uint32_t records=C00059(0x1748u).addr;Game_InitRecordBlocksAndList_C03886(gptr<void>(records));store<uint32_t>(self.addr+0x14u,records);
    (void)C03888(gptr<void>(records),route0);(void)C03889(gptr<void>(load<uint32_t>(self.addr+0x14u)),route1);
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    uint32_t floor=C00059(0x5cu).addr;Game_LoadRamblingRenderFloorRecords_C03915(gptr<void>(floor),load<uint32_t>(self.addr+0x14u));store<uint32_t>(self.addr+0x10u,floor);
    uint32_t framework=load<uint32_t>(kFrameworkSlot[GA2_DISC]);
    if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(kFrameworkSlot[GA2_DISC],framework);}
    const uint32_t resource=Common_ElementAddr50(gptr<void>(framework),0).addr;
    uint32_t task=C00059(0x90u).addr;C03853(gptr<void>(task),resource,gptr<void>(load<uint32_t>(self.addr+0xcu)));store<uint32_t>(self.addr+0x24u,load<uint32_t>(task+0x30u));
    uint32_t camera=C00059(0x130u).addr;AdvMode_CRamblingCamera_CRamblingCamera(gptr<void>(camera));Game_StoreWord120_C03874(gptr<void>(camera),load<uint32_t>(self.addr+0x24u));
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(kFrameworkManager[GA2_DISC])+0x0cu)),0,gptr<void>(camera));
    store<uint32_t>(load<uint32_t>(self.addr+0x10u)+0x14u,0u);
    uint32_t holder=C00059(0x18u).addr;Game_InitSortedNodeHolder_C04177(gptr<void>(holder),load<uint32_t>(self.addr+0xcu),0x76cu);store<uint32_t>(self.addr+0x18u,holder);
    Game_SetRaHandleIndexedBitsAndVisible_C03959(self,1u);Game_UpdateCgDisplayFromFlags_C03936(self);
    return 1u;
}
GA2_END_DISC_NS
