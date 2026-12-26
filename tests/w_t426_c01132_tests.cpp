#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t422.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>
#include <initializer_list>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kManager = 0x00901000u;
constexpr uint32_t kCg = 0x00902000u;
constexpr uint32_t kFramework = 0x00910000u;
constexpr uint32_t kChildren = 0x00911000u;
constexpr uint32_t kChild = 0x00912000u;
constexpr uint32_t kVtable = 0x00913000u;
constexpr uint32_t kTable = 0x00914000u;
constexpr uint32_t kSoundTestFramework = kData_Ptr_ChapterFramework_t422;

void prepareSoundTest(Env &env, int32_t selected, int32_t page, int32_t count,
                      std::initializer_list<uint64_t> answers)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t voices=0x960000, busy=0x970000;
    put32(kData_Word_VoiceManager_t227, voices);
    put32(busy+8, 1);
    for (uint32_t i=0; i<24; ++i) put32(voices+8+4*i, busy);
    put32(kSelf + 0x04u, kManager);
    put32(kSelf + 0x08u, 1u);
    put32(kSelf + 0x14u, kCg);
    put32(kSelf + 0x44u, 0xffffffffu);
    put32(kSelf + 0x48u, static_cast<uint32_t>(selected));
    put32(kSelf + 0x4cu, static_cast<uint32_t>(page));
    put32(kSelf + 0x50u, static_cast<uint32_t>(count));
    put32(kCg + 8u, 4u);
    put32(kCg + 0x10u, 4u);

    // C00307 reads the pointer at framework +0x24. C00363 reads the indexed words at
    // children +0x48; C00363/C00347 dispatch through these two vtable slots.
    put32(kSoundTestFramework, kFramework);
    put32(kFramework + 0x24u, kChildren);
    put32(kChildren + 0x40u, 0u);
    put32(kChildren + 0x48u, kTable);
    for (uint32_t key : {1u, 2u, 5u, 6u})
        put32(kTable + 4u * key, 0x100u + key);
    put32(kChildren, kChild);
    vtableSlot(kChild, kVtable, 0x10u, 0, stubAddress(0));
    vtableSlot(kChild, kVtable, 0x20u, 0, stubAddress(0));
    stubs().results[0].assign(answers.begin(), answers.end());
}

void navigationCase(bool guest, int32_t selected, int32_t page, int32_t count,
                    std::initializer_list<uint64_t> answers, int32_t expectedSelected,
                    int32_t expectedPage, unsigned expectedCalls)
{
    Env env;
    if (!env.ok)
        return;
    prepareSoundTest(env, selected, page, count, answers);
    (void)invoke<&COmakeSoundTest_vfn_2>(env, guest, kAddr_COmakeSoundTest_vfn_2, gptr<void>(kSelf));
    GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x48u)) == expectedSelected);
    GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x4cu)) == expectedPage);
    GA2T_CHECK(stubs().seen.size() == expectedCalls);
    GA2T_CHECK(env.preserved());
}

void soundTestNavigation(bool guest)
{
    // Branch keys follow the listing's order: left, right, page up, page down.
    navigationCase(guest, 3, 3, 12, {1}, 2, 2, 4);
    navigationCase(guest, 3, 1, 12, {0, 1}, 4, 1, 5);
    navigationCase(guest, 3, 2, 12, {0, 0, 1}, 0, 0, 6);
    navigationCase(guest, 10, 0, 13, {0, 0, 0, 1}, 12, 6, 7);

    Env env;
    if (!env.ok) return;
    prepareSoundTest(env, 3, 0, 12, {0,0,0,0,0,1});
    constexpr uint32_t bgm=0x980000, marker=0x990000;
    put32(kData_Ptr_BgmMgr_t216, bgm);
    put32(bgm+0x2d00+0xabb8, 1);
    put32(kSelf+0x44, 3);
    put32(kSelf+0x18, marker);
    put32(marker+0x10, 0x20000000u);
    invoke<&COmakeSoundTest_vfn_2>(env, guest, kAddr_COmakeSoundTest_vfn_2, gptr<void>(kSelf));
    GA2T_CHECK(get32(kSelf+0x44)==0xffffffffu);
    GA2T_CHECK(get32(bgm+0x2d00+0xaba4)==0xffffffffu);
    GA2T_CHECK((get32(marker+0x10)&0x20000000u)==0);
    GA2T_CHECK(stubs().seen.size()==6);
    GA2T_CHECK(env.preserved());
}
}

int runW426C01132()
{
    const int before = ::ga2test::counters().failures;
    soundTestNavigation(false);
    soundTestNavigation(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW426C01132);
}
#endif
GA2_END_DISC_NS
