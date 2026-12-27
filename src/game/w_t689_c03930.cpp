#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
constexpr uint32_t sceneSlot689[5] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t handlesSlot689[5] = {0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t interfaceSlot689[5] = {0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t frameworkSlot689[5] = {0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t nullWordSlot689[5] = {0x7eb988u,0x50d4a8u,0x7ed618u,0x517d38u,0x50a928u};
constexpr uint32_t bgmSlot689[5] = {0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t volumeSlot689[5] = {0x2cdb40u,0x2ea170u,0x2cf660u,0x2f8270u,0x2eb220u};
constexpr uint32_t indexPath689[5] = {0x2e5ca8u,0x3033a8u,0x2e7948u,0x311be8u,0x304828u};
constexpr uint32_t format689[5] = {0x2e5cb0u,0x3033b0u,0x2e7950u,0x311bf0u,0x304830u};
constexpr uint32_t format2_689[5] = {0u,0x3033e8u,0u,0x311c28u,0x304868u};
constexpr uint32_t groupPath689[5] = {0u,0x3033f8u,0u,0x311c38u,0x304878u};
constexpr uint32_t setPairWord689[5] = {0x1f8970u,0x211f28u,0x1fa418u,0x21e5c0u,0x212c88u};
constexpr uint32_t indexSection689[5] = {0u,0x3033c8u,0u,0x311c08u,0x304848u};
constexpr uint32_t lookupSection689[5] = {0u,0x3033d8u,0u,0x311c18u,0x304858u};
constexpr bool compact689 = GA2_FAMILY_IS(A) || GA2_DISC_IS(MUGEN_2);
constexpr uint32_t extra689 = compact689 ? 0u : 4u;

// SRA uses the signed low word, ANDI extracts its unsigned low half.
struct Selection689 {
    int32_t first;
    uint32_t second;
    constexpr explicit Selection689(uint32_t word)
        : first(std::bit_cast<int32_t>(word) >> 16), second(word & 0xffffu) {}
};
static_assert(Selection689(0x00010001u).first == 1 && Selection689(0x00010001u).second == 1);
static_assert(Selection689(0x8000ffffu).first == -32768 && Selection689(0x8000ffffu).second == 65535u);
constexpr uint32_t gameStateSlot689[5] = {0x2b6640u,0x2d2b40u,0x2b8040u,0x2e0bc0u,0x2d3ac0u};
constexpr uint32_t materialSlot689[5] = {0x2cdb80u,0x2ea1b0u,0x2cf6a0u,0x2f82b0u,0x2eb260u};
constexpr uint64_t signedArg689(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

uint32_t handleTable689() {
    const uint32_t slot=handlesSlot689[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
uint32_t interfaceManager689() {
    const uint32_t slot=interfaceSlot689[GA2_DISC];
    uint32_t manager=load<uint32_t>(slot);
    if(!manager) {
        const uint32_t bytes=GA2_DISC_IS(EIGOU_1)?0x4cu:0x48u;
        manager=C00059(bytes).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(slot,manager);
    }
    return manager;
}
uint32_t scene689() {
    const uint32_t slot=sceneSlot689[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
}

// orig zettai 0x1f5a48, mugen-1 0x20ee88, mugen-2 0x1f7500, eigou-1 0x21b4b0, eigou-2 0x20fbe8; cluster C03930
// Build the selected character group and bind its handles, scene state, and audio entry.
uint32_t C03930(gptr<void> self,uint64_t selected,uint64_t sceneMode,uint64_t setFlags) {
    ::ga2::GuestFrame frame((GA2_FAMILY_IS(A)||GA2_DISC_IS(MUGEN_2))?0xc0u:0x130u);
    const uint32_t sp=frame.addr(), obj=self.addr;
    if(GA2_FAMILY_IS(A)||GA2_DISC_IS(MUGEN_2)) {
        w114::save(frame,0x70u,16u); w114::save(frame,0x78u,17u);
        w114::save(frame,0x80u,18u); w114::save(frame,0x88u,19u);
        w114::save(frame,0x90u,20u); w114::save(frame,0x98u,21u);
        w114::save(frame,0xa0u,22u); w114::save(frame,0xa8u,23u);
        w114::save(frame,0xb0u,30u); w114::save(frame,0xb8u,31u);
    } else {
        for(unsigned i=0;i<8;++i) w114::save(frame,0xe0u+i*8u,16u+i);
        w114::save(frame,0x120u,30u); w114::save(frame,0x128u,31u);
    }
    if(static_cast<int64_t>(selected)<0) return 0u;

    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(indexPath689[GA2_DISC]),gptr<void>(0u),1u,0u);
    store<uint32_t>(obj+0x74u,static_cast<uint32_t>(selected));
    uint32_t flags=load<uint32_t>(obj+4u)&0xffffff50u;
    store<uint32_t>(obj+4u,flags);
    if(setFlags) store<uint32_t>(obj+4u,flags|0x80u);
    C03933();

    const uint32_t scene=scene689();
    const auto indexed=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu)));
    const Selection689 parts(static_cast<uint32_t>(selected));
    const uint32_t ordinal=compact689 ? Game_GetIndexedWord(indexed,0x14) : 0u;
    (void)Libc_sprintf_C05663(gptr<char>(sp+0x10u),gptr<const char>(format689[GA2_DISC]),
        signedArg689(parts.first),parts.second,signedArg689(ordinal),
        0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
#if !GA2_FAMILY_IS(A) && !GA2_DISC_IS(MUGEN_2)
    const uint32_t reader=sp+0x50u;
    CIdxRead_CIdxRead(gptr<void>(reader));
    if(C00234(gptr<void>(reader),gptr<const char>(indexSection689[GA2_DISC]),1u)) {
        if(CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(lookupSection689[GA2_DISC]))) {
            const uint32_t lookup=Game_GetIndexedWord(indexed,0x18);
            (void)Libc_sprintf_C05663(gptr<char>(sp+0x70u),gptr<const char>(format2_689[GA2_DISC]),
                signedArg689(parts.first),parts.second,signedArg689(lookup),
                0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const auto key=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(sp+0x70u),gptr<const char>(0u));
            if(key.addr) (void)Libc_strcpy(gptr<char>(sp+0x10u),key);
        }
        CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    }
    CIdxRead_Delete_C00251(gptr<void>(reader),2u);
#endif

    const uint32_t list=C00059(0x68u+extra689).addr;
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(MUGEN_2)
    Game_C07230(gptr<void>(list));
#else
    Game_InitBlockWithFixString30_C04103(gptr<void>(list));
#endif
    store<uint32_t>(obj+0x7cu+extra689,list);
    (void)C04105(gptr<void>(list),gptr<const char>(sp+0x10u));
    const int32_t count=load<int32_t>(list+4u);
    store<int32_t>(obj+0x68u,count);
    for(int32_t i=0;i<count;++i) {
        const uint32_t id=load<uint32_t>(list+8u+4u*static_cast<uint32_t>(i));
        const uint32_t task=C00059(0x90u).addr;
        Game_ConstructRmbChara_C04118(gptr<void>(task),id);
        const uint32_t handle=load<uint32_t>(task+0x30u);
        store<uint32_t>(obj+0x28u+4u*static_cast<uint32_t>(i),handle);
        (void)C03926(gptr<void>(load<uint32_t>(obj+0x10u)),handle);
    }
    const uint32_t limit=count>0?(static_cast<uint32_t>(count)<16u?static_cast<uint32_t>(count):16u):0u;
    for(uint32_t i=limit;i<16u;++i) store<uint32_t>(obj+0x28u+4u*i,load<uint32_t>(nullWordSlot689[GA2_DISC]));

    const uint32_t table=handleTable689(), manager=interfaceManager689();
    const uint32_t handle6=HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),6u));
    Game_ReleaseSceneTextures_C01473(gptr<void>(handle6));
    const uint32_t idBuffer=sp+(compact689?0x50u:0xb0u);
    for(int32_t i=0;i<count;++i) {
        const uint32_t off=4u*static_cast<uint32_t>(i);
        store<uint32_t>(idBuffer+off,load<uint32_t>(list+8u+off));
    }
    const uint32_t fwSlot=frameworkSlot689[GA2_DISC];
    uint32_t framework=load<uint32_t>(fwSlot);
    if(!framework) {
        framework=C00059(200u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(fwSlot,framework);
    }
    const uint32_t refBase=Common_ElementAddr50(gptr<void>(framework),0).addr;
    {
        const auto ids=gptr<const int32_t>(idBuffer);
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(MUGEN_2)
        Game_LoadGroupReferences_C06774(gptr<void>(handle6),gptr<void>(load<uint32_t>(obj+0x0cu)),refBase,ids,
            gptr<const int32_t>(0u),count,1u);
#else
        Game_LoadGroupReferences_C01472(gptr<void>(handle6),gptr<void>(load<uint32_t>(obj+0x0cu)),refBase,ids,
            gptr<const int32_t>(0u),count,gptr<const char>(groupPath689[GA2_DISC]),gptr<const int32_t>(0u));
#endif
    }
    Game_SetWordPair_C01501(gptr<void>(handle6),setPairWord689[GA2_DISC],obj);

    const uint32_t state=load<uint32_t>(gameStateSlot689[GA2_DISC]);
    const uint32_t stateObject=load<uint32_t>(load<uint32_t>(state+0x0cu));
    const uint32_t handle=Game_GetRaHandleValue_C03966(self);
    Game_SetWord_C03859(gptr<void>(handle),load<uint32_t>(list+0x28u+extra689));
    const uint32_t handleAgain=Game_GetRaHandleValue_C03966(self);
    (void)Game_ResetVecAndFindBit_C03854(gptr<void>(handleAgain));
    Game_InitializeFloatQuad_C03873(gptr<void>(stateObject));
    Game_FollowRaHandleNodeSnap_C03877(gptr<void>(stateObject));

    const uint32_t handle7=HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),7u));
    store<uint32_t>(handle7+0x74u,load<uint32_t>(list+0x28u+extra689));
    if(sceneMode==0u) {
        const auto address=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu)));
        Game_SetWordAt(address,0x18u+extra689,load<uint32_t>(list+0x24u+extra689));
        Game_ClearSceneMaterialWords_C03961();
    }
    C03940(self,1,1);
    Game_SetRaHandleIndexedBitsAndVisible_C03959(self,0u);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
    Game_UpdateCgDisplayFromFlags_C03936(self);
    if(sceneMode==0u) {
        const auto node=Game_GetWord30WhenFlag_C04112(gptr<void>(list));
        if(node.addr) {
            Game_SetFlag2AndRefresh_C03962(self,1u);
            (void)Game_SetMaterialName_C04057(gptr<void>(load<uint32_t>(materialSlot689[GA2_DISC])),2u,0u,node.addr);
            Game_SetSceneHandleWords_C03944(self,-1);
        }
        const int32_t bgm=load<int32_t>(list+0x2cu+extra689);
        if(bgm>=0) {
            const uint32_t volume=static_cast<uint32_t>(::ga2::cvtWS(load<float>(volumeSlot689[GA2_DISC])*16383.0f));
#if GA2_DISC_IS(ZETTAI)
            (void)Game_SwitchBgmEntry_C06701(gptr<void>(load<uint32_t>(bgmSlot689[GA2_DISC])),bgm,volume,volume,1u,0.5f,0.f);
#else
            (void)Game_SwitchBgmEntry_C00696(gptr<void>(load<uint32_t>(bgmSlot689[GA2_DISC])),bgm,volume,volume,1u,0.5f,0.f);
#endif
        }
    }
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
    return 1u;
}
GA2_END_DISC_NS
