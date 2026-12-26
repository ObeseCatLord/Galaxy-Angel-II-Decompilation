// orig zettai 0x142cb8, mugen-1 0x144fe0, mugen-2 0x1435d0, eigou-2 0x145b28; cluster C06739
// Build the scene's part references and indexed record rows from an already-open CIdxRead.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t section06739[5]={0x2dd8a0u,0x2fa310u,0x2df450u,0u,0x2fb600u};
constexpr uint32_t baseKey06739[5]={0x2dd6d8u,0x2fa148u,0x2df2d8u,0u,0x2fb478u};
constexpr uint32_t nodeKeys06739[5][3]={{0x2dd8a8u,0x2dd8b0u,0x2dd8b8u},{0x2fa318u,0x2fa320u,0x2fa328u},{0x2df458u,0x2df460u,0x2df468u},{0u,0u,0u},{0x2fb608u,0x2fb610u,0x2fb618u}};
constexpr uint32_t partKeys06739[5]={0x2dd888u,0x2fa2f8u,0x2df438u,0u,0x2fb5e8u};
constexpr uint32_t recordsSection06739[5]={0x2dd8c0u,0x2fa330u,0x2df470u,0u,0x2fb620u};
constexpr uint32_t recordKey06739[5]={0x2dd8c8u,0x2fa338u,0x2df478u,0u,0x2fb628u};
constexpr uint32_t recordTemplate06739[5]={0x2dd8d0u,0x2fa340u,0x2df480u,0u,0x2fb630u};
constexpr uint32_t pairKey06739[5]={0x2861f0u,0x2a2050u,0x287cb0u,0u,0x2a30d0u};
constexpr uint32_t sceneSlot06739[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0u,0x2f12a8u};
uint64_t sx06739(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
}
void C06739(gptr<void> self,gptr<::ga2::types::CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x10u,16u);w114::save(frame,0x18u,17u);w114::save(frame,0x20u,18u);w114::save(frame,0x28u,19u);
    w114::save(frame,0x30u,20u);w114::save(frame,0x38u,21u);w114::save(frame,0x40u,22u);w114::save(frame,0x48u,23u);
    w114::save(frame,0x50u,30u);w114::save(frame,0x58u,31u);
    const uint32_t p=self.addr,d=GA2_DISC;
    (void)CIdxRead_OpenSection(reader,gptr<const char>(section06739[d]));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(baseKey06739[d]),gptr<const char>(0u));
    for(uint32_t i=0;i<3u;++i){
        const auto value=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(nodeKeys06739[d][i]),gptr<const char>(0u));
        store<uint32_t>(p+0x14u+4u*i,C00581(gptr<void>(load<uint32_t>(p+4u)),value,base,0u,0u).addr);
    }
    for(uint32_t i=0;i<6u;++i){
        const uint32_t key=load<uint32_t>(partKeys06739[d]+4u*i);
        store<uint32_t>(p+0x20u+4u*i,Cg_FindPart(gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+0x14u)),static_cast<int32_t>(key)).addr);
    }
    const uint32_t groupBase=p+(GA2_DISC_IS(MUGEN_2)?8:12);
    store<uint32_t>(frame.addr(),groupBase);
    Cg_SetPair(gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+0x34u)),pairKey06739[d],p);
    for(uint32_t group=0;group<4u;++group){
        for(uint32_t j=0;j<4u;++j){
            const auto value=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(group*10u+j),gptr<const char>(0u));
            store<uint32_t>(groupBase+0x30u+group*0x10u+j*4u,
                value.addr&&load<uint8_t>(value.addr)?C00191(value,sx06739(base.addr)).addr:0u);
        }
    }
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(recordsSection06739[d]));
    const int32_t defaultValue=200;
    int32_t count=0;
    uint32_t rows=0u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    store<int32_t>(p+0x98u,CIdxRead_GetIntFromKey(reader,gptr<const char>(recordKey06739[d]),defaultValue));
    count=CIdxRead_GetMaxId(reader)/10+1;
    store<int32_t>(p+0x94u,count);
    rows=C00061(sx06739(static_cast<uint32_t>(count)*0x44u)).addr;
    store<uint32_t>(p+0xa0u,rows);
#elif GA2_DISC_IS(ZETTAI)
    while(CIdxRead_GetIntFromIdx(reader,count*10,-1)!=-1)++count;
    store<int32_t>(p+0x94u,count);
    rows=C00061(sx06739(static_cast<uint32_t>(count)*0x44u)).addr;
    store<uint32_t>(p+0x9cu,rows);
#else
    while(CIdxRead_GetIntFromIdx(reader,count*10,-1)!=-1)++count;
    store<int32_t>(p+0x90u,count);
    rows=C00061(sx06739(static_cast<uint32_t>(count)*0x44u)).addr;
    store<uint32_t>(p+0x98u,rows);
#endif
    for(int32_t i=0;i<count;++i){
        const int32_t at=i*10;
        const int32_t id=CIdxRead_GetIntFromIdx(reader,at,0);
        store<int32_t>(rows+static_cast<uint32_t>(i)*0x44u,id);
        const auto label=CIdxRead_GetStrPtrFromIdx(reader,at+1,gptr<const char>(0u));
        const uint32_t dst=rows+static_cast<uint32_t>(i)*0x44u+4u;
        if(label.addr&&load<uint8_t>(label.addr)){
            (void)Libc_memset(gptr<void>(dst),0,0x40u);
            (void)Libc_strncpy(gptr<char>(dst),label,0x3eu);
        }else{
            const uint32_t src=recordTemplate06739[d];
            for(uint32_t b=0;b<0x0fu;++b)store<uint8_t>(dst+b,load<uint8_t>(src+b));
        }
    }
    CIdxRead_CloseSection(reader);
    for(uint32_t i=0;i<4u;++i)store<uint32_t>(groupBase+0x70u+4u*i,0u);
#if GA2_DISC_IS(ZETTAI)
    store<uint32_t>(p+0x8cu,1u);store<uint32_t>(p+0x90u,0u);store<uint32_t>(p+0x98u,0u);
    Game_C06751(self);
    (void)Game_ReplaceFourReferences_C06754(self);
#elif GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(p+0x88u,1u);store<uint32_t>(p+0x8cu,0u);store<uint32_t>(p+0x94u,0u);
    Game_C06751(self);
    (void)Game_ReplaceFourReferences_C06754(self);
#else
    store<uint32_t>(p+0x8cu,1u);store<uint32_t>(p+0x90u,0u);
    uint32_t scene=load<uint32_t>(sceneSlot06739[d]);
    if(!scene){scene=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(sceneSlot06739[d],scene);}
    const uint32_t sub=load<uint32_t>(scene+0x1cu);
    uint32_t selected=0u;
    while(selected<static_cast<uint32_t>(count)){
        const uint32_t row=load<uint32_t>(p+0xa0u)+load<uint32_t>(p+0x90u)*0x44u;
        if(Game_C01578(gptr<void>(sub+(GA2_DISC_IS(EIGOU_2)?12:8)),sx06739(load<uint32_t>(row))))break;
        ++selected;
        const uint32_t next=load<uint32_t>(p+0x90u)+static_cast<uint32_t>(count)+1u;
        store<uint32_t>(p+0x90u,count?next%static_cast<uint32_t>(count):0u);
    }
    store<uint32_t>(p+0x9cu,0u);store<uint32_t>(p+0x98u,200u);
    Game_C06751(self);
    (void)Game_ReplaceFourReferences_C06754(self);
#endif
}
#endif
GA2_END_DISC_NS
