#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack=0x01fc0000u,kSelf=0x00960000u,kGame=0x00970000u,kManager=0x00980000u,kItems=0x00990000u,kPath=0x00950000u;
constexpr uint32_t kManagerSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry[5]={0x00183398u,0u,0x00184e38u,0u,0u};
constexpr unsigned d=GA2_DISC;
void boot(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();put32(kData_GamePtr_2cca6c,kGame);put32(kGame+0x458u,kManager);put32(kManagerSlot[d],1u);
 std::memcpy(mem(kPath),"folder/file.unsupported",24u);
 const uint32_t list=kSelf+0x8ccu;put32(list+4u,kItems);put32(list+8u,kItems);put32(list+0xcu,kItems+4u);
 put32(list+0x10u,0u);put32(list+0x1cu,0xa5u);put32(kItems,0xdeadbeefu);
}
#if GA2_FAMILY_IS(A)
void appendAndHide(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);
 invoke<&C06914>(e,guest,kEntry[d],gptr<void>(kSelf),gptr<const char>(kPath),5u);
 const uint32_t list=kSelf+0x8ccu;
 GA2T_CHECK(get32(kItems)==0u && get32(list+8u)==kItems+4u);
 GA2T_CHECK(get32(list+0x1cu)==0xa4u && get32(list+0x10u)==0u);
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && ::t115test::get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(kStack-8u)==kReturn);GA2T_CHECK(e.preserved());
}
#endif
}
#if GA2_FAMILY_IS(A)
int runW578C06914(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})appendAndHide(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW578C06914);
#endif
}
GA2_END_DISC_NS
