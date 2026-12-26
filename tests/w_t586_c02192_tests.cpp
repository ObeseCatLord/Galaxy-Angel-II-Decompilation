#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00980000u, path=0x00950000u, name=0x00950100u, header=0x00950200u, entry=0x00950300u, data=0x00950400u;
constexpr uint32_t cb=0x00950500u, node=0x00951000u, owner=0x00950700u, array=0x00950900u, game=0x009a0000u, list=0x009a1000u, vector=0x009a2000u;
constexpr uint32_t kSlots[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kPools[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kGlobal[5]={0u,0x2e8fbcu,0u,0x2f7070u,0x2ea06cu};
constexpr uint32_t kMgrOff[5]={0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t kTarget[5]={0u,0x920u,0u,0xa28u,0x920u};
constexpr uint32_t kGeometry[5]={0u,0x934u,0u,0xa3cu,0x934u};
constexpr uint32_t kEntryPc[5]={0u,0x18e508u,0u,0x193b18u,0x18f068u};
constexpr uint32_t kSuffix[5][5]={{0x2da3a8u,0x2da3b0u,0x2da2e0u,0x2da300u,0x2da308u},{0x2f6bb8u,0x2f6bc0u,0x2f6af0u,0x2f6b10u,0x2f6b18u},{0x2dbf28u,0x2dbf30u,0x2dbe60u,0x2dbe80u,0x2dbe88u},{0x304e38u,0x304e40u,0x304d70u,0x304d90u,0x304d98u},{0x2f7cb8u,0x2f7cc0u,0x2f7bf0u,0x2f7c10u,0x2f7c18u}};
uint64_t read64(uint32_t p) { uint64_t v; std::memcpy(&v,mem(p),sizeof(v)); return v; }
void text(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void fixture(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); stubs().reset();
    text(path,"folder/file.bin"); text(name,"folder/file.bin");
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry); put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); put32(entry,name); put32(entry+8u,65u);
    put32(kSlots[GA2_DISC],cb); put32(cb,0x00950600u); put32(cb+4u,stubAddress(0)); put32(cb+8u,stubAddress(1));
    AxlFixedMemPool_Init(gptr<void>(kPools[GA2_DISC]),node,0x80u,0x80u); stubs().results[0]={owner,array};
    for(unsigned i=0;i<5u;++i) text(kSuffix[GA2_DISC][i],".other"); text(kSuffix[GA2_DISC][0],".bin");
    put32(kGlobal[GA2_DISC],game); put32(game+kMgrOff[GA2_DISC],list); put32(kData_GamePtr_2cca6c,game);
    std::memset(mem(self),0,0xb00u);
    const uint32_t target=self+kTarget[GA2_DISC]; put32(target+4u,vector); put32(target+8u,vector); put32(target+0xcu,vector+4u); put32(target+0x1cu,0xffffffffu);
    std::memset(mem(vector),0,0x20u); std::memset(mem(list),0,0x100u);
    put32(list,list); put32(list+4u,list);
}
void caseRun(bool guest,bool supported) {
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return; fixture(e);
    const uint32_t sp=get(e.ctx,29u), target=self+kTarget[GA2_DISC];
    // A type 4 node leaves the rectangle scratch space untouched.
    std::memset(mem(sp-0x40u),0,16u);
    const uint64_t s0=static_cast<uint64_t>(_mm_cvtsi128_si64(e.ctx.r[16])), ra=static_cast<uint64_t>(_mm_cvtsi128_si64(e.ctx.r[31]));
    constexpr uint32_t pc[5]={0u,0x18e508u,0u,0x193b18u,0x18f068u};
    invoke<&Game_OpenCgListSetScaledRect_C02192>(e,guest,pc[GA2_DISC],gptr<void>(self),gptr<const char>(path),0x25u);
    GA2T_CHECK(get(e.ctx,29u)==sp && e.preserved());
    GA2T_CHECK(read64(sp-0x30u)==s0); GA2T_CHECK(read64(sp-0x10u)==ra);
    GA2T_CHECK(get32(target+8u)==vector+4u && get32(target+0x1cu)==0xfffffffeu);
    if(supported) {
       GA2T_CHECK(get32(vector)==node && get32(node+0xcu)==0x25u+0xbu);
       GA2T_CHECK(get32(node+8u)==4u);
       GA2T_CHECK(get32(list)==node && get32(list+4u)==node);
       GA2T_CHECK(get32(self+kGeometry[GA2_DISC])==0u);
    } else { GA2T_CHECK(get32(vector)==0u); }
}
}
int runW586C02192() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) caseRun(guest,true); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW586C02192);
}
GA2_END_DISC_NS
#endif
