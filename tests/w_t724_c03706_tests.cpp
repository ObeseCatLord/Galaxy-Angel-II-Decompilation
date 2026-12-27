#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t197_support.h"
#include "w_strtod_env.h"
#include "ga2gen.h"
#include "w_t44_idx_env.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t39.h"
#include <cstring>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kSelf=0x00960000u,kManager=0x00970000u,kScene=0x00980000u,kSceneChild=0x00990000u,kDb=0x009a0000u,kPool=0x00a00000u,kSlots=0x00a04000u,kTags=0x00a04100u,kFree=0x00a04200u;
constexpr uint32_t kEntry[5]={0x1e67d0u,0x1feeb0u,0x1e8278u,0x209778u,0x1ffab0u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e5488u,0x302b60u,0x2e7128u,0x3112e0u,0x303f90u};
constexpr uint32_t kPairCount[5]={86u,94u,86u,107u,95u};
constexpr uint32_t kDisplayEntries=0x00ac0000u, kDisplayAllocator=0x00ad0000u;
constexpr uint32_t kNodeSize=0x80u, kNodeCount=0x80u;
constexpr uint32_t kFlashBlock=0x00c10000u, kFadeBlock=0x00c12000u;
constexpr uint32_t kTexture=0x009b0000u;
static_assert(kData_Obj_DisplayListPool_t197==kData_FixedPool_2b6690);

bool isDisplayNode(uint32_t node){
    return node>=kDisplayEntries && node<kDisplayEntries+kNodeCount*kNodeSize &&
           (node-kDisplayEntries)%kNodeSize==0u;
}

void seed(Env &e){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); t44idx::setupLibc(); t181test::seedDefaultHeap();
    // C03706's VM constructor stores this .data vtable address in its prime
    // table. The disc's .data image is not part of readOnlyData(), so seed the
    // two callbacks that C04470 actually dispatches: compare at +0 and hash at
    // +4. The listing's prime lookup selects entry 2 for request 0x10; 257
    // buckets keep this fixture's inserted keys below the rehash threshold.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t tableVtable=kData_Obj_C07237_vtable, primes=kData_Obj_C07237_primes;
#else
    constexpr uint32_t tableVtable=kData_Obj_C04466_vtable, primes=kData_Obj_C04466_primes;
#endif
    put32(tableVtable,kAddr_Unknown_NonzeroXor_C04474);
    put32(tableVtable+4u,kAddr_Common_C04475);
    put64(primes+0u,11u);
    put64(primes+8u,19u);
    put64(primes+16u,257u);
    std::memset(mem(kSelf),0xa5,0x140u);std::memset(mem(kManager),0,0x100u);
    std::memset(mem(kScene),0,0x20u);std::memset(mem(kSceneChild),0,0x8000u);
    std::memset(mem(kPool),0,0x4000u);std::memset(mem(kSlots),0,0x100u);std::memset(mem(kTags),0,0x100u);std::memset(mem(kFree),0,0x100u);
    put32(kPool+4u,kSlots);put32(kPool+8u,kSlots+0x10u);put32(kPool+0x14u,kTags);put32(kPool+0x18u,kTags+0x10u);
    put32(kPool+0x20u,kFree);put32(kPool+0x24u,kFree);put32(kPool+0x28u,kFree+0x10u);put32(kPool+0x2cu,kFree+0x20u);
    for(uint32_t i=0;i<4u;++i)put32(kFree+4u*i,i);
    put32(kData_Ptr_HandleTables_t105,kPool);put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    // Renderer callbacks are reached even when the chunk query returns zero.
    t197test::openPacket();
    constexpr uint32_t renderer=0x00c40000u, chunk=0x00c50000u;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t modes=0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t modes=0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t modes=0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t modes=0x304e58u;
#else
    constexpr uint32_t modes=0x2f7cd8u;
