#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00980000u, openGame=0x009a0000u, cgGame=0x009a1000u;
constexpr uint32_t openList=0x009a2000u, cgManager=0x009a3000u, vector=0x009a4000u;
constexpr uint32_t path=0x00950000u, name=0x00950100u, header=0x00950200u, entryName=0x00950300u;
constexpr uint32_t data=0x00950400u, callback=0x00950500u, node=0x00951000u, owner=0x00950700u, array=0x00950900u;
constexpr uint32_t gameGlobal[5]={0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t managerOffset[5]={0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t openManagerSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t fixedPool[5]={0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t entryPc[5]={0x000000u, 0x18e9c8u, 0x000000u, 0x193fd8u, 0x18f528u};
constexpr uint32_t listOffset[5]={0x0u, 0x9f8u, 0x0u, 0xb00u, 0x9f8u};
constexpr uint32_t outputOffset[5]={0x0u, 0xa10u, 0x0u, 0xb18u, 0xa10u};
constexpr uint32_t selectOffset[5]={0x0u, 0x8fcu, 0x0u, 0xa04u, 0x8fcu};
constexpr uint32_t suffixes[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}
};
uint32_t rd32(uint32_t p) { uint32_t x; std::memcpy(&x,mem(p),4); return x; }
float rdF(uint32_t p) { float x; std::memcpy(&x,mem(p),4); return x; }
void textAt(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void wrF(uint32_t p,float x) { std::memcpy(mem(p),&x,4); }
void seed(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); stubs().reset();
    textAt(path,"folder/file.bin"); textAt(name,"folder/file.bin");
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entryName); put32(kData_NamedTables+0x0cu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); put32(entryName,name); put32(entryName+8u,65u);
    put32(openManagerSlot[GA2_DISC],callback); put32(callback,0x00950600u); put32(callback+4u,stubAddress(0)); put32(callback+8u,stubAddress(1));
    AxlFixedMemPool_Init(gptr<void>(fixedPool[GA2_DISC]),node,0x80u,0x80u);
    stubs().results[0]={owner,array};
    for(unsigned i=0;i<5u;++i) textAt(suffixes[GA2_DISC][i],".other");
    textAt(suffixes[GA2_DISC][0],".bin");
    put32(openList,openList); put32(openList+4u,openList);
    put32(gameGlobal[GA2_DISC],openGame); put32(openGame+managerOffset[GA2_DISC],openList);
    put32(kData_GamePtr_2cca6c,cgGame); put32(cgGame+managerOffset[GA2_DISC],cgManager);
    std::memset(mem(self),0,0xc00u); std::memset(mem(vector),0,0x100u); std::memset(mem(cgManager),0,0x100u);
    put32(cgManager,cgManager); put32(cgManager+4u,cgManager);
    const uint32_t target=self+listOffset[GA2_DISC];
    put32(target+4u,vector); put32(target+8u,vector); put32(target+0x0cu,vector+4u); put32(target+0x10u,0u); put32(target+0x1cu,0xffffffffu);
    put32(owner+8u,0u); wrF(data+0x3cu,12.0f); wrF(owner+0x40u,21.0f); wrF(owner+0x4cu,28.0f); wrF(owner+0x50u,43.0f);
    const uint32_t selection=self+selectOffset[GA2_DISC], selectedVector=0x009a5000u, selected=0x009a6000u;
    put32(selection+4u,selectedVector); put32(selection+0x10u,2u); put32(selectedVector+8u,selected);
    put32(vector,selected); put32(target+8u,vector+4u); put32(target+0xcu,vector+8u);
    put32(selectedVector+8u,owner);
    put32(selected+8u,0u); wrF(selected+0x3cu,2.0f); wrF(selected+0x40u,3.0f); wrF(selected+0x4cu,22.0f); wrF(selected+0x50u,14.0f);
}
void run(bool guest) {
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return; seed(e);
    const uint32_t sp=get(e.ctx,29u);
    invoke<&C02198>(e,guest,entryPc[GA2_DISC],gptr<void>(self),gptr<const char>(path),0x25u);
    GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
    const uint32_t target=self+listOffset[GA2_DISC];
    GA2T_CHECK(rd32(target+8u)==vector+8u && rd32(target+0x1cu)==0xfffffffeu);
    GA2T_CHECK(rd32(vector)==0x009a6000u && rd32(vector+4u)==node && rd32(node+0x0cu)==0x25u+14u);
    GA2T_CHECK(rdF(self+outputOffset[GA2_DISC]-4u)==-5.5f);
    GA2T_CHECK(rdF(self+outputOffset[GA2_DISC])==17.5f);
    GA2T_CHECK(rdF(owner+0x3cu)==12.0f && rdF(owner+0x50u)==43.0f);
    GA2T_CHECK(rdF(0x009a6000u+0x3cu)==2.0f);
    GA2T_CHECK(get64(sp-0x20u)==pattern(16u) && get64(sp-0x18u)==pattern(17u));
    GA2T_CHECK(get64(sp-0x10u)==pattern(18u) && get64(sp-0x08u)==kReturn);
}
}
int runW592C02198() { const int b=::ga2test::counters().failures; run(false); run(true); return ::ga2test::counters().failures-b; }
GA2T_REGISTER(runW592C02198);
}
GA2_END_DISC_NS
#endif
