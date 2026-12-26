#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

#if !GA2_FAMILY_IS(A)
    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kRecord = 0x00810000u;
        constexpr uint32_t kLink = 0x00820000u;
        constexpr uint32_t kChild = 0x00830000u;
        constexpr uint32_t kOwner = 0x00840000u;
        constexpr uint32_t kTab = 0x00900000u;

#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSceneGlobal = 0x002e8fbcu;
        constexpr uint32_t kSceneType = 0x554u;
        constexpr uint32_t kSceneMode = 0x450u;
        constexpr uint32_t kSceneChild = 0x3bcu;
        constexpr uint32_t kSceneCount = 0x204u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSceneGlobal = 0x002f7070u;
        constexpr uint32_t kSceneType = 0x5fcu;
        constexpr uint32_t kSceneMode = 0x4f0u;
        constexpr uint32_t kSceneChild = 0x3ecu;
        constexpr uint32_t kSceneCount = 0x208u;
#else
        constexpr uint32_t kSceneGlobal = 0x002ea06cu;
        constexpr uint32_t kSceneType = 0x554u;
        constexpr uint32_t kSceneMode = 0x450u;
        constexpr uint32_t kSceneChild = 0x3bcu;
        constexpr uint32_t kSceneCount = 0x204u;
#endif

        void seedBase(uint32_t linkValue, uint32_t state)
        {
            std::memset(mem(kSelf), 0x91, 0x200u);
            std::memset(mem(kRecord), 0x82, 0x200u);
            std::memset(mem(kLink), 0x73, 0x200u);
            put32(kSelf + 0xb4u, kRecord);
            put32(kRecord + 0x28u, kLink);
            put32(kRecord + 0x50u, state);
            put32(kLink + 0x160u, linkValue);
        }

        void checkSavedPrologue(Env &env)
        {
            const uint32_t frame = kStack - 0x130u;
            GA2T_CHECK(get64(frame + 0xf0u) == pattern(16u));
            GA2T_CHECK(get64(frame + 0xf8u) == pattern(17u));
            GA2T_CHECK(get64(frame + 0x100u) == pattern(18u));
            GA2T_CHECK(get64(frame + 0x108u) == pattern(19u));
            GA2T_CHECK(get64(frame + 0x110u) == pattern(20u));
            GA2T_CHECK(get64(frame + 0x118u) == kReturn);
            GA2T_CHECK(get32(frame + 0x120u) == floatBitsOf(env.ctx.f[20]));
            GA2T_CHECK(env.preserved());
        }

        void checkInactiveLink(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedBase(0u, 0u);
            std::memset(mem(kStack - 0x200u), 0xa5, 0x200u);
            (void)invoke<&C03086>(env, guest, kAddr_C03086, gptr<void>(kSelf), 0.375f);
            GA2T_CHECK(get32(kRecord + 0x50u) == 0u);
            GA2T_CHECK(get32(kLink + 0x160u) == 0u);
            GA2T_CHECK(get32(kRecord + 0x24u) == 0x82828282u);
            checkSavedPrologue(env);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }

        void emptyQueueTable()
        {
            put32(kData_Word_C00090_HandleTable_t131, kTab);
            put32(kTab + 4u, kTab + 0x100u);
            put32(kTab + 8u, kTab + 0x100u);
            put32(kTab + 0x14u, kTab + 0x200u);
        }

        void checkLiveStateTimerAndQueue(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedBase(1u, 1u);
            put32(kSceneGlobal, kOwner);
            put32(kOwner + kSceneType, 0x11223344u);
            put32(kOwner + kSceneMode, 0u);
            put32(kLink + 0x168u, 0x55667788u);
            put32(kLink + kSceneChild, 0u);
            put32(kLink + kSceneCount, 0u);
            put32(kRecord + 0x2cu, 0u);
            put32(kRecord + 0x30u, kChild);
            put32(kRecord + 0x58u, 0u);
            put32(kSelf + 0x30u, 0x00400000u);
            put32(kRecord + 0x24u, floatBitsOf(2.0f));
            put32(kChild + 0x34u, floatBitsOf(4.0f));
            emptyQueueTable();
            std::memset(mem(kStack - 0x200u), 0xa5, 0x200u);

            (void)invoke<&C03086>(env, guest, kAddr_C03086, gptr<void>(kSelf), 0.75f);
            GA2T_CHECK(get32(kRecord + 0x24u) == floatBitsOf(2.75f));
            GA2T_CHECK(get32(kRecord + 0x50u) == 1u);
            // C03078 has returned before the queue call. C00090 stores two
            // copies of self->handle at the base of its own 0x30-byte frame.
            GA2T_CHECK(get32(kStack - 0x160u) == 0x00400000u);
            GA2T_CHECK(get32(kStack - 0x15cu) == 0x00400000u);
            checkSavedPrologue(env);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }
    }

    int runWT425C03086()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kAddr_C03086 == 0x001d0c48u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kAddr_C03086 == 0x001d8390u);
#else
        GA2T_CHECK(kAddr_C03086 == 0x001d17e0u);
#endif
        for (bool guest : {false, true})
        {
            checkInactiveLink(guest);
            checkLiveStateTimerAndQueue(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT425C03086);
#endif
}
GA2_END_DISC_NS
