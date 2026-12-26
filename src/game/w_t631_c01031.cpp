#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t entry[5]={0x13d120u,0x13e370u,0x13dcd0u,0x13df80u,0x13f1a0u};
constexpr uint32_t sectionA[5]={0x2dd5d0u,0x2f9db8u,0x2df1d0u,0x308028u,0x2fb0e8u};
constexpr uint32_t keyName[5]={0x2dd590u,0x2f9d90u,0x2df190u,0x308000u,0x2fb0c0u};
constexpr uint32_t sectionB[5]={0x2dd5d8u,0x2f9dc0u,0x2df1d8u,0x308030u,0x2fb0f0u};
}
// orig zettai 0x13d120, mugen-1 0x13e370, mugen-2 0x13dcd0, eigou-1 0x13df80, eigou-2 0x13f1a0; cluster C01031
// Open the configured resource, load its two indexed paths, then resolve part IDs 1 through 3.
void C01031(gptr<void> self,gptr<CIdxRead> reader)
{
 ::ga2::GuestFrame f(0x40u);for(unsigned i=0;i<6u;++i)w114::save(f,i*8u,16u+i);w114::save(f,0x30u,w114::kRa);
 const uint32_t s=self.addr,k=keyName[GA2_DISC];(void)CIdxRead_OpenSection(reader,gptr<const char>(sectionA[GA2_DISC]));
 const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));const auto base=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
 store<uint32_t>(s+0x24u,C00581(gptr<void>(load<uint32_t>(s+0x20u)),base,first,1u,0u).addr);CIdxRead_CloseSection(reader);
 (void)CIdxRead_OpenSection(reader,gptr<const char>(sectionB[GA2_DISC]));const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));
 for(uint32_t i=0;i<2u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0x34u+i*4u,C00191(path,suffix.addr).addr);}CIdxRead_CloseSection(reader);
 for(int32_t i=1;i<=3;++i){const uint32_t manager=load<uint32_t>(s+0x20u),object=load<uint32_t>(s+0x24u);store<uint32_t>(s+0x28u+static_cast<uint32_t>(i-1)*4u,Cg_FindPart(gptr<void>(manager),gptr<void>(object),i).addr);}
}
GA2_END_DISC_NS