#endif
    put32(kData_Obj_Chunks_C04762+4u,chunk);
    put32(kData_Obj_Chunks_C04762+8u,100u);
    put32(chunk+8u,chunk+0x1000u);
    put32(kData_Obj_AxlFlush_t182+0xcu,0x7fffffffu);
    put32(kData_AxlBss-0x370u,renderer);
    for(uint32_t o=0;o<0x100u;o+=4u)put32(renderer+o,stubAddress(3));
    put32(renderer+0x20u,t197test::kRoom);
    // +0x34 is the flags callback, not the room callback.
    put32(renderer+0x34u,stubAddress(3));
    put32(renderer+0x3cu,stubAddress(2));
    put32(renderer+0x40u,stubAddress(3));
    put32(renderer+0x74u,stubAddress(3));
    put32(kData_Word_7fd7f8_t118,3u);
    for(uint32_t i=0;i<8u;++i){
        put32(kData_Obj_PointTables_t190+0x30u+4u*i,1u);
        put32(kData_Obj_PointTables_t190+0x10u+4u*i,4u);
        put32(modes+4u*i,i==2u?0x12u:2u+i);
    }
    stubs().reset();
    put32(kDisplayAllocator,0x1234abcdu);
    put32(kDisplayAllocator+4u,stubAddress(0));
    put32(kData_Word_DisplayListTag_t197,0x44332211u);
    *mem(kData_Word_DisplayListTag_t197+4u)=0x85u;
    stubs().results[0]={kDisplayEntries,kFlashBlock,kFadeBlock};
    stubs().results[2]={0x21u,0x13u,0x7u,0x5u};

    // Framework allocator and scene owner for the child tasks.
    constexpr uint32_t resourceCount[]={0x2cd9c4u,0x2e9ff4u,0x2cf4e4u,0x2f80e4u,0x2eb0a4u};
    constexpr uint32_t framework[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t sceneOwner[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
    constexpr uint32_t fw=0x00ae0000u, fwBlocks=0x00af0000u;
    constexpr uint32_t sceneSlots=0x00c70000u;
    put32(resourceCount[GA2_DISC],1u);
    put32(framework[GA2_DISC],fw);
    put32(fw+0x2cu,fw+0x100u);
    put32(fw+0x30u,stubAddress(1));
    stubs().results[1]={fwBlocks,fwBlocks+0x1000u};
    put32(sceneOwner[GA2_DISC],kScene+0x100u);
    put32(kScene+0x10cu,sceneSlots);
    put32(sceneSlots+4u,0u);

    strtodenv::seedDivisionTables();
    Common_ListInit(gptr<void>(kManager));
    put32(kSceneSlot[GA2_DISC],kScene);put32(kScene+0x1cu,kSceneChild);
    put32(kDbSlot[GA2_DISC],kDb);put32(kDb+0x150u,t44idx::kReader);
    constexpr uint32_t kSuffix[5][5]={
     {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
     {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
     {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
     {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
     {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
    for(auto addr:kSuffix[GA2_DISC])t44idx::putText(addr,".other");
    // C00546 dispatches the third suffix to C00541 and C00533.
    t44idx::putText(kSuffix[GA2_DISC][2],".bin");
    std::memset(mem(kTexture),0,0x100u);
    t44idx::putText(kTexture+0x34u,"scene");
    put32(kTexture+0x18u,1u);
    put16(kTexture+0x54u,640u);put16(kTexture+0x56u,480u);
    put32(kData_NodeList_7fb700,kTexture+0x1cu);
    put32(kData_NodeList_7fb700+4u,kTexture+0x1cu);
    put32(kTexture+0x1cu,kData_NodeList_7fb700);
    put32(kTexture+0x20u,kData_NodeList_7fb700);
    // The preinitialized resource DB points to the real CIdxRead fixture.
    // Only the event section contains the two texture paths.
    constexpr uint32_t sceneSection[]={0x2e4db0u,0x302480u,0x2e6a50u,0x310bf8u,0x3038b0u};
    constexpr uint32_t indexKey[]={0x2e4db8u,0x302488u,0x2e6a58u,0x310c00u,0x3038b8u};
    t44idx::putText(sceneSection[GA2_DISC],"SCENE");
    t44idx::putText(indexKey[GA2_DISC],"INDEX");
    t44idx::putText(kSection[GA2_DISC],"FILES_LOOKAHEAD_DEBUG");
    t44idx::buildTable({
        {"FILES_LOOKAHEAD_DEBUG",{{"#0","scene.bin"},{"#1","scene.bin"}}},
        {"SCENE",{{"#0","scene.idx"},{"#1","scene.idx"}}},
        {"INDEX",{{"INDEX",".other"}}}
    });

    // C00575 installs the allocator and creates the shared 0x80-byte CG pool.
    // The first allocation supplies its backing store, then C00532 requests
    // separate point buffers for the two rectangles.
    Common_CreateCgNodePool_C00575(gptr<void>(kDisplayAllocator),kNodeCount);
    const uint32_t pool=kData_Obj_DisplayListPool_t197;
    GA2T_CHECK(get32(pool)==kDisplayEntries && get32(pool+4u)==kNodeSize);
    GA2T_CHECK(get32(pool+0xcu)==kNodeCount && get32(pool+0x10u)==kDisplayEntries+(kNodeCount-1u)*kNodeSize);
    GA2T_CHECK(get32(pool+0x14u)==kDisplayAllocator && get32(kData_Ptr_DisplayListAlloc_t197)==kDisplayAllocator);
    e.prepare();
}
void run(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);
    const uint32_t oldSp=get(e.ctx,29u);const uint64_t oldRa=get(e.ctx,31u);
    auto &rt=e.scope.runtime;
    GA2T_CHECK(rt.registerFunction(t197test::kRoom,&t197test::roomHandler));
    const bool compareMissing=!rt.hasFunction(kAddr_Unknown_NonzeroXor_C04474);
    const bool hashMissing=!rt.hasFunction(kAddr_Common_C04475);
    if(compareMissing) GA2T_CHECK(rt.registerFunction(kAddr_Unknown_NonzeroXor_C04474,&::ga2::abi::callin<&Unknown_NonzeroXor_C04474,0u>));
    if(hashMissing) GA2T_CHECK(rt.registerFunction(kAddr_Common_C04475,&::ga2::abi::callin<&Common_C04475,0u>));
    e.ctx.f[20] = 37.25f;
    invoke<&C03706>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kManager));
    GA2T_CHECK(e.ctx.f[20] == 37.25f);
    if(compareMissing)rt.registerFunction(kAddr_Unknown_NonzeroXor_C04474,PS2Runtime::RecompiledFunction{});
    if(hashMissing)rt.registerFunction(kAddr_Common_C04475,PS2Runtime::RecompiledFunction{});
    // Env::preserved() expects the default F20 pattern. This case uses 37.25f.
    GA2T_CHECK(get(e.ctx,29u)==oldSp && get(e.ctx,31u)==oldRa);
    for(unsigned reg:{16u,17u,18u,19u,20u,21u,22u,23u,28u,30u})
        GA2T_CHECK(get(e.ctx,reg)==pattern(reg));
    for(unsigned reg:{21u,22u})
        GA2T_CHECK(floatBitsOf(e.ctx.f[reg])==0x3f000000u+reg);
    GA2T_CHECK(get32(kSelf+0x4u)==0u&&get32(kSelf+0x30u)==0xbf800000u);
    GA2T_CHECK(get32(kSelf+0xb0u)==0xffffffffu&&get32(kSelf+0xc0u)==0xffffffffu);
    GA2T_CHECK(get32(kSelf+0xb4u)==0u&&get32(kSelf+0xb8u)==0u&&get32(kSelf+0xbcu)==0u);
    GA2T_CHECK(get32(kSelf+0xe8u)==0u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(kSelf+0xecu)==0xffffffffu&&get32(kSelf+0xc8u)==0u);
    for(uint32_t off=0xccu;off<0xd0u;++off) GA2T_CHECK(*mem(kSelf+off)==0u);
    GA2T_CHECK(*mem(kSelf+0xd4u)==0u);
    for(uint32_t off:{0xd0u,0xd8u,0xdcu,0xe0u,0xe4u,0x10cu,0x114u,0x118u,0x120u,0x124u,0x12cu,0x130u})
        GA2T_CHECK(get32(kSelf+off)==0u);
    GA2T_CHECK(get32(kSelf+0x128u)==0xbf800000u&&get32(kSelf+0x134u)==0xbf800000u);
#else
    GA2T_CHECK(get32(kSelf+0xc8u)==0xffffffffu);
    GA2T_CHECK(get32(kSelf+0xf0u)==0u&&get32(kSelf+0xf4u)==0u);
#endif
    GA2T_CHECK(get32(kSelf+0x34u)==kManager&&get32(kSelf+0x8u)!=0u&&get32(kSelf+0x10u)!=0u);
    const uint32_t vm=get32(kSelf+0x8u);
    const uint32_t hashTable=get32(vm+0x68u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t tableVtable=kData_Obj_C07237_vtable;
#else
    constexpr uint32_t tableVtable=kData_Obj_C04466_vtable;
#endif
    GA2T_CHECK(hashTable!=0u&&get32(hashTable)==tableVtable);
    GA2T_CHECK(get32(hashTable+4u)==257u&&get32(hashTable+8u)==kPairCount[GA2_DISC]);
    GA2T_CHECK(get32(tableVtable)==kAddr_Unknown_NonzeroXor_C04474);
    GA2T_CHECK(get32(tableVtable+4u)==kAddr_Common_C04475);
    GA2T_CHECK(get32(kData_Ptr_DisplayListAlloc_t197)==kDisplayAllocator);
    // C03734 and C03741 store the manager at +0 and the entry at +4.
    constexpr uint32_t flashRecord=kSelf+(GA2_DISC_IS(EIGOU_1)?0x7cu:0x78u);
    constexpr uint32_t fadeRecord=flashRecord+0x10u;
    GA2T_CHECK(get32(flashRecord)==kManager && get32(fadeRecord)==kManager);
    const uint32_t flash=get32(flashRecord+4u), fade=get32(fadeRecord+4u);
    GA2T_CHECK(isDisplayNode(flash) && isDisplayNode(fade) && flash!=fade);
    if(isDisplayNode(flash) && isDisplayNode(fade)){
        GA2T_CHECK(get32(flash+0xcu)==0x708u && get32(fade+0xcu)==0x76cu);
        GA2T_CHECK(get32(flash+0x28u)==kFlashBlock && get32(fade+0x28u)==kFadeBlock);
        for(uint32_t node:{flash,fade}){
            GA2T_CHECK(get32(node+8u)==2u && (get32(node+0x10u)&0x20000000u)==0u);
        }
    }
    GA2T_CHECK(stubs().served[0]==3u);

    const uint32_t resource0=get32(kSelf+0x38u), resource1=get32(kSelf+0x3cu);
    GA2T_CHECK(isDisplayNode(resource0) && isDisplayNode(resource1) && resource0!=resource1);
    if(isDisplayNode(resource0) && isDisplayNode(resource1)){
        for(uint32_t node:{resource0,resource1}){
            GA2T_CHECK(get32(node+8u)==0u && get32(node+0xcu)==10000u);
            GA2T_CHECK(get32(node+0x28u)==kTexture);
            GA2T_CHECK(get32(node+0x40u)==floatBitsOf(32.0f));
        }
        GA2T_CHECK(get32(resource0+0x3cu)==floatBitsOf(544.0f));
        GA2T_CHECK(get32(resource1+0x3cu)==floatBitsOf(576.0f));
    }
    GA2T_CHECK(get32(kTexture+0x18u)==3u);
    GA2T_CHECK(get32(t44idx::kReader+4u)==1u);

    // Four task nodes precede the rectangles. Equal resource keys retain ID order.
    const uint32_t keys[]={0x320u,0x41au,0x5dcu,0x6a4u,0x708u,0x76cu,10000u,10000u};
    const uint32_t entries[]={flash,fade,resource0,resource1};
    uint32_t previous=kManager;
    for(unsigned i=0;i<8u;++i){
        const uint32_t node=get32(previous);
        GA2T_CHECK(isDisplayNode(node));
        if(!isDisplayNode(node)) break;
        GA2T_CHECK(get32(node+4u)==previous && get32(node+0xcu)==keys[i]);
        if(i>=4u) GA2T_CHECK(node==entries[i-4u]);
        previous=node;
    }
    GA2T_CHECK(get32(previous)==kManager && get32(kManager+4u)==previous);
    GA2T_CHECK(get32(kData_Obj_DisplayListPool_t197+0xcu)==kNodeCount-8u);
    GA2T_CHECK(get32(kSceneSlot[GA2_DISC])==kScene&&get32(kDbSlot[GA2_DISC])==kDb);
}
}}
namespace tests {int runW724C03706(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW724C03706);}
GA2_END_DISC_NS
