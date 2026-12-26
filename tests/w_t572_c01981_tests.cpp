#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t3.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf572=0x00960000u, kVector572=0x00961000u, kCg572=0x00962000u;
constexpr uint32_t kGame572=0x00963000u, kManager572=0x00964000u, kPath572=0x00965000u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGameSlot572=0x002e8fbcu, kListOffset572=0xcc0u, kMgrOff572=0x460u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGameSlot572=0x002f7070u, kListOffset572=0xdc0u, kMgrOff572=0x500u;
#else
constexpr uint32_t kGameSlot572=0x002ea06cu, kListOffset572=0xcc0u, kMgrOff572=0x460u;
#endif
constexpr uint32_t kC00546Manager572[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};

void case572(bool guest, bool selectFirst)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); t44idx::setupLibc();
    std::memset(mem(kSelf572),0,0xe00u); std::memset(mem(kVector572),0,0x20u); std::memset(mem(kCg572),0,0x60u);
    std::memset(mem(kGame572),0,0x600u); std::memset(mem(kManager572),0,0x100u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath572)),"synthetic.unsupported");
    const uint32_t list=kSelf572+kListOffset572;
    put32(kGameSlot572,kGame572); put32(kGame572+kMgrOff572,kManager572);
    put32(kC00546Manager572[GA2_DISC],kManager572);
    put32(list+4u,kVector572); put32(list+8u,kVector572+4u); put32(list+0xcu,kVector572+0x10u);
    put32(list+0x10u,selectFirst?0xffffffffu:0u); put32(list+0x1cu,0x1201u);
    put32(kVector572,kCg572);
    put32(kCg572+8u,0u); put32(kCg572+0x10u,0x20000003u);
    ::ga2::store<float>(list+0x14u,20.0f); ::ga2::store<float>(list+0x18u,5.0f);

    invoke<&C01981>(e,guest,kAddr_C01981,gptr<void>(kSelf572),gptr<const char>(kPath572));
    GA2T_CHECK(get32(list+8u)==kVector572+8u);
    GA2T_CHECK(get32(kVector572)==kCg572 && get32(kVector572+4u)==0u);
    GA2T_CHECK(get32(list+0x10u)==0u && get32(list+0x1cu)==0x1200u);
    GA2T_CHECK(get32(kCg572+0x10u)==3u);
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kCg572+0x3cu))==floatBitsOf(548.0f));
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kCg572+0x40u))==floatBitsOf(83.0f));
    GA2T_CHECK(get64(kStack-0x10u)==pattern(16u) && get64(kStack-8u)==kReturn);
    GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn && e.preserved());
}
}
int runW572C01981(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){case572(guest,false);case572(guest,true);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW572C01981);
}
GA2_END_DISC_NS
#endif
