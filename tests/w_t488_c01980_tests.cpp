#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t91.h"
#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry488 = 0x1810f0u;
constexpr uint32_t kVoiceBankWord488 = 0x2e952cu, kVoiceStatusWord488 = 0x2e8fbcu;
constexpr uint32_t kStateGate488 = 0x648u, kFlag488 = 0xc74u, kClear488 = 0xca0u, kUnitFlag488 = 0xa7cu;
constexpr uint32_t kCount488 = 0x210u, kCounter488 = 0xc8cu;
constexpr uint32_t kUpper488 = 0xc58u, kLower488 = 0xc54u, kHandle488 = 0xc94u, kFinalState488 = 0x334u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry488 = 0x184fd0u;
constexpr uint32_t kVoiceBankWord488 = 0x2f75dcu, kVoiceStatusWord488 = 0x2f7070u;
constexpr uint32_t kStateGate488 = 0x720u, kFlag488 = 0xd74u, kClear488 = 0xda0u, kUnitFlag488 = 0xb7cu;
constexpr uint32_t kCount488 = 0x21cu, kCounter488 = 0xd8cu;
constexpr uint32_t kUpper488 = 0xd58u, kLower488 = 0xd54u, kHandle488 = 0xd94u, kFinalState488 = 0x354u;
#else
constexpr uint32_t kEntry488 = 0x181c10u;
constexpr uint32_t kVoiceBankWord488 = 0x2ea5dcu, kVoiceStatusWord488 = 0x2ea06cu;
constexpr uint32_t kStateGate488 = 0x648u, kFlag488 = 0xc74u, kClear488 = 0xca0u, kUnitFlag488 = 0xa7cu;
constexpr uint32_t kCount488 = 0x210u, kCounter488 = 0xc8cu;
constexpr uint32_t kUpper488 = 0xc58u, kLower488 = 0xc54u, kHandle488 = 0xc94u, kFinalState488 = 0x334u;
#endif

constexpr uint32_t kSelf488 = 0x00900000u;
constexpr uint32_t kUnitSub488 = 0x00902000u, kUnitVtable488 = 0x00903000u;
constexpr uint32_t kVoiceBank488 = 0x00910000u, kVoiceStatus488 = 0x00920000u;
constexpr uint32_t kSoundManager488 = 0x00930000u;
constexpr uint32_t kKeyedTable488 = 0x00940000u, kKeyedNode488 = 0x00960000u, kReleaseVtable488 = 0x00961000u;
constexpr uint32_t kSlot488 = 7u, kSoundKey488 = (5u << 9u) | kSlot488;

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kSubOffset488 = 0x764u, kEnable488 = 0x184u, kNestedFrames488 = 0x50u;
#else
constexpr uint32_t kSubOffset488 = 0x684u, kEnable488 = 0x180u, kNestedFrames488 = 0x40u;
#endif
constexpr uint32_t kClearResult488 = 0x00904000u;
uint32_t gCallSp488 = 0u;
uint32_t gOuterF20Bits488 = 0u;
uint64_t gOuterSavedS0488 = 0u;
uint64_t gOuterSavedRa488 = 0u;

void captureUnitCall(unsigned stub, R5900Context *ctx)
{
    if (stub != 0u) return;
    gCallSp488 = static_cast<uint32_t>(::t115test::get(*ctx, 29u));
    const uint32_t outer = gCallSp488 + kCalloutGap + kNestedFrames488;
    std::memcpy(&gOuterSavedS0488, mem(outer), sizeof(gOuterSavedS0488));
    std::memcpy(&gOuterSavedRa488, mem(outer + 8u), sizeof(gOuterSavedRa488));
    gOuterF20Bits488 = get32(outer + 0x10u);
}

