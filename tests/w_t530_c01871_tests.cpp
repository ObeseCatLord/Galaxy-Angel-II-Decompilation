#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kGlobal530 = 0x2ccfacu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGlobal530 = 0x2e952cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kGlobal530 = 0x2ceaccu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGlobal530 = 0x2f75dcu;
#else
constexpr uint32_t kGlobal530 = 0x2ea5dcu;
#endif
constexpr uint32_t kText530 = 0x00910000u;
uint64_t get64_530(uint32_t at) { uint64_t v; std::memcpy(&v, mem(at), sizeof(v)); return v; }
void runCase530(bool guest, bool nonzero) {
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    clearArena(); env.prepare();
    put32(kGlobal530, nonzero ? kText530 : 0u);
    std::memset(mem(kText530), 0, 16u); // both real initializers return immediately on an empty string
    invoke<&C01871>(env, guest, kAddr_C01871);
    GA2T_CHECK(get(env.ctx, 4u) == (nonzero ? static_cast<uint64_t>(kText530) : 0u));
    GA2T_CHECK(get64_530(kStack - 0x10u) == kReturn);
    GA2T_CHECK(get(env.ctx, 29u) == kStack && get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW530C01871() {
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) { runCase530(guest, false); runCase530(guest, true); }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW530C01871);
}
GA2_END_DISC_NS
#endif
