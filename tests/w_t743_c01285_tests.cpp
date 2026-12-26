#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t705_display.h"
#include "w_t44_idx_env.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00950000u;
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kScene=0x00960000u,kSub=0x00970000u;
constexpr uint32_t kHeader=0x00a10000u,kEntries=0x00a10100u,kNamedData=0x00a10200u;
constexpr uint32_t kIndexName=0x00a11000u,kStartupName=0x00a11020u;
constexpr uint32_t kAudioManager=0x00980000u,kAudioState=0x00981000u;
constexpr uint32_t kPanelManager=0x00982000u,kViewOwner=0x00983000u,kViewRecords=0x00984000u;
// C01285 uses the real renderer/display-list allocator path. Keep these separate from t181's default heap at 0xb00000.
constexpr uint32_t kDisplayEntries=0x00c80000u,kDisplayPoints=0x00c90000u,kDisplayAllocator=0x00ca0000u;
constexpr uint32_t kAxoCache=0x00990000u,kAxoHead=0x00991000u,kAxoNode=0x00992000u,kAxo=0x00993000u;
constexpr uint32_t kStartupPath[5]={0x2ddda8u,0x2fa898u,0x2df958u,0x308ca8u,0x2fbba8u};
constexpr uint32_t kIndexPath[5]={0x2dddb8u,0x2fa8a8u,0x2df968u,0x308cb8u,0x2fbbb8u};
constexpr uint32_t kMainSection[5]={0x2ddc00u,0x2fa6f0u,0x2df7b0u,0x308ae0u,0x2fba00u};
constexpr uint32_t kCountKey[5]={0x2ddc08u,0x2fa6f8u,0x2df7b8u,0x308ae8u,0x2fba08u};
constexpr uint32_t kPathKey[5]={0x2ddc10u,0x2fa700u,0x2df7c0u,0x308af0u,0x2fba10u};
constexpr uint32_t kIndexSection[5]={0x2ddc18u,0x2fa708u,0x2df7c8u,0x308af8u,0x2fba18u};
constexpr uint32_t kAssetsSection[5]={0x2ddc20u,0x2fa710u,0x2df7d0u,0x308b00u,0x2fba20u};
constexpr uint32_t kBaseKey[5]={0x2ddc28u,0x2fa718u,0x2df7d8u,0x308b08u,0x2fba28u};
constexpr uint32_t kRowFormat[5]={0x2ddc30u,0x2fa720u,0x2df7e0u,0x308b10u,0x2fba30u};
constexpr uint32_t kRowPathKey[5]={0x2ddc40u,0x2fa730u,0x2df7f0u,0x308b20u,0x2fba40u};
constexpr uint32_t kRowNameKey[5]={0x2ddc48u,0x2fa738u,0x2df7f8u,0x308b28u,0x2fba48u};
constexpr uint32_t kExtraSection[5]={0x2ddc50u,0x2fa740u,0x2df800u,0x308b30u,0x2fba50u};
constexpr uint32_t kAxoPathFormat[5]={0x2ddc58u,0x2fa748u,0x2df808u,0x308b38u,0x2fba58u};
constexpr uint32_t kAudioSlots[5]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
constexpr uint32_t kOpenSlots[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kDefaultTables[5]={0x2dddd0u,0x2fa8c0u,0x2df980u,0x308cd0u,0x2fbbd0u};
constexpr uint32_t kPanelSlots[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t kFinalData[5]={0x2dde18u,0x2fa908u,0x2df9c8u,0x308d10u,0x2fbc18u};
constexpr uint32_t kFinalVtable0[5]={0x2d48c8u,0x2f0f18u,0x2d63c8u,0x2ff0a8u,0x2f1fd8u};
constexpr uint32_t kFinalVtable1[5]={0x2d4908u,0x2f0f58u,0x2d6408u,0x2ff0e8u,0x2f2018u};
constexpr uint32_t kFinalVtable2[5]={0x2d48f0u,0x2f0f40u,0x2d63f0u,0x2ff0d0u,0x2f2000u};
void putTextAt(uint32_t address,const char *text){std::memcpy(mem(address),text,std::strlen(text)+1u);}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x14c6a0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x14fbe8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x14cf08u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x151458u;
#else
constexpr uint32_t kEntry=0x150800u;
#endif
void run(bool guest,uint32_t flags)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    t181test::seedDefaultHeap();
    prepareSceneDisplay(e);
    AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197),kDisplayEntries,0x2000u,0x80u);
    put32(kData_Ptr_DisplayListAlloc_t197,kDisplayAllocator);
    put32(kDisplayAllocator,0x1234abcdu);
    put32(kDisplayAllocator+4u,stubAddress(0));
    put32(kData_Word_DisplayListTag_t197,0x44332211u);
    stubs().results[0]={kDisplayPoints,kDisplayPoints+0x2000u,kDisplayPoints+0x4000u};
    std::memcpy(mem(kStartupPath[GA2_DISC]),"selector.start",15u);
    std::memcpy(mem(kIndexPath[GA2_DISC]),"selector.idx",13u);
    for(uint32_t i=0;i<6u;++i) put32(kDefaultTables[GA2_DISC]+4u*i,i+1u);
    putTextAt(kMainSection[GA2_DISC],"MAIN"); putTextAt(kCountKey[GA2_DISC],"COUNT"); putTextAt(kPathKey[GA2_DISC],"PATH");
    putTextAt(kIndexSection[GA2_DISC],"INDEX"); putTextAt(kAssetsSection[GA2_DISC],"ASSETS");
    putTextAt(kBaseKey[GA2_DISC],"BASE"); putTextAt(kRowFormat[GA2_DISC],"ROW_%u_%u");
    putTextAt(kRowPathKey[GA2_DISC],"IMAGE"); putTextAt(kRowNameKey[GA2_DISC],"NAME");
    putTextAt(kExtraSection[GA2_DISC],"EXTRA");
    putTextAt(kAxoPathFormat[GA2_DISC],"%s%s");
    std::string index="[MAIN]\nCOUNT=0\nPATH=scene.asset\n[INDEX]\n";
    for(unsigned i=1;i<=5u;++i) index+="#"+std::to_string(i)+"=0\n";
    index+="[ASSETS]\nBASE=dir/\n#0=one.zzz\n#1=two.zzz\n[EXTRA]\nBASE=dir/\n#0=one.axo\n";
    std::memset(mem(kHeader),0,0x40u); std::memset(mem(kEntries),0,0x20u);
    std::memset(mem(kNamedData),0,0x3000u);
    std::memcpy(mem(kIndexName),"selector.idx",13u);
    std::memcpy(mem(kStartupName),"selector.start",15u);
    std::memcpy(mem(kNamedData),"start",6u);
    std::memcpy(mem(kNamedData+0x100u),index.data(),index.size());
    put32(kData_NamedTables+4u,kHeader); put32(kData_NamedTables+8u,kEntries); put32(kData_NamedTables+0xcu,kNamedData);
    put32(kData_NamedTables+0x24u,1u); put32(kHeader+4u,2u);
    put32(kEntries,kIndexName); put32(kEntries+4u,0x100u); put32(kEntries+8u,static_cast<uint32_t>(index.size()));
    put32(kEntries+0x10u,kStartupName); put32(kEntries+0x14u,0u); put32(kEntries+0x18u,6u);
    for(uint32_t i=0;i<8u;++i) mem(kFinalData[GA2_DISC])[i]=static_cast<uint8_t>(0xa0u+i);
    put32(kAudioManager+8u,kAudioState); put32(kAudioState+0x9cu,1u);
    put32(kAudioSlots[GA2_DISC],kAudioManager); put32(kAudioManager+0xa4u,1u);
    std::memset(mem(kPanelManager),0,0x40u); std::memset(mem(kViewOwner),0,0x100u); std::memset(mem(kViewRecords),0,0x400u);
    put32(kPanelManager+8u,kViewRecords); put32(kPanelManager+0xcu,kViewOwner);
    put32(kViewOwner+0x18u,0xffffffffu);
    put32(kPanelSlots[GA2_DISC],kPanelManager);
    put32(kPanelManager+4u,kAxoCache);
    put32(kAxoCache+0xcu,1u); put32(kAxoCache+8u,kAxoHead);
    put32(kAxoHead+4u,kAxoNode); put32(kAxoHead+8u,kAxoNode); put32(kAxoHead+0xcu,kAxoNode);
    put32(kAxoNode,1u); put32(kAxoNode+4u,kAxoHead); put32(kAxoNode+0x58u,kAxo);
    putTextAt(kAxoNode+0x10u,"dir/one.axo"); *mem(kAxoNode+0x51u)=11u;
    put32(kAxo+4u,kAxo+0x100u); put32(kAxo+0x120u,kAxo+0x200u);
    if(GA2_DISC_IS(EIGOU_1)) {
        prepareSceneParts(kHeader,kEntries,kNamedData,2u);
        put32(0x2e0bc4u,kAxoCache); put32(0x2e0bc8u,kViewRecords); put32(0x2e0bccu,kViewOwner);
    }
    std::memset(mem(kSelf),0,0x300u);
    std::memset(mem(kScene),0,0x20u);
    std::memset(mem(kSub),0,0x9000u);
    put32(kScene+0x1cu,kSub);
    put32(kSceneSlot[GA2_DISC],kScene);
    constexpr uint32_t fades[]={0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
    put32(fades[GA2_DISC],0x992000u);
    const uint32_t beforeSp=get(e.ctx,29u);
    invoke<&C01285>(e,guest,kEntry,gptr<void>(kSelf),flags);
    GA2T_CHECK(get(e.ctx,29u)==beforeSp);
    GA2T_CHECK(get(e.ctx,31u)==kReturn);
    GA2T_CHECK(e.preserved());
    const uint32_t list=get32(kSelf+8u);
    GA2T_CHECK(list!=0u);
    GA2T_CHECK(list>=t181test::kHeapBlock && list<t181test::kHeapBlock+t181test::kHeapSize);
    if(list) {
        const uint32_t first=get32(list),last=get32(list+4u);
        GA2T_CHECK(first!=0u&&last!=0u);
        GA2T_CHECK(get32(first+4u)==list&&get32(last)==list);
        // Every inserted display entry belongs to the initialized fixed pool and the ring remains circular/sorted.
        uint32_t node=first,previousValue=0u; unsigned visited=0u;
        while(node!=list&&node!=0u&&visited<16u) {
            GA2T_CHECK(node>=kDisplayEntries&&node<kDisplayEntries+0x2000u);
            GA2T_CHECK(get32(get32(node)+4u)==node);
            const uint32_t value=get32(node+0xcu);
            if(visited) GA2T_CHECK(previousValue<=value);
            previousValue=value; ++visited; node=get32(node);
        }
        GA2T_CHECK(node==list&&visited>0u);
        GA2T_CHECK(get32(kData_Obj_DisplayListPool_t197+4u)==0x80u);
        GA2T_CHECK(get32(kData_Obj_DisplayListPool_t197+8u)==64u);
        GA2T_CHECK(get32(kData_Obj_DisplayListPool_t197+0xcu)+visited==64u);
    }
    GA2T_CHECK(get32(kSceneSlot[GA2_DISC])==kScene);
    const uint32_t chartHandle=get32(kSelf+0x0cu),finalHandle=get32(kSelf+0x10u);
    GA2T_CHECK(chartHandle!=0u&&finalHandle!=0u);
    const uint32_t handles=get32(kData_Ptr_HandleTables_t105);
    GA2T_CHECK(handles!=0u);
    const auto allocatedTask=[](uint32_t a){return a>=t181test::kHeapBlock && a<t181test::kHeapBlock+t181test::kHeapSize;};
    if(handles!=0u) {
        const uint32_t chartNode=get32(handles+0x30u);
        const uint32_t finalNode=get32(handles+0x3cu);
        GA2T_CHECK(chartNode!=0u&&finalNode!=0u);
        if(chartNode&&finalNode) {
            const uint32_t chartTask=chartNode-0x1cu,finalTask=finalNode-0x1cu;
            GA2T_CHECK(allocatedTask(chartTask)&&allocatedTask(finalTask)&&chartTask!=finalTask);
            const uint32_t slotIds[5]={0xe0u,0xf0u,0xe0u,0x100u,0xf0u};
            const uint32_t slotCounts[5]={0x15cu,0x184u,0x15cu,0x194u,0x184u};
            const uint32_t selected[5]={0x174u,0x19cu,0x174u,0x1acu,0x19cu};
            GA2T_CHECK(get32(chartTask+slotCounts[GA2_DISC])==(GA2_FAMILY_IS(A)?5u:6u));
            GA2T_CHECK(get32(chartTask+slotIds[GA2_DISC])==get32(kDefaultTables[GA2_DISC]));
            GA2T_CHECK(get32(chartTask+selected[GA2_DISC])==0u);
            GA2T_CHECK(get32(finalTask+0x08u)==kFinalVtable0[GA2_DISC]);
            GA2T_CHECK(get32(finalTask+0x24u)==kFinalVtable1[GA2_DISC]);
            GA2T_CHECK(get32(finalTask+0x2cu)==kFinalVtable2[GA2_DISC]);
            GA2T_CHECK(get32(finalTask+0x48u)==kSelf);
            for(uint32_t i=0;i<8u;++i) GA2T_CHECK(mem(finalTask+0x4cu)[i]==static_cast<uint8_t>(0xa0u+i));
            GA2T_CHECK(get32(finalTask+0x30u)==finalHandle);
        }
    }
}
}}
namespace tests {
int runW743C01285(){const int before=::ga2test::counters().failures;run(false,2u);run(true,2u);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW743C01285);
}
GA2_END_DISC_NS
