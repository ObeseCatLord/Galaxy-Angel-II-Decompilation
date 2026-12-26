#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kObject549=0x00910000u, kManager549=0x00920000u;
constexpr uint32_t kAxoManager549=0x00920100u, kTree549=0x00920200u, kHeader549=0x00920300u;
constexpr uint32_t kNode549=0x00920400u, kEmptyKey549=0x00920500u, kClump549=0x00920600u;
constexpr uint32_t kManagerGlobal549[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
uint64_t get64_549(uint32_t at){uint64_t v;std::memcpy(&v,mem(at),sizeof(v));return v;}
void case549(bool guest) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); std::memset(mem(kObject549),0,0x100u); std::memset(mem(kManager549),0,0x40u);
    std::memset(mem(kAxoManager549),0,0x20u); std::memset(mem(kTree549),0,0x20u);
    std::memset(mem(kHeader549),0,0x20u); std::memset(mem(kNode549),0,0x60u);
    put32(kManagerGlobal549[GA2_DISC],kManager549);
    // C00430 forwards manager+4 to C06161. Its empty-key hit must return a valid
    // clump and avoid C06164 -> C00510, which loads an AXO file from disk.
    put32(kManager549+4u,kAxoManager549);
    put32(kAxoManager549+4u,kTree549); put32(kAxoManager549+8u,kHeader549);
    put32(kTree549+4u,kHeader549); put32(kHeader549+4u,kNode549);
    put32(kNode549+8u,0u); put32(kNode549+0x0cu,0u);
    put32(kNode549+0x58u,kClump549); mem(kEmptyKey549)[0]=0;
    std::memcpy(mem(kNode549+0x10u),mem(kEmptyKey549),1u);
    put32(kObject549+0x50u,0x20u); put32(kObject549+0x54u,0xffffffffu);
    put32(0x98u,0u);
    // Null motion path exercises the clear branch; the real C00430/C06161 lookup hits the valid empty-key entry above.
    invoke<&C03351>(env,guest,kAddr_C03351,gptr<void>(kObject549),0u,gptr<const char>(0u),0xffffffffu);
    GA2T_CHECK(get32(kObject549+0x50u)==0x21u);
    GA2T_CHECK(get32(kObject549+0x54u)==0xffffffffu && get32(kObject549+0x58u)==kClump549);
    GA2T_CHECK(get32(kObject549+0x5cu)==0u && get32(kObject549+0x60u)==0u);
    GA2T_CHECK(get32(kObject549+0x70u)==0xffffffffu && get32(kObject549+0x6cu)==0u);
    for(uint32_t off:{0x00u,0x08u,0x10u,0x18u,0x20u})
        GA2T_CHECK(get64_549(kStack-0x30u+off)==(off==0x20u?kReturn:pattern(16u+off/8u)));
    GA2T_CHECK(get(env.ctx,29u)==kStack && get(env.ctx,31u)==kReturn && env.preserved());
}
}
int runW549C03351(){const int before=::ga2test::counters().failures;case549(false);case549(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW549C03351);
}
GA2_END_DISC_NS
#endif
