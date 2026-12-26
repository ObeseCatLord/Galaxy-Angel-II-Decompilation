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
constexpr uint32_t kSelf573=0x00960000u, kVector573=0x00961000u, kCg573=0x00962000u;
constexpr uint32_t kGame573=0x00963000u, kManager573=0x00964000u, kPath573=0x00965000u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGameSlot573=0x002e8fbcu, kListOffset573=0xce4u, kMgrOff573=0x460u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGameSlot573=0x002f7070u, kListOffset573=0xde4u, kMgrOff573=0x500u;
#else
constexpr uint32_t kGameSlot573=0x002ea06cu, kListOffset573=0xce4u, kMgrOff573=0x460u;
#endif
constexpr uint32_t kC00546Manager573[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};

void case573(bool guest, bool selectFirst)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); t44idx::setupLibc();
    std::memset(mem(kSelf573),0,0xe00u); std::memset(mem(kVector573),0,0x20u); std::memset(mem(kCg573),0,0x60u);
    std::memset(mem(kGame573),0,0x600u); std::memset(mem(kManager573),0,0x100u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath573)),"synthetic.unsupported");
    const uint32_t list=kSelf573+kListOffset573;
    put32(kGameSlot573,kGame573); put32(kGame573+kMgrOff573,kManager573);
    put32(kC00546Manager573[GA2_DISC],kManager573);
    put32(list+4u,kVector573); put32(list+8u,kVector573+4u); put32(list+0xcu,kVector573+0x10u);
    put32(list+0x10u,selectFirst?0xffffffffu:0u); put32(list+0x1cu,0x1201u);
    put32(kVector573,kCg573);
    put32(kCg573+8u,0u); put32(kCg573+0x10u,0x20000003u);
    ::ga2::store<float>(list+0x14u,20.0f); ::ga2::store<float>(list+0x18u,5.0f);

    invoke<&C01982>(e,guest,kAddr_C01982,gptr<void>(kSelf573),gptr<const char>(kPath573));
    GA2T_CHECK(get32(list+8u)==kVector573+8u);
    GA2T_CHECK(get32(kVector573)==kCg573 && get32(kVector573+4u)==0u);
    GA2T_CHECK(get32(list+0x10u)==0u && get32(list+0x1cu)==0x1200u);
    GA2T_CHECK(get32(kCg573+0x10u)==3u);
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kCg573+0x3cu))==floatBitsOf(548.0f));
    GA2T_CHECK(floatBitsOf(::ga2::load<float>(kCg573+0x40u))==floatBitsOf(83.0f));
    GA2T_CHECK(get64(kStack-0x10u)==pattern(16u) && get64(kStack-8u)==kReturn);
    GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn && e.preserved());
}
}
int runW573C01982(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){case573(guest,false);case573(guest,true);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW573C01982);
}
GA2_END_DISC_NS
#endif
