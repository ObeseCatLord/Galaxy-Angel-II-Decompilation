#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace {
struct C01255Data {
    uint32_t fadeSlot, filePath, frameworkSlot;
    uint32_t dbSlot, dbPrefix, dbPath, section, keyPath, keyName;
    uint32_t taskVtable, taskPtrA, taskPtrB, taskTextA, taskTextB;
    uint32_t interfaceSlot, eventSlot, advSlot, historySlot;
    uint32_t soundSlot, viewSlots, sceneSlot, sceneControl;
    uint32_t initSceneSlot, packedOffset;
};

#if GA2_DISC_IS(ZETTAI)
constexpr C01255Data kC01255{
    0x002b68f4u,0x002ddb70u,0x002d3be4u,
    0x002d4820u,0x002ddb88u,0x002ddb90u,0x002ddb98u,0x002ddba8u,0x002ddbb0u,
    0x002d4828u,0x002d4868u,0x002d4850u,0x002ddb78u,0x002ddb80u,
    0x002d481cu,0x002d4814u,0x002d4810u,0x002d4818u,
    0x002b68e0u,0x002b6640u,0x002d3be8u,0x002cdb80u,
    0x002d3be8u,0x00008b48u
};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C01255Data kC01255{
    0x002b83f4u,0x002df720u,0x002d56e4u,
    0x002d6320u,0x002df738u,0x002df740u,0x002df748u,0x002df758u,0x002df760u,
    0x002d6328u,0x002d6368u,0x002d6350u,0x002df728u,0x002df730u,
    0x002d631cu,0x002d6314u,0x002d6310u,0x002d6318u,
    0x002b83e0u,0x002b8140u,0x002d56e8u,0x002cf6a0u,
    0x002d56e8u,0x00008b50u
};
#endif

void saveC01255Frame(const ::ga2::GuestFrame &f)
{
    w114::save(f,0x130u,w114::kS0); w114::save(f,0x138u,w114::kS1);
    w114::save(f,0x140u,w114::kS2); w114::save(f,0x148u,w114::kS3);
    w114::save(f,0x150u,w114::kS4); w114::save(f,0x158u,w114::kS5);
    w114::save(f,0x160u,22u); w114::save(f,0x168u,23u);
    w114::save(f,0x170u,30u); w114::save(f,0x178u,w114::kRa);
}
}

