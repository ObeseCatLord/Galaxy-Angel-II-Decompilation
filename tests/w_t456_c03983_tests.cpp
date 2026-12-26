#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kTable = 0x00c10000u, kSlots = 0x00c11000u, kGenerations = 0x00c12000u;
constexpr uint32_t kInterface = 0x00c20000u, kEvent = 0x00c30000u, kString = 0x00c40000u;
constexpr uint32_t kReady = 0x00c41000u, kActive = 0x00c42000u, kDispatch = 0x00c43000u;
constexpr uint32_t kPair = 0x00c44000u, kStringArray = 0x00c45000u, kStringObjects = 0x00c48000u;
constexpr uint32_t kC045Object = 0x00c50000u;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001fa1f0u, kHandlesGlobal = 0x2b64c0u, kInterfaceGlobal = 0x2d481cu;
constexpr uint32_t kEventGlobal = 0x2d4814u, kStringOffset = 0xd3u, kFloatOffset = 0x44u, kBias = 0x41u, kLarge = 0x1c4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x002137a0u, kHandlesGlobal = 0x2d29c0u, kInterfaceGlobal = 0x2f0e60u;
constexpr uint32_t kEventGlobal = 0x2f0e68u, kStringOffset = 0xd7u, kFloatOffset = 0x44u, kBias = 0x4du, kLarge = 0x1d0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x001fbc98u, kHandlesGlobal = 0x2b7fc0u, kInterfaceGlobal = 0x2d631cu;
constexpr uint32_t kEventGlobal = 0x2d6314u, kStringOffset = 0xd3u, kFloatOffset = 0x44u, kBias = 0x41u, kLarge = 0x1c4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x00220118u, kHandlesGlobal = 0x2e0a40u, kInterfaceGlobal = 0x2feff0u;
constexpr uint32_t kEventGlobal = 0x2feff8u, kStringOffset = 0xffu, kFloatOffset = 0x48u, kBias = 0x81u, kLarge = 0x1e0u;
#else
constexpr uint32_t kEntry = 0x00214500u, kHandlesGlobal = 0x2d3a40u, kInterfaceGlobal = 0x2f1f20u;
constexpr uint32_t kEventGlobal = 0x2f1f28u, kStringOffset = 0xd7u, kFloatOffset = 0x44u, kBias = 0x4du, kLarge = 0x1d0u;
#endif

uint64_t word64(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}
uint32_t align16(uint32_t value) { return (value + 0x0fu) & 0xfffffff0u; }

void seed()
{
    installArena();
    std::memset(mem(kTable), 0, 0x40u);
    std::memset(mem(kSlots), 0, 0x40u);
    std::memset(mem(kGenerations), 0, 0x40u);
    std::memset(mem(kInterface), 0, 0x100u);
    std::memset(mem(kEvent), 0, 0x500u);
    std::memset(mem(kString), 0, 0x300u);
    std::memset(mem(kReady), 0, 0x200u);
    std::memset(mem(kActive), 0, 0x500u);
    std::memset(mem(kDispatch), 0, 0x200u);
    std::memset(mem(kPair), 0, 0x200u);
    std::memset(mem(kStringArray), 0, 0x400u);
    std::memset(mem(kStringObjects), 0, 0x3000u);
    std::memset(mem(kC045Object), 0, 0x100u);

    put32(kHandlesGlobal, kTable);
    put32(kTable + 4u, kSlots);
    put32(kTable + 8u, kSlots + 24u);
    put32(kTable + 0x14u, kGenerations);
    for (uint32_t i = 0; i < 6u; ++i) put32(kGenerations + i * 4u, 1u);
    const uint32_t objects[6] = {kString, kReady, kActive, kDispatch, kPair, kStringArray};
    for (uint32_t i = 0; i < 6u; ++i) put32(kSlots + i * 4u, objects[i]);
    put32(kInterfaceGlobal, kInterface);
    put32(kInterface + 4u, 0x00010000u); // case 1's handle
    put32(kEventGlobal, kEvent);
    put32(kEvent + 8u, kC045Object);
    put32(kEvent + 0x14u, 0x00010004u); // case 10: table index 0
    put32(kEvent + 0x1cu, 0x00010003u); // case 9: table index 2
    put32(kEvent + 0x20u, 0x00010001u); // case 7: table index 3
    put32(kEvent + 0x24u, 0x00010002u); // case 8: table index 4
    put32(kEvent + 0x28u, 0x00010005u); // case 12: table index 5

    std::memcpy(mem(kString + kStringOffset), "abc", 4u);
    put32(kC045Object + 0x6cu, 2u);
    put32(kC045Object + 0x70u, 0u);
    put32(kC045Object + 0x30u, 0u);
    put32(kReady + 0x4cu, 1u);
    put32(kReady + 0x50u, 0u);
    put32(kActive + 0xa8u, 1u);
    put32(kPair + 0x94u, 0x12345678u);
    put32(kEvent + kFloatOffset, 0xbf800000u);

    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t object = kStringObjects + i * 0x200u;
        put32(kStringArray + 0x50u + i * 0xa0u, object);
        put32(object + 0x1c08u, 1u);
        mem(kStringArray + 0x70u + i * 0xa0u)[0] = 0;
    }
}

uint32_t expected(uint32_t selector)
{
    switch (selector)
    {
    case 1u: return align16(3u + kBias);
    case 2u: return align16(kLarge);
    case 3u: case 13u: return align16(6u);
    case 4u: return align16(0x0cu);
    case 5u: return align16(28u);
    case 6u: return align16(0x14u);
    case 7u: return align16(16u);
    case 8u: return align16(16u);
    case 9u: return 0u;
    case 10u: return align16(16u);
    case 11u: return align16(0x0cu);
    case 12u: return align16(84u);
    default: return 0u;
    }
}

void runOne(bool guest, uint32_t selector)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed();
    const uint32_t want = expected(selector);
    const uint64_t got = invoke<&Game_AlignedResourceSize_C03983>(env, guest, kEntry, selector);
    GA2T_CHECK(got == want);
    GA2T_CHECK(env.preserved());
    const uint32_t frame = kStack - 0x20u;
    GA2T_CHECK(word64(frame + 0x00u) == pattern(16u));
    GA2T_CHECK(word64(frame + 0x08u) == pattern(17u));
    GA2T_CHECK(word64(frame + 0x10u) == pattern(18u));
    GA2T_CHECK(word64(frame + 0x18u) == kReturn);
}
}

int runW456C03983()
{
    const int before = counters().failures;
    for (uint32_t selector = 0u; selector <= 14u; ++selector)
    {
        runOne(false, selector);
        runOne(true, selector);
    }
    runOne(false, 0xffffffffu);
    runOne(true, 0xffffffffu);
    return counters().failures - before;
}
GA2T_REGISTER(runW456C03983);
}
GA2_END_DISC_NS
#endif
