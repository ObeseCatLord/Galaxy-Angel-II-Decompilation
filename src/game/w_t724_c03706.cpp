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
constexpr uint32_t kHeap[5]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t kPath[5]={0x2e5448u,0x302b20u,0x2e70e8u,0x3112a0u,0x303f50u};
constexpr uint32_t kName[5]={0x2e5458u,0x302b30u,0x2e70f8u,0x3112b0u,0x303f60u};
constexpr uint32_t kFile[5]={0x2e5468u,0x302b40u,0x2e7108u,0x3112c0u,0x303f70u};
constexpr uint32_t kTaskVt[5]={0x2d6168u,0x2f2980u,0x2d7cb0u,0x300bc0u,0x2f3a40u};
constexpr uint32_t kTaskVt24[5]={0x2d61a8u,0x2f29c0u,0x2d7cf0u,0x300c00u,0x2f3a80u};
constexpr uint32_t kTaskVt2c[5]={0x2d6190u,0x2f29a8u,0x2d7cd8u,0x300be8u,0x2f3a68u};
constexpr uint32_t kAssetSection[5]={0x2e5488u,0x302b60u,0x2e7128u,0x3112e0u,0x303f90u};
constexpr uint32_t kEventBytes[5]={0x2e5480u,0x302b58u,0x2e7120u,0x3112d8u,0x303f88u};
constexpr uint32_t kScriptTable[5]={0x1e8688u,0x200d68u,0x1ea130u,0x20b7a8u,0x201968u};
constexpr uint32_t kVmCallRa[5]={0xd0u,0xd0u,0xd0u,0xd4u,0xd0u};
constexpr uint32_t kOpen0Ra[5]={0x3c0u,0x3c0u,0x3c0u,0x410u,0x3c0u};
constexpr uint32_t kOpen1Ra[5]={0x3d8u,0x3d8u,0x3d8u,0x428u,0x3d8u};
inline void setRa(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);}
}

// orig zettai 0x1e67d0, mugen-1 0x1feeb0, mugen-2 0x1e8278, eigou-1 0x209778, eigou-2 0x1ffab0; cluster C03706
// Constructs the advanced event-mode owner, its task objects, and its indexed resource entries.
void C03706(gptr<void> self,gptr<void> manager)
{
    constexpr uint32_t entries[5]={0x1e67d0u,0x1feeb0u,0x1e8278u,0x209778u,0x1ffab0u};
    const uint32_t entry=entries[GA2_DISC];
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x60u);
#else
    ::ga2::GuestFrame frame(0x50u);