// orig zettai 0x148e40, mugen-2 0x1496a8; cluster C01255
// Initializes the adventure scene controller and dispatches its requested transition.
void C01255(gptr<void> self, int64_t mode)
{
    ::ga2::GuestFrame frame(0x180u);
    saveC01255Frame(frame);
    const uint32_t s=self.addr, sp=frame.addr();

    Common_InitFade(gptr<void>(load<uint32_t>(kC01255.fadeSlot)));
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(kC01255.filePath),gptr<void>(0u),1u,0u);

    uint32_t framework=load<uint32_t>(kC01255.frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kC01255.frameworkSlot,framework);
    }
    store<uint32_t>(s+0x1cu,Common_ExchangeWord1C(gptr<void>(framework),1u));
    Game_EnsureFileCachePair_C03241();
    (void)Common_RefFontTextureTail_C00285();

    uint32_t task=C00059(0x54u).addr;
    store<uint64_t>(sp+0x10u,load<uint64_t>(kC01255.taskTextA));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(task),10u,0u);
    store<uint32_t>(task+0x08u,kC01255.taskVtable);
    store<uint32_t>(task+0x24u,kC01255.taskPtrA);
    store<uint32_t>(task+0x2cu,kC01255.taskPtrB);
    store<uint32_t>(task+0x48u,s);
    store<uint64_t>(task+0x4cu,load<uint64_t>(sp+0x10u));
    store<uint32_t>(s+0x14u,load<uint32_t>(task+0x30u));

    task=C00059(0x54u).addr;
    store<uint64_t>(sp+0x20u,load<uint64_t>(kC01255.taskTextB));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(task),0xffu,0u);
    store<uint32_t>(task+0x08u,kC01255.taskVtable);
    store<uint32_t>(task+0x24u,kC01255.taskPtrA);
    store<uint32_t>(task+0x2cu,kC01255.taskPtrB);
    store<uint32_t>(task+0x48u,s);
    store<uint64_t>(task+0x4cu,load<uint64_t>(sp+0x20u));
    store<uint32_t>(s+0x18u,load<uint32_t>(task+0x30u));

    for(uint32_t i=0;i<2u;++i) {
        const uint32_t node=C00059(8u).addr;
        Common_ListInit(gptr<void>(node));
        store<uint32_t>(s+0x0cu+i*4u,node);
    }

    uint32_t db=load<uint32_t>(kC01255.dbSlot);
    if(db==0u) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kC01255.dbSlot,db);
    }
    (void)C03224(gptr<void>(db),gptr<const char>(kC01255.dbPrefix),gptr<const char>(kC01255.dbPath));

    uint32_t manager=load<uint32_t>(kC01255.interfaceSlot);
    if(manager==0u) {
        manager=C00059(0x48u).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(kC01255.interfaceSlot,manager);
    }
    C03698(gptr<void>(manager),load<uint32_t>(s+0x10u),0u);

    manager=load<uint32_t>(kC01255.eventSlot);
    if(manager==0u) {
        manager=C00059(0xf8u).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(manager));
        store<uint32_t>(kC01255.eventSlot,manager);
    }
    C03706(gptr<void>(manager),gptr<void>(load<uint32_t>(s+0x10u)));

    manager=load<uint32_t>(kC01255.advSlot);
    if(manager==0u) {
        manager=C00059(0x84u).addr;
        Game_InitObject2D6308(gptr<void>(manager));
        store<uint32_t>(kC01255.advSlot,manager);
    }
    (void)C03929(gptr<void>(manager),load<uint32_t>(s+0x10u),gptr<void>(load<uint32_t>(s+0x0cu)));

    uint32_t history=load<uint32_t>(kC01255.historySlot);
    if(history==0u) {
        history=C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(kC01255.historySlot,history);
    }

    db=load<uint32_t>(kC01255.dbSlot);
    if(db==0u) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kC01255.dbSlot,db);
    }
    const uint32_t reader=Game_GetWord150(gptr<void>(db));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kC01255.section));
    const uint32_t source=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kC01255.keyPath),gptr<const char>(0u)).addr;
    const uint32_t outA=sp+0x30u, outB=sp+0xb0u;
    (void)Axl_SplitPathParts(gptr<const char>(source),gptr<char>(0u),gptr<char>(outA),gptr<char>(outB),gptr<char>(0u),gptr<char>(0u),0x80);
    (void)C00651(gptr<void>(load<uint32_t>(kC01255.soundSlot)),outB,outA,0u);
    const uint32_t soundPath=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(kC01255.keyName),gptr<const char>(0u)).addr;
    (void)C00675(gptr<const char>(soundPath));
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    (void)Common_PlayOrStopSound_C06696(load<uint32_t>(kC01255.soundSlot),1,1,0u,0u,0u,0);

    const uint32_t view=C00059(0xd0u).addr;
    Common_InitViewParams(gptr<void>(view));
    const uint32_t viewTable=load<uint32_t>(kC01255.viewSlots);
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(viewTable+0x0cu)),2,gptr<void>(view));
    const uint32_t advCtrl=C00059(0xa4u).addr;
    AdvMode_CAdvCtrl_CAdvCtrl(gptr<void>(advCtrl),load<uint32_t>(s+0x10u));

    if(mode==1) {
        Game_ResetGalaxyScene_C04046(gptr<void>(load<uint32_t>(kC01255.sceneControl)));
    } else if(mode==2) {
        (void)C04047(gptr<void>(load<uint32_t>(kC01255.sceneControl)));
    } else if(mode==3) {
        uint32_t scene=load<uint32_t>(kC01255.initSceneSlot);
        if(scene==0u) {
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(kC01255.initSceneSlot,scene);
        }
        const uint32_t object=load<uint32_t>(scene+0x1cu);
        const uint32_t packed=load<uint32_t>(object+kC01255.packedOffset);
        (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(kC01255.sceneControl)),2,
                                           static_cast<int32_t>(packed)>>16u,packed&0xffffu);
    }
    store<uint32_t>(s+8u,1u);
    (void)Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
}
#endif
GA2_END_DISC_NS

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
struct C01255Data {
    uint32_t blendSlot, frameworkSlot, resourceSlot, interfaceSlot, eventSlot, objectSlot, historySlot;
    uint32_t handleTableSlot, sceneSlot, postEffectSlot, stateManagerSlot;
    uint32_t preloadPath, resourcePrefix, resourcePath, taskVtable, taskName0, taskName1, taskField24, taskField2c;
    uint32_t resourceSection, resourceKey, resourcePathKey, resourceTailKey, resourceTailPath;
    uint32_t interfaceBytes, eventBytes, objectBytes, historyBytes;
};
#if GA2_DISC_IS(MUGEN_1)
constexpr C01255Data d1255{
    0x2d2df4u,0x2f01e4u,0x2f0e70u,0x2f0e60u,0x2f0e68u,0x2f0e64u,0x2f0e6cu,
    0x2d29c0u,0x2f01e8u,0x2ea1b0u,0x2d2b40u,
    0x2fa620u,0x2fa638u,0x2fa640u,0x2f0e78u,0x2fa628u,0x2fa630u,0x2f0eb8u,0x2f0ea0u,
    0x2fa648u,0x2fa658u,0x2fa660u,0x2fa680u,0x2fa668u,
    0x48u,0x100u,0x88u,0x14u
};
#else
constexpr C01255Data d1255{
    0x2d3e74u,0x2f12a4u,0x2f1f30u,0x2f1f20u,0x2f1f28u,0x2f1f24u,0x2f1f2cu,
    0x2d3a40u,0x2f12a8u,0x2eb260u,0x2d3bc0u,
    0x2fb920u,0x2fb938u,0x2fb940u,0x2f1f38u,0x2fb928u,0x2fb930u,0x2f1f78u,0x2f1f60u,
    0x2fb948u,0x2fb958u,0x2fb960u,0x2fb980u,0x2fb968u,
    0x48u,0x100u,0x88u,0x14u
};
#endif
uint32_t ensure1255(uint32_t slot,uint32_t bytes,void(*init)(gptr<void>)) {
    uint32_t value=load<uint32_t>(slot);
    if(value==0u){value=C00059(bytes).addr;init(gptr<void>(value));store<uint32_t>(slot,value);}
    return value;
}
void initFramework1255(gptr<void> p){CFramework_Init_C00296(p);}
void initResource1255(gptr<void> p){Game_InitAdvModeResourceDB_C03221(p);}
void initInterface1255(gptr<void> p){AdvMode_CIntefaceMgr_CIntefaceMgr(p);}
void initEvent1255(gptr<void> p){AdvMode_CEventMode_CEventMode(p);}
void initObject1255(gptr<void> p){Game_InitObject2D6308(p);}
void initHistory1255(gptr<void> p){AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(p);}
void initScene1255(gptr<void> p){Game_InitGalaxyScene_C00986(p);}
void initTask1255(uint32_t p,uint32_t self,uint32_t group,uint64_t name) {
    (void)Common_ConstructTaskBase_C00086(gptr<void>(p),group,0u);
    store<uint32_t>(p+8u,d1255.taskVtable);
    store<uint32_t>(p+0x24u,d1255.taskField24);
    store<uint32_t>(p+0x2cu,d1255.taskField2c);
    store<uint32_t>(p+0x48u,self);
    store<uint64_t>(p+0x4cu,load<uint64_t>(static_cast<uint32_t>(name)));
}
uint32_t interfaceObject1255(uint32_t index) {
    const uint32_t table=ensure1255(d1255.handleTableSlot,0x144cu,Common_InitRaHandleTables_C00077);
    const uint32_t manager=ensure1255(d1255.interfaceSlot,d1255.interfaceBytes,initInterface1255);
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),index));
}

}

