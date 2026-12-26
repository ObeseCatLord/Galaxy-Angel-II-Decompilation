#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t210.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry449[]={0x001530b0u,0x00156f18u,0x001539a0u,0x00158f08u,0x00157db0u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t ownerGlobal449=0x2bcf40u,frameworkGlobal449=0x2d3be4u,firstVtable449=0x2d4a50u,finalVtable449=0x2d3c68u,child449=0x148u,nodes449=0x130u,texture449=0xcecu,flag449=0xd14u,clear449=0xd2cu,flagB449=0xd10u,clearB449=0xd18u,clearC449=0xd1cu,byteA449=0xe34u,byteB449=0xd34u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t ownerGlobal449=0x2d9444u,frameworkGlobal449=0x2f01e4u,firstVtable449=0x2f10a0u,finalVtable449=0x2f0268u,child449=0x1e4u,nodes449=0x1b8u,texture449=0xe28u,flag449=0xe50u,clear449=0xe68u,flagB449=0xe4cu,clearB449=0xe54u,clearC449=0xe58u,byteA449=0xf70u,byteB449=0xe70u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t ownerGlobal449=0x2bea40u,frameworkGlobal449=0x2d56e4u,firstVtable449=0x2d6550u,finalVtable449=0x2d5768u,child449=0x148u,nodes449=0x130u,texture449=0xcecu,flag449=0xd14u,clear449=0xd2cu,flagB449=0xd10u,clearB449=0xd18u,clearC449=0xd1cu,byteA449=0xe34u,byteB449=0xd34u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t ownerGlobal449=0x2e74e0u,frameworkGlobal449=0x2fe2e4u,firstVtable449=0x2ff230u,finalVtable449=0x2fe368u,child449=0x1b0u,nodes449=0x180u,texture449=0x1094u,flag449=0x10c0u,clear449=0x10d8u,flagB449=0x10bcu,clearB449=0x10c4u,clearC449=0x10c8u,byteA449=0x11e0u,byteB449=0x10e0u;
#else
constexpr uint32_t ownerGlobal449=0x2da4ecu,frameworkGlobal449=0x2f12a4u,firstVtable449=0x2f2160u,finalVtable449=0x2f1328u,child449=0x1e8u,nodes449=0x1b8u,texture449=0xe2cu,flag449=0xe54u,clear449=0xe6cu,flagB449=0xe50u,clearB449=0xe58u,clearC449=0xe5cu,byteA449=0xf74u,byteB449=0xe74u;
#endif
constexpr uint32_t self449=0x00900000u, framework449=0x00920000u;
static_assert(ownerGlobal449 == kData_Word_SaveLoadScene_t210);
void case449(bool guest,bool releaseGlobals)
{
 Env env;
 GA2T_CHECK(env.ok);
 if(!env.ok) return;
 clearArena();
 env.prepare();
 t181test::seedDefaultHeap();
 const uint32_t emptyBytes=t181test::heapUsed();
 const uint32_t owner449=C00059(0x2000u).addr;
 GA2T_CHECK(owner449!=0u);
 if(!owner449) return;
 std::memset(mem(owner449),0,0x2000u);
 put32(self449+4u,0xdeadbeefu);
 put32(ownerGlobal449,owner449);
 put32(owner449+child449,0x00930000u);
 // C01343 destroys the embedded reader via its adjusted +8 entry.
 vtableSlot(0x00930024u,0x00970000u,8u,0,stubAddress(0));
 put32(frameworkGlobal449,framework449);
 put32(framework449+0x1cu,0x55667788u);
 put32(self449+0xcu,0x12345678u);
#if !GA2_FAMILY_IS(A)
 constexpr uint32_t source=GA2_DISC_IS(EIGOU_1)?0x10a4u:GA2_DISC_IS(MUGEN_1)?0xe38u:0xe3cu;
 constexpr uint32_t destination=GA2_DISC_IS(EIGOU_1)?0xaea4u:GA2_DISC_IS(MUGEN_1)?0x9d90u:0x9d94u;
 put32(frameworkGlobal449+4u,0x00940000u);
 put32(0x0094001cu,0x00950000u);
 put32(0x0095001cu,0x00960000u);
 put32(owner449+source,0x12343210u);
#endif
 if(releaseGlobals)put32(self449+8u,1u);
 invoke<&CScene_SaveLoad_vfn_7_C01353>(env,guest,entry449[GA2_DISC],gptr<void>(self449),uint64_t{0});
 GA2T_CHECK(get32(self449+4u)==finalVtable449);
 GA2T_CHECK(stubs().seen.size()==(releaseGlobals?1u:0u));
 if(releaseGlobals && !stubs().seen.empty()) {
     const auto &call=stubs().seen.front();
     GA2T_CHECK(call.a0==0x0093001cu && call.a1==3u && call.a2==0x0093001cu);
 }
 GA2T_CHECK(get32(ownerGlobal449)==(releaseGlobals?0u:owner449));
 GA2T_CHECK((t181test::heapUsed()==emptyBytes)==releaseGlobals);
#if !GA2_FAMILY_IS(A)
 GA2T_CHECK(get32(0x00960000u+destination)==(releaseGlobals?0x12343210u:0u));
#endif
 if(!releaseGlobals) {
     GA2T_CHECK(get32(owner449+flag449)==4u && get32(owner449+flagB449)==4u);
     GA2T_CHECK(get32(owner449+clear449)==0xffffffffu && get32(owner449+clearB449)==0xffffffffu && get32(owner449+clearC449)==0xffffffffu);
     GA2T_CHECK(get32(owner449+texture449)==0u);
     GA2T_CHECK(get32(owner449+byteA449)==0u && get32(owner449+byteB449)==0u);
     for(uint32_t i=0;i<6u;++i)GA2T_CHECK(get32(owner449+nodes449+4u*i)==0u);
 }
 GA2T_CHECK(get32(framework449+0x1cu)==0x12345678u);
 GA2T_CHECK(get32(frameworkGlobal449)==framework449);
 GA2T_CHECK(get32(self449+8u)==(releaseGlobals?1u:0u));
 GA2T_CHECK(get64(kStack-0x30u+0x28u)==kReturn);
 GA2T_CHECK(env.preserved());
}
} int runW449C01353(){const int before=::ga2test::counters().failures;case449(false,false);case449(true,false);case449(false,true);case449(true,true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW449C01353); }
#endif
GA2_END_DISC_NS
