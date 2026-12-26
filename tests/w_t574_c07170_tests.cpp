#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t1.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSlots574=0x00970000u, kGame574=0x00971000u, kManager574=0x00972000u, kPath574=0x00973000u;
constexpr uint32_t kOpenManager574[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
void case574(bool guest)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); t44idx::setupLibc();
    std::memset(mem(kSlots574),0x5a,0x30u); std::memset(mem(kGame574),0,0x500u); std::memset(mem(kManager574),0,0x100u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath574)),"scene.unsupported");
    put32(kData_GamePtr_2cca6c,kGame574); put32(kGame574+0x458u,kManager574);
    put32(kOpenManager574[GA2_DISC],kManager574);
    invoke<&C07170>(e,guest,kAddr_C07170,gptr<void>(kSlots574),gptr<const char>(kPath574),3u);
    GA2T_CHECK(get32(kSlots574)==0x5a5a5a5au);
    GA2T_CHECK(get32(kSlots574+8u)==0x5a5a5a5au);
    GA2T_CHECK(get32(kSlots574+12u)==0u);
    GA2T_CHECK(get32(kSlots574+16u)==0x5a5a5a5au);
    GA2T_CHECK(get64(kStack-0x20u)==pattern(16u));
    GA2T_CHECK(get64(kStack-0x18u)==pattern(17u));
    GA2T_CHECK(get64(kStack-0x10u)==pattern(18u));
    GA2T_CHECK(get64(kStack-8u)==kReturn);
    GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn && e.preserved());
}
}
int runW574C07170(){const int before=::ga2test::counters().failures;case574(false);case574(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW574C07170);
}
GA2_END_DISC_NS
#endif
