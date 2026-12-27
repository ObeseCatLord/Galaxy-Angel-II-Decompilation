#include "w_strtod_env.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf=0x00a00000u;
constexpr uint32_t kHeader=0x00a10000u, kEntries=0x00a10100u, kData=0x00a10200u;
constexpr uint32_t kNameCache=0x00a11000u, kNameIndex=0x00a11100u, kNameRows=0x00a11200u;
constexpr uint32_t kPathCache[]{0x2dd940u,0x2fa3e8u,0x2df4f0u,0x3083f8u,0x2fb6d8u};
constexpr uint32_t kPathIndex[]{0x2dd948u,0x2fa3f0u,0x2df4f8u,0x308400u,0x2fb6e0u};
constexpr uint32_t kSectionMain[]{0x2dd8f8u,0x2fa360u,0x2df4a8u,0x3086e0u,0x2fb650u};
constexpr uint32_t kSectionExtra[]{0u,0x2fa3a0u,0u,0x308720u,0x2fb690u};
constexpr uint32_t kBgSection[]{0x2dd6d0u,0x2fa140u,0x2df2d0u,0x3083b0u,0x2fb470u};
constexpr uint32_t kReaderFrameBytes[]{0x70u,0x90u,0x70u,0xa0u,0x90u};
constexpr uint32_t kEntry[]{0x1451a8u,0x147ea0u,0x145ac8u,0x148d58u,0x1489f0u};
constexpr uint32_t kNestedSection[]{0x2dd750u,0x2fa1c0u,0x2df300u,0x3083c0u,0x2fb4b0u};
constexpr uint32_t kNestedKey[]{0x2dd6d8u,0x2fa148u,0x2df2d8u,0x3083b8u,0x2fb478u};
constexpr uint32_t kNestedSecond[]{0x2dd758u,0x2fa1c8u,0x2df308u,0x3083c8u,0x2fb4b8u};
constexpr uint32_t kNestedThird[]{0u,0u,0u,0x3083d0u,0u};
constexpr uint32_t kPageSection[]{0x2dd870u,0x2fa2e0u,0x2df420u,0x308658u,0x2fb5d0u};
constexpr uint32_t kPageBase[]{0x2dd6d8u,0x2fa148u,0x2df2d8u,0x3083b8u,0x2fb478u};
constexpr uint32_t kPageSecond[]{0x2dd758u,0x2fa1c8u,0x2df308u,0x3083c8u,0x2fb4b8u};
constexpr uint32_t kPageRecords[]{0x2dd878u,0x2fa2e8u,0x2df428u,0x308660u,0x2fb5d8u};
constexpr uint32_t kRowsSection[]{0x2dd8f0u,0x2fa358u,0x2df4a0u,0x3086d8u,0x2fb648u};
constexpr uint32_t kRowsBase[]{0x2dd6d8u,0x2fa148u,0x2df2d8u,0x3083b8u,0x2fb478u};
constexpr uint32_t kRowsSecond[]{0x2dd758u,0x2fa1c8u,0x2df308u,0x3083c8u,0x2fb4b8u};
constexpr uint32_t kRowsIndexCount[]{6u,10u,6u,10u,10u};
constexpr uint32_t kRowsDataSection[]{0x2dd900u,0x2fa338u,0x2df4b0u,0x308450u,0x2fb628u};
constexpr uint32_t kRowsPathKey[]{0x2dd910u,0x2fa368u,0x2df4c0u,0x3086e8u,0x2fb658u};
// C01139 uses the packed-selection section for its file lookup on family B.
constexpr uint32_t kExtraPathKey[]{0u,0x2fa3b0u,0u,0x308730u,0x2fb6a0u};
constexpr uint32_t kMusicSection[]{0x2dd8a0u,0x2fa310u,0x2df450u,0u,0x2fb600u};
constexpr uint32_t kMusicBase[]{0x2dd6d8u,0x2fa148u,0x2df2d8u,0u,0x2fb478u};
constexpr uint32_t kMusicNodes[5][3]={{0x2dd8a8u,0x2dd8b0u,0x2dd8b8u},{0x2fa318u,0x2fa320u,0x2fa328u},{0x2df458u,0x2df460u,0x2df468u},{0u,0u,0u},{0x2fb608u,0x2fb610u,0x2fb618u}};
constexpr uint32_t kMusicRecords[]{0x2dd8c0u,0x2fa330u,0x2df470u,0u,0x2fb620u};
constexpr uint32_t kManagerSlots[]{0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kC00546Suffixes[5][5]={
  {0x2da3a8u,0x2da3b0u,0x2da2e0u,0x2da300u,0x2da308u},
  {0x2f6bb8u,0x2f6bc0u,0x2f6af0u,0x2f6b10u,0x2f6b18u},
  {0x2dbf28u,0x2dbf30u,0x2dbe60u,0x2dbe80u,0x2dbe88u},
  {0x304e38u,0x304e40u,0x304d70u,0x304d90u,0x304d98u},
  {0x2f7cb8u,0x2f7cc0u,0x2f7bf0u,0x2f7c10u,0x2f7c18u}};
constexpr uint32_t kFrameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kSceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kScene=0x009a0000u,kSceneData=0x009b0000u;
constexpr uint32_t kHeapBlock=0x00d00000u,kHeapSize=0x00300000u;
constexpr uint32_t kPools[]{0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kFrameworkObject=0x00c00000u,kFrameworkElements=0x00c01000u,kPoolStorage=0x00bd0000u;
constexpr uint32_t kAllocatorObject=0x00c02000u;

void installVtableStubs()
{
    constexpr uint32_t tables[5][8]={
      {0x2d46f0u,0x2d46a8u,0x2d4618u,0x2d4660u,0,0,0,0},
      {0x2f0d40u,0x2f0cf8u,0x2f0c68u,0x2f0cb0u,0,0,0,0},
      {0x2d61f0u,0x2d61a8u,0x2d6118u,0x2d6160u,0,0,0,0},
      {0x2feed0u,0x2fee88u,0x2fee40u,0x2fedf8u,0x2fedb0u,0x2fed68u,0,0},
      {0x2f1e00u,0x2f1db8u,0x2f1d28u,0x2f1db8u,0,0,0,0}};
    for(uint32_t p:tables[GA2_DISC]) if(p!=0u) {
        put16(p+0x20u,0u); put32(p+0x24u,stubAddress(0));
        // C01222 dispatches the state change at +0x30, independently
        // of the +0x38 state setter used by C01148.
        put16(p+0x30u,0u); put32(p+0x34u,stubAddress(1));
        put16(p+0x38u,0u); put32(p+0x3cu,stubAddress(0));
    }
}

std::string guestString(uint32_t address)
{
    std::string value;
    for(uint32_t i=0; i<0x100u; ++i) {
        const char c=static_cast<char>(::ga2::load<uint8_t>(address+i));
        if(c=='\0') break;
        value.push_back(c);
    }
    return value;
}

void addNamedFile(uint32_t ordinal,uint32_t nameAddress,uint32_t offset,const std::string &bytes)
{
    const uint32_t entry=kEntries+ordinal*0x10u;
    put32(entry,nameAddress);
    put32(entry+4u,offset);
    put32(entry+8u,static_cast<uint32_t>(bytes.size()));
    put32(entry+0xcu,0u);
    std::memcpy(mem(kData+offset),bytes.data(),bytes.size());
}

void initTextureNameCache()
{
    constexpr uint32_t node=0x00bc0000u;
    const uint32_t head=kData_NodeList_7fb700;
    // C00191 resolves tile.zzz by basename through Axl's circular list.
    std::memset(mem(node),0,0x60u);
    put32(head,node+0x1cu);put32(node+0x1cu,head);
    std::memcpy(mem(node+0x34u),"tile",5u);
    put16(node+0x54u,32u);put16(node+0x56u,16u);
}


// C01148 owns a circular sorted list. Page constructors insert real pool
// nodes (C00551); the head is empty only immediately after ListInit.
bool validPageList(uint32_t owner)
{
    const uint32_t head=get32(owner+4u);
    if(!head) return false;
    uint32_t previous=head, node=get32(head);
    unsigned count=0;
    while(node!=head) {
        if(node<kPoolStorage || node>=kPoolStorage+0x400u ||
           (node-kPoolStorage)%0x80u || ++count>8u) return false;
        if(get32(node+4u)!=previous || get32(node+0x7cu)==0u) return false;
        previous=node;
        node=get32(node);
    }
    return count!=0u && get32(head+4u)==previous;
}

// C01222 uses the selector to index the page pointer array through the
// index word at +8. The callback fires on a change of the page's +8 word;
// +0xc is a separate page state. All pages start with +8 cleared here.
void checkSync(uint32_t owner, int64_t mode)
{
    constexpr uint32_t selectorOff=GA2_DISC_IS(EIGOU_1)?0x14u:0x10u;
    constexpr uint32_t flagOff=GA2_DISC_IS(EIGOU_1)?0x18u:0x14u;
    constexpr uint32_t objects=GA2_DISC_IS(EIGOU_1)?0x30u:0x2cu;
    const uint32_t expectedSelector=(mode>0 && mode<3)?1u:0u;
    const uint32_t selector=get32(owner+selectorOff);
    GA2T_CHECK(selector==expectedSelector);
    GA2T_CHECK(get32(owner+flagOff)==0u);
    if(selector!=expectedSelector) return;
    const uint32_t index=get32(owner+8u+4u*selector);
    GA2T_CHECK(index==(selector?(GA2_DISC_IS(EIGOU_1)?5u:2u):0u));
    if(index>5u) return;
    const uint32_t selected=get32(owner+objects+4u*index);
    GA2T_CHECK(selected!=0u);
    if(!selected) return;
    GA2T_CHECK(get32(selected+8u)==1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    const uint32_t other=get32(owner+0x38u);
    GA2T_CHECK(other!=0u);
    if(other) GA2T_CHECK(get32(other+8u)==0u);
#endif
    unsigned calls=0;
    for(const auto &call:stubs().seen) if(call.stub==1u) {
        ++calls;
        GA2T_CHECK(call.a0==selected && call.a1==selected);
    }
    GA2T_CHECK(calls==1u);
}

void prepare(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t36test::seedHeap(kData_Heap_t181, kHeapBlock, kHeapSize);
    // The page callees require an existing scene and its indexed storage.
    std::memset(mem(kScene),0,0x2000u);
    std::memset(mem(kSceneData),0,0x10000u);
    put32(kScene+0x1cu,kSceneData);
    put32(kSceneSlots[GA2_DISC],kScene);
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    initTextureNameCache();
    auto label=[](uint32_t at,const char *str){if(at)std::memcpy(mem(at),str,std::strlen(str)+1u);};
    const unsigned d=GA2_DISC;
    label(kPathCache[d],"cache");label(kPathIndex[d],"index");
    label(kSectionMain[d],"MAIN");label(kSectionExtra[d],"EXTRA");label(kBgSection[d],"BG");
    label(kNestedSection[d],"NEST");label(kNestedKey[d],"BASE");label(kNestedSecond[d],"AXO");label(kNestedThird[d],"AXOB");
    label(kPageSection[d],"PAGE");label(kPageBase[d],"BASE");label(kPageSecond[d],"AXO");label(kPageRecords[d],"RECS");
    label(kExtraPathKey[d],"ROWFILE");label(kRowsSection[d],"ROWS");label(kRowsBase[d],"BASE");label(kRowsSecond[d],"AXO");
    label(kRowsDataSection[d],"DATA");label(kRowsPathKey[d],"PATH");
    put32(kData_Word_FontRefs_t173,1u);
    std::memset(mem(kSelf),0,0x100u);
    put32(kSelf+0x54u,0u);
    installVtableStubs();
    put32(kAllocatorObject,kAllocatorObject);
    put32(kAllocatorObject+4u,kAllocatorObject);
    put32(kManagerSlots[GA2_DISC],kAllocatorObject);
    for(uint32_t address:kC00546Suffixes[GA2_DISC])
        std::memcpy(mem(address),".other",7u);
    if(kFrameworkSlots[GA2_DISC]) {
        std::memset(mem(kFrameworkObject),0,0x100u);
        std::memset(mem(kFrameworkElements),0,0x200u);
        put32(kFrameworkObject+0x24u,kFrameworkElements);
        put32(kFrameworkSlots[GA2_DISC],kFrameworkObject);
    }
    AxlFixedMemPool_Init(gptr<void>(kPools[GA2_DISC]),kPoolStorage,0x400u,0x80u);

    // C00234 resolves its path through Common_FindNamedEntry and parses the bytes read
    // from that named entry. Keep the path and its IDX payload in the same real table.
    const std::string cachePath=guestString(kPathCache[GA2_DISC]);
    const std::string indexPath=guestString(kPathIndex[GA2_DISC]);
    std::string idx="["+guestString(kSectionMain[GA2_DISC])+"]\n#0=-1\n#1=177\n";
    if(kSectionExtra[GA2_DISC]) {
        idx += "["+guestString(kSectionExtra[GA2_DISC])+"]\n#1=17,34,51,68";
#if GA2_DISC_IS(EIGOU_1)
        idx += ",85";
#endif
        idx += "\n"+guestString(kExtraPathKey[d])+"=rowsfile\n";
    }
    idx += "["+guestString(kNestedSection[GA2_DISC])+ "]\n";
    idx += guestString(kNestedKey[GA2_DISC])+"=.zzz\n";
    idx += guestString(kNestedSecond[GA2_DISC])+"=asset.zzz\n";
    if(kNestedThird[GA2_DISC]) idx += guestString(kNestedThird[GA2_DISC])+"=asset.zzz\n";
    const unsigned nestedPaths=GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_1)?14u:(GA2_DISC_IS(MUGEN_2)?2u:(GA2_DISC_IS(EIGOU_1)?1u:3u));
    for(unsigned i=0;i<nestedPaths;++i) idx += "#"+std::to_string(i)+"=tile.zzz\n";

#if GA2_DISC_IS(EIGOU_1)
    // C01111 reads eight primary paths followed by eight optional paths.
    label(0x308540u,"HEAD");
    idx += "[HEAD]\nBASE=\nAXO=asset.zzz\n";
    for(unsigned i=0;i<16u;++i) idx += "#"+std::to_string(i)+"=tile.zzz\n";
#endif
    idx += "["+guestString(kPageSection[GA2_DISC])+"]\n";
    idx += guestString(kPageBase[GA2_DISC])+"=\n"+guestString(kPageSecond[GA2_DISC])+"=tile.zzz\n";
    const unsigned galleryPaths=GA2_DISC_IS(EIGOU_1)?26u:22u;
    for(unsigned i=0;i<galleryPaths;++i) idx += "#"+std::to_string(i)+"=tile.zzz\n";
    idx += "["+guestString(kPageRecords[GA2_DISC])+"]\n"+guestString(kPageRecords[GA2_DISC])+"=rowsfile\n";

    idx += "["+guestString(kRowsSection[GA2_DISC])+"]\n";
    idx += guestString(kRowsBase[GA2_DISC])+"=\n"+guestString(kRowsSecond[GA2_DISC])+"=tile.zzz\n";
    idx += guestString(kSectionMain[d])+"=-1\n";
    idx += guestString(kRowsPathKey[d])+"=rowsfile\n";
    for(unsigned i=0;i<kRowsIndexCount[GA2_DISC];++i) idx += "#"+std::to_string(i)+"=tile.zzz\n";
    idx += "["+guestString(kRowsDataSection[GA2_DISC])+"]\n";
    idx += guestString(kRowsPathKey[GA2_DISC])+"=rowsfile\n";

#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // The original C01139 reads two more texture tables indexed by
    // 10,11 through 80,81 (Eigou 1) or 60,61 (Eigou 2).
    constexpr uint32_t firstTable=GA2_DISC_IS(EIGOU_1)?0x308710u:0x2fb680u;
    constexpr uint32_t groups=GA2_DISC_IS(EIGOU_1)?8u:6u;
    label(firstTable,"TEXA");
    label(firstTable+8u,"TEXB");
    for(uint32_t section:{firstTable,firstTable+8u}) {
        idx += "["+guestString(section)+"]\nBASE=\n";
        for(unsigned group=1;group<=groups;++group)
            for(unsigned i=0;i<2u;++i)
                idx += "#"+std::to_string(group*10u+i)+"=tile.zzz\n";
    }
#endif
    if(kMusicSection[GA2_DISC]) {
        idx += "["+guestString(kMusicSection[GA2_DISC])+"]\n";
        idx += guestString(kMusicBase[GA2_DISC])+"=tile.zzz\n";
        for(uint32_t key:kMusicNodes[GA2_DISC]) idx += guestString(key)+"=tile.zzz\n";
        for(unsigned i=0;i<40u;++i) idx += "#"+std::to_string(i)+"=tile.zzz\n";
        idx += "["+guestString(kMusicRecords[GA2_DISC])+"]\n#0=-1\n";
    }

#if GA2_DISC_IS(EIGOU_1)
    label(0x308670u,"SCORE");
    label(0x308678u,"FIRST");
    label(0x308680u,"SECOND");
    label(0x308688u,"THIRD");
    label(0x308690u,"VALUES");
    idx += "[SCORE]\nBASE=\nFIRST=asset.zzz\nSECOND=asset.zzz\nTHIRD=asset.zzz\n";
    idx += "[VALUES]\nDATA=200\n#0=0\n#1=score\n#2=200\n";
#endif
    idx += "["+guestString(kBgSection[d])+"]\n";
    idx += guestString(kNestedKey[d])+"=\n#0=tile.zzz\n#1=tile.zzz\n";
    idx += "#100=255,128,0\n#101=0,64,255\n";
    const unsigned pairCount=GA2_DISC_IS(EIGOU_1)?6u:3u;
    for(unsigned i=0;i<pairCount;++i)
        idx += "#"+std::to_string(200u+i)+"="+std::to_string(0x1100u+i)+","+std::to_string(0x2200u+i)+"\n";
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    std::memcpy(mem(kNameCache),cachePath.c_str(),cachePath.size()+1u);
    std::memcpy(mem(kNameIndex),indexPath.c_str(),indexPath.size()+1u);
    put32(kData_NamedTables+4u,kHeader);
    put32(kData_NamedTables+8u,kEntries);
    put32(kData_NamedTables+0xcu,kData);
    put32(kData_NamedTables+0x24u,1u);
    constexpr uint32_t idxParts[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
    constexpr uint32_t stringsParts[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
    label(idxParts[d],"parts");
    label(idxParts[d]+0x18u,"MSG%d");
    label(0xb80000u,"BASE");label(0xb80010u,"BASEDIR");label(0xb80020u,"PARTS");
    for(uint32_t i=0;i<3u;++i) put32(stringsParts[d]+i*4u,0xb80000u+i*16u);

    // Keep the main IDX clear of the two nested files as it grows.
    // Common_FindNamedEntry searches cache, index, parts, rowsfile in order.
    put32(kHeader+4u,4u);
    addNamedFile(0,kNameCache,0u,"cache");
    addNamedFile(1,kNameIndex,0x100u,idx);
    addNamedFile(2,idxParts[d],0x2000u,
        "[BASE]\nBASEDIR=base\n[PARTS]\n#0=tile.zzz\n#1=tile.zzz\n[MSG6]\n#0=tile.zzz\n");
    label(kNameRows,"rowsfile");
    std::string records="[EMPTY]\n";
#if GA2_DISC_IS(EIGOU_1)
    // C01115 scans eight sections, then looks up the resource directory.
    label(0x308550u,"%s/%s");
    label(0x308558u,"S%d");
    label(0x308560u,"FILES");
    records += "[S0]\n#0=0\n[FILES]\nBASE=base\n#0=tile.zzz\n";
#elif GA2_DISC_IS(EIGOU_2)
    // C06736 copies the label format even when there are no indexed rows.
    label(0x2fb4c8u,"%s/%s");
    label(0x2fb4e8u,"S%d");
    label(0x2fb4f0u,"LABELS");
    label(0x2fb4f8u,"PRIMARY");
    label(0x2fb508u,"ALT");
    records += "[LABELS]\nBASE=fmt\n[PRIMARY]\nBASE=base\n#0=tile.zzz\n[ALT]\nBASE=base\n";
#endif
    addNamedFile(3,kNameRows,0x2400u,records);
}

void frameCheck(uint32_t sp)
{
    const uint32_t base=sp-kReaderFrameBytes[GA2_DISC];
#if GA2_DISC_IS(ZETTAI)
    for(unsigned i=0;i<7u;++i) GA2T_CHECK(get64(base+0x30u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(base+0x68u)==kReturn);
#elif GA2_DISC_IS(MUGEN_2)
    for(unsigned i=0;i<6u;++i) GA2T_CHECK(get64(base+0x30u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(base+0x60u)==kReturn);
#elif GA2_DISC_IS(EIGOU_1)
    for(unsigned i=0;i<8u;++i) GA2T_CHECK(get64(base+0x50u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(base+0x90u)==kReturn);
    GA2T_CHECK(get32(base+0x98u)==0x3f000014u);
#else
    for(unsigned i=0;i<7u;++i) GA2T_CHECK(get64(base+0x40u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(base+0x78u)==kReturn);
    GA2T_CHECK(get32(base+0x80u)==0x3f000014u);
#endif
}

void modeCase(bool guest,int64_t mode)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
    prepare(e);
    put32(kSelf+0x48u,0u);
    put32(kSelf+0x4cu,0x77777777u);
    const uint32_t sp=get(e.ctx,29u);
    invoke<&C01148>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),mode);
    GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
    frameCheck(sp);
    GA2T_CHECK(get32(kSceneSlots[GA2_DISC])==kScene && get32(kScene+0x1cu)==kSceneData);
    GA2T_CHECK(get32(kSelf)==8u && get32(kSelf+0x20u)==0u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(kSelf+0x1cu)==0u && get32(kSelf+0x24u)==0u);
#else
    GA2T_CHECK(get32(kSelf+0x18u)==0u);
#endif
    GA2T_CHECK(get32(kSelf+4u)!=0u);
    GA2T_CHECK(validPageList(kSelf));
    if(mode==0 || ((GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)) && mode==3)) {
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kSelf+8u)==0u && get32(kSelf+0x14u)==0u && get32(kSelf+0x18u)==0u);
#else
        GA2T_CHECK(get32(kSelf+8u)==0u && get32(kSelf+0x10u)==0u && get32(kSelf+0x14u)==0u);
#endif
    } else if(mode>0 && mode<=2) {
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kSelf+8u)==0u && get32(kSelf+0x0cu)==5u);
        GA2T_CHECK(get32(kSelf+0x14u)==1u && get32(kSelf+0x18u)==0u);
#else
        GA2T_CHECK(get32(kSelf+8u)==0u && get32(kSelf+0x0cu)==2u);
        GA2T_CHECK(get32(kSelf+0x10u)==1u && get32(kSelf+0x14u)==0u);
#endif
    }
    const uint32_t gallery=get32(kSelf+(GA2_DISC_IS(EIGOU_1)?0x3cu:0x30u));
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t topSlot=GA2_DISC_IS(EIGOU_1)?0x30u:0x2cu;
    constexpr uint32_t taskSlot=GA2_DISC_IS(EIGOU_1)?0x78u:0x40u;
    constexpr uint32_t languageSlot=GA2_DISC_IS(EIGOU_1)?0x250u:0x1f0u;
    const uint32_t top=get32(kSelf+topSlot);
    const uint32_t task=get32(top+taskSlot);
    GA2T_CHECK(top!=0u && task!=0u);
    GA2T_CHECK(get32(task+0x48u)==get32(kSelf+4u));
    GA2T_CHECK(get32(task+0x4cu)==kFrameworkElements);
    GA2T_CHECK(get32(task+0x60u)==0xbc0000u && get32(task+0x64u)==0xbc0000u);
    GA2T_CHECK(get32(task+languageSlot)==6u);
    for(unsigned i=0;i<(GA2_DISC_IS(EIGOU_1)?26u:22u);++i)
        GA2T_CHECK(get32(gallery+0x9cu+i*4u)==0xbc0000u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t head=get32(kSelf+0x38u);
    GA2T_CHECK(head!=0u && get32(head+0x98u)==0xbc0000u);
    const uint32_t score=get32(kSelf+0x40u);
    GA2T_CHECK(score!=0u && get32(score+0x50u)==1u && get32(score+0x5cu)==1u);
    GA2T_CHECK(get32(score+0x58u)!=0u && get32(get32(score+0x58u)+0x44u)==200u);
    const uint32_t records=get32(gallery+0x11cu);
    GA2T_CHECK(records!=0u && guestString(records+8u)=="rowsfile");
#else
    const uint32_t records=get32(gallery+0x108u);
    GA2T_CHECK(records!=0u && guestString(records+0x68u)=="fmt");
#endif
#endif
    const uint32_t cache=gallery+(GA2_DISC_IS(EIGOU_1)?0x124u:0x110u);
    const uint32_t block=get32(cache+0x70u);
    GA2T_CHECK(block>=kHeapBlock+0x10u && block<=kHeapBlock+kHeapSize-0x200000u);
    GA2T_CHECK(get32(cache+0x74u)==kData_Heap_t181);
    GA2T_CHECK(get32(cache+0x78u)==cache+0x78u && get32(cache+0x7cu)==cache+0x78u);
    const uint32_t background=GA2_DISC_IS(EIGOU_1)?get32(kSelf+0x48u):get32(kSelf+(GA2_DISC_IS(EIGOU_2)?0x38u:0x3cu));
    GA2T_CHECK(background!=0u);
    GA2T_CHECK(get32(background)==0xbc0000u && get32(background+4u)==0xbc0000u);
    GA2T_CHECK(::ga2::load<uint8_t>(background+8u)==128u && ::ga2::load<uint8_t>(background+9u)==64u && ::ga2::load<uint8_t>(background+10u)==0u);
    GA2T_CHECK(::ga2::load<uint8_t>(background+12u)==0u && ::ga2::load<uint8_t>(background+13u)==32u && ::ga2::load<uint8_t>(background+14u)==128u);
    const unsigned selectedPair=(mode>0 && mode<3)?(GA2_DISC_IS(EIGOU_1)?5u:2u):0u;
    GA2T_CHECK(get32(background+(GA2_DISC_IS(EIGOU_1)?0x40u:0x28u))==0x1100u+selectedPair);
    GA2T_CHECK(get32(background+(GA2_DISC_IS(EIGOU_1)?0x44u:0x2cu))==0x2200u+selectedPair);
#if GA2_DISC_IS(MUGEN_1)
    GA2T_CHECK(get32(kSelf+0x48u)==((17u<<16u)|34u));
#elif GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(kSelf+0x54u)==((17u<<16u)|34u));
    if(mode>0 && mode<3) GA2T_CHECK(get32(kSelf+0x14u)==1u);
#elif GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(get32(kSelf+0x44u)==((17u<<16u)|34u));
#endif
    if(mode==2) GA2T_CHECK(get32(background+(GA2_DISC_IS(EIGOU_1)?0x50u:0x38u))==0xbf800000u);
    else GA2T_CHECK(get32(background+(GA2_DISC_IS(EIGOU_1)?0x50u:0x38u))==0u);
    checkSync(kSelf,mode);
    unsigned pageCall=0;
    while(pageCall<stubs().seen.size() && stubs().seen[pageCall].stub!=0u) ++pageCall;
    const bool hasPageCall=pageCall<stubs().seen.size();
    // The real heap allocates pages and cache; there is no allocator virtual stub.
    GA2T_CHECK(get32(kData_Heap_t181+0x34u)>=0x200000u);
    if(mode==0 || (mode>0 && mode<=2) ||
       ((GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)) && mode==3))
        GA2T_CHECK(hasPageCall);
    if(hasPageCall) {
        // Native callouts reserve 16 bytes. The original uses its existing frame.
        uint32_t gap=kCalloutGap;
#ifdef runNative
        if(guest && ::origcheck::find(reinterpret_cast<void *>(&C01148))) gap=0u;
#endif
        GA2T_CHECK(stubs().seen[pageCall].sp+gap==sp-kReaderFrameBytes[GA2_DISC]);
    }
    if(mode>0 && mode<=2 && hasPageCall) {
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(stubs().seen[pageCall].a1==4u && stubs().seen[pageCall].a2==3u);
        GA2T_CHECK(stubs().seen[pageCall].a3==get32(kSelf+0x30u));
        GA2T_CHECK(stubs().seen.size()>pageCall+1u);
        if(stubs().seen.size()>pageCall+1u)
            GA2T_CHECK(stubs().seen[pageCall+1u].a1==10u && stubs().seen[pageCall+1u].a2==0u);
#else
        GA2T_CHECK(stubs().seen[pageCall].a0==get32(kSelf+0x2cu));
        GA2T_CHECK(stubs().seen[pageCall].a1==5u);
        // The selected page index is 2, but the action argument varies by disc.
        constexpr uint32_t expectedArgument[]{6u,6u,1u,3u,2u};
        GA2T_CHECK(stubs().seen[pageCall].a2==expectedArgument[GA2_DISC]);
        GA2T_CHECK(stubs().seen[pageCall].a3==(static_cast<uint32_t>(mode)^2u));
        GA2T_CHECK(stubs().seen.size()>pageCall+1u);
        if(stubs().seen.size()>pageCall+1u)
            GA2T_CHECK(stubs().seen[pageCall+1u].a1==11u && stubs().seen[pageCall+1u].a2==0u);
#endif
    }
#if GA2_DISC_IS(EIGOU_1)
    if(mode==3 && hasPageCall) {
        bool foundAction=false;
        for(const auto &call:stubs().seen)
            if(call.stub==0u && call.a1==4u && call.a2==4u) foundAction=true;
        GA2T_CHECK(foundAction);
    }
#endif
}
}

int runW727C01148()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        modeCase(guest,0);
        modeCase(guest,1);
        modeCase(guest,2);
        modeCase(guest,3);
        modeCase(guest,-1);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW727C01148);
}
GA2_END_DISC_NS
