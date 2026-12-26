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
constexpr uint32_t kStack598=0x01fc0000u,kSelf598=0x00960000u,kGame598=0x00970000u,kManager598=0x00980000u;
constexpr uint32_t kItems598=0x00990000u,kCg598=0x009a0000u,kPath598=0x009b0000u;
constexpr uint32_t kManagerSlot598[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry598[5]={0x00176760u,0u,0x00178200u,0u,0u};
constexpr unsigned d598=GA2_DISC;
void boot598(Env& e){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();stubs().reset();
    put32(kData_GamePtr_2cca6c,kGame598);put32(kGame598+0x458u,kManager598);
    put32(kManagerSlot598[d598],1u);
    std::memcpy(mem(kPath598),"missing.bad",12u);
    const uint32_t list=kSelf598+0xb14u;
    put32(list+4u,kItems598);put32(list+8u,kItems598+4u);put32(list+0xcu,kItems598+0x10u);
    put32(list+0x10u,0u);put32(list+0x14u,ga2::bitsOfFloat(-3.0f));put32(list+0x18u,ga2::bitsOfFloat(4.0f));
    put32(list+0x1cu,0x201u);put32(kItems598,kCg598);put32(kCg598+8u,0u);put32(kCg598+0x10u,0xa0000007u);
}
void appendPositionHide598(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot598(e);
    invoke<&C06866>(e,guest,kEntry598[d598],gptr<void>(kSelf598),gptr<const char>(kPath598));
    const uint32_t list=kSelf598+0xb14u;
    GA2T_CHECK(get32(list+8u)==kItems598+8u && get32(kItems598+4u)==0u);
    GA2T_CHECK(get32(kCg598+0x10u)==0x80000007u);
    GA2T_CHECK(get32(kCg598+0x3cu)==ga2::bitsOfFloat(571.0f) && get32(kCg598+0x40u)==ga2::bitsOfFloat(84.0f));
    GA2T_CHECK(get32(list+0x1cu)==0x200u);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack598 && ::t115test::get(e.ctx,31u)==kReturn);
    GA2T_CHECK(get64(kStack598-0x10u)==kReturn && e.preserved());
}
}
int runW598C06866(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})appendPositionHide598(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW598C06866);
}
GA2_END_DISC_NS
#endif