// orig mugen-1 0x14be30, eigou-2 0x14c9b8; cluster C01255
// Build the adventure save/load scene controller for Mugen-1 and Eigou-2.
void C01255(gptr<void> self,int64_t mode) {
    const uint64_t variant=static_cast<uint64_t>(mode);
    ::ga2::GuestFrame frame(0x180u);
    const uint32_t saveBase=0x130u;
    for(uint32_t i=0u;i<8u;++i)w114::save(frame,saveBase+8u*i,16u+i);
    w114::save(frame,0x170u,30u);w114::save(frame,0x178u,31u);
    const uint32_t sp=frame.addr(),p=self.addr;
    Common_InitFade(gptr<void>(load<uint32_t>(d1255.blendSlot)));
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(d1255.preloadPath),gptr<void>(0u),1u,0u);
    const uint32_t framework=ensure1255(d1255.frameworkSlot,0xc8u,initFramework1255);
    store<uint32_t>(p+0x1cu,Common_ExchangeWord1C(gptr<void>(framework),1u));
    Game_EnsureFileCachePair_C03241();
    (void)Common_RefFontTextureTail_C00285();

    for(uint32_t i=0u;i<2u;++i){
        const uint32_t task=C00059(0x54u).addr;
        const uint32_t name=sp+0x10u+0x10u*i;
        store<uint64_t>(name,load<uint64_t>(i==0u?d1255.taskName0:d1255.taskName1));
        initTask1255(task,p,i==0u?10u:0xffu,name);
        store<uint32_t>(p+(i==0u?0x14u:0x18u),load<uint32_t>(task+0x30u));
    }
    for(uint32_t i=0u;i<2u;++i){
        const uint32_t list=C00059(8u).addr;
        Common_ListInit(gptr<void>(list));
        store<uint32_t>(p+0x0cu+4u*i,list);
    }

    const uint32_t resource=ensure1255(d1255.resourceSlot,0x154u,initResource1255);
    (void)C03224(gptr<void>(resource),gptr<const char>(d1255.resourcePrefix),gptr<const char>(d1255.resourcePath));
