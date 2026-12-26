#include "ga2gen.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t199.h"
#include "w_t209_support.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test;
using namespace t209test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00b00000u;
constexpr uint32_t kGame = 0x00b01000u;
constexpr uint32_t kTable = 0x00b02000u;
constexpr uint32_t kFirst = 0x00b03000u;
constexpr uint32_t kSourceRecord = 0x00b05000u;
constexpr uint32_t kInput = 0x00b06000u;
constexpr uint32_t kMatrix = 0x00b07000u;
constexpr uint32_t kQueue = 0x00b08000u;
constexpr uint32_t kBank = 0x00b09000u;
constexpr uint32_t kSceneTables[]{0x002ccb30u,0x002e9080u,0x002ce650u,0x002f7130u,0x002ea130u};
constexpr uint32_t kBanks[]{0x002ccfacu,0x002e952cu,0x002ceaccu,0x002f75dcu,0x002ea5dcu};
constexpr uint32_t kGameSlot =
#if GA2_DISC_IS(EIGOU_1)
    0x002f7070u;
#elif GA2_DISC_IS(MUGEN_1)
    0x002e8fbcu;
#else
    0x002ea06cu;
#endif
constexpr uint32_t kObjectOffset =
#if GA2_DISC_IS(EIGOU_1)
    0x3d8u;
#else
    0x3a8u;
#endif
constexpr uint32_t kConfigOffset =
#if GA2_DISC_IS(EIGOU_1)
    0xea4u;
#else
    0xcb8u;
#endif
constexpr uint32_t kEntry =
#if GA2_DISC_IS(EIGOU_1)
    0x00191dd0u;
#elif GA2_DISC_IS(MUGEN_1)
    0x0018c720u;
#else
    0x0018d240u;
#endif

void prepare(Env &env)
{
    clearArena();
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    stubs().reset();
    put32(kGameSlot, kGame);
    put32(kGame + kConfigOffset, kTable);
    put32(kSelf + kObjectOffset + 4u, kFirst);
    put32(kSelf + kObjectOffset + 8u, kFirst);
}

void emptyAndNoEntry(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    (void)invoke<&C02166>(env, guest, kEntry, gptr<void>(kSelf), 3, gptr<void>(0x00b04000u));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());

    prepare(env);
    put32(kSelf + kObjectOffset + 8u, kFirst + 0x18u);
    put32(kFirst + 4u, 0u);
    put32(kFirst + 8u, 1u);
    put32(kTable + 0x80u + 4u, 3u);
    (void)invoke<&C02166>(env, guest, kEntry, gptr<void>(kSelf), 3, gptr<void>(0x00b04000u));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

void filterAndUnsupported(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    put32(kSelf + kObjectOffset + 8u, kFirst + 0x30u);
    put32(kFirst + 4u, 1u);
    put32(kFirst + 8u, 0u);
    put32(kTable + 4u, 2u); // valid config kind, but differs from the requested kind
    put32(kFirst + 0x18u + 4u, 1u);
    put32(kFirst + 0x18u + 8u, 1u);
    put32(kTable + 0x80u + 4u, 8u); // matching request is outside the seven-entry jump table
    (void)invoke<&C02166>(env, guest, kEntry, gptr<void>(kSelf), 8, gptr<void>(0x00b04000u));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

uint32_t createdVector()
{
    uint32_t node = get32(kSentinel + 4u);
    for (unsigned n = 0; n < 4u && node != 0u && node != kSentinel; ++n) {
        const uint32_t record = get32(node + 8u);
        const uint32_t object = get32(record + 0x24u);
        if (get32(object + 0x64u) == kSourceRecord) return object;
        node = get32(node + 4u);
    }
    return 0u;
}

void realVectorCallee(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    seedBase();
    seedModel(0x2au * 4u);
    put32(kData_ListOwner_t199, kSystem);
    put32(kSystem + 0xcu, kQueue);
    put32(kQueue, 0u);
    put32(kOwner + 0x450u, 0u);
    put32(kOwner + 0x4f0u, 0u);
    put32(kBanks[GA2_DISC], kBank);
    for (uint32_t group : {9u, 11u})
        std::memset(mem(kSceneTables[GA2_DISC] + 48u * group), 0, 48u);
    put32(kData_RandomIndex, 0u);
    put32(kData_RandomState + 4u, 0u);
    put32(kData_RandomState + 8u, 0x80000000u);
    for (uint32_t i = 0; i < 16u; ++i)
        put32(kMatrix + 4u * i, floatBitsOf(i == 0u ? 2.f : i == 5u ? 3.f : i == 10u ? 4.f : i == 15u ? 1.f : 0.f));
    put32(kMatrix + 0x30u, floatBitsOf(10.f));
    put32(kMatrix + 0x34u, floatBitsOf(20.f));
    put32(kMatrix + 0x38u, floatBitsOf(30.f));
    put32(kFirst + 4u, kMatrix);
    put32(kFirst + 8u, 0u);
    put32(kSelf + kObjectOffset + 4u, kFirst);
    put32(kSelf + kObjectOffset + 8u, kFirst + 0x18u);
    put32(kSourceRecord + 4u, 1u);
    put32(kSourceRecord + 0x14u, floatBitsOf(2.f));
    put32(kSourceRecord + 0x18u, floatBitsOf(5.f));
    put32(kSourceRecord + 0x1cu, floatBitsOf(4.f));
    put32(kSourceRecord + 0x20u, 0u);
    put32(kOwner + kConfigOffset, kSourceRecord);
    (void)invoke<&C02166>(env, guest, kEntry, gptr<void>(kSelf), 1, gptr<void>(kInput));
    GA2T_CHECK(get32(kData_RandomIndex) == 2u);
    GA2T_CHECK(get32(kData_Word_ObjSerial_t209) == 43u);
    const uint32_t object = createdVector();
    GA2T_CHECK(object != 0u);
    if (object != 0u) {
        GA2T_CHECK(get32(object + 0x90u) == kSelf);
        GA2T_CHECK(get32(object + 0x80u) == floatBitsOf(-4.f));
        GA2T_CHECK(get32(object + 0x84u) == 0x35400000u);
        GA2T_CHECK(get32(object + 0x88u) == floatBitsOf(8.f));
    }
    if (guest) GA2T_CHECK(env.preserved());
}
}

int runW446C02166()
{
    const auto savedEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
    emptyAndNoEntry(false);
    emptyAndNoEntry(true);
    filterAndUnsupported(false);
    filterAndUnsupported(true);
    realVectorCallee(false);
    realVectorCallee(true);
    ::ga2::g_env = savedEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW446C02166);
}
#endif
GA2_END_DISC_NS
