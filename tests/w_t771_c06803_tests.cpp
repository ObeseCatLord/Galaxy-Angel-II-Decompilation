#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

void selectedCurrentEntry(bool guest, uint32_t slotKind)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
    env.prepare();
    t181test::seedDefaultHeap();

    constexpr uint32_t self = 0x00940000u;
    constexpr int32_t index = 0x34;
    constexpr uint32_t entry = self + 4u + static_cast<uint32_t>(index) * 4u;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t function = 0x00162000u;
#else
    constexpr uint32_t function = 0x00163aa0u;
#endif
    std::memset(mem(self), 0, 0x600u);
    put32(self + 0x544u, static_cast<uint32_t>(index));
    const uint32_t sp = get(env.ctx, 29u);
    const uint64_t result = invoke<&C06803>(env, guest, function, gptr<void>(self), index,
                                             gptr<const char>(), gptr<const char>(), slotKind);
    const uint32_t object = static_cast<uint32_t>(result);
    GA2T_CHECK(object != 0u);
    if (slotKind != 0u) {
        GA2T_CHECK(get32(entry + 0x170u) == object);
        GA2T_CHECK(get32(object + 0x178u) == 1u);
        GA2T_CHECK(get32(entry + 0x2b0u) == 0u);
    } else {
        GA2T_CHECK(get32(entry + 0x170u) == 0u);
        GA2T_CHECK(get32(entry + 0x2b0u) == object);
        GA2T_CHECK(get32(object + 0x178u) == 0u);
    }
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
}
}

int runW771C06803()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (uint32_t slotKind : {0u, 1u})
            selectedCurrentEntry(guest, slotKind);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW771C06803);
}
GA2_END_DISC_NS
#endif
