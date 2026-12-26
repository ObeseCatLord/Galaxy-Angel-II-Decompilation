#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kDb[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e5120u,0x3027f0u,0x2e6dc0u,0x310f70u,0x303c20u};
constexpr uint32_t kKey[5]={0x2e5138u,0x302808u,0x2e6dd8u,0x310f88u,0x303c38u};
constexpr uint32_t kSection2[5]={0x2e5140u,0x302810u,0x2e6de0u,0x310f90u,0x303c40u};
constexpr uint32_t kNodeArg[5]={0x1e0be8u,0x1f9250u,0x1e2690u,0x2039b8u,0x1f9e30u};
constexpr uint32_t kCacheField[5]={0x67cu,0x680u,0x67cu,0x6a8u,0x680u};
}
// orig zettai 0x1de7c8, mugen-1 0x1f6c88, mugen-2 0x1e0270, eigou-1 0x2010d8, eigou-2 0x1f7868; cluster C03590
// Build the event resource nodes, model path, sorted node, reset fields, and paired resource cache.
void Game_InitEventResources_C03590(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3); w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5); w114::save(frame,0x30u,w114::kRa);
    uint32_t db=load<uint32_t>(kDb[GA2_DISC]);
    if(!db){ db=C00059(0x154u).addr; Game_InitAdvModeResourceDB_C03221(gptr<void>(db)); store<uint32_t>(kDb[GA2_DISC],db); }
    const gptr<CIdxRead> reader(Game_GetWord150(gptr<void>(db)));
    (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection[GA2_DISC]));
    const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    uint32_t i=0u;
    do {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        const auto node=C00581(gptr<void>(load<uint32_t>(self.addr+0x54u)),path,suffix,0u,0u);
        store<uint32_t>(self.addr+0x58u+4u*i,node.addr);
        (void)Common_ReinsertNodesShifted(gptr<void>(load<uint32_t>(self.addr+0x54u)),node,2);
        ++i;
    } while(i<3u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection2[GA2_DISC]));
    const auto suffix2=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey[GA2_DISC]),gptr<const char>(0u));
    const auto path2=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
    const auto texture=C00191(path2,suffix2.addr);
    store<uint32_t>(self.addr+0x68u,texture.addr);
    const auto sorted=Common_AllocSortedNode(gptr<void>(load<uint32_t>(self.addr+0x54u)),kNodeArg[GA2_DISC],self.addr,1u,0x7d2u);
    store<uint32_t>(self.addr+0x4cu,0u);
    store<uint32_t>(self.addr+0x64u,sorted.addr);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0xc0u,0xffffffffu); store<uint32_t>(self.addr+0x6cu,0xffffffffu);
    store<uint32_t>(self.addr+0x7cu,0xffffffffu); store<uint32_t>(self.addr+0xa8u,0xffffffffu);
    store<uint32_t>(self.addr+0xacu,0xffffffffu); store<uint32_t>(self.addr+0xbcu,0xffffffffu);
    store<uint32_t>(self.addr+0xb4u,0u); store<uint32_t>(self.addr+0xb8u,0u);
    store<uint32_t>(self.addr+0x48u,0u); store<uint32_t>(self.addr+0x70u,0u); store<uint32_t>(self.addr+0x74u,0u);
    store<uint32_t>(self.addr+0x78u,0u); store<uint32_t>(self.addr+0xb0u,0u);
    store<uint8_t>(self.addr+0xffu,0u); store<uint8_t>(self.addr+0xccu,0u);
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(self.addr+0x98u,0xffffffffu); store<uint32_t>(self.addr+0x84u,0xffffffffu);
    store<uint32_t>(self.addr+0x94u,0xffffffffu); store<uint32_t>(self.addr+0x8cu,0u); store<uint32_t>(self.addr+0x90u,0u);
    store<uint32_t>(self.addr+0x88u,0u); store<uint8_t>(self.addr+0xd7u,0u); store<uint8_t>(self.addr+0xa4u,0u);
#else
    store<uint32_t>(self.addr+0x94u,0xffffffffu); store<uint32_t>(self.addr+0x90u,0xffffffffu);
    store<uint32_t>(self.addr+0x88u,0u); store<uint32_t>(self.addr+0x8cu,0u);
    store<uint32_t>(self.addr+0x84u,0u); store<uint8_t>(self.addr+0xd3u,0u); store<uint8_t>(self.addr+0xa0u,0u);
#endif
    store<uint32_t>(self.addr+0x6cu,0xffffffffu); store<uint32_t>(self.addr+0x7cu,0xffffffffu);
    store<uint32_t>(self.addr+0x48u,0u); store<uint32_t>(self.addr+0x70u,0u); store<uint32_t>(self.addr+0x74u,0u);
    store<uint32_t>(self.addr+0x78u,0u);
#endif
    const uint32_t cache=C00059(0x1c24u).addr;
    Game_ClearResCacheAndInitPair_C03268(gptr<void>(cache));
    store<uint32_t>(self.addr+kCacheField[GA2_DISC],cache);
}
GA2_END_DISC_NS
