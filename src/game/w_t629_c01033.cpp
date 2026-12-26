#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t entry[5]={0u,0x13e738u,0u,0x13e348u,0x13f568u};
constexpr uint32_t sectionA[5]={0u,0x2f9ef8u,0u,0x308168u,0x2fb228u};
constexpr uint32_t sectionB[5]={0u,0x2f9f00u,0u,0x308170u,0x2fb230u};
constexpr uint32_t keyName[5]={0u,0x2f9d90u,0u,0x308000u,0x2fb0c0u};
constexpr uint32_t sectionC[5]={0u,0x2f9da0u,0u,0x308010u,0x2fb0d0u};
constexpr uint32_t partTable[5]={0u,0x2f9dc8u,0u,0x308198u,0x2fb0f8u};
}
// orig mugen-1 0x13e738, eigou-1 0x13e348, eigou-2 0x13f568; cluster C01033
// Load six indexed resource paths, read the selected integer, and cache all 46 configured parts.
void C01033(gptr<void> self,gptr<CIdxRead> reader)
{
 ::ga2::GuestFrame f(0x40u);for(unsigned i=0;i<6u;++i)w114::save(f,i*8u,16u+i);w114::save(f,0x30u,w114::kRa);
 const uint32_t s=self.addr,k=keyName[GA2_DISC];(void)CIdxRead_OpenSection(reader,gptr<const char>(sectionA[GA2_DISC]));
 const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));const auto base=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
 store<uint32_t>(s+0x24u,C00581(gptr<void>(load<uint32_t>(s+0x20u)),base,first,1u,0u).addr);CIdxRead_CloseSection(reader);
 (void)CIdxRead_OpenSection(reader,gptr<const char>(sectionB[GA2_DISC]));const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));
 for(uint32_t i=0;i<6u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0xe0u+i*4u,C00191(path,suffix.addr).addr);}CIdxRead_CloseSection(reader);
 store<uint32_t>(s+0x11cu,0u);(void)CIdxRead_OpenSection(reader,gptr<const char>(sectionC[GA2_DISC]));store<int32_t>(s+0x118u,CIdxRead_GetIntFromIdx(reader,0,0));CIdxRead_CloseSection(reader);
 for(uint32_t i=0;i<46u;++i){const int32_t id=static_cast<int32_t>(load<uint32_t>(partTable[GA2_DISC]+i*4u));const uint32_t manager=load<uint32_t>(s+0x20u),object=load<uint32_t>(s+0x24u);store<uint32_t>(s+0x28u+i*4u,Cg_FindPart(gptr<void>(manager),gptr<void>(object),id).addr);}
}
GA2_END_DISC_NS
#endif
