#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kFrameworkSlot[5] = {0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t kEntry[5] = {0x00154468u, 0x00158380u, 0x00154d60u, 0x0015a348u, 0x001591f0u};
constexpr uint32_t kFramework = 0x00910000u;
constexpr uint32_t kControlArray = 0x00911000u;
constexpr uint32_t kControls = kControlArray;
constexpr uint32_t kEntries = 0x00912000u;
constexpr uint32_t kObject = 0x00913000u;
constexpr uint32_t kVtable = 0x00914000u;
// CScene passes self+8 to C00646; its final AxlFixedMemPool_Free returns the clump here.
constexpr uint32_t kPool = kSelf + 8u;
constexpr uint32_t kPoolMemory = 0x00921000u;
constexpr uint32_t kInfo = 0x00930000u;
constexpr uint32_t kModelA = 0x00940000u;
constexpr uint32_t kModelB = 0x00941000u;
constexpr unsigned d = GA2_DISC;

uint32_t gEffectSelf = 0u;
uint32_t gEffectModel = 0u;
bool gReplaceModel = false;

void stubEffect(unsigned, R5900Context *)
{
    if (gReplaceModel)
        put32(gEffectSelf + 0x38u, gEffectModel);
}

void setModel(uint32_t model, uint32_t info)
{
    put32(model, model + 0x50u);
    put32(model + 4u, info);
    put32(model + 8u, 0u);
    put32(model + 0x50u + 0x14u, 0u);
    put32(info, 0u); // EffectModelAnimUpdate exits before reading animation data.
}

void setup(Env &env, uint64_t dispatchResult)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    gEffectSelf = kSelf;
    gEffectModel = 0u;
    gReplaceModel = false;

    put32(kFrameworkSlot[d], kFramework);
    put32(kFramework + 0x24u, kControlArray);
    put32(kControls + 0x48u, kEntries);
    put32(kControls + 0x40u, 0u);
    put32(kControls + 0x4cu, 1u);
    put32(kEntries + 5u * 4u, 0x13572468u);
    vtableSlot(kObject, kVtable, 0x10u, 0, stubAddress(0));
    put32(kControls, kObject);
    stubs().results[0] = {dispatchResult};

    AxlFixedMemPool_Init(gptr<void>(kPool), kPoolMemory, 0x400u, 0x200u);
    put32(kSelf + 0x44u, 0x00950000u);
    put32(kSelf + 0x38u, 0u);
}

void checkEntryFrame(Env &env)
{
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(kStack - 0x18u) == kReturn);
    GA2T_CHECK(get32(kStack - 0x10u) == 0x3f000014u);
    GA2T_CHECK(env.preserved());
}

void checkDispatchCall(bool guest, bool hadModel)
{
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u) {
        GA2T_CHECK(stubs().seen[0].a0 == kObject);
        GA2T_CHECK(stubs().seen[0].a1 == 0x13572468u);
        const auto &call = stubs().seen[0];
        GA2T_CHECK(call.sp == kStack - 0x80u);
        bool original = false;
#ifdef runNative
        original = guest && ::origcheck::find(reinterpret_cast<void *>(&CScene_3DEffectTest_vfn_2));
#endif
        // The real dispatcher saves its caller's live registers and link.
        GA2T_CHECK(call.frame[0] == (original ? kFramework : pattern(16u)));
        GA2T_CHECK(call.frame[1] == (original ? kSelf : pattern(17u)));
        GA2T_CHECK(call.frame[2] == (original ? kFrameworkSlot[d] : pattern(18u)));
        const uint32_t link = kEntry[d] + (hadModel ? 0xc8u : 0x74u);
        GA2T_CHECK(call.frame[6] == (original ? link : kReturn));
    }
}

void tickAfterDispatchReload(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 0u);
    setModel(kModelA, kInfo);
    setModel(kModelB, kInfo + 0x100u);
    put32(kSelf + 0x38u, kModelA);
    for (uint32_t i = 0; i < 16u; ++i)
        put32(kModelA + 0x10u + 4u * i, 0xa5000000u + i);
    gEffectModel = kModelB;
    gReplaceModel = true;
    stubs().effect = &stubEffect;
    (void)invoke<&CScene_3DEffectTest_vfn_2>(env, guest, kEntry[d], gptr<void>(kSelf), 0.25f);

    checkEntryFrame(env);
    checkDispatchCall(guest, true);
    GA2T_CHECK(get32(kSelf + 0x38u) == kModelB);
    for (uint32_t i = 0; i < 16u; ++i)
        GA2T_CHECK(get32(kModelB + 0x10u + 4u * i) == (i % 5u == 0u ? 0x3f800000u : 0u));
    for (uint32_t i = 0; i < 16u; ++i)
        GA2T_CHECK(get32(kModelA + 0x10u + 4u * i) == 0xa5000000u + i);
}

void releaseAfterDispatchReload(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 1u);
    const uint32_t first = AxlFixedMemPool_Alloc(gptr<void>(kPool)).addr;
    const uint32_t replacement = AxlFixedMemPool_Alloc(gptr<void>(kPool)).addr;
    GA2T_CHECK(first && replacement && first != replacement);
    setModel(first, kInfo);
    setModel(replacement, kInfo + 0x100u);
    put32(kSelf + 0x38u, first);
    gEffectModel = replacement;
    gReplaceModel = true;
    stubs().effect = &stubEffect;
    (void)invoke<&CScene_3DEffectTest_vfn_2>(env, guest, kEntry[d], gptr<void>(kSelf), 0.5f);

    checkEntryFrame(env);
    checkDispatchCall(guest, true);
    GA2T_CHECK(get32(kSelf + 0x38u) == 0u);
    GA2T_CHECK(get32(kPool + 0x0cu) == 1u);
    GA2T_CHECK(get32(kPool + 0x10u) == replacement);
    GA2T_CHECK(get32(first + 0x50u + 0x14u) == 0u);
}

void nullDispatchNoClone(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 0u);
    // An empty model slot must skip all matrix writes, including at null + 0x10.
    for (uint32_t i = 0; i < 16u; ++i)
        put32(0x10u + 4u * i, 0xa5000000u + i);
    (void)invoke<&CScene_3DEffectTest_vfn_2>(env, guest, kEntry[d], gptr<void>(kSelf), 0.0f);

    checkEntryFrame(env);
    checkDispatchCall(guest, false);
    GA2T_CHECK(get32(kSelf + 0x38u) == 0u);
    for (uint32_t i = 0; i < 16u; ++i)
        GA2T_CHECK(get32(0x10u + 4u * i) == 0xa5000000u + i);
}
}

int runW476C01397()
{
    const int before = ::ga2test::counters().failures;
    tickAfterDispatchReload(false);
    tickAfterDispatchReload(true);
    releaseAfterDispatchReload(false);
    releaseAfterDispatchReload(true);
    nullDispatchNoClone(false);
    nullDispatchNoClone(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW476C01397);
}
#endif
GA2_END_DISC_NS
