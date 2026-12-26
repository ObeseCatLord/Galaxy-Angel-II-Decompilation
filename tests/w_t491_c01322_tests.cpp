#include "ga2gen.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_t181_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kFrameworkSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kResultVtables[]{0x2d4a08u, 0x2f1058u, 0x2d6508u, 0x2ff1e8u, 0x2f2118u};
constexpr uint32_t kSceneVtables[]{0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u};
constexpr uint32_t kFramework = 0x00910000u;
constexpr uint32_t kInitialOwnerWord = 0x13579bdfu;

void runCase(bool guest, bool statePresent, uint64_t flags)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;

    clearArena();
    t181test::seedDefaultHeap();
    const uint32_t initialBytes = t181test::heapUsed();
    const uint32_t self = t181test::heapTake(0x100u);
    const uint32_t selfBytes = t181test::heapUsed();
    const uint32_t state = statePresent ? t181test::heapTake(0x100u) : 0u;
    env.prepare();
    stubs().reset();

    put32(kFrameworkSlots[GA2_DISC], kFramework);
    put32(kFramework + 0x1cu, kInitialOwnerWord);
    put32(kData_Word_FontRefs_t173, 4u);
    put32(self + 4u, 0xfeedfaceu);
    put32(self + 8u, state);
    put32(self + 0x0cu, 0x2468ace0u);
    if (statePresent)
        put32(state + 4u, 0u); // C01317's real owner-zero early return; C00060 still releases the payload.

    const uint64_t s0 = get(env.ctx, 16u), s1 = get(env.ctx, 17u), s2 = get(env.ctx, 18u), s3 = get(env.ctx, 19u);
    const uint64_t entryRa = get(env.ctx, 31u);
    const uint64_t result = invoke<&CScene_Result_vfn_7>(env, guest, kAddr_CScene_Result_vfn_7,
                                                          gptr<void>(self), flags);

    const bool released = (flags & 1u) != 0u;
    GA2T_CHECK(t181test::heapUsed() == (released ? initialBytes : selfBytes));
    if (!released) {
        GA2T_CHECK(get32(self + 4u) == kSceneVtables[GA2_DISC]);
        GA2T_CHECK(get32(self + 8u) == 0u);
    }
    GA2T_CHECK(get32(kFramework + 0x1cu) == 0x2468ace0u);
    GA2T_CHECK(get32(kData_Word_FontRefs_t173) == 3u);
    GA2T_CHECK(result == ((flags & 1u) ? get32(0x10000000u) : kSceneVtables[GA2_DISC]));
    GA2T_CHECK(env.preserved());

    const uint32_t frame = kStack - 0x30u;
    // On deletion the tail-entered heap release reuses the lower part of this frame.
    if (!released) {
        GA2T_CHECK(get64(frame + 0x00u) == s0);
        GA2T_CHECK(get64(frame + 0x08u) == s1);
        GA2T_CHECK(get64(frame + 0x10u) == s2);
    }
    GA2T_CHECK(get64(frame + 0x18u) == s3);
    GA2T_CHECK(get64(frame + 0x20u) == entryRa);
    GA2T_CHECK(get(env.ctx, 29u) == kStack);
}
}

int runW491C01322()
{
    const int before = counters().failures;
    for (const bool guest : {false, true})
    {
        runCase(guest, false, 0u);
        runCase(guest, true, 0u);
        runCase(guest, true, 2u);
        runCase(guest, true, 1u);
        runCase(guest, true, 3u);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW491C01322);
}
GA2_END_DISC_NS
#endif
