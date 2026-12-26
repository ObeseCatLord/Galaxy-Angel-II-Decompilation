#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kSection=0x00308670u,kBaseKey=0x003083b8u,kFirst=0x00308678u,kSecond=0x00308680u,kThird=0x00308688u;
constexpr uint32_t kValuesSection=0x00308690u,kLimitKey=0x00308450u,kDefaultFields=0x00308698u;
}
// orig eigou-1 0x146028; cluster C01131
// Load three resources and nine parts, then build the indexed 0x48-byte records and reset selection state.
void C01131(gptr<void> self,gptr<CIdxRead> reader)
{
 ::ga2::GuestFrame f(0x50u);
 for(unsigned i=0;i<8u;++i)w114::save(f,i*8u,16u+i);
 w114::save(f,0x40u,w114::kRa);
 const uint32_t s=self.addr;
 (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));
 const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kBaseKey),gptr<const char>(0u));
 const auto a=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kFirst),gptr<const char>(0u));
 store<uint32_t>(s+0x14u,C00581(gptr<void>(load<uint32_t>(s+4u)),a,base,0u,0u).addr);
 const auto b=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));
 store<uint32_t>(s+0x18u,C00581(gptr<void>(load<uint32_t>(s+4u)),b,base,0u,0u).addr);
 const auto c=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kThird),gptr<const char>(0u));
 store<uint32_t>(s+0x1cu,C00581(gptr<void>(load<uint32_t>(s+4u)),c,base,0u,0u).addr);
 for(uint32_t id=1u;id<=9u;++id){const uint32_t manager=load<uint32_t>(s+4u),object=load<uint32_t>(s+0x14u);const auto part=Cg_FindPart(gptr<void>(manager),gptr<void>(object),static_cast<int32_t>(id));store<uint32_t>(s+0x20u+(id-1u)*4u,part.addr);if(id<=7u)Cg_SetPair(gptr<void>(load<uint32_t>(s+4u)),part,0x2aefa0u,s);}
 CIdxRead_CloseSection(reader);
 (void)CIdxRead_OpenSection(reader,gptr<const char>(kValuesSection));
 store<int32_t>(s+0x54u,CIdxRead_GetIntFromKey(reader,gptr<const char>(kLimitKey),200));
 const int32_t maxId=CIdxRead_GetMaxId(reader);const int32_t count=maxId/10+1;
 store<int32_t>(s+0x50u,count);const uint32_t records=C00061(static_cast<uint32_t>(count)*0x48u).addr;store<uint32_t>(s+0x58u,records);
 for(int32_t i=0;i<count;++i){const uint32_t off=static_cast<uint32_t>(i)*0x48u;const uint32_t baseId=static_cast<uint32_t>(i)*10u;store<int32_t>(records+off,CIdxRead_GetIntFromIdx(reader,baseId,0));const auto text=CIdxRead_GetStrPtrFromIdx(reader,baseId+1,gptr<const char>(0u));if(!text||load<uint8_t>(text.addr)==0u){store<uint64_t>(records+off+4u,load<uint64_t>(kDefaultFields));store<uint32_t>(records+off+0xcu,load<uint32_t>(kDefaultFields+8u));store<uint16_t>(records+off+0x10u,load<uint16_t>(kDefaultFields+0xcu));store<uint8_t>(records+off+0x12u,load<uint8_t>(kDefaultFields+0xeu));}else{(void)Libc_memset(gptr<void>(records+off+4u),0,0x40u);(void)Libc_strncpy(gptr<char>(records+off+4u),text,0x3eu);}store<int32_t>(records+off+0x44u,CIdxRead_GetIntFromIdx(reader,baseId+2,load<int32_t>(s+0x54u)));}
 CIdxRead_CloseSection(reader);store<uint32_t>(s+0x44u,0xffffffffu);store<uint32_t>(s+0x54u,200u);store<uint32_t>(s+0x48u,0u);store<uint32_t>(s+0x4cu,0u);
 ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2],~uint64_t{0});
}
GA2_END_DISC_NS
#endif
