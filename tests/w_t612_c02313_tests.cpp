#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t self=0x00980000u,openGame=0x009a0000u,cgGame=0x009a1000u,openList=0x009a2000u,cgManager=0x009a3000u;
constexpr uint32_t vector=0x009a4000u,path=0x00950000u,name=0x00950100u,header=0x00950200u,entryName=0x00950300u,data=0x00950400u;
constexpr uint32_t callback=0x00950500u,node=0x00951000u,owner=0x00950700u,array=0x009a9000u,desc=owner,parts=array;
constexpr uint32_t entry[5]={0x18b8d8u,0x198e58u,0x18d378u,0x19e5b8u,0x1999e0u};
constexpr uint32_t tableAddr[5]={0x002cd2b0u,0x002e97e8u,0x002cedd0u,0x002f7898u,0x002ea898u};
constexpr uint32_t gameGlobal[5]={0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t listOff[5]={0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t openSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t fixedPool[5]={0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t suffixes[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
void textAt(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void postCallback(unsigned,R5900Context*){
 put32(tableAddr[GA2_DISC]+2u*4u,0x11223344u);put32(tableAddr[GA2_DISC]+7u*4u,0x55667788u);
 put32(desc+0x14u,8u);
 for(uint32_t i=0;i<8u;++i){textAt(desc+0x18u+i*0x40u,"RESERVE");put32(desc+i*0x40u+0x44u,i);const uint32_t part=0x009aa000u+i*0x100u;put32(parts+i*4u,part);put32(part+8u,0u);put32(part+0x78u,0xdead0000u+i);put32(part+0x7cu,0xbeef0000u+i);}
}
void seed(Env&e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();textAt(path,"folder/file.bin");textAt(name,"folder/file.bin");
 std::memset(mem(kData_NamedTables),0,8u*0x28u);put32(kData_NamedTables+4u,header);put32(kData_NamedTables+8u,entryName);put32(kData_NamedTables+0x0cu,data);put32(kData_NamedTables+0x24u,1u);put32(header+4u,1u);put32(entryName,name);put32(entryName+8u,65u);
 put32(data+0x14u,8u);textAt(data+0x18u,"RESERVE");
 textAt(suffixes[GA2_DISC][2]-8u,"RESERVE");
 put32(openSlot[GA2_DISC],callback);put32(callback,0x00950600u);put32(callback+4u,stubAddress(0));put32(callback+8u,stubAddress(1));AxlFixedMemPool_Init(gptr<void>(fixedPool[GA2_DISC]),node,0x80u,0x80u);stubs().results[0]={owner,array};stubs().effect=postCallback;
 for(unsigned i=0;i<5u;++i)textAt(suffixes[GA2_DISC][i],".other");textAt(suffixes[GA2_DISC][0],".bin");
 put32(cgManager,cgManager);put32(cgManager+4u,cgManager);put32(openList,openList);put32(openList+4u,openList);
 if(GA2_DISC==0u||GA2_DISC==2u){put32(kData_GamePtr_2cca6c,cgGame);put32(cgGame+0x458u,cgManager);}
 else{put32(gameGlobal[GA2_DISC],openGame);put32(openGame+listOff[GA2_DISC],cgManager);}
 std::memset(mem(self),0,0x100u);std::memset(mem(vector),0,0x100u);put32(self+0x64u,vector);put32(self+0x68u,vector);put32(self+0x6cu,vector+4u);put32(self+0x70u,0u);put32(self+0x7cu,0xffffffffu);
 for(uint32_t i=0;i<46u;++i)put32(tableAddr[GA2_DISC]+i*4u,0u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);const uint32_t sp=get(e.ctx,29u);invoke<&C02313>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get32(self+0x68u)==vector+4u&&get32(self+0x7cu)==0xffffffffu);GA2T_CHECK(get32(vector)==node);
 const uint32_t part2=0x009aa000u+2u*0x100u,part7=0x009aa000u+7u*0x100u;
 GA2T_CHECK(get32(part2+0x78u)==0x11223344u&&get32(part2+0x7cu)==self);
 GA2T_CHECK(get32(part7+0x78u)==0x55667788u&&get32(part7+0x7cu)==self);
 GA2T_CHECK(get32(tableAddr[GA2_DISC]+8u)==0x11223344u&&get32(tableAddr[GA2_DISC]+28u)==0x55667788u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get64(sp-0x50u)==pattern(16u)&&get64(sp-0x48u)==pattern(17u)&&get64(sp-0x40u)==pattern(18u)&&get64(sp-0x38u)==pattern(19u));
 GA2T_CHECK(get64(sp-0x30u)==pattern(20u)&&get64(sp-0x28u)==pattern(21u)&&get64(sp-0x20u)==pattern(22u)&&get64(sp-0x18u)==pattern(23u)&&get64(sp-0x10u)==kReturn);
#else
 GA2T_CHECK(get64(sp-0x40u)==pattern(16u)&&get64(sp-0x38u)==pattern(17u)&&get64(sp-0x30u)==pattern(18u)&&get64(sp-0x28u)==pattern(19u));
 GA2T_CHECK(get64(sp-0x20u)==pattern(20u)&&get64(sp-0x18u)==pattern(21u)&&get64(sp-0x10u)==pattern(22u)&&get64(sp-8u)==kReturn);
#endif
}
}
int runW612C02313(){const int b=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW612C02313);
}
GA2_END_DISC_NS
