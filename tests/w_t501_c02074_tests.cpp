#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t59.h"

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
constexpr uint32_t kGame = 0x00910000u;
constexpr uint32_t kSubobject = 0x00920000u;
constexpr uint32_t kSubVtable = 0x00921000u;
constexpr uint32_t kBaseResult = 0x00922000u;
constexpr uint32_t kDispatchSubobject = 0x00923000u;
constexpr uint32_t kDispatchVtable = 0x00924000u;
constexpr uint32_t kEntries[5] = {0x0017aeb0u, 0x00185bc0u, 0x0017c950u, 0x00189ae0u, 0x001866e0u};
constexpr uint32_t kDispatchTable[5] = {0x002cd140u, 0x002e96c8u, 0x002cec60u, 0x002f7778u, 0x002ea778u};
constexpr uint32_t kGameSlots[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kIndexOffsets[] = {0x9c0u, 0xab0u, 0x9c0u, 0xbb0u, 0xab0u};
constexpr uint32_t kIndexOffset = kIndexOffsets[GA2_DISC];
#if GA2_FAMILY_IS(A)
constexpr uint32_t kBaseSubobjectOffset = 0x624u;
constexpr uint32_t kBaseEnableOffset = 0x178u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kBaseSubobjectOffset = 0x764u;
constexpr uint32_t kBaseEnableOffset = 0x184u;
#else
constexpr uint32_t kBaseSubobjectOffset = 0x684u;
constexpr uint32_t kBaseEnableOffset = 0x180u;
#endif
constexpr unsigned d = GA2_DISC;

uint32_t gMutateIndex = 0u;
void effects501(unsigned stub, R5900Context *)
{
    if (stub == 0u && gMutateIndex != 0u)
        put32(kSelf + kIndexOffset, 7u);
}

void setup(Env &env, uint32_t dispatchActive)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    gMutateIndex = 0u;

    put32(kGameSlots[d], kGame);
    put32(kGame + 0x544u, 0u);
    put32(kGame + 0x554u, 0u);
    put32(kGame + 0x5fcu, 0u);
    put32(kSelf + 0x160u, dispatchActive);
    put32(kSelf + 0x1d0u, 0u);
#if !GA2_FAMILY_IS(A)
    put32(kSelf + 0x208u, 0u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    // 0x189b00 selects +0xbb0. A read from +0xab0 must give a different callback.
    put32(kSelf + 0xab0u, 1u);
    const uint32_t alternate = kDispatchTable[d] + 8u;
    put16(alternate, 0x20u);
    put16(alternate + 2u, 0xffffu);
    put32(alternate + 4u, stubAddress(2));
#endif
    put32(kSelf + kIndexOffset, 2u);
    put32(kSelf + kBaseEnableOffset, 0u);
    put32(kSelf + kBaseSubobjectOffset, kSubobject);
    put32(kSubobject, kSubVtable);
    put16(kSubVtable + 0x60u, static_cast<uint16_t>(-4));
    put32(kSubVtable + 0x64u, stubAddress(1));
    put32(kBaseResult, 0x12345678u);
    stubs().results[1] = {kBaseResult};
#if GA2_DISC_IS(EIGOU_1)
    put32(kData_Flag_C02200, 0u);
#endif
}

void checkOuterFrame(Env &env, uint32_t savedF20)
{
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 0x18u) == kReturn);
    GA2T_CHECK(get32(kStack - 0x10u) == savedF20);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == savedF20);
    GA2T_CHECK(env.preserved());
}

void putFixedEntry(uint32_t state, int16_t outerAdjust)
{
    const uint32_t entry = kDispatchTable[d] + state * 8u;
    put16(entry, static_cast<uint16_t>(outerAdjust));
    put16(entry + 2u, static_cast<uint16_t>(-1));
    put32(entry + 4u, stubAddress(0));
}

void putVirtualEntry(uint32_t state, int16_t outerAdjust, int16_t slotIndex, int16_t subobjectOffset,
                     uint32_t function, int16_t innerAdjust)
{
    const uint32_t entry = kDispatchTable[d] + state * 8u;
    put16(entry, static_cast<uint16_t>(outerAdjust));
    put16(entry + 2u, static_cast<uint16_t>(slotIndex));
    put16(entry + 4u, static_cast<uint16_t>(subobjectOffset));
    const uint32_t subobject = kSelf + static_cast<uint32_t>(static_cast<int32_t>(subobjectOffset));
    put32(subobject, kDispatchVtable);
    const uint32_t slot = kDispatchVtable + static_cast<uint32_t>(slotIndex) * 8u - 8u;
    put64(slot, (static_cast<uint64_t>(function) << 32u) | static_cast<uint16_t>(innerAdjust));
}

void checkCallbacks(bool dispatchExpected, uint32_t expectedDispatchThis, uint32_t expectedDt)
{
    GA2T_CHECK(stubs().seen.size() == (dispatchExpected ? 2u : 1u));
    if (dispatchExpected && stubs().seen.size() >= 1u) {
        const auto &call = stubs().seen[0];
        const bool bridge = call.ra == 0x10u;
        GA2T_CHECK(call.stub == 0u && call.a0 == expectedDispatchThis);
        GA2T_CHECK(call.f12 == expectedDt);
        GA2T_CHECK(call.sp + (bridge ? kCalloutGap : 0u) == kStack - 0x20u);
        if (bridge)
            GA2T_CHECK(call.frame[1] == kReturn);
        else
            GA2T_CHECK(get64(static_cast<uint32_t>(call.sp) + 8u) == kReturn);
    }
    if (stubs().seen.size() == (dispatchExpected ? 2u : 1u)) {
        const auto &base = stubs().seen[dispatchExpected ? 1u : 0u];
        GA2T_CHECK(base.stub == 1u && base.a0 == kSubobject - 4u);
        GA2T_CHECK(get32(kBaseResult) == 0u);
    }
}

void fixedDispatch(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 1u);
    putFixedEntry(2u, -12);
    gMutateIndex = 1u;
    stubs().effect = &effects501;
    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);
    (void)invoke<&CUnitOCHappy_vfn_2>(env, guest, kEntries[d], gptr<void>(kSelf), 0.625f);
    checkOuterFrame(env, savedF20);
    GA2T_CHECK(get32(kSelf + kIndexOffset) == 7u);
    checkCallbacks(true, kSelf - 12u, floatBitsOf(0.625f));
}

void virtualDispatch(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 1u);
    putVirtualEntry(2u, 5, 3, 0x700, stubAddress(0), -9);
    gMutateIndex = 1u;
    stubs().effect = &effects501;
    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);
    (void)invoke<&CUnitOCHappy_vfn_2>(env, guest, kEntries[d], gptr<void>(kSelf), 1.25f);
    checkOuterFrame(env, savedF20);
    GA2T_CHECK(get32(kSelf + kIndexOffset) == 7u);
    checkCallbacks(true, kSelf - 4u, floatBitsOf(1.25f));
}

void inactiveStillCallsBase(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 0u);
    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);
    (void)invoke<&CUnitOCHappy_vfn_2>(env, guest, kEntries[d], gptr<void>(kSelf), 0.375f);
    checkOuterFrame(env, savedF20);
    checkCallbacks(false, 0u, 0u);
}
}

int runW501C02074()
{
    const int before = ::ga2test::counters().failures;
    for (const bool guest : {false, true}) {
        fixedDispatch(guest);
        virtualDispatch(guest);
        inactiveStillCallsBase(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW501C02074);
}
#endif
GA2_END_DISC_NS