#if GA2_DISC_IS(MUGEN_1)
    const uint32_t interface=ensure1255(d1255.interfaceSlot,d1255.interfaceBytes,initInterface1255);
    C03698(gptr<void>(interface),load<uint32_t>(p+0x10u),0u);
#endif
#if GA2_DISC_IS(EIGOU_2)
    uint32_t scene=load<uint32_t>(d1255.sceneSlot);
    if(scene==0u){scene=C00059(0x20u).addr;initScene1255(gptr<void>(scene));store<uint32_t>(d1255.sceneSlot,scene);}
    const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
    const uint32_t packedForInterface=load<uint32_t>(sceneData+0x9d98u);
    uint32_t interfaceSelector=static_cast<uint32_t>(variant);
    if(variant==4u && (packedForInterface>>16u)==3u)
        interfaceSelector=load<uint32_t>(sceneData+8u)!=0u ? 5u : 1u;
    const uint32_t interface=ensure1255(d1255.interfaceSlot,d1255.interfaceBytes,initInterface1255);
    C03698(gptr<void>(interface),load<uint32_t>(p+0x10u),interfaceSelector);
#endif

    const uint32_t event=ensure1255(d1255.eventSlot,d1255.eventBytes,initEvent1255);
    C03706(gptr<void>(event),gptr<void>(load<uint32_t>(p+0x10u)));
    const uint32_t object=ensure1255(d1255.objectSlot,d1255.objectBytes,initObject1255);
    (void)C03929(gptr<void>(object),load<uint32_t>(p+0x10u),gptr<void>(load<uint32_t>(p+0x0cu)));
    (void)ensure1255(d1255.historySlot,d1255.historyBytes,initHistory1255);

    const auto getSceneData=[&](){
        uint32_t scene=load<uint32_t>(d1255.sceneSlot);
        if(scene==0u){scene=C00059(0x20u).addr;initScene1255(gptr<void>(scene));store<uint32_t>(d1255.sceneSlot,scene);}
        return load<uint32_t>(scene+0x1cu);
    };
#if GA2_DISC_IS(MUGEN_1)
    const uint32_t firstObject=interfaceObject1255(0u);
    const uint32_t firstSceneData=getSceneData();
    (void)C03591(gptr<void>(firstObject),load<uint32_t>(firstSceneData+0x9da4u));
    const uint32_t secondObject=interfaceObject1255(0u);
    const uint32_t sceneFlagData=getSceneData();
    Game_SetInterfaceFlag100_C03628(gptr<void>(secondObject),
                                    static_cast<int32_t>(load<uint32_t>(sceneFlagData+0x9da0u)));
#else
    const uint32_t firstObject=interfaceObject1255(0u);
    const uint32_t firstSceneData=getSceneData();
    (void)C03591(gptr<void>(firstObject),load<uint32_t>(firstSceneData+0x9da8u));
#endif

#if GA2_DISC_IS(EIGOU_2)
    const uint32_t secondObject=interfaceObject1255(0u);
    const uint32_t sceneFlagData=getSceneData();
    Game_SetInterfaceFlag100_C03628(gptr<void>(secondObject),
                                    static_cast<int32_t>(load<uint32_t>(sceneFlagData+0x9da4u)));
