#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t entry[5]={0x13c7e0u,0x13d9f0u,0x13d390u,0x13d600u,0x13e820u};
constexpr uint32_t keyName[5]={0x2dd590u,0x2f9d90u,0x2df190u,0x308000u,0x2fb0c0u};
constexpr uint32_t partTable[5]={0x2dd400u,0x2f9ca0u,0x2df000u,0x308198u,0x2fafd0u};
constexpr uint32_t pathOffset[5]={0x10cu,0x9cu,0x10cu,0x9cu,0x9cu};
constexpr uint32_t pathCount[5]={8u,4u,8u,4u,4u};
constexpr uint32_t resetOffset[5]={0x158u,0xccu,0x158u,0xccu,0xccu};
constexpr uint32_t intOffset[5]={0x154u,0xc8u,0x154u,0xc8u,0xc8u};
constexpr uint32_t partCount[5]={57u,29u,57u,29u,29u};
constexpr uint32_t bitKey[5]={0x50u,0x32u,0x50u,0x32u,0x32u};
}
// orig zettai 0x13c7e0, mugen-1 0x13d9f0, mugen-2 0x13d390, eigou-1 0x13d600, eigou-2 0x13e820; cluster C01026
// Load indexed resource paths and cache the disc's part set, then set the selected part bit.
void C01026(gptr<void> self,gptr<CIdxRead> reader)
{
 ::ga2::GuestFrame f(0x40u); for(unsigned i=0;i<6u;++i)w114::save(f,i*8u,16u+i); w114::save(f,0x30u,w114::kRa);
 const uint32_t s=self.addr,k=keyName[GA2_DISC];
 (void)CIdxRead_OpenSection(reader,gptr<const char>(k-8u));
 const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));
 const auto base=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
 store<uint32_t>(s+0x24u,C00581(gptr<void>(load<uint32_t>(s+0x20u)),base,first,1u,0u).addr);
 CIdxRead_CloseSection(reader);
 (void)CIdxRead_OpenSection(reader,gptr<const char>(k+8u));
 const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k),gptr<const char>(0u));
 for(uint32_t i=0;i<pathCount[GA2_DISC];++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+pathOffset[GA2_DISC]+i*4u,C00191(path,suffix.addr).addr);}
 CIdxRead_CloseSection(reader);
 store<uint32_t>(s+resetOffset[GA2_DISC],0u);
 (void)CIdxRead_OpenSection(reader,gptr<const char>(k+0x10u));
 store<int32_t>(s+intOffset[GA2_DISC],CIdxRead_GetIntFromIdx(reader,0,0)); CIdxRead_CloseSection(reader);
 for(uint32_t i=0;i<partCount[GA2_DISC];++i){const int32_t id=static_cast<int32_t>(load<uint32_t>(partTable[GA2_DISC]+i*4u));const uint32_t manager=load<uint32_t>(s+0x20u),object=load<uint32_t>(s+0x24u);store<uint32_t>(s+0x28u+i*4u,Cg_FindPart(gptr<void>(manager),gptr<void>(object),id).addr);}
 const uint32_t manager=load<uint32_t>(s+0x20u),object=load<uint32_t>(s+0x24u);
 const auto selected=Cg_FindPart(gptr<void>(manager),gptr<void>(object),static_cast<int32_t>(bitKey[GA2_DISC]));
 (void)Cg_SetBit30(gptr<void>(load<uint32_t>(s+0x20u)),selected,static_cast<int32_t>(load<uint32_t>(s+0x10u)));
}
GA2_END_DISC_NS
