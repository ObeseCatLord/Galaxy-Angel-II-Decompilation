#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kEntryInfo = 0x00810000u;
        constexpr uint32_t kCandidate = 0x00820000u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTimer = 0x9b4u, kState = 0x9b0u, kEntry = 0x9b8u, kOwner = 0x2fcu;
        constexpr uint32_t kTarget = 0x9c4u, kCleared = 0x9ecu, kTaskFlag = 0x9e8u;
        constexpr uint32_t kIndex = 0x9dcu, kCount = 0x9e0u, kList = 0x9c0u, kSelected = 0x2fcu;
        constexpr uint32_t kUsable = 0x364u, kPositive = 0x1d0u;
        constexpr uint32_t kOwnerPosition = 0x180u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTimer = 0xba4u, kState = 0xba0u, kEntry = 0xba8u, kOwner = 0x360u;
        constexpr uint32_t kTarget = 0xbb4u, kCleared = 0xbdcu, kTaskFlag = 0xbd8u;
        constexpr uint32_t kIndex = 0xbccu, kCount = 0xbd0u, kList = 0xbb0u, kSelected = 0x360u;
        constexpr uint32_t kUsable = 0x3ecu, kPositive = 0x208u;
        constexpr uint32_t kOwnerPosition = 0x190u;
#else
        constexpr uint32_t kTimer = 0xaa4u, kState = 0xaa0u, kEntry = 0xaa8u, kOwner = 0x340u;
        constexpr uint32_t kTarget = 0xab4u, kCleared = 0xadcu, kTaskFlag = 0xad8u;
        constexpr uint32_t kIndex = 0xaccu, kCount = 0xad0u, kList = 0xab0u, kSelected = 0x340u;
        constexpr uint32_t kUsable = 0x3bcu, kPositive = 0x204u;
        constexpr uint32_t kOwnerPosition = 0x190u;
#endif

        void checkSavedFrame(Env &env)
        {
            const uint32_t frame = kStack - 0xb0u;
            GA2T_CHECK(get64(frame + 0x80u) == pattern(16u));
            GA2T_CHECK(get64(frame + 0x88u) == pattern(17u));
            GA2T_CHECK(get64(frame + 0x90u) == pattern(18u));
            GA2T_CHECK(get64(frame + 0x98u) == pattern(19u));
            GA2T_CHECK(get64(frame + 0xa0u) == kReturn);
            GA2T_CHECK(get32(frame + 0xa8u) == floatBitsOf(env.ctx.f[20]));
            GA2T_CHECK(env.preserved());
        }

        void runNoEntry(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kSelf), 0, 0xc00u);
            put32(kSelf + kIndex, 0u);
            put32(kSelf + kCount, 0u);
            put32(kSelf + kTimer, floatBitsOf(2.25f));
            put32(kSelf + kState, 3u);
            (void)invoke<&C02086>(env, guest, kAddr_C02086, gptr<void>(kSelf), 0.5f);
            GA2T_CHECK(get32(kSelf + kTimer) == 0u);
            GA2T_CHECK(get32(kSelf + kState) == 5u);
            checkSavedFrame(env);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }

        void runSelectedWrongKind(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kSelf), 0, 0xc00u);
            std::memset(mem(kCandidate), 0, 0x500u);
            put32(kSelf + kIndex, 0u);
            put32(kSelf + kCount, 1u);
            put32(kSelf + 8u + kList, kCandidate);
            put32(kCandidate + kUsable, 1u);
            put32(kCandidate + kPositive, 1u);
            put32(kSelf + kEntry, kEntryInfo);
            put32(kEntryInfo + 4u, 3u);
            put32(kSelf + kTimer, floatBitsOf(0.25f));
            put32(kSelf + kState, 2u);
            (void)invoke<&C02086>(env, guest, kAddr_C02086, gptr<void>(kSelf), 0.375f);
            GA2T_CHECK(get32(kSelf + kSelected) == kCandidate);
            GA2T_CHECK(get32(kSelf + kTimer) == floatBitsOf(0.625f));
            GA2T_CHECK(get32(kSelf + kState) == 2u);
            checkSavedFrame(env);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }

        void runLiveNoShotReady(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kSelf), 0, 0xc00u);
            std::memset(mem(kEntryInfo), 0, 0x100u);
            std::memset(mem(kCandidate), 0, 0x500u);
            std::memset(mem(0x00830000u), 0, 0x200u);
            const uint32_t target = 0x00830000u;
            put32(kSelf + kIndex, 0u);
            put32(kSelf + kCount, 1u);
            put32(kSelf + 8u + kList, kCandidate);
            put32(kCandidate + kUsable, 1u);
            put32(kCandidate + kPositive, 1u);
            put32(kSelf + kEntry, kEntryInfo);
            put32(kEntryInfo + 4u, 4u);
            put32(kEntryInfo + 8u + 0x20u, floatBitsOf(0.0f));
            put32(kEntryInfo + 8u + 0x14u, floatBitsOf(0.0f));
            put32(kSelf + kTarget, target);
            put32(kCandidate + kOwnerPosition, floatBitsOf(0.0f));
            put32(kCandidate + kOwnerPosition + 4u, floatBitsOf(0.0f));
            put32(kCandidate + kOwnerPosition + 8u, floatBitsOf(0.0f));
            put32(kCandidate + kOwnerPosition + 0xcu, floatBitsOf(1.0f));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            put32(kCandidate + 0x1a0u, floatBitsOf(1.0f));
            put32(kCandidate + 0x1a4u, floatBitsOf(0.0f));
            put32(kCandidate + 0x1a8u, floatBitsOf(0.0f));
            put32(kCandidate + 0x1acu, floatBitsOf(1.0f));
