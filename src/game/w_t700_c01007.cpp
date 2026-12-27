#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct TitleData700 {
    uint32_t indexLoad, indexFile, firstSection, baseKey, scalarSection, valueSection;
    uint32_t floatKey, intKey, nameKey0, nameKey1, selectionSection, objectSection;
    uint32_t tripleSection, pathSection, pathKey;
    uint32_t voiceSlot, frameworkSlot, sceneSlot, fadeSlot;
    uint32_t negOffset, leftOffset, rightOffset, thirdOffset, scalarWords, scalarCount;
    uint32_t floatOffset, intOffset, nameOffset0, nameOffset1;
    uint32_t clearA, clearB, selectedCount, selectedList, objectCount, objects, overlay;
    uint32_t tripleCount, triples, configObject, modeField;
    uint32_t finalStateField, resetA, resetB;
};
constexpr TitleData700 d700[5] = {
    {0x2dd328,0x2dd330,0x2dd348,0x2dd2f8,0x2dd350,0x2dd358,0x2dd360,0x2dd370,0x2dd378,0x2dd380,
     0x2dd390,0x2dd398,0x2dd3a0,0x2dd3b0,0x2dd3b8,0x2b68e0,0x2d3be4,0x2d3be8,0x2bcea8,
     0x44,0x10,0x1c,0,0x5c,3,0x50,0x70,0x9c,0x11c,0x19c,0x1a0,0x74,0x78,0x7c,0x80,0x84,0x8c,0x90,0x98,0x54,0x48,0x3c,0x40},
    {0x2f9b88,0x2f9b90,0x2f9ba8,0x2f9b58,0x2f9bb0,0x2f9bb8,0x2f9bc0,0x2f9bd0,0x2f9be0,0x2f9be8,
     0x2f9bf8,0x2f9c00,0x2f9c08,0x2f9c18,0x2f9c20,0x2d2de0,0x2f01e4,0x2f01e8,0x2d93a8,
     0x80,0x10,0x18,0x20,0x98,2,0x8c,0xa8,0xd8,0x158,0x1d8,0x1dc,0xb0,0xb4,0xb8,0xbc,0xc0,0xc8,0xcc,0xd4,0x90,0x84,0x78,0x7c},
    {0x2deef0,0x2deef8,0x2def10,0x2deec0,0x2def18,0x2def20,0x2def28,0x2def38,0x2def40,0x2def48,
     0x2def58,0x2def60,0x2def68,0x2def78,0x2def80,0x2b83e0,0x2d56e4,0x2d56e8,0x2be9a8,
     0x48,0x10,0x18,0x20,0x60,2,0x54,0x70,0x9c,0x11c,0x19c,0x1a0,0x74,0x78,0x7c,0x80,0x84,0x8c,0x90,0x98,0x58,0x4c,0x40,0x44},
    {0x307e00,0x307e08,0x307e20,0x307dd0,0x307e28,0x307e30,0x307e38,0x307e48,0x307e58,0x307e60,
     0x307e70,0x307e78,0x307e80,0x307e90,0x307e98,0x2e0e60,0x2fe2e4,0x2fe2e8,0x2e7428,
     0x68,0x10,0x18,0,0x80,2,0x74,0x90,0xc0,0x140,0,0,0x98,0x9c,0xa0,0xa4,0xa8,0xb0,0xb4,0xbc,0x78,0x6c,0x60,0x64},
    {0x2faeb8,0x2faec0,0x2faed8,0x2fae88,0x2faee0,0x2faee8,0x2faef0,0x2faf00,0x2faf10,0x2faf18,
     0x2faf28,0x2faf30,0x2faf38,0x2faf48,0x2faf50,0x2d3e60,0x2f12a4,0x2f12a8,0x2da450,0x80,
     0x10,0x18,0x20,0x98,2,0x8c,0xa8,0xd8,0x158,0x1d8,0x1dc,0xb0,0xb4,0xb8,0xbc,0xc0,0xc8,0xcc,0xd4,0x90,0x84,0x78,0x7c}
};

