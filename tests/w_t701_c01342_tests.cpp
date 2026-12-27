#include "ga2/data_addr_n4_a.h"
#include "w_t181_support.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/types/CIdxRead.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t self=0x00950000u;
constexpr uint32_t entries[5]={0x001508e0u,0x00154398u,0x00151190u,0x00156080u,0x00154fc0u};
constexpr uint32_t managerSlots[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t sectionParts[5]={0x2de1a0u,0x2facf0u,0x2dfd50u,0x3090e0u,0x2fc000u};
constexpr uint32_t sectionFiles[5]={0x2de1a8u,0x2facf8u,0x2dfd58u,0x3090e8u,0x2fc008u};
constexpr uint32_t sectionFiles2[5]={0,0x2fad08u,0,0x3090f8u,0x2fc018u};
constexpr uint32_t sectionRows[5]={0x2de1b8u,0x2fad10u,0x2dfd68u,0x309100u,0x2fc020u};
constexpr uint32_t baseKeys[5]={0x2de1b0u,0x2fad00u,0x2dfd60u,0x3090f0u,0x2fc010u};
constexpr uint32_t fallback[5]={0x2de1c8u,0x2fad20u,0x2dfd78u,0x309110u,0x2fc030u};
constexpr uint32_t rowOffsets[5]={0x14cu,0x1e8u,0x14cu,0x1b4u,0x1ecu};
constexpr uint32_t rowStrides[5]={0xc0u,0xe0u,0xc0u,0xe0u,0xe0u};
constexpr uint32_t rowCounts[5]={12u,11u,12u,11u,11u};
constexpr uint32_t rowCells[5]={6u,7u,6u,7u,7u};
constexpr uint32_t rowSteps[5]={10u,7u,10u,7u,7u};
constexpr uint32_t indexPath701=0x00650000u, indexHeader701=0x00651000u;
constexpr uint32_t indexEntries701=0x00652000u, indexBytes701=0x00653000u;
std::string textAt(uint32_t p) {
    std::string s;
    for(uint32_t i=0;i<128u;++i) { const char c=static_cast<char>(load<uint8_t>(p+i)); if(!c) break; s.push_back(c); }
    return s;
}
std::string guestString(uint32_t p) {
    std::string s;
    for(uint32_t i=0;i<64u;++i) { const char c=static_cast<char>(load<uint8_t>(p+i)); if(!c) break; s.push_back(c); }
    return s;
}
void installIndexFile(const std::string &text) {
    std::memcpy(mem(indexPath701),"c01342-fixture.idx",19u);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,indexHeader701);
    put32(kData_NamedTables+8u,indexEntries701);
    put32(kData_NamedTables+0x0cu,indexBytes701);
    put32(kData_NamedTables+0x24u,1u);
    put32(indexHeader701+4u,1u);
    put32(indexEntries701,indexPath701);
    put32(indexEntries701+4u,0u);
    put32(indexEntries701+8u,static_cast<uint32_t>(text.size()));
    put32(indexEntries701+0x0cu,0u);
    std::memcpy(mem(indexBytes701),text.data(),text.size());
}
void run(bool guest, bool cached=false) {
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();strtodenv::seedDivisionTables();
    t181test::seedDefaultHeap();
    auto setName=[](uint32_t at,const char *text){std::memcpy(mem(at),text,std::strlen(text)+1u);};
    setName(sectionParts[GA2_DISC],"PARTS");setName(sectionFiles[GA2_DISC],"IMAGES");
    if(sectionFiles2[GA2_DISC]) setName(sectionFiles2[GA2_DISC],"EXTRA");
    setName(sectionRows[GA2_DISC],"ROWS");setName(baseKeys[GA2_DISC],"BASE");
    setName(fallback[GA2_DISC],"default");
    put32(kData_NodeList_7fb700,0x99001cu);put32(0x99001cu,kData_NodeList_7fb700);
    setName(0x990034u,"atlas");put32(0x990018u,0u);
    std::string images;
    for(uint32_t i=0;i<9;++i)images+="#"+std::to_string(i)+"=atlas.zzz\n";
    std::string indexText;
    indexText += "["+textAt(sectionParts[GA2_DISC])+ "]\n#0=" + (cached ? "atlas.bin\n" : "unused.unsupported\n");
    indexText += "["+textAt(sectionFiles[GA2_DISC])+ "]\n"+textAt(baseKeys[GA2_DISC])+"=root/\n"+images;
    if(sectionFiles2[GA2_DISC])
        indexText += "["+textAt(sectionFiles2[GA2_DISC])+ "]\n"+textAt(baseKeys[GA2_DISC])+"=root/\n"+images;
    indexText += "["+textAt(sectionRows[GA2_DISC])+ "]\n#0=material-A\n#2=material-C\n";
    installIndexFile(indexText);
    std::memset(mem(t44idx::kReader),0,0x18u);
    const uint32_t parsed=invoke<&C00234>(env,guest,kAddr_C00234,gptr<void>(t44idx::kReader),
                                          gptr<const char>(indexPath701),0ull);
    GA2T_CHECK(parsed==3u+(sectionFiles2[GA2_DISC]?1u:0u));
    GA2T_CHECK((get32(t44idx::kReader+4u)&1u)!=0u && get32(t44idx::kReader+0xcu)!=0u);

    std::memset(mem(self),0xcc,0x1000u);
    put32(self,0x00960000u);
    put32(managerSlots[GA2_DISC],0x00961000u);
    // A cached texture creates a root with no child 0x5a. Losing the root
    // would leave the scene unable to release its own node at teardown.
    constexpr uint32_t node=0x00971000u, list=0x00960000u;
    constexpr uint32_t textureSuffix[]{0x2da2e0u,0x2f6af0u,0x2dbe60u,0x304d70u,0x2f7bf0u};
    if(cached) {
        setName(textureSuffix[GA2_DISC],".bin");
        put32(list,list);
        put32(list+4u,list);
        put32(0x990020u,kData_NodeList_7fb700);
        put16(0x990054u,640u);
        put16(0x990056u,480u);
        AxlFixedMemPool_Init(gptr<void>(managerSlots[GA2_DISC]+8u),node,0x80u,0x80u);
    }
    const uint32_t stack=get(env.ctx,29u);
    invoke<&C01342>(env,guest,entries[GA2_DISC],gptr<void>(self),gptr<::ga2::types::CIdxRead>(t44idx::kReader));

    const uint32_t row=self+rowOffsets[GA2_DISC];
    const auto partWasCleared=[&](uint32_t offset) { GA2T_CHECK(get32(self+offset)==0u); };
    if(cached) { GA2T_CHECK(get32(list)==node); GA2T_CHECK(get32(node+0x28u)==0x990000u); }
    else partWasCleared(4u);
    if(GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)) {
        for(uint32_t i=0;i<5u;++i) { partWasCleared(0x08u+4u*i); partWasCleared(0x1cu+4u*i); partWasCleared(0x30u+4u*i); }
        for(uint32_t i=0;i<(GA2_DISC_IS(ZETTAI)?10u:3u);++i) partWasCleared((GA2_DISC_IS(ZETTAI)?0x44u:0x60u)+4u*i);
        partWasCleared(0x110u); partWasCleared(0x118u);
    } else if(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)) {
        for(uint32_t i=0;i<6u;++i) {
            for(uint32_t off:{0x08u,0x20u,0x38u,0x50u}) partWasCleared(off+4u*i);
            for(uint32_t off:{0x68u,0x80u,0x98u,0xb0u}) partWasCleared(off+4u*i);
        }
        for(uint32_t i=0;i<9u;++i) partWasCleared(0xc8u+4u*i);
        for(uint32_t i=0;i<0x25u;++i) partWasCleared(0xecu+4u*i);
        partWasCleared(0x188u); partWasCleared(0x18cu); partWasCleared(0x1a0u);
    } else {
        for(uint32_t off:{0x08u,0x0cu,0x10u,0x14u,0x18u,0x1cu,0x20u,0x68u,0x8cu,0x90u,0x140u,0x144u,0x148u,0x14cu,0x150u,0x154u,0x158u,0x168u}) partWasCleared(off);
        for(uint32_t i=0;i<5u;++i) GA2T_CHECK(get32(self+0x16cu+4u*i)==0x990000u);
        for(uint32_t i=0;i<6u;++i) GA2T_CHECK(get32(self+0x198u+4u*i)==0x990000u);
        for(uint32_t i=0;i<0x24u;++i) partWasCleared(0x94u+4u*i);
    }
    GA2T_CHECK(guestString(row)=="material-A");
    GA2T_CHECK(guestString(row+0x20u)=="material-A");
    GA2T_CHECK(guestString(row+0x40u)=="material-C");
    const uint32_t emptyRow=row+rowStrides[GA2_DISC];
    GA2T_CHECK(guestString(emptyRow)==textAt(fallback[GA2_DISC]));
    GA2T_CHECK(get32(self+4u)==(cached?node:0u));
    GA2T_CHECK(get(env.ctx,29u)==stack && get(env.ctx,31u)==kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW701C01342() {
    const int before=::ga2test::counters().failures;
    run(false);
    run(true);
    run(false,true);
    run(true,true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW701C01342);
}
GA2_END_DISC_NS
