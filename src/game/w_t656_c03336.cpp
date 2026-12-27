#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kPathCount[5]={100u,128u,100u,128u,128u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4af8u,0x3021c8u,0x2e6798u,0x310940u,0x3035f8u};
constexpr uint32_t kKey[5]={0x2e4b10u,0x3021e0u,0x2e67b0u,0x310958u,0x303610u};
uint32_t getDb(uint32_t slot)
{
    uint32_t db=load<uint32_t>(slot);
    if(!db){const auto made=C00059(0x154u);Game_InitAdvModeResourceDB_C03221(made);db=made.addr;store<uint32_t>(slot,db);}
    return db;
}
}
// orig zettai 0x1d25d0, mugen-1 0x1ea800, mugen-2 0x1d4070, eigou-1 0x1f47f0, eigou-2 0x1eb3e0; cluster C03336
// Refresh both 100-entry resource path arrays, then rebuild the two background model records.
void Game_RefreshAdvResourceCache_C03336(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5);
    w114::save(frame,0x30u,22u); w114::save(frame,0x38u,23u);
    w114::save(frame,0x40u,30u); w114::save(frame,0x48u,w114::kRa);
    const uint32_t slot=kDbSlot[GA2_DISC];
    const uint32_t db=getDb(slot);
    const auto first=Game_AddressOfRecord38(gptr<void>(db),1u);
    const auto second=Game_AddressOfRecord38(gptr<void>(db),2u);
    const uint64_t suffix=Game_ReturnArg0(first.addr);
    // The two path arrays are contiguous. Zettai and Mugen 2 have 100
    // entries per array, so their second array starts at +0x204.
    constexpr uint32_t secondOffset=0x74u+4u*kPathCount[GA2_DISC];
    for(int32_t i=0;i<static_cast<int32_t>(kPathCount[GA2_DISC]);i++) {
        const auto p0=Game_ElementAddr28(first,i);
        const auto p1=Game_ElementAddr28(second,i);
        const uint32_t out0=(!p0.addr || !load<uint8_t>(p0.addr))?0u:C00191(gptr<const char>(p0.addr),suffix).addr;
        const uint32_t out1=(!p1.addr || !load<uint8_t>(p1.addr))?0u:C00191(gptr<const char>(p1.addr),suffix).addr;
        store<uint32_t>(self.addr+0x74u+static_cast<uint32_t>(i)*4u,out0);
        store<uint32_t>(self.addr+secondOffset+static_cast<uint32_t>(i)*4u,out1);
    }
    const uint32_t reader=Game_GetWord150(gptr<void>(getDb(slot)));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSection[GA2_DISC]));
    const auto key=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    for(uint32_t i=0;i<2;i++) {
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i),gptr<const char>(0u));
        const auto resource=C00581(gptr<void>(load<uint32_t>(self.addr+0x48u)),path,key,0u,0u);
        store<uint32_t>(self.addr+0x4cu+i*4u,resource.addr);
        const auto part0=Cg_FindPart(gptr<void>(load<uint32_t>(self.addr+0x48u)),resource,0);
        store<uint32_t>(self.addr+0x54u+i*8u,part0.addr);
        const auto part1=Cg_FindPart(gptr<void>(load<uint32_t>(self.addr+0x48u)),resource,1);
        store<uint32_t>(self.addr+0x58u+i*8u,part1.addr);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    store<uint32_t>(self.addr+0x64u,0u);
    store<uint32_t>(self.addr+0x68u,0u);
    Game_ChangeAdvResource_C03338(self,-1);
}
GA2_END_DISC_NS