#else
            put32(kCandidate + 0x190u, floatBitsOf(1.0f));
            put32(kCandidate + 0x194u, floatBitsOf(0.0f));
            put32(kCandidate + 0x198u, floatBitsOf(0.0f));
            put32(kCandidate + 0x19cu, floatBitsOf(1.0f));
#endif
            put32(target + 0xa0u, floatBitsOf(0.0f));
            put32(target + 0xa4u, floatBitsOf(2.0f));
            put32(target + 0xa8u, floatBitsOf(0.0f));
            put32(target + 0xacu, floatBitsOf(1.0f));
            put32(target + 0x90u, floatBitsOf(2.0f));
            put32(target + 0x94u, floatBitsOf(0.0f));
            put32(target + 0x98u, floatBitsOf(0.0f));
            put32(target + 0x9cu, floatBitsOf(1.0f));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kMatrix = 0x710u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMatrix = 0x870u;
#else
            constexpr uint32_t kMatrix = 0x780u;
#endif
            put32(kSelf + kMatrix + 0x00u, floatBitsOf(1.0f));
            put32(kSelf + kMatrix + 0x14u, floatBitsOf(1.0f));
            put32(kSelf + kMatrix + 0x28u, floatBitsOf(1.0f));
            put32(kSelf + kMatrix + 0x3cu, floatBitsOf(1.0f));
            put32(kSelf + kTimer, floatBitsOf(0.0f));
            put32(kSelf + kState, 2u);
            put32(kSelf + kCleared, 1u);
            put32(kSelf + kTaskFlag, 1u);
            (void)invoke<&C02086>(env, guest, kAddr_C02086, gptr<void>(kSelf), 0.0f);
            GA2T_CHECK(get32(kSelf + kOwner) == kCandidate);
            GA2T_CHECK(get32(kStack - 0xb0u + 0x30u) == floatBitsOf(1.0f));
            GA2T_CHECK(get32(kSelf + kTimer) == floatBitsOf(0.0f));
            GA2T_CHECK(get32(kSelf + kState) == 2u);
            GA2T_CHECK(get32(kSelf + kCleared) == 1u);
            GA2T_CHECK(get32(kSelf + kTaskFlag) == 1u);
            checkSavedFrame(env);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }
    }

    int runWT425C02086()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kAddr_C02086 == 0x0017bbb0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kAddr_C02086 == 0x001868c0u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kAddr_C02086 == 0x0017d650u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kAddr_C02086 == 0x0018a7e8u);
#else
        GA2T_CHECK(kAddr_C02086 == 0x001873e0u);
#endif
        for (bool guest : {false, true})
        {
            runNoEntry(guest);
            runSelectedWrongKind(guest);
            runLiveNoShotReady(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT425C02086);
}
GA2_END_DISC_NS