uint64_t signed700(uint32_t value) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
void saveFrame700(const ::ga2::GuestFrame &frame) {
    const uint32_t base=GA2_DISC_IS(EIGOU_1)?0x140u:0x150u;
    for(uint32_t i=0;i<8u;++i) w114::save(frame,base+8u*i,16u+i);
    w114::save(frame,base+0x40u,30u);
    w114::save(frame,base+0x48u,31u);
    store<uint32_t>(frame.addr()+(GA2_DISC_IS(EIGOU_1)?0x190u:0x1a0u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    store<uint32_t>(frame.addr()+(GA2_DISC_IS(EIGOU_1)?0x198u:0x1a8u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(frame.addr()+(GA2_DISC_IS(EIGOU_1)?0x1a0u:0x1b0u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[22]));
}
}

// orig zettai 0x13ad28, mugen-1 0x13b920, mugen-2 0x13b588, eigou-1 0x13bae8, eigou-2 0x13c638; cluster C01007
// Load the title's indexed records, construct display entries, and initialize its scene state.
void CScene_Title_vfn_1(gptr<void> self,int32_t mode) {
    constexpr auto &d=d700[GA2_DISC];
    ::ga2::GuestFrame frame(GA2_DISC_IS(EIGOU_1)?0x1b0u:0x1c0u);
    saveFrame700(frame);
    const uint32_t sp=frame.addr(), obj=self.addr;
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(d.indexLoad),gptr<void>(0u),1u,0u);
    store<uint32_t>(obj+d.negOffset,0xffffffffu);

#if GA2_DISC_IS(ZETTAI)
    store<uint32_t>(sp+0x144u,obj+0xcu);
#elif !GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x144u,0u);
    store<uint32_t>(sp+0x148u,obj+8u);
#endif
    const auto list=C00059(8u);
    Common_ListInit(list);
    store<uint32_t>(obj+0x0cu,list.addr);
    const auto reader=gptr<CIdxRead>(sp+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(d.indexFile),1u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.firstSection));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.baseKey),gptr<const char>(0u));
    constexpr uint32_t groups=GA2_DISC_IS(ZETTAI)?3u:2u;
    constexpr uint32_t lanes=d.thirdOffset?3u:2u;
    constexpr uint32_t laneOffsets[]={d.leftOffset,d.rightOffset,d.thirdOffset};
    for(uint32_t group=0;group<groups;++group) {
        gptr<const char> paths[lanes]{};
        for(uint32_t lane=0;lane<lanes;++lane)
            paths[lane]=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(group*lanes+lane),gptr<const char>(0u));
        for(uint32_t lane=0;lane<lanes;++lane)
            if(paths[lane].addr)
                store<uint32_t>(obj+laneOffsets[lane]+4u*group,C00581(list,paths[lane],base,0u,0u).addr);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp+0x144u,group+1u);
#endif
    }
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.scalarSection));
    for(uint32_t i=0;i<d.scalarCount;++i)
        store<uint32_t>(obj+d.scalarWords+4u*i,static_cast<uint32_t>(CIdxRead_GetIntFromIdx(reader,static_cast<int32_t>(i),0)));
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.valueSection));
    store<float>(obj+d.floatOffset,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(d.floatKey),0.f));
    store<uint32_t>(obj+d.intOffset,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(d.intKey),0)));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t volumeKey=GA2_DISC_IS(MUGEN_1)?0x2f9bd8u:GA2_DISC_IS(EIGOU_1)?0x307e50u:0x2faf08u;
    store<uint32_t>(obj+d.intOffset+4u,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(volumeKey),200)));
#endif
    (void)Libc_strcpy(gptr<char>(obj+d.nameOffset0),CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.nameKey0),gptr<const char>(0u)));
    (void)Libc_strcpy(gptr<char>(obj+d.nameOffset1),CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.nameKey1),gptr<const char>(0u)));
    if(d.clearA) store<uint32_t>(obj+d.clearA,0u);
    if(d.clearB) store<uint32_t>(obj+d.clearB,0u);
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.selectionSection));
    int32_t sourceCount=CIdxRead_GetKeyCount(reader);
    store<int32_t>(obj+d.selectedCount,sourceCount);
    uint32_t selectedList=0u;
    if(sourceCount>0) {
        selectedList=C00061(signed700(static_cast<uint32_t>(sourceCount)*4u)).addr;
        int32_t kept=0;
        for(int32_t i=0;i<sourceCount;++i) {
            const int32_t value=CIdxRead_GetIntFromIdx(reader,i,0);
            if(value>=0) store<uint32_t>(selectedList+4u*static_cast<uint32_t>(kept++),static_cast<uint32_t>(value));
        }
        sourceCount=kept;
        if(kept==0) {
            if(selectedList) (void)C00062(gptr<void>(selectedList));
            selectedList=0u;
        }
    }
    store<int32_t>(obj+d.selectedCount,sourceCount);
    store<uint32_t>(obj+d.selectedList,selectedList);
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.objectSection));
    const int32_t objectCount=CIdxRead_GetKeyCount(reader);
    store<int32_t>(obj+d.objectCount,objectCount);
    if(objectCount<=0) {
        store<uint32_t>(obj+d.objects,0u); store<uint32_t>(obj+d.overlay,0u);
    } else {
        const uint32_t objects=C00061(signed700(static_cast<uint32_t>(objectCount)*4u)).addr;
        store<uint32_t>(obj+d.objects,objects);
        for(int32_t i=0;i<objectCount;++i) {
            const auto name=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
            const uint32_t graphic=C00546(list,name,0u,1u).addr;
            store<uint32_t>(objects+4u*static_cast<uint32_t>(i),graphic);
            (void)Cg_GetRect(list,gptr<void>(graphic),gptr<float>(sp+0x30u));
            const float width=load<float>(sp+0x38u)-load<float>(sp+0x30u);
            const float height=load<float>(sp+0x3cu)-load<float>(sp+0x34u);
            (void)Cg_SetPosition((640.0f-width)*0.5f,(480.0f-height)*0.5f,list,gptr<void>(graphic));
        }
        const auto overlay=Common_AddDisplayRect_C00582(list,0xffe3e3e3u,0u,0.f,0.f,640.f,480.f);
        store<uint32_t>(obj+d.overlay,overlay.addr);
        (void)Cg_SetVisible(list,overlay,0);
    }
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.tripleSection));
    const auto triples=Game_ReadIdxIntTriples_C01000(reader,gptr<int32_t>(obj+d.tripleCount));
    store<uint32_t>(obj+d.triples,triples.addr);
    CIdxRead_CloseSection(reader);
    store<uint32_t>(obj+d.configObject,0u);
    const auto config=C00059(0x40u);
    C01003(gptr<void>(config.addr),reader);
    store<uint32_t>(obj+d.configObject,config.addr);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.pathSection));
    const auto filename=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.pathKey),gptr<const char>(0u));
    (void)Axl_SplitPathParts(filename,gptr<char>(0u),gptr<char>(sp+0x40u),gptr<char>(sp+0xc0u),gptr<char>(0u),gptr<char>(0u),0x80);
    (void)C00651(gptr<void>(load<uint32_t>(d.voiceSlot)),sp+0xc0u,sp+0x40u,0u);
    CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);

    // The clear loops use different bases and directions across discs.
