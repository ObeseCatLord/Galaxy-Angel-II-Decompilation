#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;using ::ga2::types::CIdxRead;
namespace {
struct Config647 { uint32_t dbSlot,listSlot,defaultBase,baseFormat,nameFormat,allocName,allocFile,heap; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config647 k647{0x2d4820u,0x2cd9a8u,0x2e6418u,0x2e6420u,0x2e6428u,0x2e6438u,0x2e6440u,0x2b6420u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config647 k647{0x2f0e70u,0x2e9fd0u,0x303ba8u,0x303bb0u,0x303bb8u,0x303bc8u,0x303bd0u,0x2d2920u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config647 k647{0x2d6320u,0x2cf4c8u,0x2e80b8u,0x2e80c0u,0x2e80c8u,0x2e80d8u,0x2e80e0u,0x2b7f20u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Config647 k647{0x2ff000u,0x2f80c0u,0x312408u,0x312410u,0x312418u,0x312428u,0x312430u,0x2e09a0u};
#else
constexpr Config647 k647{0x2f1f30u,0x2eb080u,0x305038u,0x305040u,0x305048u,0x305058u,0x305060u,0x2d39a0u};
#endif
uint64_t signed647(uint32_t v){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));}
void format647(uint32_t dst,uint32_t format,uint64_t value,uint64_t suffix=0){(void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(format),value,suffix,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);}
}
// orig zettai 0x201d00, mugen-1 0x21b3f0, mugen-2 0x2037a8, eigou-1 0x2280a8, eigou-2 0x21c460; cluster C04127
// Resolve the indexed resource name, return a cached record or request and open the resource, decompressing cached bytes when required.
gptr<void> Game_FindOrOpenAdvMatResource_C04127(gptr<void> self,uint64_t key)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame,0x60u,16u);w114::save(frame,0x68u,17u);w114::save(frame,0x70u,18u);w114::save(frame,0x78u,19u);
    w114::save(frame,0x80u,20u);w114::save(frame,0x88u,21u);w114::save(frame,0x90u,22u);w114::save(frame,0x98u,31u);
    const uint32_t sp=frame.addr();
    uint32_t db=load<uint32_t>(k647.dbSlot);
    if(db==0u){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(k647.dbSlot,db);}
    const auto record=Game_AddressOfRecord38(gptr<void>(db),3u);
    uint64_t base=Game_ReturnArg0(signed647(record.addr));
    const auto element=Game_ElementAddr28(record,static_cast<int32_t>(key));
    if(base==0u)base=k647.defaultBase;
    if(element.addr==0u)return gptr<void>(0u);
    format647(sp,k647.baseFormat,base,signed647(element.addr));
    format647(sp+0x40u,k647.nameFormat,key);
    const auto found=Game_FindRecordInSlot_C03251(gptr<void>(load<uint32_t>(k647.listSlot)),0,gptr<const char>(sp+0x40u));
    if(found.addr==0u){
        (void)C00225(gptr<uint32_t>(sp+0x54u),gptr<const char>(sp+0x40u),gptr<void>(0u),1u,0u);
        const auto opened=C00546(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<const char>(sp),0u,0u);
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp+0x54u),2u);
        return opened;
    }
    (void)Common_GetNodeState90(found);
    const uint32_t aux=sp+0x50u;
    (void)Common_GetWordPairA4(found,gptr<uint32_t>(0u),gptr<uint32_t>(aux));
    const uint32_t auxData=load<uint32_t>(aux);
    const uint32_t dataBase=load<uint32_t>(auxData+0x34u);
    const uint32_t count=load<uint32_t>(auxData+0x38u);
    const uint32_t entries=load<uint32_t>(auxData+0x3cu);
    uint32_t i=0u;
    while(i<count && Libc_strcmp(gptr<const char>(load<uint32_t>(entries+i*0x10u)),gptr<const char>(sp))!=0)++i;
    if(i>=count)return gptr<void>(0u);
    const uint32_t row=entries+i*0x10u;
    const uint32_t offset=load<uint32_t>(row+4u),length=load<uint32_t>(row+8u),compressed=load<uint32_t>(row+0xcu);
    if(compressed==0u)return C00538(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<const void>(dataBase+offset),length,0u,0u,0u,0u);
    const auto buffer=C00023(gptr<void>(k647.heap),length,0x10u,gptr<const char>(k647.allocName),gptr<const char>(k647.allocFile),0xffu);
    (void)Arz_Decompress(gptr<uint8_t>(buffer.addr),gptr<int32_t>(row+8u),gptr<const char>(dataBase+offset),static_cast<int32_t>(compressed));
    const auto opened=C00538(gptr<void>(load<uint32_t>(self.addr+0x48u)),gptr<const void>(buffer.addr),load<uint32_t>(row+8u),0u,0u,0u,0u);
    C00024(gptr<void>(k647.heap),buffer,gptr<void>(k647.allocFile).addr,0x104u);
    return opened;
}
GA2_END_DISC_NS
