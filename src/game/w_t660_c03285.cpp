#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4650u,0x301d20u,0x2e62f0u,0x310390u,0x303150u};
constexpr uint32_t kKey[5]={0x2e4668u,0x301d38u,0x2e6308u,0x3103a8u,0x303168u};
constexpr uint32_t kListSection[5]={0x2e4670u,0x301d40u,0x2e6310u,0x3103b0u,0x303170u};
constexpr uint32_t kNodeP1[5]={0x1d1110u,0x1e8c20u,0x1d2bb0u,0x1f2bd8u,0x1e9800u};
constexpr uint32_t kDefaults[5]={0x2e46a8u,0x301d78u,0x2e6348u,0x3103e8u,0x3031a8u};
constexpr uint32_t kStaticRows[5]={0x2e48c8u,0x301f98u,0x2e6568u,0x310698u,0x3033c8u};
constexpr uint32_t kTextureOffset[5]={0x60u,0x60u,0x60u,0x68u,0x60u};
constexpr uint32_t kTextureCount[5]={26u,26u,26u,30u,26u};
constexpr uint32_t kLayoutShift[5]={0u,0u,0u,0x18u,0u};
}
// orig zettai 0x1ceba0, mugen-1 0x1e66a8, mugen-2 0x1d0640, eigou-1 0x1f05f8, eigou-2 0x1e7288; cluster C03285
// Load the advanced particle texture table, its named resources, and the object defaults.
void Game_LoadAdvParticleTextures_C03285(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4);w114::save(frame,0x28u,w114::kS5);
    w114::save(frame,0x30u,22u);w114::save(frame,0x38u,23u);
    w114::save(frame,0x40u,w114::kRa);
    uint32_t db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(!db){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    const uint32_t reader=Game_GetWord150(gptr<void>(db));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSection[GA2_DISC]));
    const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];i++){
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),i,gptr<const char>(0u));
        const auto texture=C00191(path,suffix.addr);
        store<uint32_t>(self.addr+kTextureOffset[GA2_DISC]+i*4u,texture.addr);
        if(texture.addr){
            const uint32_t width=Axl_GetU16_54(texture),height=Axl_GetU16_56(texture);
            const uint64_t packed=(static_cast<uint64_t>(width-1u)<<14u)|(static_cast<uint64_t>(height-1u)<<34u)|10u;
            Axl_SetU64_10(texture,packed);
        }
    }
    (void)Common_AllocSortedNode(gptr<void>(load<uint32_t>(self.addr+0x48u)),kNodeP1[GA2_DISC],self.addr,1u,0x7d1u);
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kListSection[GA2_DISC]));
    const auto suffix2=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    for(int32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?6:4);i++){
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),i,gptr<const char>(0u));
        const auto item=C00581(gptr<void>(load<uint32_t>(self.addr+0x48u)),path,suffix2,0u,0x7d1u);
        store<uint32_t>(self.addr+0x50u+static_cast<uint32_t>(i)*4u,item.addr);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    const uint32_t shift=kLayoutShift[GA2_DISC];
    store<uint32_t>(self.addr+0xc8u+shift,0x18u);
    for(uint32_t off=0xccu;off<=0xd8u;off+=4u)store<uint32_t>(self.addr+off+shift,0x20u);
    store<uint32_t>(self.addr+0xdcu+shift,0x28u);
    store<uint32_t>(self.addr+0x1a4u+shift,0xbf800000u);
    store<uint32_t>(self.addr+0x1a8u+shift,0u);store<uint32_t>(self.addr+0x1acu+shift,0u);
    store<uint32_t>(self.addr+0x1b0u+shift,0u);
    for(uint32_t i=0;i<0x24u;i++)store<uint8_t>(self.addr+0xe0u+shift+i,load<uint8_t>(kDefaults[GA2_DISC]+i));
    store<uint32_t>(self.addr+0x100u+shift,0u);store<uint32_t>(self.addr+0xfcu+shift,0u);
    for(uint32_t i=0;i<0x24u;i++)store<uint8_t>(self.addr+0x128u+shift+i,load<uint8_t>(self.addr+0xe0u+shift+i));
    for(uint32_t i=0;i<0x24u;i++)store<uint8_t>(self.addr+0x104u+shift+i,load<uint8_t>(self.addr+0x128u+shift+i));
    for(uint32_t i=0;i<0x1cu;i++)store<uint8_t>(self.addr+0x14cu+shift+i,load<uint8_t>(kStaticRows[GA2_DISC]+i));
    store<uint32_t>(self.addr+0x164u+shift,0u);
    for(uint32_t i=0;i<0x1cu;i++)store<uint8_t>(self.addr+0x184u+shift+i,load<uint8_t>(self.addr+0x14cu+shift+i));
    for(uint32_t i=0;i<0x1cu;i++)store<uint8_t>(self.addr+0x168u+shift+i,load<uint8_t>(self.addr+0x184u+shift+i));
}
GA2_END_DISC_NS
