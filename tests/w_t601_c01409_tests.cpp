#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x155248u,kManagerSlot=0x2b6688u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x159160u,kManagerSlot=0x2d2b88u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x155b40u,kManagerSlot=0x2b8188u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x15b128u,kManagerSlot=0x2e0c08u;
#else
constexpr uint32_t kEntry=0x159fd0u,kManagerSlot=0x2d3c08u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kArray=0x00c21000u,kPath0=0x00c22000u,kPath1=0x00c22100u;
void textAt(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();installArena();std::memset(mem(kSelf),0,0x80u);std::memset(mem(kArray),0,0x20u);
    textAt(kPath0,"unused.foo");textAt(kPath1,"selected.foo");textAt(kSelf+0x28u,"prefix/");
    put32(kSelf,kArray);put32(kSelf+0x18u,1u);put32(kArray+4u,kPath1);put32(kManagerSlot,1u);
    const uint32_t sp=get(e.ctx,29u);(void)invoke<&C01409>(e,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());
    GA2T_CHECK(get32(kSelf+4u)==0u&&get32(kSelf+0x14u)==1u);
    GA2T_CHECK(get64(sp-0x10u)==pattern(16u)&&get64(sp-8u)==kReturn);
}
}
int runW601C01409(){const int before=counters().failures;run(false);run(true);return counters().failures-before;}
GA2T_REGISTER(runW601C01409);
}
GA2_END_DISC_NS
#endif
