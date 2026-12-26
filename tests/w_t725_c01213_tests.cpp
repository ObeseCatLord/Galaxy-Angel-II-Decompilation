#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0x147720u,0x14a498u,0x147fc8u,0x14b7c8u,0x14b060u};
constexpr uint32_t kFirstSection[5]={0x2dd8f0u,0x2fa358u,0x2df4a0u,0x3086d8u,0x2fb648u};
constexpr uint32_t kFirstKey[5]={0x2dd6d8u,0x2fa148u,0x2df2d8u,0x3083b8u,0x2fb478u};
constexpr uint32_t kSecondKey[5]={0x2dd758u,0x2fa1c8u,0x2df308u,0x3083c8u,0x2fb4b8u};
constexpr uint32_t kDataSection[5]={0x2dd900u,0x2fa338u,0x2df4b0u,0x308450u,0x2fb628u};
constexpr uint32_t kPathKey[5]={0x2dd910u,0x2fa368u,0x2df4c0u,0x3086e8u,0x2fb658u};
constexpr uint32_t kIntKey[5]={0x2dd8f8u,0x2fa360u,0x2df4a8u,0x3086e0u,0x2fb650u};
constexpr uint32_t kTextureCount[5]={6u,10u,6u,10u,10u};
constexpr uint32_t kMainPart[5]={0x18u,0x1cu,0x18u,0x1cu,0x1cu};
constexpr uint32_t kSortedName[5]={0x286288u,0x2a20e8u,0x287d48u,0x2af038u,0x2a3168u};
constexpr uint32_t kSortedNode[5]={0x20u,0x24u,0x20u,0x24u,0x24u};
constexpr uint32_t kRowData[5]={0x64u,0xe8u,0x64u,0xe8u,0xe8u};
constexpr uint32_t kSecondaryData[5]={0x58u,0xd8u,0x58u,0xf8u,0xd8u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kPoolAddr[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kManager=0x00971000u, kSelf=0x00970000u;
constexpr uint32_t kFixedPool=0x00990000u, kScene=0x009a0000u, kIndexedScene=0x009b0000u;
constexpr uint32_t kCacheHeader=0x00a20000u, kCacheEntry=0x00a20100u, kCacheData=0x00a30000u;
constexpr uint32_t kCachePath=0x00a40000u;

std::string textAt(uint32_t p)
{
    std::string s;
    for(uint32_t i=0;i<96u;++i) {
        const char c=static_cast<char>(load<uint8_t>(p+i));
        if(c==0) break;
        s.push_back(c);
    }
    return s;
}
void putText(uint32_t p,const std::string &s)
{
    std::memcpy(mem(p),s.c_str(),s.size()+1u);
}
void seedNamedFile(bool present)
{
    std::memset(mem(kData_NamedTables),0,0x140u);
    std::memset(mem(kCacheHeader),0,0x40u);
    std::memset(mem(kCacheEntry),0,0x40u);
    if(!present) return;
    const std::string path="unhandled.zzz";
    const std::string contents="[ROWS]\n#0=0,0,5,6\n";
    putText(kCachePath,path);
    putText(kCacheData,contents);
    put32(kData_NamedTables+4u,kCacheHeader);
    put32(kData_NamedTables+8u,kCacheEntry);
    put32(kData_NamedTables+0x0cu,kCacheData);
    put32(kData_NamedTables+0x24u,1u);
    put32(kCacheHeader+4u,1u);
    put32(kCacheEntry,kCachePath);
    put32(kCacheEntry+8u,static_cast<uint32_t>(contents.size()));
}

void run(bool guest,bool cacheHit)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t181test::seedDefaultHeap();
    t44idx::setupLibc();strtodenv::seedDivisionTables();
    // C01213 tail-forwards into C01139, whose sorted-node allocation uses this disc pool.
    AxlFixedMemPool_Init(gptr<void>(kPoolAddr[GA2_DISC]),0x00aa0000u,0x400u,0x80u);
    AxlFixedMemPool_Init(::ga2::gptr<void>(kPoolAddr[GA2_DISC]),kFixedPool,0x400u,0x80u);
    seedNamedFile(cacheHit);
    putText(kFirstSection[GA2_DISC],"FIRST");putText(kFirstKey[GA2_DISC],"BASE");
    putText(kSecondKey[GA2_DISC],"BG");putText(kDataSection[GA2_DISC],"DATA");
    putText(kPathKey[GA2_DISC],"PATH");putText(kIntKey[GA2_DISC],"N");
    uint32_t link=kData_NodeList_7fb700;
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i){
        const uint32_t node=0xbc0000u+i*0x100u;
        put32(link,node+0x1cu);put32(node+0x18u,2u);
        putText(node+0x34u,"texture_"+std::to_string(i));
        link=node+0x1cu;
    }
    put32(link,kData_NodeList_7fb700);

    const std::string firstKey=textAt(kFirstKey[GA2_DISC]);
    const std::string secondKey=textAt(kSecondKey[GA2_DISC]);
    const std::string intKey=textAt(kIntKey[GA2_DISC]);
    const std::string pathKey=textAt(kPathKey[GA2_DISC]);
    std::vector<t44idx::Entry> firstRows{{firstKey,"prefix/"},{secondKey,"background.zzz"},
        {intKey,"7"},{pathKey,"unhandled.zzz"}};
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i)
        firstRows.emplace_back("#"+std::to_string(i),"texture_"+std::to_string(i)+".tga");
    t44idx::buildTable({{textAt(kFirstSection[GA2_DISC]),firstRows},
                        {textAt(kDataSection[GA2_DISC]),{{pathKey,"unhandled.zzz"}}}});

    // C00546 first checks this global manager slot; C00581's unsupported .zzz path then exits before node creation.
    put32(kPoolAddr[GA2_DISC]-8u,kManager);
    put32(kManager,kManager);
    put32(kManager+4u,kManager);
    std::memset(mem(kSelf),0,0x300u);
    put32(kSelf+4u,kManager);
    put32(kSelf+0x38u,0x005a0041u);

    // Reuse an initialized scene with a valid +0x1c data pointer. This keeps the fixture on C01139's row setup paths
    // without entering C00986's unrelated game-wide initialization graph.
    std::memset(mem(kScene),0,0x2000u);
    put32(kScene+0x1cu,kIndexedScene);
    put32(kSceneSlot[GA2_DISC],kScene);
    const uint32_t finalCount=(GA2_DISC==0u || GA2_DISC==2u)?0x40u:0xe0u;
    put32(kSelf+finalCount,0u);
    put32(kSelf+(GA2_DISC==0u || GA2_DISC==2u?0x44u:0xe4u),0u);

    const uint32_t oldSp=get(e.ctx,29u);
    (void)invoke<&C01213>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),0x970000u,gptr<void>(kManager),gptr<::ga2::types::CIdxRead>(t44idx::kReader));
    constexpr uint32_t expected[]={0x2d4618u,0x2f0c68u,0x2d6118u,0x2fed68u,0x2f1d28u};
    GA2T_CHECK(get32(kSelf)==0x970000u && get32(kSelf+4u)==kManager);
    GA2T_CHECK(get32(kSelf+8u)==0u && get32(kSelf+12u)==0u);
    GA2T_CHECK(get32(kSelf+16u)==expected[GA2_DISC]);

    GA2T_CHECK(e.preserved());
    GA2T_CHECK(get(e.ctx,29u)==oldSp);
    GA2T_CHECK(load<uint32_t>(kSelf+0x14u)==7u);
    GA2T_CHECK(load<uint32_t>(kSelf+kMainPart[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kSelf+kSortedNode[GA2_DISC])!=0u);
    const uint32_t sorted=load<uint32_t>(kSelf+kSortedNode[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(sorted+8u)==3u);
    GA2T_CHECK(load<uint32_t>(sorted+0x78u)==kSortedName[GA2_DISC] && load<uint32_t>(sorted+0x7cu)==kSelf);
    // C00234 loads and parses the cached file; this caller never opens a section on its temporary reader,
    // so GetStrPtrFromIdx takes the native no-section path and the row allocations stay null.
    GA2T_CHECK(load<uint32_t>(kSelf+kRowData[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kSelf+kSecondaryData[GA2_DISC])==0u);
    GA2T_CHECK((load<uint32_t>(t44idx::kReader+4u)&2u)==0u);
    GA2T_CHECK(load<uint32_t>(kSceneSlot[GA2_DISC])==kScene);
    if(cacheHit) {
        GA2T_CHECK(load<uint32_t>(kCacheEntry+8u)==18u);
        GA2T_CHECK(load<uint32_t>(kCacheEntry)==kCachePath);
    } else {
        GA2T_CHECK(load<uint32_t>(kCacheEntry+8u)==0u);
    }
}
}}
namespace tests {
int runW725C01213()
{
    const int before=::ga2test::counters().failures;
    run(false,true);
    run(true,true);
    run(false,false);
    run(true,false);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW725C01213);
}
GA2_END_DISC_NS
