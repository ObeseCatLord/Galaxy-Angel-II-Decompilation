// orig eigou-1 0x141e58; cluster C01105
// Load the omake scene's resource tables, scene records, and two indexed families of parts.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t kIndexPath=0x3083f8u,kIndexFile=0x308400u,kMainSection=0x308418u,kSuffixKey=0x3083b8u;
constexpr uint32_t kPartFormat=0x308420u,kResourceFormat=0x308428u,kPartSection=0x308438u,kPartSection2=0x308440u;
constexpr uint32_t kPartKey=0x308448u,kPartKey2=0x308450u,kTableSection=0x308458u,kTableSection2=0x308468u;
constexpr uint32_t kScenePath=0x308478u,kSceneSection=0x308490u,kDefaultRecord=0x3084a0u,kFrameworkSlot=0x2fe2e4u;
void format01105(uint32_t dst,uint32_t fmt,uint32_t n){(void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(fmt),n,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);}
}
void C01105(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame,0x80u,w114::kS0);w114::save(frame,0x88u,w114::kS1);w114::save(frame,0x90u,w114::kS2);
    w114::save(frame,0x98u,w114::kS3);w114::save(frame,0xa0u,w114::kS4);w114::save(frame,0xa8u,w114::kS5);
    w114::save(frame,0xb0u,22u);w114::save(frame,0xb8u,23u);w114::save(frame,0xc0u,30u);w114::save(frame,0xc8u,w114::kRa);
    const uint32_t p=self.addr,sp=frame.addr();store<uint32_t>(p+0xb78u,1u);
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(kIndexPath),gptr<void>(0u),1u,0u);
    store<uint32_t>(sp+0x70u,p+4u);
    const uint32_t reader=sp+0x10u;CIdxRead_CIdxRead(gptr<void>(reader));
    (void)C00234(gptr<void>(reader),gptr<const char>(kIndexFile),1u);
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kMainSection));
    const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kSuffixKey),gptr<const char>(0u));
    for(uint32_t i=0;i<2u;i++){
        format01105(sp+0x30u,kPartFormat,i);const auto key=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(sp+0x30u),gptr<const char>(0u));
        const auto resource=C00581(gptr<void>(load<uint32_t>(p+4u)),key,suffix,0u,0u);store<uint32_t>(p+0x14u+4u*i,resource.addr);
        constexpr int32_t partKeys[6]={1,2,3,10,11,12};
        for(uint32_t j=0;j<6u;j++){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(p+4u)),resource,partKeys[j]);store<uint32_t>(p+0x1cu+0x18u*i+4u*j,part.addr);if(j==5u)Cg_SetPair(gptr<void>(load<uint32_t>(p+4u)),part,0x2aed60u,p);}
    }
    for(uint32_t i=0;i<3u;i++){
        const uint32_t handle=load<uint32_t>(p+0x1cu+4u*i);const uint32_t object=Common_GetWord28IfState0(load<uint32_t>(p+4u),gptr<void>(handle));
        store<uint32_t>(p+0x4cu+8u*i,object);Axl_AddRef(gptr<void>(object));
        format01105(sp+0x50u,kResourceFormat,i);const auto path=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(sp+0x50u),gptr<const char>(0u));
        store<uint32_t>(p+0x50u+8u*i,C00191(path,suffix.addr).addr);
    }
    const auto list13=Cg_FindPart(gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+0x18u)),0xd);
    store<uint32_t>(p+0xb68u,list13.addr);store<uint32_t>(p+0xb6cu,Cg_FindPart(gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+0x18u)),0xe).addr);
    store<uint32_t>(p+0xb70u,C00191(CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kPartSection),gptr<const char>(0u)),suffix.addr).addr);
    store<uint32_t>(p+0xb74u,C00191(CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kPartSection2),gptr<const char>(0u)),suffix.addr).addr);
    store<int32_t>(p+0xd4u,CIdxRead_GetIntFromKey(gptr<CIdxRead>(reader),gptr<const char>(kPartKey),0));
    store<int32_t>(p+0xd8u,CIdxRead_GetIntFromKey(gptr<CIdxRead>(reader),gptr<const char>(kPartKey2),200));
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kTableSection));
    const auto suffix0=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kSuffixKey),gptr<const char>(0u));
    for(uint32_t i=0;i<6u;i++){
        const uint32_t base=p+0x64u+4u*i,index=i*10u;store<int32_t>(base+0x40u,CIdxRead_GetIntFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(index),0));
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(index+1u),gptr<const char>(0u));if(path.addr)store<uint32_t>(base,C00191(path,suffix0.addr).addr);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));(void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kTableSection2));
    const auto suffix1=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kSuffixKey),gptr<const char>(0u));
    for(uint32_t i=0;i<6u;i++){
        const uint32_t base=p+0x7cu+4u*i,index=i*10u;store<int32_t>(base+0x40u,CIdxRead_GetIntFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(index),0));
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(index+1u),gptr<const char>(0u));if(path.addr)store<uint32_t>(base,C00191(path,suffix1.addr).addr);
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    (void)C00234(gptr<void>(reader),gptr<const char>(kScenePath),1u);(void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kSceneSection));
    for(uint32_t i=0;i<14u;i++){
        store<uint32_t>(sp+0x74u,i*2u);
        const auto sceneName=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i*10u),gptr<const char>(0u));
        const uint32_t row=p+0xe0u+i*0xc0u;
        if(!sceneName.addr){for(uint32_t j=0;j<6u;j++){store<uint64_t>(row+j*0x20u,load<uint64_t>(kDefaultRecord));for(uint32_t b=8;b<11;b++)store<uint8_t>(row+j*0x20u+b,load<uint8_t>(kDefaultRecord+b));}}
        else{
            for(uint32_t j=0;j<6u;j++){
                const auto name=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i*10u+j+1u),gptr<const char>(0u));
                const uint32_t record=row+j*0x20u;(void)Libc_memset(gptr<void>(record),0,0x20u);
                if(name.addr)(void)Libc_strncpy(gptr<char>(record),name,0x1eu);
                else (void)Libc_strncpy(gptr<char>(record),sceneName,0x1eu);
            }
        }
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    store<uint32_t>(sp+0x74u,28u);
    store<uint32_t>(p+0x94u,0u);store<uint32_t>(p+0x98u,0u);store<uint32_t>(p+0x9cu,0u);store<uint32_t>(p+0xa0u,1u);store<uint32_t>(p+0xdcu,0u);
    const auto scene=C00059(0x278u);uint32_t framework=load<uint32_t>(kFrameworkSlot);if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(kFrameworkSlot,framework);}
    Game_ConstructSceneParts_C01533(scene,0u,load<uint32_t>(p+4u),Common_ElementAddr50(gptr<void>(framework),0).addr);store<uint32_t>(p+0xb60u,scene.addr);
    C01527(scene,6u);Game_SetWordPair1FC(scene,0x14a968u,p);store<uint32_t>(p+0xb64u,0u);
    CIdxRead_Delete_C00251(gptr<void>(reader),2u);Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
}
GA2_END_DISC_NS
#endif
