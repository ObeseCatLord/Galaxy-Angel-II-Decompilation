#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x00950000u, state=0x00951000u, framework=0x00952000u, elements=0x00952100u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x155468u, frameworkSlot=0x2d3be4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x159380u, frameworkSlot=0x2f01e4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x155d60u, frameworkSlot=0x2d56e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x15b348u, frameworkSlot=0x2fe2e4u;
#else
constexpr uint32_t entry=0x15a1f0u, frameworkSlot=0x2f12a4u;
#endif
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();e.prepare();put32(frameworkSlot,framework);put32(framework+0x24u,elements);std::memset(mem(elements),0,0x60u);std::memset(mem(state),0,0x80u);put32(state+0x10u,0u);put32(state+0x14u,0xffffffffu);put32(self+8u,state);const uint32_t sp=get(e.ctx,29u);invoke<&CScene_MatTest_vfn_2_C01413>(e,guest,entry,gptr<void>(self),0.25f);GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get64(sp-0x10u)==kReturn);GA2T_CHECK(get32(state+0x10u)==0u&&get32(state+0x14u)==0xffffffffu);}
}
int runW670C01413(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW670C01413);
}
GA2_END_DISC_NS
#endif
