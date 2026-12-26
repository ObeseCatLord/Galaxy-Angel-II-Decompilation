#include "ga2gen.h"

#include "w_t181_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kOutput = 0x00c20000u;
constexpr uint32_t kRender = 0x00c30000u;
constexpr uint32_t kEvent = 0x00c40000u, kResource = 0x00c50000u;
constexpr uint32_t kTable = 0x00c60000u, kManager = 0x00c61000u;
constexpr uint32_t kScene = 0x00c62000u, kSceneObject = 0x00c63000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001f9760u, kRenderGlobal = 0x2d4810u, kEventGlobal = 0x2d4814u, kTableGlobal = 0x2b64c0u, kManagerGlobal = 0x2d481cu, kSceneGlobal = 0x2d3be8u, kSceneWord = 0x5d74u, kSummaryZero = 0x3eu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x00212d10u, kRenderGlobal = 0x2f0e64u, kEventGlobal = 0x2f0e68u, kTableGlobal = 0x2d29c0u, kManagerGlobal = 0x2f0e60u, kSceneGlobal = 0x2f01e8u, kSceneWord = 0x7444u, kSummaryZero = 0x4au;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x001fb208u, kRenderGlobal = 0x2d6310u, kEventGlobal = 0x2d6314u, kTableGlobal = 0x2b7fc0u, kManagerGlobal = 0x2d631cu, kSceneGlobal = 0x2d56e8u, kSceneWord = 0x5d7cu, kSummaryZero = 0x3eu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0021f688u, kRenderGlobal = 0x2feff4u, kEventGlobal = 0x2feff8u, kTableGlobal = 0x2e0a40u, kManagerGlobal = 0x2feff0u, kSceneGlobal = 0x2fe2e8u, kSceneWord = 0x77bcu, kSummaryZero = 0x5au;
#else
constexpr uint32_t kEntry = 0x00213a70u, kRenderGlobal = 0x2f1f24u, kEventGlobal = 0x2f1f28u, kTableGlobal = 0x2d3a40u, kManagerGlobal = 0x2f1f20u, kSceneGlobal = 0x2f12a8u, kSceneWord = 0x7448u, kSummaryZero = 0x4au;
#endif