#endif

    const uint32_t voiceDb=ensure1255(d1255.resourceSlot,0x154u,initResource1255);
    const uint32_t reader=Game_GetWord150(gptr<void>(voiceDb));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(d1255.resourceSection));
    const auto voice=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(d1255.resourceKey),gptr<const char>(0u));
    (void)Axl_SplitPathParts(voice,gptr<char>(0u),gptr<char>(sp+0x30u),gptr<char>(sp+0xb0u),gptr<char>(0u),gptr<char>(0u),0x80);
    (void)C00651(gptr<void>(load<uint32_t>(d1255.blendSlot-0x14u)),sp+0xb0u,sp+0x30u,0u);
    const auto tail=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(d1255.resourcePathKey),gptr<const char>(0u));
    (void)C00675(tail);
    (void)Common_GetEmbeddedWord8_C00671(gptr<void>(load<uint32_t>(d1255.blendSlot-0x14u)));
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));

    // The second section supplies the sound parameters. C00263 is called
    // once for each listing load; the second value is scaled and capped at 0x7fff.
    const uint32_t actionDb=ensure1255(d1255.resourceSlot,0x154u,initResource1255);
    const uint32_t actionReader=Game_GetWord150(gptr<void>(actionDb));
    const uint32_t configSection=GA2_DISC_IS(MUGEN_1)?0x2fa668u:0x2fb968u;
    const uint32_t configKey0=GA2_DISC_IS(MUGEN_1)?0x2fa678u:0x2fb978u;
    const uint32_t configKey1=GA2_DISC_IS(MUGEN_1)?0x2fa680u:0x2fb980u;
    const uint32_t configKey2=GA2_DISC_IS(MUGEN_1)?0x2fa688u:0x2fb988u;
    const uint32_t configKey3=GA2_DISC_IS(MUGEN_1)?0x2fa690u:0x2fb990u;
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(actionReader),gptr<const char>(configSection));
    const int32_t soundEntry=CIdxRead_GetIntFromKey(gptr<CIdxRead>(actionReader),gptr<const char>(configKey0),4);
    const int32_t rawAmount=CIdxRead_GetIntFromKey(gptr<CIdxRead>(actionReader),gptr<const char>(configKey1),12);
    const auto scale=[](int32_t n){
        const uint32_t bits=(static_cast<uint32_t>(n)<<15u)-static_cast<uint32_t>(n);
        return static_cast<int32_t>(bits)/100;
    };
    const int32_t firstScale=scale(rawAmount);
    int32_t scaledAmount=0x7fff;
    if(firstScale<=0x7fff){
        const int32_t repeatedAmount=CIdxRead_GetIntFromKey(gptr<CIdxRead>(actionReader),gptr<const char>(configKey1),12);
        scaledAmount=scale(repeatedAmount);
    }
    const int32_t soundArg4=CIdxRead_GetIntFromKey(gptr<CIdxRead>(actionReader),gptr<const char>(configKey2),0);
    const int32_t soundArg5=CIdxRead_GetIntFromKey(gptr<CIdxRead>(actionReader),gptr<const char>(configKey3),0);
    const uint32_t soundOwner=d1255.blendSlot-0x14u;
    (void)Common_PlayOrStopSound_C06696(load<uint32_t>(soundOwner),1,soundEntry,
                                        static_cast<uint32_t>(scaledAmount),
                                        static_cast<uint32_t>(soundArg4),static_cast<uint32_t>(soundArg5),1);
    CIdxRead_CloseSection(gptr<CIdxRead>(actionReader));
    const uint32_t view=C00059(0xd0u).addr;Common_InitViewParams(gptr<void>(view));
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(d1255.stateManagerSlot)+0xcu)),2,gptr<void>(view));
    const uint32_t ctrl=C00059(0xa4u).addr;AdvMode_CAdvCtrl_CAdvCtrl(gptr<void>(ctrl),load<uint32_t>(p+0x10u));

#if GA2_DISC_IS(MUGEN_1)
    if(variant==1u)Game_ResetGalaxyScene_C04046(gptr<void>(load<uint32_t>(d1255.postEffectSlot)));
    else if(variant==2u)(void)C04047(gptr<void>(load<uint32_t>(d1255.postEffectSlot)));
    else if(variant==3u){
        const uint32_t packed=load<uint32_t>(getSceneData()+0x9d94u);
        (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(d1255.postEffectSlot)),2,
                                           static_cast<int32_t>(packed)>>16,packed&0xffffu);
    }
