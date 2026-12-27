#include "ga2gen.h"
#include "w_t705_display.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/types/CIdxRead.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
constexpr uint32_t entry[5]={0x14a678u,0x14d978u,0x14aee0u,0x14ee18u,0x14e590u};
constexpr uint32_t mainSection[5]={0x2ddc00u,0x2fa6f0u,0x2df7b0u,0x308ae0u,0x2fba00u};
constexpr uint32_t firstKey[5]={0x2ddc08u,0x2fa6f8u,0x2df7b8u,0x308ae8u,0x2fba08u};
constexpr uint32_t pathKey[5]={0x2ddc10u,0x2fa700u,0x2df7c0u,0x308af0u,0x2fba10u};
constexpr uint32_t indexSection[5]={0x2ddc18u,0x2fa708u,0x2df7c8u,0x308af8u,0x2fba18u};
constexpr uint32_t assetSection[5]={0x2ddc20u,0x2fa710u,0x2df7d0u,0x308b00u,0x2fba20u};
constexpr uint32_t commonKey[5]={0x2ddc28u,0x2fa718u,0x2df7d8u,0x308b08u,0x2fba28u};
constexpr uint32_t rowFormat[5]={0x2ddc30u,0x2fa720u,0x2df7e0u,0x308b10u,0x2fba30u};
constexpr uint32_t rowPathKey[5]={0x2ddc40u,0x2fa730u,0x2df7f0u,0x308b20u,0x2fba40u};
constexpr uint32_t rowNameKey[5]={0x2ddc48u,0x2fa738u,0x2df7f8u,0x308b28u,0x2fba48u};
constexpr uint32_t extraSection[5]={0x2ddc50u,0x2fa740u,0x2df800u,0x308b30u,0x2fba50u};
constexpr uint32_t extraFormat[5]={0x2ddcc8u,0x2fa7b8u,0x2df878u,0x308ba8u,0x2fbac8u};
constexpr uint32_t c00651Slot[5]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
constexpr uint32_t panelManagerSlot[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t bgmSlot[5]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t self=0x00950000u,payload=0x00952000u,audioManager=0x00953000u,audioState=0x00954000u,viewOwner=0x00955000u,viewRecords=0x00956000u,panelManager=0x00957000u,poolMemory=0x00a00000u;
void putText(uint32_t at,const char *text){std::memcpy(mem(at),text,std::strlen(text)+1u);}
void run(bool guest){
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); t44idx::setupLibc(); t181test::seedDefaultHeap(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    prepareSceneDisplay(env);
    const uint32_t pool[5]={kData_FixedPool_2b6690,kData_FixedPool_2b6690,kData_FixedPool_2b6690,kData_FixedPool_2b6690,kData_FixedPool_2b6690};
    AxlFixedMemPool_Init(gptr<void>(pool[GA2_DISC]),poolMemory,0x2000u,0x80u);
    putText(mainSection[GA2_DISC],"MAIN");putText(firstKey[GA2_DISC],"COUNT");putText(pathKey[GA2_DISC],"PATH");
    putText(indexSection[GA2_DISC],"INDEX");putText(assetSection[GA2_DISC],"ASSETS");putText(commonKey[GA2_DISC],"BASE");
    putText(rowFormat[GA2_DISC],"ROW_%u_%u");putText(rowPathKey[GA2_DISC],"IMAGE");putText(rowNameKey[GA2_DISC],"NAME");
    putText(extraSection[GA2_DISC],"EXTRA");putText(extraFormat[GA2_DISC],"PANEL_%u_%u");
    std::vector<t44idx::Entry> idx;for(int i=1;i<=6;++i)idx.push_back({"#"+std::to_string(i),std::to_string(30+i)});
    CIdxRead_CIdxRead(gptr<void>(t44idx::kReader));
    t44idx::buildTable({{"MAIN",{{"COUNT","37"},{"PATH","scene.asset"}}},{"INDEX",std::move(idx)},
        {"ASSETS",{{"BASE","dir/"},{"#0","one.zzz"},{"#1","two.zzz"}}},{"EXTRA",{{"BASE","dir/"},{"#0","one.axo"}}},
        {GA2_DISC_IS(EIGOU_1)?"PANEL_3_1":"UNUSED",{{"VALUE","10,20,30,40,50,60"},{"GAIN","1,2,3,4,5,6"}}}});

    std::memset(mem(self),0,0xf00u);std::memset(mem(payload),0,0x100u);
    put32(payload,payload);put32(payload+4u,payload);
    std::memset(mem(audioManager),0,0x120u);std::memset(mem(audioState),0,0x100u);
    put32(audioManager+8u,audioState);put32(audioState+0x9cu,1u);put32(c00651Slot[GA2_DISC],audioManager);
    GA2T_CHECK(get32(kData_Ptr_DisplayListAlloc_t197+0u)==0xc20000u);
    std::memset(mem(panelManager),0,0x40u);put32(panelManager+8u,viewRecords);put32(panelManager+0x0cu,viewOwner);
    std::memset(mem(viewOwner),0,0x40u);std::memset(mem(viewRecords),0,0x200u);
    put32(viewOwner+0x18u,0xffffffffu);put32(panelManagerSlot[GA2_DISC],panelManager);
    put32(bgmSlot[GA2_DISC],0x958000u);put32(0x958008u,0u);

    put32(audioManager+0xa4u,1u);
    putText(extraSection[GA2_DISC]+8u,"%s%s");
    // Circular AXO cache with a six-row parts record.
    constexpr uint32_t cache=0x990000u, head=0x991000u, node=0x992000u, axo=0x993000u;
    put32(cache+0xcu,1u);put32(cache+8u,head);
    put32(head+4u,node);put32(head+8u,node);put32(head+12u,node);
    put32(node,1u);put32(node+4u,head);put32(node+0x58u,axo);
    putText(node+0x10u,"dir/one.axo");*mem(node+0x51u)=11u;
    put32(axo+4u,axo+0x100u);put32(axo+0x120u,axo+0x200u);
    put32(panelManager+4u,cache);
    if(GA2_DISC_IS(EIGOU_1)){
        putText(0x308bb8u,"VALUE");putText(0x308bc0u,"GAIN");
        std::memset(mem(0x2e74b0u),0,0x20u);
        put32(self+0x80u,1u);put32(self+0xbcu,0xdeadbeefu);
        put32(self+0x414u,1u);put32(self+0x650u,1u);
        prepareSceneParts(0xa10000u,0xa10100u,0xa10200u,0u);
    }
    constexpr uint32_t countOff[]={0x180u,0x1a8u,0x180u,0x1b8u,0x1a8u};
    constexpr uint32_t indexOff[]={0xe20u,0xe50u,0xe20u,0x954u,0xe50u};
    constexpr uint32_t sortedOff[]={0x60u,0x74u,0x60u,0x78u,0x74u};
    const uint32_t sp=get(env.ctx,29u);
    put32(self+0x48u,payload);
    GA2T_CHECK(get32(t44idx::kReader+12u)==t44idx::kData);
    invoke<&C01276>(env,guest,entry[GA2_DISC],gptr<void>(self),gptr<CIdxRead>(t44idx::kReader));
    if(GA2_DISC_IS(EIGOU_1)){
        GA2T_CHECK(get32(self+0x48cu)==10u&&get32(self+0x5c0u)==6u);
        GA2T_CHECK(get32(0x2e74b0u)==14u&&get32(0x2e74c0u)==60u);
        GA2T_CHECK(get32(0x2e74c4u)==114u&&get32(0x2e74ccu)==0u);
        GA2T_CHECK(get32(self+0x950u)==0xffffffffu);
        GA2T_CHECK(get32(self+0x7cu)==axo);
        GA2T_CHECK(get32(self+0x80u)==0u);
        GA2T_CHECK(get32(self+0xacu)==0x3f800000u);
        GA2T_CHECK(get32(self+0xbcu)==0xdeadbeefu);
        GA2T_CHECK(get32(self+0x414u)==0u&&get32(self+0x650u)==0u);
    }
    GA2T_CHECK(get32(self+0x48u)==payload);
    GA2T_CHECK(get32(self+countOff[GA2_DISC])==37u);
    for(uint32_t i=0;i<(GA2_FAMILY_IS(A)?5u:6u);++i)
        GA2T_CHECK(get32(self+indexOff[GA2_DISC]+4u*i)==31u+i);
    GA2T_CHECK(get32(self+sortedOff[GA2_DISC]-4u)==0u&&get32(self+sortedOff[GA2_DISC])!=0u);
    const uint32_t sorted=get32(self+sortedOff[GA2_DISC]);
    GA2T_CHECK(get32(sorted+0x78u)==kAddr_Game_CallStaticDelegate_C06286);
    GA2T_CHECK(get32(sorted+0x7cu)==self);
    const uint32_t part=get32(self+0x54u);
    if(part) {
        GA2T_CHECK(get32(part+0x78u)==kAddr_Game_CallStaticDelegateShifted_C06287);
        GA2T_CHECK(get32(part+0x7cu)==self);
    }
    const uint32_t taskOffset[5]={0xe34u,0xe68u,0xe34u,0x96cu,0xe68u};GA2T_CHECK(get32(self+taskOffset[GA2_DISC])!=0u);
    GA2T_CHECK(get(env.ctx,29u)==sp&&get(env.ctx,31u)==kReturn&&env.preserved());
}
}}
namespace tests { int runW705C01276(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW705C01276); }
GA2_END_DISC_NS
