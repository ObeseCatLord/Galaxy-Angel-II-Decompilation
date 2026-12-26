// Art-free C00397 checks for its rejected-reader path and final entry selection.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf397 = 0x00940000u;
constexpr uint32_t kPath397 = 0x00941000u;
constexpr uint32_t kEntryArray397 = 0x00942000u;
constexpr uint32_t kSelectedEntry397 = 0x00943000u;
constexpr uint32_t kEntryAddress397[]{0x001169f0u, 0x00116ac8u, 0x00116a70u, 0x00116ac8u, 0x00116ac8u};
constexpr uint32_t kFrameSize397 = 0xd0u;
constexpr uint32_t kSelectorSentinel397 = 0xdeadbeefu;
constexpr uint32_t kAxoBegin397 = 0xa0a00001u;
constexpr uint32_t kAxoEnd397 = 0xa0a00002u;
constexpr uint32_t kModelBegin397 = 0xb0b00001u;
constexpr uint32_t kModelEnd397 = 0xb0b00002u;
constexpr uint32_t kRecordBegin397 = 0xc0c00001u;
constexpr uint32_t kRecordEnd397 = 0xc0c00002u;
constexpr uint32_t kAtomicBegin397 = 0xd0d00001u;
constexpr uint32_t kAtomicEnd397 = 0xd0d00002u;

void setup397(bool negativeState)
{
    std::memset(mem(kSelf397), 0, 0x80u);
    std::memset(mem(kEntryArray397), 0, 0x20u);
    std::memset(mem(kSelectedEntry397), 0, 0x40u);

    // A trailing separator makes C00153 reject the path before any host or disc file lookup.
    std::strcpy(reinterpret_cast<char *>(mem(kPath397)), "synthetic/");
    put32(kSelf397 + 0x44u, kEntryArray397);
    put32(kSelf397 + 0x50u, 0u);
    put32(kSelf397 + 0x104u, kSelectorSentinel397);
    put32(kEntryArray397, kSelectedEntry397);
    put32(kSelectedEntry397 + 4u, negativeState ? 0xffffffffu : 0u);
    put32(kSelectedEntry397 + 0xcu, 0x3f800000u);
    put32(kSelectedEntry397 + 0x10u, 0x3f400000u);
    put32(kSelectedEntry397 + 0x14u, 0x40000000u);

    put32(kSelf397 + 0x28u, kAxoBegin397);
    put32(kSelf397 + 0x2cu, kAxoEnd397);
    put32(kSelf397 + 0x38u, kModelBegin397);
    put32(kSelf397 + 0x3cu, kModelEnd397);
    put32(kSelf397 + 0x48u, kRecordBegin397);
    put32(kSelf397 + 0x4cu, kRecordEnd397);
    put32(kSelf397 + 0x5cu, kAtomicBegin397);
    put32(kSelf397 + 0x60u, kAtomicEnd397);
}

void rejectedIndexPath397(bool guest, bool negativeState)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    t157test::seedStdio();
    setup397(negativeState);
    const uint32_t initialF20 = floatBitsOf(env.ctx.f[20]);

    const uint64_t result = invoke<&C00397_Load>(env, guest, kEntryAddress397[GA2_DISC],
        gptr<void>(kSelf397), gptr<const char>(kPath397));

    GA2T_CHECK(result == 1u);
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == initialF20);

    const uint32_t frame = kStack - kFrameSize397;
    GA2T_CHECK(get64(frame + 0x70u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x78u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x80u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x88u) == pattern(19u));
    GA2T_CHECK(get64(frame + 0x90u) == pattern(20u));
    GA2T_CHECK(get64(frame + 0x98u) == pattern(21u));
    GA2T_CHECK(get64(frame + 0xa0u) == pattern(22u));
    GA2T_CHECK(get64(frame + 0xa8u) == pattern(23u));
    GA2T_CHECK(get64(frame + 0xb0u) == pattern(30u));
    GA2T_CHECK(get64(frame + 0xb8u) == kReturn);
    GA2T_CHECK(get32(frame + 0xc0u) == initialF20);

    GA2T_CHECK(get32(kSelf397 + 0x50u) == 0u);
    GA2T_CHECK(get32(kSelf397 + 0x100u) == (negativeState ? 0u : 1u));
    GA2T_CHECK(get32(kSelf397 + 0x104u) == (negativeState ? kSelectorSentinel397 : 0x3f400000u));
    GA2T_CHECK(get32(kSelf397 + 0x44u) == kEntryArray397);
    GA2T_CHECK(get32(kSelf397 + 0x28u) == kAxoBegin397 && get32(kSelf397 + 0x2cu) == kAxoEnd397);
    GA2T_CHECK(get32(kSelf397 + 0x38u) == kModelBegin397 && get32(kSelf397 + 0x3cu) == kModelEnd397);
    GA2T_CHECK(get32(kSelf397 + 0x48u) == kRecordBegin397 && get32(kSelf397 + 0x4cu) == kRecordEnd397);
    GA2T_CHECK(get32(kSelf397 + 0x5cu) == kAtomicBegin397 && get32(kSelf397 + 0x60u) == kAtomicEnd397);
}
}

int runW506C00397()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        rejectedIndexPath397(guest, false);
        rejectedIndexPath397(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW506C00397);
}
#endif
GA2_END_DISC_NS
