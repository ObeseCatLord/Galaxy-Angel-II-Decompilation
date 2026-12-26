#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kOuter = 0x00c90000u;
constexpr uint32_t kInner = 0x00c91000u;
constexpr uint32_t kConfig = 0x00c92000u;
constexpr uint32_t kListHead = 0x00c93000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x00147e30u, kConfigOff = 0x3cu, kBias = 0u, kElapsed = 0x38u, kChildArray = 0x2cu, kChildCount = 4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x0014abd8u, kConfigOff = 0x3cu, kBias = 0u, kElapsed = 0x38u, kChildArray = 0x2cu, kChildCount = 4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x00148698u, kConfigOff = 0x3cu, kBias = 0u, kElapsed = 0x38u, kChildArray = 0x2cu, kChildCount = 4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0014beb0u, kConfigOff = 0x48u, kBias = 0x18u, kElapsed = 0x38u, kChildArray = 0x30u, kChildCount = 6u;
#else
constexpr uint32_t kEntry = 0x0014b760u, kConfigOff = 0x38u, kBias = 0u, kElapsed = 0x38u, kChildArray = 0x2cu, kChildCount = 3u;
#endif

uint32_t read32(uint32_t address)
{
    uint32_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void runTimer(bool guest, float start, float dt, float limit, uint32_t expected)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    installArena();
    std::memset(mem(kOuter), 0, 0x40u);
    std::memset(mem(kInner), 0, 0x100u);
    std::memset(mem(kConfig), 0, 0x80u);
    put32(kOuter + 0x10u, kInner);
    put32(kInner, 8u); // enter the active scene timer path
    put32(kInner + 4u, kListHead);
    put32(kInner + kConfigOff, kConfig);
    put32(kListHead, kListHead); // a valid empty circular Cg list
    for (uint32_t i = 0u; i < kChildCount; ++i)
        put32(kInner + kChildArray + i * 4u, 0u);
    put32(kInner + 0x18u, 0u); // no pending scene-stack command
    put32(kConfig + kBias + kElapsed, ga2::bitsOfFloat(start));
    put32(kConfig + kBias + 0x3cu, ga2::bitsOfFloat(limit));

    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C01231>(env, guest, kEntry, gptr<void>(kOuter), dt);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read32(initialSp - 0x10u) == static_cast<uint32_t>(kReturn));
    GA2T_CHECK(read32(kOuter + 0x10u) == kInner);
    GA2T_CHECK(read32(kConfig + kBias + kElapsed) == expected);
}
}

int runW510C01231()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        runTimer(guest, 1.0f, 0.5f, 3.0f, ga2::bitsOfFloat(1.5f));
        runTimer(guest, 2.5f, 0.5f, 3.0f, ga2::bitsOfFloat(-1.0f));
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW510C01231);
}
GA2_END_DISC_NS
