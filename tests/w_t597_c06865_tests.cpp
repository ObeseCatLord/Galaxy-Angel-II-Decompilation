#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t3.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack597=0x01fc0000u,kSelf597=0x00960000u,kGame597=0x00970000u,kManager597=0x00980000u;
constexpr uint32_t kItems597=0x00990000u,kCg597=0x009a0000u,kPath597=0x009b0000u;
constexpr uint32_t kManagerSlot597[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry597[5]={0x001766e0u,0u,0x00178180u,0u,0u};
constexpr unsigned d597=GA2_DISC;
void boot597(Env& e){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();stubs().reset();
    put32(kData_GamePtr_2cca6c,kGame597);put32(kGame597+0x458u,kManager597);
    put32(kManagerSlot597[d597],1u);
    std::memcpy(mem(kPath597),"missing.bad",12u);
    const uint32_t list=kSelf597+0xaf0u;
    put32(list+4u,kItems597);put32(list+8u,kItems597+4u);put32(list+0xcu,kItems597+0x10u);
    put32(list+0x10u,0u);put32(list+0x14u,ga2::bitsOfFloat(10.0f));put32(list+0x18u,ga2::bitsOfFloat(-5.0f));
    put32(list+0x1cu,0x101u);put32(kItems597,kCg597);put32(kCg597+8u,0u);put32(kCg597+0x10u,0x20000005u);
}
void appendPositionHide597(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot597(e);
    invoke<&C06865>(e,guest,kEntry597[d597],gptr<void>(kSelf597),gptr<const char>(kPath597));
    const uint32_t list=kSelf597+0xaf0u;
    GA2T_CHECK(get32(list+8u)==kItems597+8u && get32(kItems597+4u)==0u);
    GA2T_CHECK(get32(kCg597+0x10u)==5u);
    GA2T_CHECK(get32(kCg597+0x3cu)==ga2::bitsOfFloat(558.0f) && get32(kCg597+0x40u)==ga2::bitsOfFloat(93.0f));
    GA2T_CHECK(get32(list+0x1cu)==0x100u);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack597 && ::t115test::get(e.ctx,31u)==kReturn);
    GA2T_CHECK(get64(kStack597-0x10u)==kReturn && e.preserved());
}
}
int runW597C06865(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})appendPositionHide597(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW597C06865);
}
GA2_END_DISC_NS
#endif
