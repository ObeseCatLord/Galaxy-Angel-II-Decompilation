#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t1.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests { namespace { using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t kSelf=0x00980000u,kPath=0x00950000u,kGame=0x00970000u,kManager=0x00990000u,kHeader=0x00950200u,kEntry=0x00950300u,kData=0x00950400u,kOwner=0x009b0700u,kArray=0x009b0900u,kNode=0x009b1000u;
constexpr uint32_t kEntryFn[5]={0x001bcdb8u,0u,0x001be858u,0u,0u},kGameSlot[5]={0x002cca6cu,0u,0x002ce58cu,0u,0u},kPool[5]={0x002b6690u,0u,0x002b8190u,0u,0u},kMgrSlot[5]={0x002b6688u,0u,0x002b8188u,0u,0u},kSuffix[5][5]={{0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},{},{0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},{},{}};
void seed(Env&e,bool valid){clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();stubs().reset();std::memset(mem(kData_NamedTables),0,8u*0x28u);put32(kData_NamedTables+4u,kHeader);put32(kData_NamedTables+8u,kEntry);put32(kData_NamedTables+0xcu,kData);put32(kData_NamedTables+0x24u,1u);put32(kHeader+4u,1u);put32(kEntry,kHeader+0x80u);std::strcpy(reinterpret_cast<char*>(mem(kHeader+0x80u)),"folder/parts.bin");put32(kEntry+8u,65u);std::strcpy(reinterpret_cast<char*>(mem(kPath)),valid?"folder/parts.bin":"bad.nope");for(unsigned j=0;j<5;j++)std::strcpy(reinterpret_cast<char*>(mem(kSuffix[GA2_DISC][j])),".other");if(valid)std::strcpy(reinterpret_cast<char*>(mem(kSuffix[GA2_DISC][0])),".bin");put32(kGameSlot[GA2_DISC],kGame);put32(kGame+0x458u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);put32(kMgrSlot[GA2_DISC],0x009b0500u);put32(0x009b0500u,0x009b0600u);put32(0x009b0504u,stubAddress(0));put32(0x009b0508u,stubAddress(1));if(valid){AxlFixedMemPool_Init(gptr<void>(kPool[GA2_DISC]),kNode,0x80u,0x80u);stubs().results[0]={kOwner,kArray};}std::memset(mem(kSelf),0,0x100u);}
void run(bool guest,bool valid){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e,valid);const uint32_t sp=get(e.ctx,29u);invoke<&C07152>(e,guest,kEntryFn[GA2_DISC],gptr<void>(kSelf),gptr<const char>(kPath),3);const uint32_t object=valid?kNode:0u;GA2T_CHECK(get32(kSelf+0x1cu)==object);GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());if(valid){GA2T_CHECK(get32(kNode+8u)==4u);GA2T_CHECK(get32(kNode+0x78u)==0u&&get32(kNode+0x7cu)==0u);}}
} int runW639C07152(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})run(guest,false);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW639C07152); }
GA2_END_DISC_NS
