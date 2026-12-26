#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t20.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t194_support.h"
#include <vector>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t194test;
constexpr uint32_t self=0x900000, control=0x910000, sound=0x920000, vector=0x930000, table=0x940000;
constexpr uint32_t slots=0x950000, generations=0x951000, linked=0x960000, root=0x970000, rootList=0x980000;
constexpr uint32_t framework=0x990000, galaxy=0x9a0000, record=0x9b0000, manager=0x9c0000, first=0x9d0000, vt=0x9e0000, callback=0x2bff00;
constexpr uint32_t fwSlots[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t galaxySlots[]={0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
std::vector<uint64_t> calls;
void releaseStub(uint8_t *,R5900Context *ctx,PS2Runtime *)
{
    calls.push_back(get(*ctx,4)); calls.push_back(get(*ctx,5)); calls.push_back(get(*ctx,6));
    ctx->pc=static_cast<uint32_t>(get(*ctx,31));
}
void teardown()
{
    World world; GA2T_CHECK(world.ram!=nullptr); if(!world.ram) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedPrinter(world.runtime); seedPackets(4); seedClient(kData_Obj_SndRpcClient_t185);
    put32(kData_Word_SoundLockOwner_t165,0xffffffffu); put32(kData_Byte_SoundLockCount_t165,0);
    put32(kData_Word_SndCmd_t185,0xffffffffu); put32(kData_Word_SndCmdCount_t185,0);
    put32(kData_Word_SndCmdOffset_t185,0); put32(kData_Word_SndCmdSerial_t185,7);
    *mem(kData_Byte_SndCmdBusy_t185)=1;
    put32(kData_Ptr_StateOwner_t104,control); put32(control+0x3c,2);
    put32(kData_Ptr_ActivateSlotMgr_t104,sound); put32(kData_ElemVecPtr_2b694c,vector);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+4); put32(table+0x14,generations);
    put32(slots,linked); put32(generations,0x40); put32(linked+0x48,0x102);
    put32(kData_Ptr_ModelSystem_t197,root); put32(root+0xc,rootList);
    put32(fwSlots[GA2_DISC],framework); put32(framework+0x1c,0x9876); put32(self+0x1c,0x1234);
    put32(kData_Word_7eb3b0,0xffffffffu); put32(self+0x14,0xffffffffu); put32(self+0x18,0xffffffffu);
    put32(kData_Word_SharedTexUsers_t187,2);
    put32(kData_Ptr_RmbInfoWinMgr_t108,first); put32(first,vt); putHalf(vt+8,4); put32(vt+0xc,callback);
#if !GA2_FAMILY_IS(A)
    put32(galaxySlots[GA2_DISC],galaxy); put32(galaxy+0x1c,record);
    put32(kData_Ptr_InterfaceMgr_t104,manager); put32(manager,vt); put32(manager+4,0x00400000);
#endif
    calls.clear(); world.runtime.registerFunction(callback,&releaseStub);
    uint64_t result=99;
    const int turns=served(world,kData_Obj_SndRpcClient_t185,[&](R5900Context &ctx,PS2Runtime &rt) {
        result=enter<&CScene_Adv_vfn_7>(kAddr_CScene_Adv_vfn_7,ctx,rt,{self,0});
    },[&](int) { freePackets(); });
    GA2T_CHECK(turns==1 && result==0);
    GA2T_CHECK(get32(self+4)==kData_Vt_Scene_t232 && get32(framework+0x1c)==0x1234);
    GA2T_CHECK(get32(rootList+8)==0 && get32(rootList+0x18)==0xffffffffu);
    GA2T_CHECK(get32(kData_Ptr_RmbInfoWinMgr_t108)==0 && get32(kData_Word_SharedTexUsers_t187)==1);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(calls.size()==3);
#else
    GA2T_CHECK(calls.size()==6 && get32(kData_Ptr_InterfaceMgr_t104)==0);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(record+0xaeb8)==1 && get32(record+0xaeb4)==1);
#elif GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(get32(record+0x9da8)==1 && get32(record+0x9da4)==1);
#else
    GA2T_CHECK(get32(record+0x9da4)==1 && get32(record+0x9da0)==1);
#endif
#endif
    if(calls.size()>=3) GA2T_CHECK(calls[0]==first+4 && calls[1]==3 && calls[2]==first);
}
}
int runW424C01254()
{
    const int before=::ga2test::counters().failures;
    teardown();
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW424C01254);
}
GA2_END_DISC_NS
