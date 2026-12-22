// t158: art-free tests of the small routines: the powf tail call (C05486), the interrupt handler release (C04564),
// PatchIsNeeded (C05974), the SIF DMA send (C05072) and the record range fill (C06551).
#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        uint32_t get158(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void put158(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        uint64_t sign(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // Env, plus the syscall override table restored.
        struct Overrides
        {
            Env &env;
            uint32_t number = 0;
            explicit Overrides(Env &e) : env(e) {}
            void set(uint32_t n)
            {
                number = n;
                env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, n, 0x00180000u);
            }
            ~Overrides()
            {
                if (number)
                    env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, number, 0u);
            }
        };
        struct CtxRestore
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxRestore() { ::ga2::g_env.ctx = old; }
        };
    }

    int runW158PowfTail()
    {
        const int before = counters().failures;
        CtxRestore restore;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            env.prepare();
            // powf(x, 0) is 1 for every x, powf(x, 1) is x, powf(1, y) is 1: exact results that need no tables
            for (const auto &c : {std::pair<float, float>{3.5f, 0.0f}, std::pair<float, float>{-7.25f, 1.0f}})
            {
                env.prepare();
                const uint64_t got = invoke<&Libc_PowfTail_C05486>(env, guest, kAddr_Libc_PowfTail_C05486, c.first, c.second);
                const float expect = c.second == 0.0f ? 1.0f : c.first;
                if (guest)
                {
                    GA2T_CHECK(floatBitsOf(env.ctx.f[0]) == floatBitsOf(expect));
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
                }
                else
                    GA2T_CHECK(got == ::ga2::abi::toRaw(expect));
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158PowfTail);

    int runW158ReleaseIntc()
    {
        const int before = counters().failures;
        CtxRestore restore;
        constexpr uint32_t kSelf = 0x00900000u, kMode = 0x00901000u;
        struct Case
        {
            uint32_t mode;
            int32_t id;
            uint32_t cause;
        };
        const Case cases[] = {{kMode, 5, 10u}, {kMode, 0, 10u}, {0x10000010u, 7, 9u}, {0x10000810u, 3, 10u},
                              {kMode, -1, 0u}, {kMode, static_cast<int32_t>(0x80000000u), 0u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                Overrides overrides(env);
                overrides.set(17u); // RemoveIntcHandler answers -1 exactly when it receives call 17
                put158(kSelf, c.mode);
                put158(kSelf + 0x18u, static_cast<uint32_t>(c.id));
                put158(kMode, 0xdeadbeefu);
                const uint64_t got =
                    invoke<&Common_ReleaseIntcHandler_C04564>(env, guest, kAddr_Common_ReleaseIntcHandler_C04564, gptr<void>(kSelf));
                if (c.mode == kMode)
                    GA2T_CHECK(get158(kMode) == 0u);
                if (c.id >= 0)
                {
                    GA2T_CHECK(static_cast<int32_t>(got) == -1);
                    GA2T_CHECK(get(env.ctx, 3u) == 17u && get(env.ctx, 4u) == c.cause && get(env.ctx, 5u) == sign(c.id));
                    GA2T_CHECK(get158(kSelf + 0x18u) == 0xffffffffu);
                }
                else
                {
                    GA2T_CHECK(static_cast<int32_t>(got) == c.id);
                    GA2T_CHECK(get158(kSelf + 0x18u) == static_cast<uint32_t>(c.id));
                    GA2T_CHECK(!guest || get(env.ctx, 3u) == pattern(3u));
                }
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == pattern(16u) && ::ga2::load<uint64_t>(kStack - 8u) == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158ReleaseIntc);

    int runW158PatchIsNeeded()
    {
        const int before = counters().failures;
        CtxRestore restore;
        constexpr uint32_t kOld = 0x00900000u, kNew = 0x00900010u;
        for (const bool guest : {true, false})
            for (const bool dropped : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                // the port's configuration word: start with version 0 and some other fields set
                put158(kOld, 0x00050012u);
                (void)SetOsdConfigParam(kOld);
                (void)GetOsdConfigParam(kOld);
                const uint32_t stored = get158(kOld);
                env.prepare();
                Overrides overrides(env);
                if (dropped)
                    overrides.set(74u); // the writes do not reach the configuration: the version reads back as 0
                const uint64_t got = invoke<&PatchIsNeeded>(env, guest, kAddr_PatchIsNeeded);
                GA2T_CHECK(static_cast<int32_t>(got) == (dropped ? 1 : 0));
                const uint32_t frame = kStack - 0x30u;
                GA2T_CHECK(get158(frame) == stored);
                GA2T_CHECK(get158(frame + 4u) == (dropped ? stored : (stored & 0xffff1fffu) | 0x2000u));
                if (guest)
                {
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x20u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                (void)GetOsdConfigParam(kNew);
                GA2T_CHECK(get158(kNew) == stored); // the old configuration is back
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158PatchIsNeeded);

    int runW158SifDmaSend()
    {
        const int before = counters().failures;
        CtxRestore restore;
        constexpr uint32_t kSrc = 0x00900000u, kDest = 0x00040000u; // dest: an IOP address
        for (const bool guest : {true, false})
            for (const int64_t size : {int64_t{0x40}, int64_t{0}, int64_t{-1}, int64_t{-0x100000000ll + 0x40}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                for (uint32_t i = 0; i < 0x80u; ++i)
                    mem(kSrc)[i] = static_cast<uint8_t>(i + 1u);
                uint8_t sent[0x80]{};
                GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest, sent, sizeof sent));
                const uint64_t got = invoke<&Common_SifDmaSendAndWait_C05072>(env, guest, kAddr_Common_SifDmaSendAndWait_C05072,
                                                                              kDest, kSrc, size);
                const uint32_t frame = kStack - 0x30u;
                GA2T_CHECK(env.scope.runtime.readIopMemory(kDest, sent, sizeof sent));
                if (size > 0)
                {
                    GA2T_CHECK(got == static_cast<uint64_t>(size));
                    GA2T_CHECK(std::memcmp(sent, mem(kSrc), 0x40u) == 0 && sent[0x40] == 0u);
                    GA2T_CHECK(get158(frame) == kSrc && get158(frame + 4u) == kDest && get158(frame + 8u) == 0x40u &&
                               get158(frame + 0xcu) == 0u);
                    GA2T_CHECK(get(env.ctx, 3u) == 0x76u); // the last kernel call is sceSifDmaStat
                }
                else
                {
                    GA2T_CHECK(got == 0u);
                    GA2T_CHECK(sent[0] == 0u && get158(frame + 4u) == 0u);
                }
                if (guest)
                {
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x18u) == pattern(17u));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x20u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158SifDmaSend);

    int runW158FillRecords()
    {
        const int before = counters().failures;
        CtxRestore restore;
        constexpr uint32_t kRange = 0x00900000u, kValue = 0x00902000u;
        for (const bool guest : {true, false})
            for (const unsigned count : {0u, 1u, 3u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                std::memset(mem(kRange), 0, 0x200u);
                std::memset(mem(kValue), 0, 0x40u);
                put158(kValue, 0x11111111u);
                put158(kValue + 4u, 0x80000001u);
                // The vectors of the value are empty: assigning one only sets the end of the destination to its begin.
                for (unsigned i = 0; i <= count; ++i)
                    for (const uint32_t v : {0x08u, 0x18u, 0x28u})
                    {
                        const uint32_t at = kRange + 0x38u * i + v;
                        put158(at + 4u, 0x00a00000u + 0x38u * i + v);
                        put158(at + 8u, 0x00a00100u);
                        put158(at + 0xcu, 0x00a00100u);
                    }
                const uint64_t last = kRange + 0x38u * count;
                invoke<&Game_FillRecords38_C06551>(env, guest, kAddr_Game_FillRecords38_C06551, uint64_t{kRange}, last, uint64_t{kValue});
                for (unsigned i = 0; i <= count; ++i)
                {
                    const uint32_t at = kRange + 0x38u * i;
                    const bool filled = i < count;
                    GA2T_CHECK(get158(at) == (filled ? 0x11111111u : 0u));
                    GA2T_CHECK(get158(at + 4u) == (filled ? 0x80000001u : 0u));
                    for (const uint32_t v : {0x08u, 0x18u, 0x28u})
                        GA2T_CHECK(get158(at + v + 8u) == (filled ? 0x00a00000u + 0x38u * i + v : 0x00a00100u));
                }
                if (guest)
                {
                    const uint32_t frame = kStack - 0x40u;
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x30u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158FillRecords);
}
GA2_END_DISC_NS