void seed(bool withSoundManager)
{
    clearArena();
    std::memset(mem(kSelf488), 0, 0x1000u);
    std::memset(mem(kUnitSub488), 0, 0x100u);
    std::memset(mem(kUnitVtable488), 0, 0x100u);
    std::memset(mem(kVoiceBank488), 0, 0x1000u);
    std::memset(mem(kVoiceStatus488), 0, 0x1000u);
    std::memset(mem(kSoundManager488), 0, 0x1000u);
    std::memset(mem(kKeyedTable488), 0, 0x3000u);
    std::memset(mem(kKeyedNode488), 0, 0x300u);
    std::memset(mem(kReleaseVtable488), 0, 0x100u);

    put32(kSelf488 + kSubOffset488, kUnitSub488);
    put32(kUnitSub488, kUnitVtable488);
    put16(kUnitVtable488 + 0x60u, 0u);
    put32(kUnitVtable488 + 0x64u, stubAddress(0u));
    put32(kSelf488 + 0x160u, 0u); // C01953 returns before scene/game traversal.
    put32(kSelf488 + kEnable488, 0u); // CUnit_vfn_2 takes its real virtual subobject path.
    put32(kSelf488 + kFinalState488, 5u);
    put32(kVoiceBankWord488, kVoiceBank488);
    put32(kVoiceStatusWord488, kVoiceStatus488);
    if (withSoundManager)
    {
        put32(kData_TwoVectorObjectPtr_2ccfac_t91, kSoundManager488);
        put32(kSoundManager488 + 0x94u, 0u);
        put32(kSoundManager488 + 0x98u, 0u);
    }

    gCallSp488 = 0u;
    gOuterF20Bits488 = 0u;
    gOuterSavedS0488 = 0u;
    gOuterSavedRa488 = 0u;
    stubs().reset();
    put32(kClearResult488, 0xabcdu);
    stubs().results[0] = {kClearResult488};
    stubs().effect = &captureUnitCall;
}

void invokeAndCheckFrame(Env &env, bool guest, float dt)
{
    const uint64_t entrySp = ::t115test::get(env.ctx, 29u);
    const uint32_t originalF20 = floatBitsOf(env.ctx.f[20]);
    invoke<&CUnitCrestPC_vfn_2_C01980>(env, guest, kEntry488, gptr<void>(kSelf488), dt);
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(env.ctx.f[20] == ::ga2::floatFromBits(originalF20));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(gCallSp488 + kCalloutGap + kNestedFrames488 + 0x20u == static_cast<uint32_t>(entrySp));
    GA2T_CHECK(get32(kClearResult488) == 0u);
    GA2T_CHECK(gOuterSavedS0488 == pattern(16u));
    GA2T_CHECK(gOuterSavedRa488 == kReturn);
    GA2T_CHECK(gOuterF20Bits488 == originalF20);
    GA2T_CHECK(!stubs().seen.empty());
    if (!stubs().seen.empty())
        GA2T_CHECK(stubs().seen.back().stub == 0u && stubs().seen.back().a0 == kUnitSub488);
}

void lowGateAndFloatComparison(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(false);
    put32(kSelf488 + kStateGate488, 6u);
    put32(kSelf488 + kFlag488, 1u);
    put32(kSelf488 + kClear488, 0xfeedu);
    put32(kSelf488 + kCount488, 1u);
    put32(kSelf488 + kCounter488, 1u);
    put32(kSelf488 + kUpper488, floatBitsOf(1.0f));
    put32(kSelf488 + kLower488, floatBitsOf(2.0f)); // upper < lower selects the saved handle gate.
    put32(kSelf488 + kHandle488, 0x1234u);
    invokeAndCheckFrame(env, guest, 0.25f);
    GA2T_CHECK(get32(kSelf488 + kClear488) == 0u);
    GA2T_CHECK(get32(kSelf488 + kFlag488) == 0u);
    GA2T_CHECK(get32(kSelf488 + kHandle488) == 0x1234u);
    GA2T_CHECK(get32(kSelf488 + kUnitFlag488) == 1u);
    GA2T_CHECK(stubs().seen.size() == 1u);
}

void highGateAndResetTimer(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(false);
    put32(kSelf488 + kStateGate488, 7u);
    put32(kSelf488 + kFlag488, 1u);
    put32(kSelf488 + kFinalState488, 3u); // neither 2 nor 5 clears the flag.
    put32(kSelf488 + kCount488, 0u);
    put32(kSelf488 + kCounter488, 9u);
    put32(kSelf488 + kUpper488, floatBitsOf(2.0f));
    put32(kSelf488 + kLower488, floatBitsOf(1.0f));
    invokeAndCheckFrame(env, guest, 0.5f);
    GA2T_CHECK(get32(kSelf488 + kFlag488) == 0u);
    GA2T_CHECK(get32(kSelf488 + kCounter488) == 0u);
    GA2T_CHECK(get32(kSelf488 + kLower488) == floatBitsOf(2.0f));
    GA2T_CHECK(get32(kSelf488 + kHandle488) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u); // zero handle skips release and voice-reference calls.
}

