#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf532 = 0x00910000u;
constexpr uint32_t kOwner532 = 0x00920000u;
constexpr uint32_t kHolder532 = 0x00930000u;
constexpr uint32_t kVector532 = 0x00940000u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kHolderGlobal532 = 0x2e8fc0u;
constexpr uint32_t kState532 = 0x680u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kHolderGlobal532 = 0x2f7074u;
constexpr uint32_t kState532 = 0x760u;
#else
constexpr uint32_t kHolderGlobal532 = 0x2ea070u;
constexpr uint32_t kState532 = 0x680u;
#endif
uint64_t get64_532(uint32_t at) { uint64_t v; std::memcpy(&v, mem(at), sizeof(v)); return v; }
void seed532(Env &env) {
    clearArena(); env.prepare();
    std::memset(mem(kSelf532), 0, 0x200u);
    std::memset(mem(kOwner532), 0, 0x800u);
    std::memset(mem(kHolder532), 0, 0x100u);
    put32(kHolderGlobal532, kHolder532);
    // Empty sorted vector makes C01812's real keyed-record lookup miss safely.
    put32(kHolder532 + 4u, kVector532);
    put32(kHolder532 + 8u, kVector532);
}
void one532(bool guest, int32_t key, bool badSceneIndex, int64_t index) {
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    seed532(env);
    if (badSceneIndex) {
        put32(kSelf532 + 0x17cu, kOwner532);
        put32(kOwner532 + kState532, static_cast<uint32_t>(key));
        put32(kOwner532 + 0x170u, 0u); // C01675's 1-based scene index check returns 2.
    }
    const uint64_t result = invoke<&C01729>(env, guest, kAddr_C01729,
        gptr<void>(kSelf532), key, index);
    GA2T_CHECK(static_cast<int32_t>(result) == 0);
    GA2T_CHECK(get64_532(kStack - 0x20u) == pattern(16u));
    GA2T_CHECK(get64_532(kStack - 0x18u) == pattern(17u));
    GA2T_CHECK(get64_532(kStack - 0x10u) == kReturn);
    GA2T_CHECK(get(env.ctx, 29u) == kStack && get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW532C01729() {
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        one532(guest, -1, false, 0);
        one532(guest, 42, false, -1);
        one532(guest, 42, false, 0);
        one532(guest, 42, true, 0);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW532C01729);
}
GA2_END_DISC_NS
#endif
