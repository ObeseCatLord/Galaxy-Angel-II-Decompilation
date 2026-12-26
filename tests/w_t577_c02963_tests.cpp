#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack=0x01fc0000u,kGame=0x00970000u,kOutput=0x00960000u,kPath=0x00950000u;
constexpr uint32_t kGamePointer[5]={0x002cca6cu,0x002e8fbcu,0x002ce58cu,0x002f7070u,0x002ea06cu};
constexpr uint32_t kListOffset[5]={0x460u,0x460u,0x460u,0x500u,0x460u};
constexpr uint32_t kManagerSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry[5]={0u,0x001c2fd0u,0u,0x001ca570u,0x001c3b68u};
constexpr unsigned d=GA2_DISC;
void boot(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();put32(kGamePointer[d],kGame);put32(kGame+kListOffset[d],0x00980000u);
 put32(kManagerSlot[d],1u);std::memcpy(mem(kPath),"folder/file.unsupported",24u);
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void storeNull(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);
 put32(kOutput+0u,0x11111111u);put32(kOutput+4u,0x22222222u);put32(kOutput+8u,0x33333333u);put32(kOutput+12u,0x44444444u);
 invoke<&C02963>(e,guest,kEntry[d],gptr<void>(kOutput),gptr<const char>(kPath),2u);
 GA2T_CHECK(get32(kOutput)==0x11111111u && get32(kOutput+4u)==0x22222222u);
 GA2T_CHECK(get32(kOutput+8u)==0u && get32(kOutput+12u)==0x44444444u);
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && ::t115test::get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(kStack-0x10u)==kReturn);GA2T_CHECK(e.preserved());
}
#endif
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int runW577C02963(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})storeNull(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW577C02963);
#endif
}
GA2_END_DISC_NS