uint64_t get64(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}
uint32_t get32(uint32_t address)
{
    uint32_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void seedRender()
{
    installArena();
    std::memset(mem(kOutput), 0xcc, 0x40u);
    std::memset(mem(kRender), 0, 0x100u);
    put32(kRenderGlobal, kRender);
    put32(kEventGlobal, 0u);
    put32(kRender + 0x74u, 0x13579bdfu);
    put32(kRender + 0x78u, 0x2468ace0u);
    mem(kRender + 4u)[0] = 0x80u;
}

void seedDispatch()
{
    installArena();
    std::memset(mem(kOutput), 0xa5, 0x1000u);
    put32(kOutput, 0u);
    std::memset(mem(kRender), 0, 0x100u);
    std::memset(mem(kEvent), 0, 0x300u);
    std::memset(mem(kResource), 0, 0x3000u);
    std::memset(mem(kTable), 0, 0x1500u);
    std::memset(mem(kManager), 0, 0x100u);
    std::memset(mem(kScene), 0, 0x40u);
    std::memset(mem(kSceneObject), 0, 0x100u);
    put32(kRenderGlobal, kRender);
    put32(kEventGlobal, kEvent);
    put32(kTableGlobal, kTable);
    put32(kManagerGlobal, kManager);
    put32(kSceneGlobal, kScene);
    put32(kScene + 0x1cu, kSceneObject);
    put32(kEvent + 8u, kResource);
    put32(kSceneObject + kSceneWord, 0x56781234u);
    put32(kRender + 0x74u, 0x13579bdfu);
    put32(kRender + 0x78u, 0x2468ace0u);
    mem(kRender + 4u)[0] = 0x80u;
    constexpr uint32_t offset = GA2_DISC_IS(EIGOU_1) ? 4u : 0u;
    put32(kEvent + offset + 0x48u, 0x3f800000u);
    put32(kEvent + offset + 0x58u, 0x40000000u);
    put32(kEvent + offset + 0x5cu, 0x40400000u);
}

void runSelector(bool guest, uint32_t selector)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedDispatch();
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C03981>(env, guest, kEntry, selector, gptr<void>(kOutput));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    const uint32_t frame = initialSp - 0x30u;
    // Tail callees reuse this stack space. Their spill layouts differ.
    const bool shifted = selector == 5u || selector == 9u;
    const bool savesS4 = selector == 2u || (selector == 1u && GA2_DISC_IS(EIGOU_1));
    for (unsigned i = 0; i < 4; ++i)
        GA2T_CHECK(get64(frame + i * 8u) == pattern((shifted ? 18u : 16u) + i));
    GA2T_CHECK(get64(frame + 0x20u) == (savesS4 ? pattern(20u) : kReturn));
    if (savesS4) GA2T_CHECK(get64(frame + 0x28u) == kReturn);
    if (selector == 1u || selector == 2u || selector == 3u || selector == 13u)
    {
        // Every summary path ends in C03975, whose scene halfwords and empty handle result
        // are seeded independently above.
        GA2T_CHECK(get32(kOutput) == 0x56781234u);
        GA2T_CHECK(get32(kOutput + 4u) == 0xa5a50000u);
    }
    if (selector == 2u)
    {
        // C03979 clears its complete fixed summary window before populating it.
        for (uint32_t i = 0u; i < 0x186u; ++i)
            GA2T_CHECK(mem(kOutput + kSummaryZero + i)[0] == 0u);
    }
    if (selector == 5u)
    {
        // Zero-valued resource has 0 values/bits; aligned capacity is enough for the
        // 0x14-byte empty record, with no callback iterations.
        GA2T_CHECK(get32(kOutput) == 0xffffffffu);
        GA2T_CHECK((get32(kOutput + 4u) & 0xffffu) == 0xffffu);
        GA2T_CHECK(get32(kOutput + 8u) == 0u);
        GA2T_CHECK(get32(kOutput + 0x0cu) == 0u);
    }
    if (selector == 6u)
    {
        GA2T_CHECK(get32(kOutput) == 0xffffffffu);
        GA2T_CHECK((get32(kOutput + 4u) & 0xffffu) == 0xffffu);
    }
    if (selector == 7u || selector == 8u || selector == 9u || selector == 10u || selector == 12u)
    {
        // The event's selected handle is zero and the synthetic handle table is empty,
        // so each collector/build path must publish an empty result.
        GA2T_CHECK(get32(kOutput) == 0u);
        GA2T_CHECK(get32(kTable) == 0u);
    }
    if (selector == 11u)
    {
        GA2T_CHECK(get32(kOutput) == 0x3f800000u);
        GA2T_CHECK(get32(kOutput + 4u) == 0x40000000u);
        GA2T_CHECK(get32(kOutput + 8u) == 0x40400000u);
    }
}

void runBoundary(bool guest, uint32_t selector)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    installArena();
    std::memset(mem(kOutput), 0xa5, 0x40u);
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C03981>(env, guest, kEntry, selector, gptr<void>(kOutput));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(mem(kOutput)[0] == 0xa5u);
    const uint32_t frame = initialSp - 0x30u;
    GA2T_CHECK(get64(frame + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x10u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x18u) == pattern(19u));
    GA2T_CHECK(get64(frame + 0x20u) == kReturn);
}

void runRenderState(bool guest, bool cached)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedRender();
    if (!cached) { t181test::seedDefaultHeap(); put32(kRenderGlobal, 0u); }
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C03981>(env, guest, kEntry, 4u, gptr<void>(kOutput));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    const uint32_t object = get32(kRenderGlobal);
    GA2T_CHECK(object != 0u);
    GA2T_CHECK(get32(kOutput) == (cached ? 0x13579bdfu : 0xffffffffu));
    GA2T_CHECK(get32(kOutput + 4u) == (cached ? 0x2468ace0u : 0u));
    GA2T_CHECK(get32(kOutput + 8u) == (cached ? 1u : 0u));
    const uint32_t frame = initialSp - 0x30u;
    GA2T_CHECK(get64(frame + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x10u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x18u) == pattern(19u));
    GA2T_CHECK(get64(frame + 0x20u) == kReturn);
}
}

int runW503C03981()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        runBoundary(guest, 0u);
        runBoundary(guest, 14u);
        runBoundary(guest, 0xffffffffu);
        runRenderState(guest, true);
        runRenderState(guest, false);
        for (uint32_t selector = 1u; selector <= 13u; ++selector)
            if (selector != 4u) runSelector(guest, selector);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW503C03981);
}
GA2_END_DISC_NS
#endif
