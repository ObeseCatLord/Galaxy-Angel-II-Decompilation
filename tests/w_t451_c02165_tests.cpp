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
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t selfAddr = 0x00900000u;
constexpr uint32_t recordsAddr = 0x00910000u;
constexpr uint32_t systemAddr = 0x00920000u;
constexpr uint32_t configsAddr = 0x00930000u;
constexpr uint32_t systemSlots[] = {0u, 0x002e8fbcu, 0u, 0x002f7070u, 0x002ea06cu};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t vectorOffset = 0x3d8u;
constexpr uint32_t configOffset = 0xea4u;
#else
constexpr uint32_t vectorOffset = 0x3a8u;
constexpr uint32_t configOffset = 0xcb8u;
#endif

void boot(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}

using namespace t209test;
constexpr uint32_t kSelf = 0x00b00000u;
constexpr uint32_t kFirst = 0x00b03000u;
constexpr uint32_t kSourceRecord = 0x00b05000u;
constexpr uint32_t kInput = 0x00b06000u;
constexpr uint32_t kMatrix = 0x00b07000u;
constexpr uint32_t kQueue = 0x00b08000u;
constexpr uint32_t kBank = 0x00b09000u;
constexpr uint32_t kSceneTables[]{0x002ccb30u,0x002e9080u,0x002ce650u,0x002f7130u,0x002ea130u};
constexpr uint32_t kBanks[]{0x002ccfacu,0x002e952cu,0x002ceaccu,0x002f75dcu,0x002ea5dcu};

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
    boot(env);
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
    put32(kSelf + vectorOffset + 4u, kFirst);
    put32(kSelf + vectorOffset + 8u, kFirst + 0x18u);
    put32(kSourceRecord + 4u, 1u);
    put32(kSourceRecord + 0x14u, floatBitsOf(2.f));
    put32(kSourceRecord + 0x18u, floatBitsOf(5.f));
    put32(kSourceRecord + 0x1cu, floatBitsOf(4.f));
    put32(kSourceRecord + 0x20u, 0u);
    put32(kOwner + configOffset, kSourceRecord);
    GA2T_CHECK(get32(systemSlots[GA2_DISC]) == kOwner);
    (void)invoke<&C02165>(env, guest, kAddr_C02165, gptr<void>(kSelf), 0, gptr<void>(kInput));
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

void callCase(bool guest, uint32_t count, int32_t index, bool recordEnabled, uint32_t kindWord)
{
    Env env;
    if (!env.ok)
        return;
    boot(env);

    const uint32_t vector = selfAddr + vectorOffset;
    const uint32_t end = recordsAddr + count * 0x18u;
    put32(vector + 4u, recordsAddr);
    put32(vector + 8u, end);
    for (uint32_t i = 0; i < count; ++i)
    {
        const uint32_t record = recordsAddr + i * 0x18u;
        put32(record + 4u, (recordEnabled && i == static_cast<uint32_t>(index)) ? 1u : 0u);
        put32(record + 8u, 0u);
    }
    put32(systemSlots[GA2_DISC], systemAddr);
    put32(systemAddr + configOffset, configsAddr);
    put32(configsAddr + 4u, kindWord);

    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t f21 = floatBitsOf(env.ctx.f[21]);
    const uint32_t f22 = floatBitsOf(env.ctx.f[22]);
    invoke<&C02165>(env, guest, kAddr_C02165, gptr<void>(selfAddr), index, gptr<void>(0x00940000u));

    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20);
    GA2T_CHECK(floatBitsOf(env.ctx.f[21]) == f21);
    GA2T_CHECK(floatBitsOf(env.ctx.f[22]) == f22);
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW451C02165()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        realVectorCallee(guest);
        callCase(guest, 0u, 0, false, 0u);       // empty vector
        callCase(guest, 1u, 1, false, 0u);       // index misses the only record
        callCase(guest, 1u, 0, false, 0u);       // selected record has a null payload
        callCase(guest, 1u, 0, true, 0u);        // type 0 is outside the jump table
        callCase(guest, 1u, 0, true, 8u);        // type 8 is outside the jump table
        callCase(guest, 2u, 1, true, 8u);        // scan skips one 0x18-byte record
        callCase(guest, 1u, -1, false, 0u);      // signed negative index misses
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW451C02165);
}
#endif
GA2_END_DISC_NS