void acquireSoundOnPositiveCounter(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(true);
    put32(kSelf488 + kStateGate488, 7u);
    put32(kSelf488 + kFlag488, 1u);
    put32(kSelf488 + kFinalState488, 5u); // retain the flag for mode 5.
    put32(kSelf488 + kCount488, 1u);
    put32(kSelf488 + kCounter488, 1u);
    put32(kSelf488 + kUpper488, floatBitsOf(3.0f));
    put32(kSelf488 + kLower488, floatBitsOf(2.0f)); // false compare selects the positive counter.
    put32(kSelf488 + kHandle488, 0u);
    invokeAndCheckFrame(env, guest, 0.75f);
    GA2T_CHECK(get32(kSelf488 + kFlag488) == 1u);
    GA2T_CHECK(get32(kSelf488 + kCounter488) == 1u);
    GA2T_CHECK(get32(kSelf488 + kHandle488) == 0u); // synthetic sound manager returns no matching entry.
    GA2T_CHECK(stubs().seen.back().stub == 0u);
}

void acquireSoundWhenUpperIsBelowLower(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(true);
    put32(kSelf488 + kStateGate488, 7u);
    put32(kSelf488 + kFlag488, 0u);
    put32(kSelf488 + kCount488, 1u);
    put32(kSelf488 + kCounter488, 0u); // ignored on the taken bc1tl path.
    put32(kSelf488 + kUpper488, floatBitsOf(1.0f));
    put32(kSelf488 + kLower488, floatBitsOf(2.0f)); // upper < lower tests the handle, not the counter.
    put32(kSelf488 + kHandle488, 0u);
    invokeAndCheckFrame(env, guest, 0.375f);
    GA2T_CHECK(get32(kSelf488 + kHandle488) == 0u); // the empty synthetic manager makes the real acquire callee return zero.
    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 0u);
}

void releaseSoundOnInactiveCounter(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(false);
    put32(kData_Ptr_2badf0_t119, kKeyedTable488);
    put32(kKeyedTable488 + 0x82cu + 4u * kSlot488, kSoundKey488);
    put32(kKeyedTable488 + 0x2cu + 4u * kSlot488, kKeyedNode488);
    put32(kKeyedNode488, kReleaseVtable488 - 0x18u);
    put32(kKeyedNode488 + 4u, kKeyedNode488 + 0x100u);
    put32(kKeyedNode488 + 8u, kKeyedNode488 + 0x200u);
    put16(kReleaseVtable488, 0u);
    put32(kReleaseVtable488 + 4u, stubAddress(1u));
    stubs().results[1] = {0u, 1u};
    put32(kSelf488 + kStateGate488, 7u);
    put32(kSelf488 + kFlag488, 0u);
    put32(kSelf488 + kCount488, 1u);
    put32(kSelf488 + kCounter488, 0u);
    put32(kSelf488 + kUpper488, floatBitsOf(2.0f));
    put32(kSelf488 + kLower488, floatBitsOf(1.0f));
    put32(kSelf488 + kHandle488, kSoundKey488);
    invokeAndCheckFrame(env, guest, 0.125f);
    GA2T_CHECK(get32(kSelf488 + kHandle488) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u)
    {
        GA2T_CHECK(stubs().seen[0].stub == 1u);
        GA2T_CHECK(stubs().seen[0].a0 == kKeyedNode488 && stubs().seen[0].a1 == 3u);
        GA2T_CHECK(stubs().seen[1].stub == 0u && stubs().seen[1].a0 == kUnitSub488);
    }
}
}

int runW488C01980()
{
    const int before = counters().failures;
    for (const bool guest : {false, true})
    {
        lowGateAndFloatComparison(guest);
        highGateAndResetTimer(guest);
        acquireSoundOnPositiveCounter(guest);
        acquireSoundWhenUpperIsBelowLower(guest);
        releaseSoundOnInactiveCounter(guest);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW488C01980);
}
GA2_END_DISC_NS
#endif