#if GA2_DISC_IS(ZETTAI)
    for(int32_t off=0x34;off>=0x28;off-=4) store<uint32_t>(obj+off,0u);
    store<uint32_t>(obj+0x38u,0u);
    store<uint32_t>(obj+0x3cu,0u);
    store<uint32_t>(obj+0x40u,0u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    for(int32_t off=0x3c;off>=0x28;off-=4) store<uint32_t>(obj+off,0u);
    store<uint32_t>(obj+0x40u,0u);
    store<uint32_t>(obj+0x44u,0u);
    store<uint32_t>(obj+0x78u,0u);
    store<uint32_t>(obj+0x7cu,0u);
#elif GA2_DISC_IS(MUGEN_2)
    for(int32_t off=0x38;off>=0x28;off-=4) store<uint32_t>(obj+off,0u);
    store<uint32_t>(obj+0x40u,0u);
    store<uint32_t>(obj+0x3cu,0u);
    store<uint32_t>(obj+0x44u,0u);
#elif GA2_DISC_IS(EIGOU_1)
    for(int32_t off=0x34;off>=0x20;off-=4) store<uint32_t>(obj+off,0u);
    store<uint32_t>(obj+0x60u,0u);
    store<uint32_t>(obj+0x64u,0u);
#endif
    uint32_t initMode=0xffffffffu;
    if(mode==1) initMode=3u;
    else if((GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2))&&mode==2) initMode=4u;
    store<uint32_t>(obj+d.modeField,initMode);
#if GA2_DISC_IS(ZETTAI)
    store<uint32_t>(obj+0x58u,0u);
    store<uint32_t>(obj+0x4cu,0u);
#elif GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(obj+0x5cu,0u);
    store<uint32_t>(obj+0x50u,0u);
#elif GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(obj+0x7cu,0u);
    store<uint32_t>(obj+0x70u,0u);
#else
    store<uint32_t>(obj+0x94u,0u);
    store<uint32_t>(obj+0x88u,0u);
#endif
    uint32_t fade=load<uint32_t>(d.fadeSlot);
    if(fade) {
        store<uint32_t>(d.fadeSlot,0u);
        (void)Game_ResetFadeAndNotify_C01021(self);
    } else {
#if GA2_DISC_IS(EIGOU_2)
        if(mode==3) (void)Game_StartFadeState8_C07366(self);
        else
#endif
            C01012(self);
    }

    uint32_t framework=load<uint32_t>(d.frameworkSlot);
    if(!framework) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(d.frameworkSlot,framework);
    }
    store<uint32_t>(obj+d.finalStateField,Common_ExchangeWord1C(gptr<void>(framework),1u));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t firstOffset=GA2_DISC_IS(EIGOU_1)?0xaeb8u:GA2_DISC_IS(EIGOU_2)?0x9da8u:0x9da4u;
    for(uint32_t i=0;i<2u;++i){
        uint32_t scene=load<uint32_t>(d.sceneSlot);
        if(!scene){
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(d.sceneSlot,scene);
        }
        const uint32_t sub=load<uint32_t>(scene+0x1cu);
        store<uint32_t>(sub+firstOffset-i*4u,0u);
    }
#endif
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
}
GA2_END_DISC_NS