#else
    const uint32_t packed=packedForInterface;
    // Eigou-2 dispatch table at 0x2fb9a0. Modes 1 and 5 share the same handler.
    switch(variant){
    case 1u: case 5u:
        C07373(gptr<void>(load<uint32_t>(d1255.postEffectSlot)));
        break;
    case 2u:
        Game_ResetGalaxyScene_C04046(gptr<void>(load<uint32_t>(d1255.postEffectSlot)));
        break;
    case 3u:
        (void)C04047(gptr<void>(load<uint32_t>(d1255.postEffectSlot)));
        break;
    case 4u:
        (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(d1255.postEffectSlot)),2,
                                           static_cast<int32_t>(packed)>>16,(packed>>16u)==3u?1u:packed&0xffffu);
        break;
    default:break;
    }
#endif
    store<uint32_t>(p+8u,1u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
}
GA2_END_DISC_NS
#endif

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(EIGOU_1)
namespace {
constexpr uint32_t kFade734 = 0x2e0e74u;
constexpr uint32_t kFramework734 = 0x2fe2e4u;
constexpr uint32_t kDb734 = 0x2ff000u;
constexpr uint32_t kInterface734 = 0x2feff0u;
constexpr uint32_t kEvent734 = 0x2feff8u;
constexpr uint32_t kObject2d734 = 0x2feff4u;
constexpr uint32_t kHistory734 = 0x2feffcu;
constexpr uint32_t kRaTable734 = 0x2e0a40u;
constexpr uint32_t kSound734 = 0x2e0e60u;
constexpr uint32_t kScene734 = 0x2fe2e8u;
constexpr uint32_t kPostEffect734 = 0x2f82b0u;
constexpr uint32_t kSlotOwner734 = 0x2e0bc0u;
constexpr uint32_t kSection734 = 0x3089f8u;
constexpr uint32_t kTaskVtable734 = 0x2ff008u;
constexpr uint32_t kTaskCallback734 = 0x2ff048u;
constexpr uint32_t kTaskArg734 = 0x2ff030u;
constexpr uint32_t kJumpTable734 = 0x308a70u;

uint32_t makeDelegateTask734(uint32_t self, uint32_t group, uint32_t text, uint32_t sp)
{
    const auto task = C00059(0x54u);
    store<uint64_t>(sp, load<uint64_t>(text));
    (void)Common_ConstructTaskBase_C00086(task, group, 0u);
    store<uint32_t>(task.addr + 0x08u, kTaskVtable734);
    store<uint32_t>(task.addr + 0x24u, kTaskCallback734);
    store<uint32_t>(task.addr + 0x2cu, kTaskArg734);
    store<uint32_t>(task.addr + 0x48u, self);
    store<uint64_t>(task.addr + 0x4cu, load<uint64_t>(sp));
    return load<uint32_t>(task.addr + 0x30u);
}

uint32_t ensureScene734()
{
    uint32_t scene = load<uint32_t>(kScene734);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(kScene734, scene);
    }
    return scene;
}
}

