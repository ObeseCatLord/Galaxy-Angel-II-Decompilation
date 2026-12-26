#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kPathFormat[5]={0x2e5288u,0x302958u,0x2e6f28u,0x3110d8u,0x303d88u};
constexpr uint32_t kFallbackPath[5]={0x2e5298u,0x302968u,0x2e6f38u,0x3110e8u,0x303d98u};
constexpr uint32_t kRootSection[5]={0x2e52a8u,0x302978u,0x2e6f48u,0x3110f8u,0x303da8u};
constexpr uint32_t kPositiveSection[5]={0x2e52b8u,0x302988u,0x2e6f58u,0x311108u,0x303db8u};
constexpr uint32_t kNegativeSection[5]={0x2e52c8u,0x302998u,0x2e6f68u,0x311118u,0x303dc8u};
constexpr uint32_t kSectionKey[5]={0x2e52c0u,0x302990u,0x2e6f60u,0x311110u,0x303dc0u};
constexpr uint32_t kMusicSection[5]={0x2e52d8u,0x3029a8u,0x2e6f78u,0x311128u,0x303dd8u};
constexpr uint32_t kMusicKey[5]={0u,0x3029b0u,0u,0x311130u,0x303de0u};
constexpr uint32_t kBgmSlot[5]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t kSceneBitOffset[5]={0x134u,0x1804u,0x13cu,0x1b3cu,0x1808u};
constexpr int32_t kSelectorIndex[5]={0x14,0x18,0x14,0x18,0x18};
uint64_t sx32(uint32_t v){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));}
}

// orig zettai 0x1e4b50, mugen-1 0x1fd170, mugen-2 0x1e65f8, eigou-1 0x2079a8, eigou-2 0x1fdd50; cluster C03674
// Load one advanced particle event and prepare its matching event-mode script and music state.
uint32_t Game_LoadAdvParticleEvent_C03674(gptr<void> self, uint64_t event, int64_t variant)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame,0x50u,w114::kS0); w114::save(frame,0x58u,w114::kS1);
    w114::save(frame,0x60u,w114::kS2); w114::save(frame,0x68u,w114::kS3);
    w114::save(frame,0x70u,w114::kS4); w114::save(frame,0x78u,w114::kS5);
    w114::save(frame,0x80u,22u); w114::save(frame,0x88u,23u);
    w114::save(frame,0x90u,w114::kRa);
    const uint32_t sp=frame.addr();
    Common_SetWord0ToMinus1(gptr<void>(sp));
    uint32_t scene=load<uint32_t>(kSceneSlot[GA2_DISC]);
    if(!scene){scene=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(kSceneSlot[GA2_DISC],scene);}
    Game_SetBit1OfWord0_C01581(gptr<void>(load<uint32_t>(scene+0x1cu)+kSceneBitOffset[GA2_DISC]),1);
    if(load<uint32_t>(self.addr+0x5cu)!=0u){Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);return 0u;}

    const uint32_t words=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu))).addr;
    uint32_t selector=Game_GetIndexedWord(gptr<void>(words),kSelectorIndex[GA2_DISC]);
    store<uint32_t>(self.addr+0x54u,static_cast<uint32_t>(event));
    store<uint32_t>(self.addr+0x58u,static_cast<uint32_t>(variant));
    store<uint32_t>(self.addr+0x60u,0u);
    if(variant<0){(void)Common_SetCachedPath_C00227(gptr<uint32_t>(sp),gptr<const char>(kFallbackPath[GA2_DISC]),gptr<void>(0u),1u,0u);}
    else {
        for(;;){
            (void)Libc_sprintf_C05663(gptr<char>(sp+0x10u),gptr<const char>(kPathFormat[GA2_DISC]),sx32(static_cast<uint32_t>(event)),selector,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if(Common_SetCachedPath_C00227(gptr<uint32_t>(sp),gptr<const char>(sp+0x10u),gptr<void>(0u),1u,0u)!=0u)break;
            selector=0u;
        }
    }
    uint32_t db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(!db){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    const uint32_t dbReader=Game_GetWord150(gptr<void>(db));
    CIdxRead_CIdxRead(gptr<void>(sp+0x30u));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(dbReader),gptr<const char>(kRootSection[GA2_DISC]));
    const auto indexPath=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(dbReader),0,gptr<const char>(0u));
    CIdxRead_CloseSection(gptr<CIdxRead>(dbReader));
    (void)C00234(gptr<void>(sp+0x30u),indexPath,0u);
    const uint32_t eventId=static_cast<uint32_t>(event);
    const uint32_t tableIndex=selector;
    const auto addResource=[&](gptr<const char> path,gptr<const char> suffix){
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        if(!path.addr)return gptr<void>(0u);
#endif
        return C00581(gptr<void>(load<uint32_t>(self.addr+0x48u)),path,suffix,1u,5000u);
    };
    if(variant<0){
        (void)CIdxRead_OpenSection(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kNegativeSection[GA2_DISC]));
        const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kSectionKey[GA2_DISC]),gptr<const char>(0u));
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(sp+0x30u),static_cast<int32_t>(eventId*100u+tableIndex),gptr<const char>(0u));
        const auto node=addResource(path,suffix);
        store<uint32_t>(self.addr+0x4cu,node.addr);
        CIdxRead_CloseSection(gptr<CIdxRead>(sp+0x30u));
    } else {
        (void)CIdxRead_OpenSection(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kPositiveSection[GA2_DISC]));
        const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kSectionKey[GA2_DISC]),gptr<const char>(0u));
        const uint32_t idx=eventId*10000u+static_cast<uint32_t>(variant)*100u+tableIndex;
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(sp+0x30u),static_cast<int32_t>(idx),gptr<const char>(0u));
        const auto node=addResource(path,suffix);
        store<uint32_t>(self.addr+0x4cu,node.addr);
        CIdxRead_CloseSection(gptr<CIdxRead>(sp+0x30u));
        uint32_t db2=load<uint32_t>(kDbSlot[GA2_DISC]);
        if(!db2){db2=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db2));store<uint32_t>(kDbSlot[GA2_DISC],db2);}
        const uint32_t root=static_cast<uint32_t>(Game_GetWord_C03237(gptr<void>(db2)));
        const auto found=Game_FindScriptElement_C03259(gptr<void>(root),0,static_cast<int64_t>(event),static_cast<int64_t>(selector),variant);
        selector=load<uint32_t>(found.addr)==3u?1u:0u;
    }
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kMusicSection[GA2_DISC]));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const int32_t track=CIdxRead_GetIntFromIdx(gptr<CIdxRead>(sp+0x30u),static_cast<int32_t>(selector),0);
    const int32_t tail=CIdxRead_GetIntFromKey(gptr<CIdxRead>(sp+0x30u),gptr<const char>(kMusicKey[GA2_DISC]),200);
#else
    const int32_t track=CIdxRead_GetIntFromIdx(gptr<CIdxRead>(sp+0x30u),static_cast<int32_t>(selector),0);
#endif
    CIdxRead_CloseSection(gptr<CIdxRead>(sp+0x30u));
    const auto bgm=gptr<void>(load<uint32_t>(kBgmSlot[GA2_DISC]));
    (void)Game_SwitchBgmAtFullVolume_C00695(bgm,track,0u,0.f,0.f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(kBgmSlot[GA2_DISC])),tail,0.f);
#endif
    store<uint32_t>(self.addr+0x5cu,1u);
    CIdxRead_Delete_C00251(gptr<void>(sp+0x30u),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
    return 1u;
}
GA2_END_DISC_NS
