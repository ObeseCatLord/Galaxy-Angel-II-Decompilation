#pragma once
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t75.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_strtod_env.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t734_scoped_callbacks.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t157_support.h"
#include <string>
#include <vector>
#include <cstring>
#include <initializer_list>

#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t197_support.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t104.h"
#include <algorithm>
#include <utility>
GA2_BEGIN_DISC_NS
namespace tests { namespace t734fixture {
using namespace t115test;
using ::ga2::load;
constexpr uint32_t kFramework[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kGlobalValueTask[5]={0x7eb958u,0x509478u,0x7ed5e8u,0x517d08u,0x50a8f8u};
constexpr uint32_t kInterfaceSlot[5]={0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t kSceneHandleOffset = GA2_DISC_IS(EIGOU_1) ? 0x30u : 0x2cu;
constexpr uint32_t kInitialFrameworkWord = (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 4u : 6u;
constexpr uint32_t kDb = 0x00982000u;
constexpr uint32_t kHeapBase = 0x01000000u, kHeapSize = 0x00f00000u;
constexpr uint32_t kCacheSizes[] = {0x00400000u, 0x00200000u};
static_assert(kHeapBase + kHeapSize + 0x20u < kStack && kStack < ::ga2test::kArenaBytes);
static_assert(kCacheSizes[0] + kCacheSizes[1] < kHeapSize);
constexpr uint32_t kSceneCompanion = 0x009b2000u;
constexpr uint32_t kEventSlot[5]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t kObjectSlot[5]={0x2d4810u,0x2f0e64u,0x2d6310u,0x2feff4u,0x2f1f24u};
constexpr uint32_t kOutputOwner = 0x00af2000u, kViewSlots = 0x00af4000u;
constexpr uint32_t kAxoManager = 0x00d03000u, kFloorAxos = 0x00d05000u;
constexpr uint32_t kDisplayEntries = 0x00b80000u, kDisplayAllocator = 0x00ad0000u;
constexpr uint32_t kNodeSize = 0x80u, kNodeCount = 0x80u;
constexpr uint32_t kFlashBlock = 0x00c10000u, kFadeBlock = 0x00c12000u;
constexpr uint32_t kPanelBlocks = 0x00af0000u, kEventPanels = 0x00af1000u;
constexpr uint32_t kPairCount[5] = {86u, 94u, 86u, 107u, 95u};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kTableVtable = kData_Obj_C07237_vtable, kPrimes = kData_Obj_C07237_primes;
#else
constexpr uint32_t kTableVtable = kData_Obj_C04466_vtable, kPrimes = kData_Obj_C04466_primes;
#endif
static_assert(kTableVtable != 0u && kPrimes != 0u);
static_assert(kData_Obj_DisplayListPool_t197 == kData_FixedPool_2b6690);
static_assert(kData_Ptr_DisplayListAlloc_t197 == kData_Word_CgAllocator_t173);
static_assert(kData_CgOutputGlobalPtr_t30 == kData_Ptr_ModelSystem_t197);
static_assert(kDisplayEntries + kNodeCount * kNodeSize <= t197test::kPacket);
static_assert(kPanelBlocks + 12u * 0x74u <= kEventPanels && kEventPanels + 0x1000u <= kOutputOwner);
constexpr uint32_t kFrameworkObject=0x009b0000u,kFrameworkElements=0x009b1000u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4650u,0x301d20u,0x2e62f0u,0x310390u,0x303150u};
constexpr uint32_t kKey[5]={0x2e4668u,0x301d38u,0x2e6308u,0x3103a8u,0x303168u};
constexpr uint32_t kListSection[5]={0x2e4670u,0x301d40u,0x2e6310u,0x3103b0u,0x303170u};
constexpr uint32_t kTextureNode=0x009a0000u;
constexpr uint32_t kTextureCount[5]={26u,26u,26u,30u,26u};
constexpr uint32_t kSceneKeySlots[5]={0x002bcf94u,0x002d94acu,0x002beab0u,0x002e754cu,0x002da550u};
constexpr uint32_t kSceneFiles[5]={0x002dec60u,0x002fb978u,0x002e0908u,0x00309d28u,0x002fcd90u};
constexpr uint32_t kSceneSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kSceneTextureNode=0x009a0100u;
inline void putText(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
constexpr uint32_t kEventTextureNode = 0x009a0200u;
constexpr uint32_t kDisplayTextureNode = 0x009a0300u;
constexpr uint32_t kFloorTextureNode = 0x00d07000u;
inline void seedAdvTextureFixture(std::vector<t44idx::Section> &sections)
{
    // C00191 and C00522 share the texture registry. The scene.bin
    // basename has its own entry alongside the tile and floor textures.
    const uint32_t head = kData_NodeList_7fb700;
    constexpr uint32_t nodes[] = {
        kTextureNode, kSceneTextureNode, kEventTextureNode, kDisplayTextureNode, kFloorTextureNode
    };
    constexpr const char *names[] = {"particle", "tile", "eventtex", "scene", "texture"};
    constexpr uint16_t widths[] = {32u, 32u, 32u, 640u, 16u};
    constexpr uint16_t heights[] = {16u, 16u, 16u, 480u, 8u};
    constexpr unsigned countNodes = sizeof(nodes) / sizeof(nodes[0]);
    for (unsigned i = 0; i < countNodes; ++i) {
        const uint32_t node = nodes[i];
        std::memset(mem(node), 0, 0x60u);
        putText(node + 0x34u, names[i]);
        put16(node + 0x54u, widths[i]);
        put16(node + 0x56u, heights[i]);
        put32(node + 0x1cu, i + 1u == countNodes ? head : nodes[i + 1u] + 0x1cu);
        put32(node + 0x20u, i == 0u ? head : nodes[i - 1u] + 0x1cu);
    }
    put32(head, kTextureNode + 0x1cu);
    put32(head + 4u, kFloorTextureNode + 0x1cu);
    put32(kSceneTextureNode + 0x18u, 4u);
    put32(kDisplayTextureNode + 0x18u, 1u);
    put32(kFloorTextureNode + 0x18u, 1u);
    t44idx::setupLibc();strtodenv::seedDivisionTables();
    // C01508, reached through C01513, opens this named index and resolves its BASE/PARTS/PATHS keys.
    // The named menu and scene files are separate from the DB's texture sections.
    t157test::seedStdio();
    const char *labels[]={"BASE","BASEDIR","PARTS","PATHS"};
    for(unsigned i=0;i<4u;++i){put32(kSceneKeySlots[GA2_DISC]+4u*i,0x00ab0000u+16u*i);putText(0x00ab0000u+16u*i,labels[i]);}
    constexpr uint32_t partsPath[5]={0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
    constexpr uint32_t partsKeys[5]={0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
    const uint32_t pk=partsKeys[GA2_DISC];
    put32(pk,0xab0040u);put32(pk+4u,0xab0050u);put32(pk+8u,0xab0060u);
    putText(0xab0040u,"BASE");putText(0xab0050u,"BASEDIR");putText(0xab0060u,"PARTS");
    for(uint32_t addr:kSceneSuffix[GA2_DISC])putText(addr,".other");
    putText(kSceneSuffix[GA2_DISC][2], ".bin");
    putText(kSceneFiles[GA2_DISC],"index");
    putText(partsPath[GA2_DISC],"scene.idx");putText(partsPath[GA2_DISC]+0x18u,"MSG%d");
    // setup() builds one sorted archive for the menu, scene and event readers.
    put32(kData_Hook_PathLoad_t216,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);

    // Some section/key strings live in writable disc data. Seed them
    // explicitly before constructing the reader; empty names alias sections.
    putText(kSection[GA2_DISC],"PTEX");
    putText(kKey[GA2_DISC],"BASE");
    putText(kListSection[GA2_DISC],"PLIST");
    std::vector<t44idx::Entry> rows{{"BASE",""}};
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i) rows.push_back({"#"+std::to_string(i),"particle"});
    std::vector<t44idx::Entry> list{{"BASE",""}};
    for(uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?6u:4u);++i)list.push_back({"#"+std::to_string(i),"missing.bad"});
    sections.push_back({"PTEX",rows});
    sections.push_back({"PLIST",list});
    constexpr uint32_t sec[][5]={
      {0x2e4af8u,0x3021c8u,0x2e6798u,0x310940u,0x3035f8u},
      {0x2e4ac0u,0x302190u,0x2e6760u,0x310908u,0x3035c0u},
      {0x2e5098u,0x302760u,0x2e6d38u,0x310ed8u,0x303b90u},
      {0x2e5120u,0x3027f0u,0x2e6dc0u,0x310f70u,0x303c20u},
      {0x2e5140u,0x302810u,0x2e6de0u,0x310f90u,0x303c40u},
      {0x2e51a0u,0x302870u,0x2e6e40u,0x310ff0u,0x303ca0u}};
    // C03590 and C03706 need distinct section names.
    const char *sectionNames[]={"ADV0","GUIDE","FACE","EPART","ETEX","BURST"};
    constexpr uint32_t counts[] = {2u, 3u, 1u, 3u, 1u, 17u};
    for(unsigned n=0;n<6u;++n){
      const uint32_t a=sec[n][GA2_DISC];
      putText(a,sectionNames[n]);
      if(n!=4u) putText(a+((n==0u||n==3u)?0x18u:0x10u),"BASE");
      std::vector<t44idx::Entry> e{{"BASE",""}};
      for(uint32_t i=0;i<counts[n];++i)
        e.push_back({"#"+std::to_string(i),(n==4u||(n==5u&&i>=3u))?"eventtex":"missing.bad"});
      sections.push_back({sectionNames[n],e});
    }
    constexpr uint32_t direct[][5]={
      {0x2e5228u,0x3028f8u,0x2e6ec8u,0x311078u,0x303d28u},
      {0x2e6498u,0x303c28u,0x2e8138u,0x312488u,0x3050b8u},
      {0x2e64b8u,0x303c48u,0x2e8158u,0x3124a8u,0x3050d8u}};
    const char *dn[]={"MODEL","THUMB","TMODEL"};
    putText(direct[1][GA2_DISC]+0x18u,"BASE");
    for(unsigned n=0;n<3u;++n){
      putText(direct[n][GA2_DISC],dn[n]);
      std::vector<t44idx::Entry> e{{"BASE",""}};
      for(uint32_t i=0;i<(n==1u?10u:2u);++i)
        e.push_back({"#"+std::to_string(i),n==1u?"eventtex":"missing.bad"});
      sections.push_back({dn[n],e});
    }
    // Initialize the DB ring and records once, before installing the two
    // name vectors. C03224 will open the named archive on this same DB.
    constexpr uint32_t arr0=0xac0000u, arr1=0xac2000u;
    std::memset(mem(kDb),0,0x200u);
    Game_InitAdvModeResourceDB_C03221(::ga2::gptr<void>(kDb));
    std::memset(mem(arr0),0,0x1400u);
    std::memset(mem(arr1),0,0x1400u);
    const uint32_t count=(GA2_DISC==0u||GA2_DISC==2u)?100u:128u;
    put32(kDb+0x78u,arr0);put32(kDb+0x7cu,arr0+count*0x28u);
    put32(kDb+0x80u,arr0+count*0x28u);
    put32(kDb+0xb0u,arr1);put32(kDb+0xb4u,arr1+count*0x28u);
    put32(kDb+0xb8u,arr1+count*0x28u);
}

inline void installLiveFrameworkAndCaches()
{
    constexpr uint32_t vt[] = {
        0x2d3d68u, 0x2f0368u, 0x2d5868u, 0x2fe468u, 0x2f1428u
    };
    // C00296 initializes four 0x50-byte records on every disc. The
    // exchange word at +0x1c has a separate disc-specific initial value.
    std::memset(mem(kFrameworkObject), 0, 0x100u);
    std::memset(mem(kFrameworkElements), 0, 4u * 0x50u);
    put32(kFrameworkObject, vt[GA2_DISC]);
    put32(kFrameworkObject + 0x1cu, kInitialFrameworkWord);
    put32(kFrameworkObject + 0x24u, kFrameworkElements);
    // C03415 and C04126 create two private pools through framework+0x2c.
    put32(kFrameworkObject + 0x2cu, kFrameworkObject + 0x100u);
    put32(kFrameworkObject + 0x30u, stubAddress(1));
    for (uint32_t i = 0; i < 4u; ++i)
        Common_ClearWords16AndFlag(::ga2::gptr<void>(kFrameworkElements + 8u + i * 0x50u));
    put32(kFramework[GA2_DISC], kFrameworkObject);

    // These two size words are identical in all five disc data segments.
    // Seed them explicitly because clearArena also clears writable data.
    put32(kData_SizeTable_C03243, kCacheSizes[0]);
    put32(kData_SizeTable_C03243 + 4u, kCacheSizes[1]);
    if (load<uint32_t>(kData_Word_2cd9a8_t90) == 0u)
        Game_EnsureFileCachePair_C03241();
}

inline void installDisplay(t734test::ScopedCallbacks &callbacks)
{
    // C03369 sees a resident background table, as in the C03706 case.
    constexpr uint32_t background = 0x00ad0100u;
    std::memset(mem(background), 0, 0xa0u);
    put32(kData_Table03359, background);
    put32(kData_Count03359, 1u);

    put32(kTableVtable, kAddr_Unknown_NonzeroXor_C04474);
    put32(kTableVtable + 4u, kAddr_Common_C04475);
    put64(kPrimes, 11u);
    put64(kPrimes + 8u, 19u);
    put64(kPrimes + 16u, 257u);
    GA2T_CHECK(callbacks.install(kAddr_Unknown_NonzeroXor_C04474,
        &::ga2::abi::callin<&Unknown_NonzeroXor_C04474, 0u>));
    GA2T_CHECK(callbacks.install(kAddr_Common_C04475,
        &::ga2::abi::callin<&Common_C04475, 0u>));
    GA2T_CHECK(callbacks.install(t197test::kRoom, &t197test::roomHandler));

    t197test::openPacket();
    constexpr uint32_t renderer = 0x00c40000u, chunk = 0x00c50000u;
    put32(kData_Obj_Chunks_C04762 + 4u, chunk);
    put32(kData_Obj_Chunks_C04762 + 8u, 100u);
    put32(chunk + 8u, chunk + 0x1000u);
    put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
    put32(kData_AxlBss - 0x370u, renderer);
    for (uint32_t off = 0; off < 0x100u; off += 4u)
        put32(renderer + off, stubAddress(3));
    // Only the room callback writes through its second argument.
    put32(renderer + 0x20u, t197test::kRoom);
    put32(renderer + 0x34u, stubAddress(3));
    put32(renderer + 0x3cu, stubAddress(2));
    put32(renderer + 0x40u, stubAddress(3));
    put32(renderer + 0x74u, stubAddress(3));
    put32(kData_Word_7fd7f8_t118, 3u);
    constexpr uint32_t modes[] = {0x2da3c8u, 0x2f6bd8u, 0x2dbf48u, 0x304e58u, 0x2f7cd8u};
    for (uint32_t i = 0; i < 8u; ++i) {
        put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
        put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
        put32(modes[GA2_DISC] + 4u * i, i == 2u ? 0x12u : 2u + i);
    }

    stubs().reset();
    put32(kDisplayAllocator, 0x1234abcdu);
    put32(kDisplayAllocator + 4u, stubAddress(0));
    put32(kData_Word_DisplayListTag_t197, 0x44332211u);
    *mem(kData_Word_DisplayListTag_t197 + 4u) = 0x85u;
    stubs().results[0] = {kDisplayEntries, kFlashBlock, kFadeBlock};
    stubs().results[1] = {kPanelBlocks, kEventPanels};
    stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};

    // C03698 already uses this pool. C00575 publishes its allocator
    // and consumes the first result before C00532 requests either buffer.
    Common_CreateCgNodePool_C00575(::ga2::gptr<void>(kDisplayAllocator), kNodeCount);
    const uint32_t pool = kData_Obj_DisplayListPool_t197;
    GA2T_CHECK(load<uint32_t>(pool) == kDisplayEntries);
    GA2T_CHECK(load<uint32_t>(pool + 4u) == kNodeSize);
    GA2T_CHECK(load<uint32_t>(pool + 0xcu) == kNodeCount);
    GA2T_CHECK(load<uint32_t>(pool + 0x10u) == kDisplayEntries + (kNodeCount - 1u) * kNodeSize);
    GA2T_CHECK(load<uint32_t>(pool + 0x14u) == kDisplayAllocator);
    GA2T_CHECK(load<uint32_t>(kData_Ptr_DisplayListAlloc_t197) == kDisplayAllocator);
    GA2T_CHECK(stubs().served[0] == 1u);
}

inline void setup(::t115test::Env &env, t734test::ScopedCallbacks &callbacks)
{
    // Caller has cleared the arena and called env.prepare(). Keep this
    // setup's output owner installed until the ADV constructor returns.
    t115test::seedHeap(kData_Heap_t181, kHeapBase, kHeapSize);
    std::vector<t44idx::Section> sections;
    seedAdvTextureFixture(sections);
    put32(kGlobalValueTask[GA2_DISC], kSceneCompanion);
    put32(kData_Word_FontRefs_t173,1u);
    put32(kData_Ptr_HandleTables_t105,0u);
    put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
    constexpr uint32_t sceneSlot[]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    constexpr uint32_t historySlot[]={0x2d4818u,0x2f0e6cu,0x2d6318u,0x2feffcu,0x2f1f2cu};
    for(uint32_t p:{kInterfaceSlot[GA2_DISC],
                    kEventSlot[GA2_DISC],kObjectSlot[GA2_DISC],historySlot[GA2_DISC]})
        put32(p,0u);

    // Scene backing is large enough for both scene flag and floor accesses.
    constexpr uint32_t scene=0x00ae0000u, sceneData=0x00ae1000u;
    constexpr uint32_t sceneSlots=0x00af3000u;
    std::memset(mem(scene),0,0x100u);
    std::memset(mem(sceneData),0,0xb000u);
    std::memset(mem(kOutputOwner),0,0x110u);
    std::memset(mem(sceneSlots),0,0x100u);
    put32(sceneSlot[GA2_DISC],scene);put32(scene+0x1cu,sceneData);
    // Keep this owner live through C03929. Its AXO manager, view
    // slots and scene slots occupy three distinct fields.
    put32(kData_CgOutputGlobalPtr_t30, kOutputOwner);
    put32(kOutputOwner + 0x10cu, sceneSlots);
    // Empty view slots permit the real replacement routine to install its view.
    constexpr uint32_t fade=0xaf4100u, sound=0xaf4200u;
    constexpr uint32_t post=0xaf4400u;
    std::memset(mem(kViewSlots),0,0x100u);
    std::memset(mem(fade),0,0x100u);
    std::memset(mem(sound),0,0x200u);
    std::memset(mem(post),0,0x100u);
    put32(kOutputOwner + 0x0cu, kViewSlots);
    constexpr uint32_t fadeSlot[]={0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
    constexpr uint32_t soundSlot[]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
    put32(fadeSlot[GA2_DISC],fade);
    put32(soundSlot[GA2_DISC],sound);
    // No command in progress and no EE thread holding the sound lock.
    put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
    *mem(kData_Byte_SoundLockCount_t165)=0u;
    put32(kData_Word_SndCmd_t185,0xffffffffu);
    put32(kData_Word_SndCmdCount_t185,0u);
    put32(kData_Word_SndCmdOffset_t185,0u);
    put32(kData_Word_SndCmdSerial_t185,7u);
    constexpr uint32_t limit[]={0x2ce0f4u,0x2ea6f4u,0x2cfbf4u,0x2f87f4u,0x2eb7b4u};
    put32(limit[GA2_DISC],0x30u);
    // The reset modes reach C03709 and C04045, which stop the BGM.
    constexpr uint32_t bgm = 0x00b00000u;
    std::memset(mem(bgm), 0, 0x10000u);
    put32(kData_Ptr_Bgm_t232, bgm);
    // C04044/45/46/47 receive the StateOwner object. The view owner
    // and the scene backing above are separate objects.
    put32(kData_Ptr_StateOwner_t104,post);
    // Common_InitViewParams reads Axl_GetStateMember. Supply positive
    // viewport dimensions and a nonzero scale before the real constructor.
    const uint32_t axlState=kData_AxlBss-0x2460u;
    put32(axlState+0x08u,640u);put32(axlState+0x0cu,448u);
    put32(axlState+0x18u,640u);put32(axlState+0x1cu,448u);
    put32(axlState+0x30u,0x3f800000u);
    installDisplay(callbacks);

    // Floor index and its real AXO cache, separate from the menu texture list.
    constexpr uint32_t dbsection[]={0x2e5bf0u,0x3032f0u,0x2e7890u,0x311b30u,0x304770u};
    constexpr uint32_t floorSlot[]={0x2cdb2cu,0x2ea15cu,0x2cf64cu,0x2f825cu,0x2eb20cu};
    constexpr uint32_t baseSlot[]={0x2cdb30u,0x2ea160u,0x2cf650u,0x2f8260u,0x2eb210u};
    constexpr uint32_t labelsSection[]={0x2e5a80u,0x303180u,0x2e7720u,0x3119c0u,0x304600u};
    constexpr uint32_t labelsKey[]={0x2e5a60u,0x303160u,0x2e7700u,0x3119a0u,0x3045e0u};
    constexpr uint32_t fmt[]={0x2e5a88u,0x303188u,0x2e7728u,0x3119c8u,0x304608u};
    constexpr uint32_t sectionFmt[]={0x2cdb34u,0x2ea164u,0x2cf654u,0x2f8264u,0x2eb214u};
    constexpr uint32_t textureKey[]={0x2cdb28u,0x2ea158u,0x2cf648u,0x2f8258u,0x2eb208u};
    putText(0xd09000u,"FLOOR");putText(0xd09020u,"BASE");
    putText(0xd09100u,"T%d_%d");putText(0xd09120u,"PRIMARY");
    put32(floorSlot[GA2_DISC],0xd09000u);put32(baseSlot[GA2_DISC],0xd09020u);
    put32(sectionFmt[GA2_DISC],0xd09100u);put32(textureKey[GA2_DISC],0xd09120u);
    putText(fmt[GA2_DISC],"%s%s");putText(dbsection[GA2_DISC],"DB");
    putText(labelsSection[GA2_DISC],"LABELS");putText(labelsKey[GA2_DISC],"BASE");
    constexpr uint32_t nodes=0xd04000u, head=0xd03100u;
    put32(kOutputOwner + 4u, kAxoManager);
    put32(kAxoManager+8u,head);put32(kAxoManager+0xcu,4u);
    put32(head+4u,nodes);put32(head+8u,nodes+0x100u);put32(head+0xcu,nodes+0x300u);
    constexpr const char *names[]={"floor/north","floor/east","floor/south","floor/west"};
    for(uint32_t i=0;i<4u;++i){
        uint32_t n=nodes+i*0x100u;
        put32(n,i==3u?0u:1u);put32(n+4u,i==0u?head:i==3u?nodes+0x200u:nodes);
        put32(n+8u,i==0u?nodes+0x100u:0u);
        put32(n+0xcu,i==0u?nodes+0x200u:i==2u?nodes+0x300u:0u);
        putText(n+0x10u,names[i]);*mem(n+0x51u)=static_cast<uint8_t>(std::strlen(names[i]));
        put32(n+0x58u,kFloorAxos+i*0x100u);
        put32(kFloorAxos+4u+i*0x100u,0xd06000u+i*0x100u);
        put32(0xd0601cu+i*0x100u,0u);
    }
    // C03224 opens the named archive and subsequently loads its reader at
    // db+0x150. Supply the same sections to the menu and event constructors.
    constexpr uint32_t basic[]={0x2cd964u,0x2e9f88u,0x2cf484u,0x2f8078u,0x2eb038u};
    constexpr uint32_t keyPath[]={0x2e4380u,0x301a50u,0x2e6020u,0x3100c0u,0x302e80u};
    constexpr uint32_t keyBase[]={0x2e4410u,0x301ae0u,0x2e60b0u,0x310150u,0x302f10u};
    constexpr uint32_t charPath[]={0x2e4378u,0x301a48u,0x2e6018u,0x3100b8u,0x302e78u};
    uint32_t b=basic[GA2_DISC], k=keyBase[GA2_DISC];
    put32(b,0xd09200u);put32(b+0x14u,0xd09220u);
    putText(0xd09200u,"RESOURCES");putText(0xd09220u,"CHARACTERS");
    constexpr uint32_t subSections=0x00d09300u;
    for(uint32_t i=0;i<3u;++i){
        const uint32_t section=subSections+0x20u*i;
        putText(section,("SUB"+std::to_string(i)).c_str());
        put32(b+0x20u+4u*i,section);
    }
    putText(keyPath[GA2_DISC],"MAIN");putText(charPath[GA2_DISC],"CHAR");
    constexpr uint32_t displayKey[]={0x2cd97cu,0x2e9fa0u,0x2cf49cu,0x2f8090u,0x2eb050u};
    put32(displayKey[GA2_DISC],0x00d09380u);putText(0x00d09380u,"NAME");
    for(uint32_t i=0;i<7u;++i)putText(k+8u*i,("K"+std::to_string(i)).c_str());
    putText(k+56u,"PAIRS");
    sections.push_back({"RESOURCES",{{"MAIN","adv.idx"}}});
    const std::vector<t44idx::Entry> paths{
        {"K0","adv.idx"},{"K1","adv.idx"},{"K2","flow.idx"},
        {"K3","extra.idx"},{"K4","pairs.idx"},{"K5","tail.idx"}
    };
    sections.back().entries.insert(sections.back().entries.end(),paths.begin(),paths.end());
    sections.push_back({"CHARACTERS",{{"CHAR",""}}});
    for(uint32_t i=0;i<3u;++i)
        sections.push_back({"SUB"+std::to_string(i),{{"NAME","sample"}}});
    sections.push_back({"K1",{{"NAME","sample"}}});
    sections.push_back({"DB",{{"#0","floor.idx"}}});


    // C03484 opens both SCENE paths as indices. C03706 sends its
    // two display paths to C00546, which dispatches .bin through C00541.
    constexpr uint32_t sceneKeys[]={0x2e4db0u,0x302480u,0x2e6a50u,0x310bf8u,0x3038b0u};
    constexpr uint32_t eventKeys[]={0x2e5488u,0x302b60u,0x2e7128u,0x3112e0u,0x303f90u};
    const uint32_t sk=sceneKeys[GA2_DISC];
    putText(sk,"SCENE");putText(sk+8u,"INDEX");
    putText(sk+0x10u,"BG%d");putText(sk+0x18u,"COUNT");
    putText(sk+0x20u,"ITEMS");putText(sk+0x28u,"OBJ%d");
    putText(eventKeys[GA2_DISC],"FILES_LOOKAHEAD_DEBUG");
    sections.push_back({"SCENE",{{"#0","scene.idx"},{"#1","scene.idx"}}});
    sections.push_back({"FILES_LOOKAHEAD_DEBUG",{{"#0","scene.bin"},{"#1","scene.bin"}}});

    // C03929 loads the camera and both route tables through the same reader.
    constexpr uint32_t kMainSection[5]={0x2e5c70u,0x303370u,0x2e7910u,0x311bb0u,0x3047f0u};
    constexpr uint32_t kMainKey[5]={0x2e5c80u,0x303380u,0x2e7920u,0x311bc0u,0x304800u};
    constexpr uint32_t kSecondSection[5]={0x2e5c98u,0x303398u,0x2e7938u,0x311bd8u,0x304818u};
    constexpr uint32_t taskSection[]{0x2e5878u,0x302f78u,0x2e7518u,0x3117b8u,0x3043f8u};
    putText(kMainSection[GA2_DISC],"MAIN"); putText(kMainKey[GA2_DISC],"BASE");
    putText(kSecondSection[GA2_DISC],"ROUTES"); putText(taskSection[GA2_DISC],"TASK");
    const uint32_t routeFmt=kData_Idx389-0x88u;
    const char *routeStrings[]{"ROOT","X","Y","B%d_%d","PAIR","VAL","S%d","X%d","Y%d","Z%d","T%d","A%d","B%d","C%d","D%d"};
    constexpr uint32_t offsets[]{0,8,0x10,0x18,0x28,0x38,0x40,0x48,0x50,0x58,0x60,0x68,0x70,0x78,0x80};
    for(uint32_t i=0;i<15u;++i) putText(routeFmt+offsets[i],routeStrings[i]);
    putText(kData_Idx389,"G%d"); putText(kData_Idx389+8u,"MAX"); putText(kData_Idx389+0x10u,"MIN");
    putText(kData_Idx389+0x18u,"X%d"); putText(kData_Idx389+0x20u,"Y%d");
    putText(kData_Idx389+0x28u,"K%d"); putText(kData_Idx389+0x38u,"V%d"); putText(kData_Idx389+0x48u,"L%d");
    for(uint32_t i=0;i<5u;++i) put32(kData_Tbl_2e5d50_t103+4u*i,i);
    sections.push_back({"MAIN",{{"BASE",""},{"#0","unknown-one.zzz"},{"#1","unknown-two.zzz"}}});
    sections.push_back({"ROUTES",{{"#0","route-a"},{"#1","route-b"}}});
    sections.push_back({"TASK",{{"#0","unknown-task.zzz"}}});
    constexpr uint32_t sec[]={0x2ddb98u,0x2fa648u,0x2df748u,0x3089f8u,0x2fb948u};
    constexpr uint32_t voice[]={0x2ddba8u,0x2fa658u,0x2df758u,0x308a08u,0x2fb958u};
    constexpr uint32_t soundKey[]={0x2ddbb0u,0x2fa660u,0x2df760u,0x308a10u,0x2fb960u};
    // The early discs use their path and name keys; later variants also
    // consume a configuration section. Keep strings distinct in the archive.
    putText(sec[GA2_DISC],"VOICE");
    putText(voice[GA2_DISC],"PATH");putText(soundKey[GA2_DISC],"NAME");
    // C00651 formats the split directory and name before C00675 reads NAME.
    constexpr uint32_t voiceFormats[] = {0x2dbc08u, 0x2f8418u, 0x2dd788u, 0x306698u, 0x2f9518u};
    putText(voiceFormats[GA2_DISC], "%s%s");
    putText(voiceFormats[GA2_DISC] + 0x18u, "S%s%s");
    sections.push_back({"VOICE",{{"PATH","voice/test"},{"NAME","voice"}}});
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t config=GA2_DISC==1u?0x2fa668u:0x2fb968u;
    putText(config,"CONFIG");
    for(uint32_t i=0;i<4u;++i)putText(config+0x10u+8u*i,("N"+std::to_string(i)).c_str());
    sections.push_back({"CONFIG",{{"N0","4"},{"N1","12"},{"N2","0"},{"N3","0"}}});
#endif
#if GA2_DISC_IS(EIGOU_1)
    putText(0x308a18u,"UI");putText(0x308a28u,"FILE");
    // Eigou 1 requests slot 1 of a vector of 284-byte UI bank records.
    constexpr uint32_t bank=0x00b20000u, records=bank+0x100u;
    std::memset(mem(bank),0,0x400u);
    put32(0x2e0eccu,bank);
    put32(bank+4u,records); put32(bank+8u,records+2u*284u);
    put32(records+284u,3u); putText(records+284u+0x1cu,"ui");
    sections.push_back({"UI",{{"FILE","ui"}}});
    putText(0x308a30u,"CONFIG");
    for(uint32_t i=0;i<4u;++i)putText(0x308a40u+8u*i,("N"+std::to_string(i)).c_str());
    sections.push_back({"CONFIG",{{"N0","4"},{"N1","12"},{"N2","0"},{"N3","0"}}});
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t prefix[]={0x2ddb88u,0x2fa638u,0x2df738u,0x3089e8u,0x2fb938u};
    constexpr uint32_t path[]={0x2ddb90u,0x2fa640u,0x2df740u,0x3089f0u,0x2fb940u};
    putText(prefix[GA2_DISC],"");putText(path[GA2_DISC],"adv.idx");
#else
    constexpr uint32_t prefix[]={0x2ddb88u,0x2fa638u,0x2df738u,0x3089e8u,0x2fb938u};
    constexpr uint32_t path[]={0x2ddb90u,0x2fa640u,0x2df740u,0x3089f0u,0x2fb940u};
    putText(prefix[GA2_DISC],"");putText(path[GA2_DISC],"adv.idx");
#endif
    constexpr uint32_t boot[]={0x2ddb70u,0x2fa620u,0x2df720u,0x3089d0u,0x2fb920u};
    putText(boot[GA2_DISC],"boot");
    // Keep the in-memory fixture and the named archive in sync. C03224
    // replaces db+0x150 with a fresh reader for K3 (extra.idx).
    t44idx::buildTable(sections);
    put32(kDb + 0x150u, t44idx::kReader);
    put32(kDbSlot[GA2_DISC], kDb);
    std::string adv;
    for(const auto &section:sections){
        adv+="["+section.name+"]\n";
        for(const auto &entry:section.entries)
            adv+=entry.key+"="+entry.value+"\n";
    }
    struct File { const char *name; std::string bytes; };
    // C03260 reads its own section and key strings from this address block.
    constexpr uint32_t flowKeys[]={0x2e45a8u,0x301c78u,0x2e6248u,0x3102e8u,0x3030a8u};
    const uint32_t flowKey=flowKeys[GA2_DISC];
    putText(flowKey,"FLOW");putText(flowKey+8u,"LAST");putText(flowKey+0x18u,"ROUTES");
    putText(flowKey+0x28u,"A");putText(flowKey+0x38u,"B");putText(flowKey+0x40u,"C");
    putText(flowKey+0x48u,"R%d_%d");
    std::string floor="[FLOOR]\nBASE=floor/\n#0=north\n#1=east\n#2=south\n#3=west\n[LABELS]\nBASE=texture\n";
    for(unsigned i=0;i<6u;++i)floor+="#"+std::to_string(i)+"=texture\n";
    floor+="[PRIMARY]\nBASE=floor/\n";
    for(unsigned i=0;i<12u;++i)floor+="#"+std::to_string(i)+"=north\n";
    for(unsigned i=100;i<112u;++i)floor+="#"+std::to_string(i)+"=absent\n";
    std::vector<File> files{
        {"adv.idx",adv},{"boot","[BOOT]\nK=V\n"},
        {"voice",std::string(64u, char(0))},
        {"voice/test",std::string(64u, char(0))},
        {"floor.idx",floor},
        {"route-a","[EMPTY]\n#0=0\n"},{"route-b","[EMPTY]\n#0=0\n"},
        {"flow.idx","[FLOW]\nLAST=-1\nROUTES=0\nA=0\nB=0\nC=0\n"},
        // C03224 installs K3 as the reader at db+0x150 for the nested managers.
        {"extra.idx",adv},
        {"pairs.idx","[PAIRS]\n#0=0\n"},
        {"tail.idx","[K6]\nNAME=sample\n"},
        {"index","[BASE]\nBASEDIR=synthetic/\n[PARTS]\n#0=missing.bad\n#3=missing.bad\n#4=missing.bad\n[PATHS]\n#0=tile\n#1=tile\n"},
        // C01525 reads PARTS and C03484 opens INDEX in the same file.
        {"scene.idx","[BASE]\nBASEDIR=synthetic/\n[PARTS]\n#0=tile\n#1=tile\n[MSG0]\n#0=\n[INDEX]\nINDEX=.other\n"}
    };
    std::sort(files.begin(),files.end(),[](const File &a,const File &b){return std::strcmp(a.name,b.name)<0;});
    constexpr uint32_t header=0xd08000u, entries=0xd08100u, archiveNames=0xd08200u, data=0xd10000u;
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header);put32(kData_NamedTables+8u,entries);
    put32(kData_NamedTables+0xcu,data);put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,static_cast<uint32_t>(files.size()));
    uint32_t offset=0;
    for(uint32_t i=0;i<files.size();++i){
        const uint32_t name=archiveNames+0x40u*i, entry=entries+0x10u*i;
        putText(name,files[i].name);
        put32(entry,name);put32(entry+4u,offset);
        put32(entry+8u,static_cast<uint32_t>(files[i].bytes.size()));put32(entry+12u,0u);
        std::memcpy(mem(data+offset),files[i].bytes.data(),files[i].bytes.size());
        offset+=static_cast<uint32_t>(files[i].bytes.size());
    }
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Hook_PathLoad_t216,0u);
    installLiveFrameworkAndCaches();
    env.prepare();
}
inline void checkTextureInstall(uint32_t self, uint32_t tables)
{
    const uint32_t manager = load<uint32_t>(kInterfaceSlot[GA2_DISC]);
    GA2T_CHECK(manager != 0u);
    if (!manager) return;

    // The two list heads are constructed by C01255. C03293, the menus
    // and the scene all receive the second list through C03698.
    const uint32_t group = load<uint32_t>(self + 0x10u);
    GA2T_CHECK(group != 0u && group != load<uint32_t>(self + 0x0cu));
    const auto resolve = [manager, tables](uint32_t offset) {
        const uint32_t handle = load<uint32_t>(manager + offset);
        const uint32_t task = HandleTable_GetValue(::ga2::gptr<void>(tables), handle);
        GA2T_CHECK(task != 0u);
        if (task) GA2T_CHECK(load<uint32_t>(task + 0x30u) == handle);
        return task;
    };
    const uint32_t particle = resolve(0x14u);
    if (particle) {
        GA2T_CHECK(load<uint32_t>(particle + 0x48u) == group);
        constexpr uint32_t first = GA2_DISC_IS(EIGOU_1) ? 0x68u : 0x60u;
        // PLIST supplies unsupported model paths, so C00546 returns null.
        for (uint32_t off = 0x50u; off < first; off += 4u)
            GA2T_CHECK(load<uint32_t>(particle + off) == 0u);
        for (uint32_t i = 0; i < kTextureCount[GA2_DISC]; ++i)
            GA2T_CHECK(load<uint32_t>(particle + first + 4u * i) == kTextureNode);
    }
    GA2T_CHECK(load<uint32_t>(kTextureNode + 0x18u) == kTextureCount[GA2_DISC]);
    GA2T_CHECK(load<uint64_t>(kTextureNode + 0x10u) == ((31ull << 14u) | (15ull << 34u) | 10u));

    // C03590, C03639 and C04151 use different sections of the same DB.
    const uint32_t event = resolve(0x04u);
    if (event) GA2T_CHECK(load<uint32_t>(event + 0x68u) == kEventTextureNode);
    const uint32_t burst = resolve(0x18u);
    if (burst) {
        for (uint32_t i = 0; i < 14u; ++i)
            GA2T_CHECK(load<uint32_t>(burst + 0x64u + 4u * i) == kEventTextureNode);
    }
    const uint32_t thumbnails = resolve(0x24u);
    if (thumbnails) {
        for (uint32_t i = 0; i < 10u; ++i)
            GA2T_CHECK(load<uint32_t>(thumbnails + 0x8cu + 4u * i) == kEventTextureNode);
    }

    constexpr uint32_t menuCount = GA2_DISC_IS(EIGOU_1) ? 2u : 1u;
    for (uint32_t i = 0; i < menuCount; ++i) {
        const uint32_t menu = resolve(0x28u + 4u * i);
        if (menu) {
            GA2T_CHECK(load<uint32_t>(menu + 0x48u) == group);
            GA2T_CHECK(load<uint32_t>(menu + 0x4cu) == kFrameworkElements);
            GA2T_CHECK(load<uint32_t>(menu + 0x64u) == kSceneTextureNode);
            GA2T_CHECK(load<uint32_t>(menu + 0x68u) == kSceneTextureNode);
        }
    }
    const uint32_t scene = resolve(kSceneHandleOffset);
    if (scene) {
        constexpr uint32_t parts = (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x5cu : 0x60u;
        GA2T_CHECK(load<uint32_t>(scene + 0x48u) == group);
        GA2T_CHECK(load<uint32_t>(scene + 0x4cu) == kFrameworkElements);
        GA2T_CHECK(load<uint32_t>(scene + parts) == kSceneTextureNode);
        GA2T_CHECK(load<uint32_t>(scene + parts + 4u) == kSceneTextureNode);
    }
    GA2T_CHECK(load<uint32_t>(manager + kSceneHandleOffset + 8u) == kSceneCompanion);
    GA2T_CHECK(load<uint32_t>(kSceneTextureNode + 0x18u) == 4u + 2u * menuCount + 2u);
}

inline bool isDisplayNode(uint32_t node)
{
    return node >= kDisplayEntries && node < kDisplayEntries + kNodeCount * kNodeSize &&
           (node - kDisplayEntries) % kNodeSize == 0u;
}

inline void checkDisplayInstall(uint32_t self, uint32_t tables)
{
    const uint32_t group = load<uint32_t>(self + 0x10u);
    const uint32_t event = load<uint32_t>(kEventSlot[GA2_DISC]);
    GA2T_CHECK(event != 0u && group != 0u);
    if (!event || !group) return;
    GA2T_CHECK(load<uint32_t>(event + 0x34u) == group);
    GA2T_CHECK(load<uint32_t>(event + 0x30u) == 0xbf800000u);
    GA2T_CHECK(load<uint32_t>(event + 0x10u) != 0u);
    const uint32_t vm = load<uint32_t>(event + 8u);
    GA2T_CHECK(vm != 0u);
    if (vm) {
        const uint32_t table = load<uint32_t>(vm + 0x68u);
        GA2T_CHECK(table != 0u);
        if (table) {
            GA2T_CHECK(load<uint32_t>(table) == kTableVtable);
            GA2T_CHECK(load<uint32_t>(table + 4u) == 257u);
            GA2T_CHECK(load<uint32_t>(table + 8u) == kPairCount[GA2_DISC]);
        }
    }
    GA2T_CHECK(load<uint32_t>(kTableVtable) == kAddr_Unknown_NonzeroXor_C04474);
    GA2T_CHECK(load<uint32_t>(kTableVtable + 4u) == kAddr_Common_C04475);
    GA2T_CHECK(stubs().served[0] == 3u && stubs().served[1] == 2u);
    GA2T_CHECK(load<uint32_t>(kData_Ptr_DisplayListAlloc_t197) == kDisplayAllocator);

    const uint32_t flashRecord = event + (GA2_DISC_IS(EIGOU_1) ? 0x7cu : 0x78u);
    const uint32_t fadeRecord = flashRecord + 0x10u;
    GA2T_CHECK(load<uint32_t>(flashRecord) == group && load<uint32_t>(fadeRecord) == group);
    const uint32_t flash = load<uint32_t>(flashRecord + 4u);
    const uint32_t fade = load<uint32_t>(fadeRecord + 4u);
    const uint32_t resource0 = load<uint32_t>(event + 0x38u);
    const uint32_t resource1 = load<uint32_t>(event + 0x3cu);
    GA2T_CHECK(isDisplayNode(flash) && isDisplayNode(fade) && flash != fade);
    GA2T_CHECK(isDisplayNode(resource0) && isDisplayNode(resource1) && resource0 != resource1);
    if (isDisplayNode(flash) && isDisplayNode(fade)) {
        GA2T_CHECK(load<uint32_t>(flash + 0x28u) == kFlashBlock);
        GA2T_CHECK(load<uint32_t>(fade + 0x28u) == kFadeBlock);
        for (uint32_t node : {flash, fade}) {
            GA2T_CHECK(load<uint32_t>(node + 8u) == 2u);
            GA2T_CHECK((load<uint32_t>(node + 0x10u) & 0x20000000u) == 0u);
        }
    }
    if (isDisplayNode(resource0) && isDisplayNode(resource1)) {
        for (uint32_t node : {resource0, resource1}) {
            GA2T_CHECK(load<uint32_t>(node + 8u) == 0u);
            GA2T_CHECK(load<uint32_t>(node + 0x28u) == kDisplayTextureNode);
            GA2T_CHECK(load<float>(node + 0x40u) == 32.0f);
        }
        GA2T_CHECK(load<float>(resource0 + 0x3cu) == 544.0f);
        GA2T_CHECK(load<float>(resource1 + 0x3cu) == 576.0f);
    }
    GA2T_CHECK(load<uint32_t>(kDisplayTextureNode + 0x18u) == 3u);
    GA2T_CHECK(load<uint32_t>(kFloorTextureNode + 0x18u) == 7u);

    // C03698, C03929 and C04170 also insert into this list. Match the
    // eight C03706 entries by identity, including the two equal keys.
    const auto task = [event, tables](uint32_t offset) {
        const uint32_t handle = load<uint32_t>(event + offset);
        const uint32_t value = HandleTable_GetValue(::ga2::gptr<void>(tables), handle);
        GA2T_CHECK(value != 0u);
        if (value) GA2T_CHECK(load<uint32_t>(value + 0x30u) == handle);
        return value;
    };
    const uint32_t background = task(0x14u);
    const uint32_t effects = task(0x28u);
    const uint32_t last = task(0x2cu);
    const uint32_t expected[] = {
        background ? load<uint32_t>(background + 0xccu) : 0u,
        last ? load<uint32_t>(last + 0x50u) : 0u,
        effects ? load<uint32_t>(effects + 0x4cu) : 0u,
        background ? load<uint32_t>(background + 0xd0u) : 0u,
        flash, fade, resource0, resource1
    };
    constexpr uint32_t keys[] = {0x320u, 0x41au, 0x5dcu, 0x6a4u, 0x708u, 0x76cu, 10000u, 10000u};
    uint32_t previous = group, previousKey = 0u, matched = 0u, used = 0u;
    uint32_t node = load<uint32_t>(group);
    while (node != group && used < kNodeCount) {
        GA2T_CHECK(isDisplayNode(node));
        if (!isDisplayNode(node)) return;
        const uint32_t key = load<uint32_t>(node + 0xcu);
        GA2T_CHECK(load<uint32_t>(node + 4u) == previous && key >= previousKey);
        if (matched < 8u && node == expected[matched]) {
            GA2T_CHECK(key == keys[matched]);
            ++matched;
        }
        previous = node;
        previousKey = key;
        node = load<uint32_t>(node);
        ++used;
    }
    GA2T_CHECK(node == group && load<uint32_t>(group + 4u) == previous);
    GA2T_CHECK(matched == 8u);
    GA2T_CHECK(load<uint32_t>(kData_Obj_DisplayListPool_t197 + 0xcu) == kNodeCount - used);
}

inline void checkFloorInstall(uint32_t self, uint32_t slots)
{
    const uint32_t object = load<uint32_t>(kObjectSlot[GA2_DISC]);
    GA2T_CHECK(object != 0u);
    if (!object) return;
    GA2T_CHECK(load<uint32_t>(object + 8u) == load<uint32_t>(self + 0x0cu));
    GA2T_CHECK(load<uint32_t>(object + 0x0cu) == load<uint32_t>(self + 0x10u));
    GA2T_CHECK(load<uint32_t>(object + 0x6cu) == 0u && load<uint32_t>(object + 0x70u) == 0u);
    const uint32_t camera = load<uint32_t>(slots);
    GA2T_CHECK(camera != 0u);
    if (camera) GA2T_CHECK(load<uint32_t>(camera + 0x120u) == load<uint32_t>(object + 0x24u));
    const uint32_t holder = load<uint32_t>(object + 0x18u);
    GA2T_CHECK(holder != 0u);
    if (holder) {
        GA2T_CHECK(load<uint32_t>(holder + 0x10u) == load<uint32_t>(self + 0x10u));
        const uint32_t node = load<uint32_t>(holder + 0x14u);
        GA2T_CHECK(isDisplayNode(node));
        if (isDisplayNode(node)) GA2T_CHECK(load<uint32_t>(node + 0xcu) == 0x76cu);
    }
    const uint32_t floor = load<uint32_t>(object + 0x10u);
    GA2T_CHECK(floor != 0u && load<uint32_t>(object + 0x14u) != 0u);
    if (!floor) return;
    GA2T_CHECK(load<uint32_t>(floor) == 4u);
    GA2T_CHECK(load<uint32_t>(floor + 0x58u) == load<uint32_t>(object + 0x14u));
    for (uint32_t i = 0; i < 4u; ++i) {
        const uint32_t record = load<uint32_t>(floor + 4u + 4u * i);
        GA2T_CHECK(record != 0u);
        if (!record) continue;
        GA2T_CHECK(load<uint32_t>(record + 0x10u) == kFloorAxos + i * 0x100u);
        GA2T_CHECK(load<uint32_t>(record + 0x324u) == (i < 3u ? load<uint32_t>(floor + 8u + 4u * i) : 0u));
        GA2T_CHECK(load<float>(record + 4u) == static_cast<float>(i) * -20.0f);
    }
}

inline void checkAdvInstall(uint32_t self)
{
    GA2T_CHECK(load<uint32_t>(kFramework[GA2_DISC]) == kFrameworkObject);
    GA2T_CHECK(load<uint32_t>(kFrameworkObject + 0x24u) == kFrameworkElements);
    GA2T_CHECK(load<uint32_t>(self + 0x1cu) == kInitialFrameworkWord);
    GA2T_CHECK(load<uint32_t>(kDbSlot[GA2_DISC]) == kDb);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t bank=load<uint32_t>(0x2e0eccu);
    GA2T_CHECK(bank==0x00b20000u);
    const uint32_t ui=load<uint32_t>(bank+4u)+284u;
    GA2T_CHECK(load<uint32_t>(ui)==3u && load<uint32_t>(ui+0x18u)==0u);
    GA2T_CHECK(std::memcmp(mem(ui+0x1cu),"ui",3u)==0);
#endif
    const uint32_t reader = load<uint32_t>(kDb + 0x150u);
    GA2T_CHECK(reader != 0u && reader != t44idx::kReader);
    if (reader) GA2T_CHECK((load<uint32_t>(reader + 4u) & 1u) != 0u);

    const uint32_t pair = load<uint32_t>(kData_Word_2cd9a8_t90);
    GA2T_CHECK(pair != 0u);
    if (pair) {
        const uint32_t first = load<uint32_t>(pair);
        const uint32_t second = load<uint32_t>(pair + 4u);
        GA2T_CHECK(first != 0u && second != 0u && first != second);
        for (unsigned i = 0; i < 2u; ++i) {
            const uint32_t cache = load<uint32_t>(pair + 4u * i);
            if (cache) {
                const uint32_t block = load<uint32_t>(cache + 0x70u);
                GA2T_CHECK(load<uint32_t>(cache + 0x74u) == kData_Heap_t181);
                GA2T_CHECK(load<uint32_t>(cache + 0x20u) == block);
                GA2T_CHECK(load<uint32_t>(cache + 0x24u) == kCacheSizes[i]);
                GA2T_CHECK(block >= kHeapBase && block <= kHeapBase + kHeapSize - kCacheSizes[i]);
            }
        }
    }

    const uint32_t owner = load<uint32_t>(kData_CgOutputGlobalPtr_t30);
    GA2T_CHECK(owner == kOutputOwner);
    GA2T_CHECK(owner != 0u);
    if (!owner) return;
    GA2T_CHECK(load<uint32_t>(owner + 4u) == kAxoManager);
    const uint32_t slots = load<uint32_t>(owner + 0x0cu);
    GA2T_CHECK(slots == kViewSlots);
    GA2T_CHECK(slots != 0u);
    if (!slots) return;
    const uint32_t view = load<uint32_t>(slots + 8u);
    GA2T_CHECK(view != 0u);
    GA2T_CHECK(load<uint32_t>(slots + 0x18u) == 0xffffffffu);
    if (view) {
        GA2T_CHECK(load<uint32_t>(view + 0xc8u) == kData_Block_2d3f98);
        GA2T_CHECK(load<uint32_t>(view + 0xa0u) == 0x3f860a91u);
    }

    const uint32_t tables = load<uint32_t>(kData_Ptr_HandleTables_t105);
    GA2T_CHECK(tables != 0u);
    if (!tables) return;
    checkTextureInstall(self, tables);
    checkDisplayInstall(self, tables);
    checkFloorInstall(self, slots);
    const uint32_t h0 = load<uint32_t>(self + 0x14u);
    const uint32_t h1 = load<uint32_t>(self + 0x18u);
    GA2T_CHECK(h0 != h1);
    const uint32_t t0 = HandleTable_GetValue(::ga2::gptr<void>(tables), h0);
    const uint32_t t1 = HandleTable_GetValue(::ga2::gptr<void>(tables), h1);
    GA2T_CHECK(t0 != 0u && t1 != 0u && t0 != t1);
    if (t0) {
        GA2T_CHECK(load<uint32_t>(t0 + 0x30u) == h0);
        GA2T_CHECK(load<uint32_t>(t0 + 0x34u) == 10u);
        GA2T_CHECK(load<uint32_t>(t0 + 0x48u) == self);
    }
    if (t1) {
        GA2T_CHECK(load<uint32_t>(t1 + 0x30u) == h1);
        GA2T_CHECK(load<uint32_t>(t1 + 0x34u) == 0xffu);
        GA2T_CHECK(load<uint32_t>(t1 + 0x48u) == self);
    }
}
} } // namespace tests::t734fixture
GA2_END_DISC_NS