// orig eigou-1 0x14d190; cluster C01255
// Initialize the adventure resources, then execute the requested transition.
void C01255(gptr<void> self, int64_t mode)
{
    const uint64_t action = static_cast<uint64_t>(mode);
    ::ga2::GuestFrame frame(0x190u);
    w114::save(frame, 0x140u, w114::kS0);
    w114::save(frame, 0x148u, w114::kS1);
    w114::save(frame, 0x150u, w114::kS2);
    w114::save(frame, 0x158u, w114::kS3);
    w114::save(frame, 0x160u, w114::kS4);
    w114::save(frame, 0x168u, w114::kS5);
    w114::save(frame, 0x170u, 22u);
    w114::save(frame, 0x178u, 23u);
    w114::save(frame, 0x180u, 30u);
    w114::save(frame, 0x188u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;

    Common_InitFade(gptr<void>(load<uint32_t>(kFade734)));
    (void)C00225(gptr<uint32_t>(sp), gptr<const char>(0x3089d0u), gptr<void>(0u), 1u, 0u);

    uint32_t framework = load<uint32_t>(kFramework734);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFramework734, framework);
    }
    store<uint32_t>(object + 0x1cu, Common_ExchangeWord1C(gptr<void>(framework), 1u));
    Game_EnsureFileCachePair_C03241();
    (void)Common_RefFontTextureTail_C00285();

    store<uint32_t>(object + 0x14u, makeDelegateTask734(object, 10u, 0x3089d8u, sp + 0x10u));
    store<uint32_t>(object + 0x18u, makeDelegateTask734(object, 0xffu, 0x3089e0u, sp + 0x20u));
    for (uint32_t i = 0u; i < 2u; ++i) {
        const auto node = C00059(8u);
        Common_ListInit(node);
        store<uint32_t>(object + 0x0cu + 4u * i, node.addr);
    }

    uint32_t db = load<uint32_t>(kDb734);
    if (db == 0u) {
        db = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kDb734, db);
    }
    (void)C03224(gptr<void>(db), gptr<const char>(0x3089e8u), gptr<const char>(0x3089f0u));

    const auto ensureInterface = []() {
        uint32_t manager = load<uint32_t>(kInterface734);
        if (manager == 0u) {
            manager = C00059(0x4cu).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
            store<uint32_t>(kInterface734, manager);
        }
        return manager;
    };
    uint32_t manager = ensureInterface();
    C03698(gptr<void>(manager), load<uint32_t>(object + 0x10u), 0u);

    manager = load<uint32_t>(kEvent734);
    if (manager == 0u) {
        manager = C00059(0x138u).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(manager));
        store<uint32_t>(kEvent734, manager);
    }
    C03706(gptr<void>(manager), gptr<void>(load<uint32_t>(object + 0x10u)));

    manager = load<uint32_t>(kObject2d734);
    if (manager == 0u) {
        manager = C00059(0x88u).addr;
        Game_InitObject2D6308(gptr<void>(manager));
        store<uint32_t>(kObject2d734, manager);
    }
    (void)C03929(gptr<void>(manager), load<uint32_t>(object + 0x10u),
                 gptr<void>(load<uint32_t>(object + 0x0cu)));

    uint32_t history = load<uint32_t>(kHistory734);
    if (history == 0u) {
        history = C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(kHistory734, history);
    }

    uint32_t handleTable = load<uint32_t>(kRaTable734);
    if (handleTable == 0u) {
        handleTable = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handleTable));
        store<uint32_t>(kRaTable734, handleTable);
    }
    uint32_t handle = Game_GetTableWord4OrDefault(
        gptr<void>(ensureInterface()), 0u);
    uint32_t value = HandleTable_GetValue(gptr<void>(handleTable), handle);
    uint32_t scene = ensureScene734();
    uint32_t sceneIndex = load<uint32_t>(scene + 0x1cu);
    C03591(gptr<void>(value), load<uint32_t>(sceneIndex + 0xaeb8u));

    handleTable = load<uint32_t>(kRaTable734);
    if (handleTable == 0u) {
        handleTable = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handleTable));
        store<uint32_t>(kRaTable734, handleTable);
    }
    handle = Game_GetTableWord4OrDefault(
        gptr<void>(ensureInterface()), 0u);
    value = HandleTable_GetValue(gptr<void>(handleTable), handle);
    scene = ensureScene734();
    sceneIndex = load<uint32_t>(scene + 0x1cu);
    Game_SetInterfaceFlag100_C03628(
        gptr<void>(value), static_cast<int32_t>(load<uint32_t>(sceneIndex + 0xaeb4u)));

    // Load the two media entries in the first section. C00671 runs after
    // resolving the voice path, with the sound manager loaded from its slot.
    db = load<uint32_t>(kDb734);
    if (!db) {
        db = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kDb734, db);
    }
    const auto reader = gptr<CIdxRead>(Game_GetWord150(gptr<void>(db)));
    (void)CIdxRead_OpenSection(reader, gptr<const char>(kSection734));
    const auto voicePath = CIdxRead_GetStrPtrFromKey(
        reader, gptr<const char>(0x308a08u), gptr<const char>(0u));
    (void)Axl_SplitPathParts(voicePath, gptr<char>(0u), gptr<char>(sp + 0x30u),
                             gptr<char>(sp + 0xb0u), gptr<char>(0u), gptr<char>(0u), 0x80);
    (void)C00651(gptr<void>(load<uint32_t>(kSound734)), sp + 0xb0u, sp + 0x30u, 0u);
    const auto voiceName = CIdxRead_GetStrPtrFromKey(
        reader, gptr<const char>(0x308a10u), gptr<const char>(0u));
    (void)C00675(voiceName);
    (void)Common_GetEmbeddedWord8_C00671(gptr<void>(load<uint32_t>(kSound734)));
    CIdxRead_CloseSection(reader);

    // Queue the configured UI resource from the second section.
    (void)CIdxRead_OpenSection(reader, gptr<const char>(0x308a18u));
    const auto uiResource = CIdxRead_GetStrPtrFromKey(
        reader, gptr<const char>(0x308a28u), gptr<const char>(0u));
    (void)C00799(gptr<void>(load<uint32_t>(0x2e0eccu)), 1,
                 uiResource, 0u, 0u);
    CIdxRead_CloseSection(reader);

    // Read the four display parameters. The second value is retried when
    // below 101; values at or above that threshold become 100.
    db = load<uint32_t>(kDb734);
    if (!db) {
        db = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kDb734, db);
    }
    const auto configReader = gptr<CIdxRead>(Game_GetWord150(gptr<void>(db)));
    (void)CIdxRead_OpenSection(configReader, gptr<const char>(0x308a30u));
    const auto configSound = gptr<void>(load<uint32_t>(kSound734));
    const int32_t base = CIdxRead_GetIntFromKey(
        configReader, gptr<const char>(0x308a40u), 4);
    int32_t extent = CIdxRead_GetIntFromKey(
        configReader, gptr<const char>(0x308a48u), 12);
    if (extent < 101) {
        extent = CIdxRead_GetIntFromKey(
            configReader, gptr<const char>(0x308a48u), 12);
    } else {
        extent = 100;
    }
    const int32_t rate = CIdxRead_GetIntFromKey(
        configReader, gptr<const char>(0x308a50u), 0);
    const int32_t modeValue = CIdxRead_GetIntFromKey(
        configReader, gptr<const char>(0x308a58u), 0);
    Common_SetWordsB0ToBC(configSound, static_cast<uint32_t>(base),
           static_cast<uint32_t>(extent), static_cast<uint32_t>(rate),
           static_cast<uint32_t>(modeValue));
    CIdxRead_CloseSection(configReader);

    const auto view = C00059(0xd0u);
    Common_InitViewParams(view);
    Common_ReplaceSlotObject_C00464(
        gptr<void>(load<uint32_t>(load<uint32_t>(kSlotOwner734) + 0x0cu)), 2, view);
    const auto control = C00059(0xa4u);
    AdvMode_CAdvCtrl_CAdvCtrl(control, load<uint32_t>(object + 0x10u));

    store<uint8_t>(object + 0x20u, 0u);
    if (action >= 6u) {
        store<uint32_t>(object + 0x08u, 1u);
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp), 2u);
        return;
    }
    const uint32_t target = load<uint32_t>(kJumpTable734 + static_cast<uint32_t>(action) * 4u);
    switch (target) {
    case 0x14d808u:
        Game_ResetGalaxyScene_C04046(gptr<void>(load<uint32_t>(kPostEffect734)));
        break;
    case 0x14d820u:
        store<uint8_t>(object + 0x20u, 1u);
        break;
    case 0x14d830u: {
        const uint32_t effectScene = ensureScene734();
        const uint32_t packed = load<uint32_t>(
            load<uint32_t>(effectScene + 0x1cu) + 0xaea8u);
        (void)Game_SelectPostEffect_C04044(
            gptr<void>(load<uint32_t>(kPostEffect734)), 2,
            static_cast<int32_t>(packed) >> 16, packed & 0xffffu);
        break;
    }
    case 0x14d888u: {
        uint32_t effectScene = load<uint32_t>(kScene734);
        if (effectScene == 0u) {
            effectScene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(effectScene));
            store<uint32_t>(kScene734, effectScene);
        }
        store<uint32_t>(load<uint32_t>(effectScene + 0x1cu) + 0xaea4u, 0u);
        C04045(gptr<void>(load<uint32_t>(kPostEffect734)));
        (void)Game_CopyPostEffectGlobals(gptr<void>(sp + 0x130u), gptr<void>(sp + 0x134u));
        (void)Game_SelectPostEffect_C04044(
            gptr<void>(load<uint32_t>(kPostEffect734)), 0,
            load<int32_t>(sp + 0x130u), 0);
        break;
    }
    case 0x14d8f8u:
        C04045(gptr<void>(load<uint32_t>(kPostEffect734)));
        (void)Game_SelectPostEffect_C04044(
            gptr<void>(load<uint32_t>(kPostEffect734)), 0, 0x0d, 0);
        break;
    default:
        break;
    }
    store<uint32_t>(object + 0x08u, 1u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp), 2u);
}
#endif

GA2_END_DISC_NS