#endif
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3);
    w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kS5);
    w114::save(frame,0x40u,22u); w114::save(frame,0x48u,w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    store<float>(frame.addr()+0x50u,::ga2::g_env.ctx->f[20]);
#endif
    const uint64_t callerRa=w114::reg(w114::kRa);
    uint32_t scene=load<uint32_t>(kSceneSlot[GA2_DISC]);
    if(scene==0u){scene=C00059(0x20u).addr;setRa(entry+0x44u);Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(kSceneSlot[GA2_DISC],scene);}
    const uint32_t sceneChild=load<uint32_t>(scene+0x1cu);
    uint32_t owner=C00059(0x94u).addr;
    setRa(entry+kVmCallRa[GA2_DISC]);
    const uint32_t sceneWords=Game_AddressOf5C54(gptr<void>(sceneChild)).addr;
    (void)Asn_InitVm_C04500(gptr<void>(owner),0x200u,0x40u,0x100u,sceneChild+(GA2_DISC==0?0x5a54u:(GA2_DISC==1?0x7124u:(GA2_DISC==2?0x5a5cu:(GA2_DISC==3?0x749cu:0x7128u)))),static_cast<uint32_t>(Game_ReturnArg0_C01605(sceneWords)),static_cast<uint32_t>(Game_Add100_C01608(static_cast<int32_t>(sceneWords))),self.addr);
    store<uint32_t>(self.addr+0x8u,owner);
    (void)Common_SetPathWithTrailingSlash(gptr<void>(owner),gptr<const char>(kPath[GA2_DISC]));
    const uint32_t list=C00022(gptr<void>(kHeap[GA2_DISC]),0x334u,0x10u,gptr<const char>(kName[GA2_DISC]),gptr<const char>(kFile[GA2_DISC]),0x6cu).addr;
    store<uint32_t>(self.addr+0x10u,list);
    uint32_t event=C00059(0x54u).addr;
    (void)Common_ConstructTaskBase_C00086(gptr<void>(event),0x0fu,0u);
    store<uint32_t>(event+0x8u,kTaskVt[GA2_DISC]);
    store<uint32_t>(event+0x24u,kTaskVt24[GA2_DISC]);
    store<uint32_t>(event+0x2cu,kTaskVt2c[GA2_DISC]);
    store<uint32_t>(event+0x48u,self.addr);
    store<uint64_t>(event+0x4cu,load<uint64_t>(kEventBytes[GA2_DISC]));
    store<uint32_t>(self.addr+0xcu,load<uint32_t>(event+0x30u));
    const auto addPair=[&](uint32_t key){
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        (void)Common_InsertPairIfAbsent_C04510(gptr<void>(owner),key,kScriptTable[GA2_DISC],self.addr);
#else
        (void)Common_InsertPairIfAbsent_C07247(gptr<void>(owner),key,kScriptTable[GA2_DISC],self.addr);
#endif
    };
    for(uint32_t key=0;key<=2u;++key)addPair(key);
    constexpr uint32_t endKey[]={0x63u,0x6bu,0x63u,0x78u,0x6cu};
    for(uint32_t key=0x10u;key<endKey[GA2_DISC];++key)addPair(key);
#if GA2_DISC_IS(EIGOU_1)
    // 209968–209a1c: expanded event layout.
    ::ga2::g_env.ctx->f[20]=-1.0f;
    store<uint32_t>(self.addr+0x4u,0u); store<uint32_t>(self.addr+0xecu,0xffffffffu);
    store<uint32_t>(self.addr+0xb0u,0xffffffffu); store<uint32_t>(self.addr+0xc0u,0xffffffffu);
    store<uint32_t>(self.addr+0xb8u,0u); store<uint32_t>(self.addr+0xb4u,0u);
    store<uint32_t>(self.addr+0xc8u,0u); store<uint32_t>(self.addr+0xbcu,0u);
    for(uint32_t off : {0xccu,0xcdu,0xceu,0xcfu,0xd4u}) store<uint8_t>(self.addr+off,0u);
    for(uint32_t off : {0xd0u,0xd8u,0xdcu,0xe0u,0xe4u}) store<uint32_t>(self.addr+off,0u);
    store<uint32_t>(self.addr+0xe8u,0u);
    Game_ClearNineWordRecord(gptr<void>(self.addr+0x48u));
    Game_InitEventFlashRect_C03734(gptr<void>(self.addr+0x7cu),manager);
    Game_InitEventFadeRect_C03741(gptr<void>(self.addr+0x8cu),manager);
    store<uint32_t>(self.addr+0x30u,0xbf800000u);
    store<uint32_t>(self.addr+0x10cu,0u);
    Game_StoreLowWord64_C03782(gptr<void>(self.addr+0xa8u),1u);
    Game_ClearWordF0(gptr<void>(self)); // +0x114
    store<uint32_t>(self.addr+0x118u,0u);
    store<uint32_t>(self.addr+0x134u,0xbf800000u);
    store<uint32_t>(self.addr+0x120u,0u); store<uint32_t>(self.addr+0x124u,0u);
    store<uint32_t>(self.addr+0x128u,0xbf800000u);
    store<uint32_t>(self.addr+0x12cu,0u); store<uint32_t>(self.addr+0x130u,0u);
#else
    store<uint32_t>(self.addr+0x4u,0u); store<uint32_t>(self.addr+0xc8u,0xffffffffu);
    store<uint32_t>(self.addr+0xb0u,0xffffffffu); store<uint32_t>(self.addr+0xc0u,0xffffffffu);
    store<uint32_t>(self.addr+0xb8u,0u); store<uint32_t>(self.addr+0xb4u,0u); store<uint32_t>(self.addr+0xbcu,0u);
    Game_ClearNineWordRecord(gptr<void>(self.addr+0x44u));
    Game_InitEventFlashRect_C03734(gptr<void>(self.addr+0x78u),manager);
    Game_InitEventFadeRect_C03741(gptr<void>(self.addr+0x88u),manager);
    store<uint32_t>(self.addr+0xe8u,0u); store<uint32_t>(self.addr+0x30u,0xbf800000u);
    Game_StoreLowWord64_C03782(gptr<void>(self.addr+0xa8u),1u); Game_ClearWordF0(gptr<void>(self));
    store<uint32_t>(self.addr+0xf4u,0u);
#endif
    uint32_t obj;
    const auto saveTask=[&](uint32_t offset,uint32_t task){
        store<uint32_t>(self.addr+offset,load<uint32_t>(task+0x30u));
    };
    constexpr uint32_t secondSize[]={0x98u,0xb0u,0x98u,0xe0u,0xb0u};
    constexpr uint32_t lastSize[]={0xd8u,0xe8u,0xd8u,0xe8u,0xe8u};
    obj=C00059(0xd4u).addr; C03369(gptr<void>(obj),manager.addr); saveTask(0x14u,obj);
    obj=C00059(secondSize[GA2_DISC]).addr; C03415(gptr<void>(obj),manager.addr); saveTask(0x18u,obj);
    obj=C00059(0x1acu).addr; C03482(gptr<void>(obj),manager); saveTask(0x1cu,obj);
    obj=C00059(0xecu).addr; C04134(gptr<void>(obj),manager.addr); saveTask(0x20u,obj);
    obj=C00059(0x22cu).addr; (void)Game_ConstructTask_C03540(gptr<void>(obj)); saveTask(0x24u,obj);
    obj=C00059(0x2d0u).addr; (void)Game_ConstructTask_C03560(gptr<void>(obj),manager.addr); saveTask(0x28u,obj);
    obj=C00059(lastSize[GA2_DISC]).addr; (void)Game_ConstructTask_C04212(gptr<void>(obj),manager.addr); saveTask(0x2cu,obj);
    store<uint32_t>(self.addr+0x34u,manager.addr);
    uint32_t db=load<uint32_t>(kDbSlot[GA2_DISC]);
    if(db==0u){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kDbSlot[GA2_DISC],db);}
    const uint32_t reader=Game_GetWord150(gptr<void>(db));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(kAssetSection[GA2_DISC]));
    const auto p0=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),0,gptr<const char>(0u));
    const auto p1=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),1,gptr<const char>(0u));
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    setRa(entry+kOpen0Ra[GA2_DISC]);
    store<uint32_t>(self.addr+0x38u,C00546(manager,p0,0u,10000u).addr);
    setRa(entry+kOpen1Ra[GA2_DISC]);
    store<uint32_t>(self.addr+0x3cu,C00546(manager,p1,0u,10000u).addr);
    (void)Common_SetFloatPairIfState0Or2(manager.addr,gptr<void>(load<uint32_t>(self.addr+0x38u)),0x220,0x20);
    (void)Common_SetFloatPairIfState0Or2(manager.addr,gptr<void>(load<uint32_t>(self.addr+0x3cu)),0x240,0x20);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::g_env.ctx->f[20]=load<float>(frame.addr()+0x50u);
#endif
    setRa(callerRa);
}
GA2_END_DISC_NS
