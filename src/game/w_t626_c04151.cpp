#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSectionA[5]={0x2e6498u,0x303c28u,0x2e8138u,0x312488u,0x3050b8u};
constexpr uint32_t kBaseKey[5]={0x2e64b0u,0x303c40u,0x2e8150u,0x3124a0u,0x3050d0u};
constexpr uint32_t kSectionB[5]={0x2e64b8u,0x303c48u,0x2e8158u,0x3124a8u,0x3050d8u};
}
// orig zettai 0x203110, mugen-1 0x21c840, mugen-2 0x204bb8, eigou-1 0x2294f8, eigou-2 0x21d8b0; cluster C04151
void Game_LoadAdvMatPlayThumbnail_C04151(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3); w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5);
    w114::save(frame,0x30u,22u); w114::save(frame,0x38u,w114::kRa);
    uint32_t db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(db==0u){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    const gptr<CIdxRead> reader(Game_GetWord150(gptr<void>(db)));
    (void)CIdxRead_OpenSection(reader,gptr<const char>(kSectionA[GA2_DISC]));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kBaseKey[GA2_DISC]),gptr<const char>(0u));
    for(int32_t i=0;i<10;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));store<uint32_t>(self.addr+0x8cu+4u*static_cast<uint32_t>(i),path.addr?C00191(path,base.addr).addr:0u);}
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(kSectionB[GA2_DISC]));
    for(int32_t i=0;i<2;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));const uint32_t obj=C00546(gptr<void>(load<uint32_t>(self.addr+0x48u)),path,0u,0u).addr;store<uint32_t>(self.addr+0x4cu+4u*static_cast<uint32_t>(i),obj);
      for(int32_t part=0;part<7;++part){const uint32_t manager=load<uint32_t>(self.addr+0x48u);const uint32_t current=load<uint32_t>(self.addr+0x4cu+4u*static_cast<uint32_t>(i));store<uint32_t>(self.addr+0x54u+0x1cu*static_cast<uint32_t>(i)+4u*static_cast<uint32_t>(part),Cg_FindPart(gptr<void>(manager),gptr<void>(current),part).addr);}}
    CIdxRead_CloseSection(reader);
    store<uint32_t>(self.addr+0xccu,0x3f000000u);
    const uint32_t manager=load<uint32_t>(self.addr+0x48u), object=load<uint32_t>(self.addr+0x4cu);
    const float end=Cg_GetEndTime(gptr<void>(manager),gptr<void>(object));
    store<uint32_t>(self.addr+0xc0u,0u);store<float>(self.addr+0xd0u,end);
    Game_SetSlotPage_C04159(self,1,4);
}
GA2_END_DISC_NS
