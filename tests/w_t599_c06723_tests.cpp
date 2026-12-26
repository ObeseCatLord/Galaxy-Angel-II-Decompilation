#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_t115_support.h"
#include <cstring>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack599=0x01fc0000u,kSelf599=0x00960000u,kManager599=0x00970000u,kBgm599=0x00980000u,kBlend599=0x00990000u;
constexpr uint32_t kManagerSlot599[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry599[5]={0x0013c120u,0x0013d208u,0x0013ccb8u,0u,0x0013e090u};
constexpr uint32_t kMode599[5]={0x68u,0xa0u,0x68u,0u,0xa0u};
constexpr uint32_t kClear599[5]={0x4cu,0x88u,0x50u,0u,0x88u};
constexpr uint32_t kPath599[5]={0x11cu,0x158u,0x11cu,0u,0x158u};
constexpr uint32_t kResult599[5]={0x1a0u,0x1dcu,0x1a0u,0u,0x1dcu};
constexpr uint32_t kClearEnd599[5]={0x6cu,0xa4u,0x6cu,0u,0xa4u};
constexpr unsigned d599=GA2_DISC;
void boot599(Env& e){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();stubs().reset();
    put32(kManagerSlot599[d599],1u);
    put32(kSelf599+0x0cu,0x009a0000u);
    std::memcpy(mem(kSelf599+kPath599[d599]),"missing.bad",12u);
    put32(kData_Ptr_BgmMgr_t216,kBgm599);put32(kData_Ptr_BgmMgr_t216+4u,kBlend599);
    put32(kBgm599+8u,0u); // slot 0x29 is outside this empty manager table; the real callee returns without touching audio state.
    put32(kBlend599,2u);put32(kBlend599+4u,0x55u);put32(kBlend599+8u,0x123u);
    put32(kBlend599+0xcu,ga2::bitsOfFloat(2.0f));put32(kBlend599+0x10u,ga2::bitsOfFloat(0.25f));
    // Keep the preserved-register pattern supplied by Env::prepare().
}
void sceneAndBgm599(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot599(e);
    const uint32_t savedF20=ga2::bitsOfFloat(e.ctx.f[20]);
    invoke<&C06723>(e,guest,kEntry599[d599],gptr<void>(kSelf599));
    GA2T_CHECK(get32(kSelf599+kMode599[d599])==(GA2_DISC_IS(MUGEN_2)?4u:3u));
    GA2T_CHECK(get32(kSelf599+kClear599[d599])==0u && get32(kSelf599+kClearEnd599[d599])==0u);
    GA2T_CHECK(get32(kSelf599+kResult599[d599])==0u);
    GA2T_CHECK(get32(kBlend599)==1u && get32(kBlend599+4u)==1u && get32(kBlend599+8u)==0x123u);
    GA2T_CHECK(get32(kBlend599+0xcu)==ga2::bitsOfFloat(0.5f));
    GA2T_CHECK(get32(kBlend599+0x10u)==ga2::bitsOfFloat(0.4375f));
    GA2T_CHECK(ga2::bitsOfFloat(e.ctx.f[20])==savedF20);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack599 && ::t115test::get(e.ctx,31u)==kReturn);
    GA2T_CHECK(get64(kStack599-0x18u)==kReturn && get32(kStack599-0x10u)==savedF20);
    GA2T_CHECK(e.preserved());
}
}
int runW599C06723(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})sceneAndBgm599(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW599C06723);
}
GA2_END_DISC_NS
#endif
