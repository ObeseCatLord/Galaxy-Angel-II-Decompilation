#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kSortedP1[5]={0x1e3ff8u,0x1fc618u,0x1e5aa0u,0x206e50u,0x1fd1f8u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e51a0u,0x302870u,0x2e6e40u,0x310ff0u,0x303ca0u};
constexpr uint32_t kKey[5]={0x2e51b0u,0x302880u,0x2e6e50u,0x311000u,0x303cb0u};
}
// orig zettai 0x1e16e8, mugen-1 0x1f9cc8, mugen-2 0x1e3190, eigou-1 0x204470, eigou-2 0x1fa8a8; cluster C03639
// Construct the event-mode particle resource collection and apply its packed texture dimensions.
void Game_LoadAdvParticleEventResources_C03639(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3);
    w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kS5);
    w114::save(frame,0x40u,22u); w114::save(frame,0x48u,23u);
    w114::save(frame,0x50u,30u); w114::save(frame,0x58u,w114::kRa);
    const uint32_t i=GA2_DISC;
    const auto node=Common_AllocSortedNode(gptr<void>(load<uint32_t>(self.addr+0x50u)),kSortedP1[i],self.addr,1u,0x7d2u);
    store<uint32_t>(self.addr+0x54u,node.addr);
    store<float>(self.addr+0xe0u,::ga2::floatFromBits(0x3e800000u));
    store<float>(self.addr+0xe4u,::ga2::floatFromBits(0x3e800000u));
    store<uint32_t>(self.addr+0xe8u,0u);
    uint32_t db=load<uint32_t>(kDbSlot[i]);
    if(!db){const auto made=C00059(0x154u);Game_InitAdvModeResourceDB_C03221(made);db=made.addr;store<uint32_t>(kDbSlot[i],db);}
    const uint32_t reader=Game_GetWord150(gptr<void>(db));
    if(CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSection[i]))) {
        const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kKey[i]),gptr<const char>(0u));
        for(int32_t n=0;n<3;n++) {
            const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),n,gptr<const char>(0u));
            const auto out=path.addr?C00581(gptr<void>(load<uint32_t>(self.addr+0x50u)),path,suffix,0u,0u):gptr<void>(0u);
            store<uint32_t>(self.addr+0x58u+static_cast<uint32_t>(n)*4u,out.addr);
        }
        int32_t id=3;
        for(uint32_t row=0;row<3;row++) for(uint32_t col=0;col<4;col++,id++) {
            const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),id,gptr<const char>(0u));
            const auto tex=C00191(path,suffix.addr);
            store<uint32_t>(self.addr+0x64u+row*0x10u+col*4u,tex.addr);
            if(tex.addr) {
                const uint32_t width=Axl_GetU16_54(tex),height=Axl_GetU16_56(tex);
                const int64_t h=static_cast<int64_t>(height)-((col&1u)?3:1);
                const int64_t w=static_cast<int64_t>(static_cast<int32_t>(width))-1;
                const uint64_t packed=(static_cast<uint64_t>(w)<<14u)|(static_cast<uint64_t>(h)<<34u)|10u;
                Axl_SetU64_10(tex,packed);
            }
        }
        for(uint32_t n=0;n<2;n++) {
            const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),id++,gptr<const char>(0u));
            store<uint32_t>(self.addr+0x94u+n*4u,C00191(path,suffix.addr).addr);
        }
    }
}
GA2_END_DISC_NS
