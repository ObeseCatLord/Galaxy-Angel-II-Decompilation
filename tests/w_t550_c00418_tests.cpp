#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf550=0x00920000u,kPath550=0x00930000u;
uint64_t get64_550(uint32_t at){uint64_t v;std::memcpy(&v,mem(at),sizeof(v));return v;}
void case550(bool guest) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); t44idx::setupLibc();
    std::memset(mem(kSelf550),0,0x100u); std::memcpy(mem(kPath550),"missing-model-index.idx",24u);
    invoke<&C00418>(env,guest,kAddr_C00418,gptr<void>(kSelf550),gptr<const char>(kPath550));
    // Missing input produces no indexed section entries, so no C00430 loads are dispatched.
    GA2T_CHECK(get64_550(kStack-0x20u)==pattern(16u));
    GA2T_CHECK(get64_550(kStack-0x18u)==pattern(17u));
    GA2T_CHECK(get64_550(kStack-0x10u)==kReturn);
    GA2T_CHECK(get(env.ctx,29u)==kStack && get(env.ctx,31u)==kReturn && env.preserved());
}
}
int runW550C00418(){const int before=::ga2test::counters().failures;case550(false);case550(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW550C00418);
}
GA2_END_DISC_NS
#endif
