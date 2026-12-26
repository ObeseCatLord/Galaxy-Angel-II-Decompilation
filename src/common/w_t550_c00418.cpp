// orig zettai 0x117728, mugen-1 0x117800, mugen-2 0x1177a8, eigou-1 0x117800, eigou-2 0x117800; cluster C00418
// Parse the model index file and load keyed AXO entries from its configured sections.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sections550[]={0x2d9ee8u,0x2d9ef0u,0x2d9ef8u,0x2d9f08u}; constexpr uint32_t manager550=0x2b6640u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sections550[]={0x2f66f8u,0x2f6700u,0x2f6708u,0x2f6718u}; constexpr uint32_t manager550=0x2d2b40u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sections550[]={0x2dba68u,0x2dba70u,0x2dba78u,0x2dba88u}; constexpr uint32_t manager550=0x2b8140u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sections550[]={0x304978u,0x304980u,0x304988u,0x304998u}; constexpr uint32_t manager550=0x2e0bc0u;
#else
constexpr uint32_t sections550[]={0x2f77f8u,0x2f7800u,0x2f7808u,0x2f7818u}; constexpr uint32_t manager550=0x2d3bc0u;
#endif
}
void C00418(gptr<void> self,gptr<const char> path)
{
    (void)self;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x20u,w114::kS0); w114::save(frame,0x28u,w114::kS1); w114::save(frame,0x30u,w114::kRa);
    const gptr<::ga2::types::CIdxRead> reader(frame.addr());
    CIdxRead_CIdxRead(gptr<void>(frame.addr()));
    (void)C00234(gptr<void>(frame.addr()),path,0u);
    if(CIdxRead_OpenSection(reader,gptr<const char>(sections550[0]))!=0)
        (void)CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(sections550[1]),gptr<const char>(0u));
    if(CIdxRead_OpenSection(reader,gptr<const char>(sections550[2]))!=0) {
        for(int32_t index=0;;++index) {
            const auto item=CIdxRead_GetStrPtrFromIdx(reader,index,gptr<const char>(0u));
            if(item.addr==0u) break;
            const uint32_t manager=load<uint32_t>(manager550);
            (void)Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(manager+4u)),item.addr);
        }
    }
    if(CIdxRead_OpenSection(reader,gptr<const char>(sections550[3]))!=0) {
        for(int32_t index=0;;++index)
            if(CIdxRead_GetStrPtrFromIdx(reader,index,gptr<const char>(0u)).addr==0u) break;
    }
    CIdxRead_Delete_C00251(gptr<void>(frame.addr()),2u);
}
GA2_END_DISC_NS
#endif
