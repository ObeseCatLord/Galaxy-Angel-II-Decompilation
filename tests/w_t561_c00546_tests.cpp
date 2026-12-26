#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kList=0x00960000u,kPath=0x00950000u,kName=0x00950100u;
constexpr uint32_t kHeader=0x00950200u,kEntry=0x00950300u,kData=0x00950400u;
constexpr uint32_t kCallback=0x00950500u,kNode=0x00951000u,kOwner=0x00950700u,kArray=0x00950900u;
constexpr uint32_t kManager[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kPool[5]={0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t kEntryPc[5]={0x0011f698u,0x0011f8b0u,0x0011f718u,0x0011f8b0u,0x0011f8b0u};
constexpr uint32_t kAfter36[5]={0x0011e914u,0x0011eb2cu,0x0011e994u,0x0011eb2cu,0x0011eb2cu};
constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kStack=0x01fc0000u; constexpr unsigned d=GA2_DISC;
void text(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void reset(Env &e,unsigned which){
 clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); stubs().reset();
 text(kPath,"folder/file.bin"); text(kName,"folder/file.bin");
 std::memset(mem(kData_NamedTables),0,8u*0x28u);
 put32(kData_NamedTables+4u,kHeader); put32(kData_NamedTables+8u,kEntry);
 put32(kData_NamedTables+0x0cu,kData); put32(kData_NamedTables+0x24u,1u);
 put32(kHeader+4u,1u); put32(kEntry,kName); put32(kEntry+8u,65u);
 put32(kManager[d],kCallback); put32(kCallback,0x00950600u);
 put32(kCallback+4u,stubAddress(0)); put32(kCallback+8u,stubAddress(1));
 AxlFixedMemPool_Init(gptr<void>(kPool[d]),kNode,0x80u,0x80u);
 stubs().results[0]={kOwner,kArray};
 put32(kList,kList); put32(kList+4u,kList);
 for(unsigned i=0;i<5;i++) text(kSuffix[d][i],".other");
 if (which < 5u) text(kSuffix[d][which],".bin");
}
void supported39(bool guest,unsigned which){
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
 reset(e,which);
 const auto r=invoke<&C00546>(e,guest,kEntryPc[d],gptr<void>(kList),gptr<const char>(kPath),0u,17u);
 GA2T_CHECK(r==kNode); GA2T_CHECK(get32(kList)==kNode && get32(kNode)==kList);
 GA2T_CHECK(get32(kNode+0x0cu)==17u && get32(kNode+8u)==4u);
 GA2T_CHECK(stubs().seen.size()==2u);
 if(!stubs().seen.empty()){
   const auto &call=stubs().seen[0]; const uint32_t nativeSp=static_cast<uint32_t>(call.sp)+(call.ra==0x10u?kCalloutGap:0u);
   GA2T_CHECK(nativeSp==kStack-0x2a0u); GA2T_CHECK(get64(nativeSp+0x138u)==kAfter36[d]);
 }
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && get64(kStack-8u)==kReturn);
 GA2T_CHECK(!guest || e.preserved());
}
void cachedTexture(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    reset(e, 2u);
    constexpr uint32_t texture = 0x00970000u;
    text(texture + 0x34u, "file");
    put32(texture + 0x18u, 3u);
    put32(kData_NodeList_7fb700, texture + 0x1cu);
    put32(texture + 0x1cu, kData_NodeList_7fb700);
    put32(texture + 0x20u, kData_NodeList_7fb700);
    put16(texture + 0x54u, 640u);
    put16(texture + 0x56u, 480u);
    const auto call = [&]() {
        return invoke<&C00546>(e, guest, kEntryPc[d], gptr<void>(kList),
                               gptr<const char>(kPath), 0u, 12u);
    };
    GA2T_CHECK(call() == kNode);
    GA2T_CHECK(get32(kList) == kNode && get32(kList + 4u) == kNode);
    GA2T_CHECK(get32(kNode) == kList && get32(kNode + 4u) == kList);
    GA2T_CHECK(get32(kNode + 0xcu) == 12u && get32(kNode + 0x28u) == texture);
    GA2T_CHECK(get32(texture + 0x18u) == 4u);
    GA2T_CHECK(get32(kNode + 0x4cu) == 0x44200000u && get32(kNode + 0x50u) == 0x43f00000u);
    GA2T_CHECK(get32(kNode + 0x44u) == 0x43a00000u && get32(kNode + 0x48u) == 0x43700000u);
    GA2T_CHECK(::t115test::get(e.ctx, 29u) == kStack && get64(kStack - 8u) == kReturn);
    GA2T_CHECK(e.preserved());
    // The single pool slot is now taken. Failure must leave the list and reference count intact.
    GA2T_CHECK(call() == 0u);
    GA2T_CHECK(get32(kList) == kNode && get32(kList + 4u) == kNode);
    GA2T_CHECK(get32(texture + 0x18u) == 4u && stubs().seen.empty());
    GA2T_CHECK(e.preserved());
}
void rejected(bool guest,unsigned which){
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
 reset(e,which); if(which==6u) { std::memset(mem(kPath), 'x', 128u); mem(kPath)[128]=0; }
 // Exercise both unsupported table entries, a miss, and an oversized basename.
 const auto r=invoke<&C00546>(e,guest,kEntryPc[d],gptr<void>(kList),gptr<const char>(kPath),5u,17u);
 GA2T_CHECK(r==0u); GA2T_CHECK(get32(kList)==kList && get32(kList+4u)==kList);
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && get64(kStack-8u)==kReturn);
 GA2T_CHECK(!guest || e.preserved());
}
}
int runW561C00546(){
 const int before=::ga2test::counters().failures;
 for(bool guest:{false,true}){supported39(guest,0u);supported39(guest,1u);cachedTexture(guest);for(unsigned i=3;i<=6;++i) rejected(guest,i);}
 return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW561C00546);
}
GA2_END_DISC_NS
