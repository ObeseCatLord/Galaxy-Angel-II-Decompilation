// t134: art-free tests of the scene-object wrappers C02843/C02844 (flag 0x40 set/clear plus a state word) and C02894 (the scene
// init call). Each case runs as a guest entry through the call-in thunk and as a C++ call; the expected memory image comes from
// running the wrapped native directly on an identical state (what the listing does) plus the listing's own state-word store.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t114.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u, kStateWord = 0xB94u;
        constexpr uint32_t kFirst = 0xB00u, kSecond = 0xCE0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u, kStateWord = 0xD80u;
        constexpr uint32_t kFirst = 0xC6Cu, kSecond = 0xECCu;
#else
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u, kStateWord = 0x6F0u;
        constexpr uint32_t kFirst = 0x660u, kSecond = 0x828u;
#endif
        constexpr uint32_t kSelf = 0x00900000u;
        std::vector<uint8_t> image(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        uint64_t runWrapper(int which, Env &env, bool guest)
        {
            switch (which)
            {
            case 0: return invoke<&Game_SetFlag40AndClearStateWord_C02843>(env, guest, kAddr_Game_SetFlag40AndClearStateWord_C02843);
            default: return invoke<&Game_ClearFlag40AndSetStateWord_C02844>(env, guest, kAddr_Game_ClearFlag40AndSetStateWord_C02844);
            }
        }
    }

    int runW134FlagStateWrappers()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134FlagStateWrappers\n", GA2_DISC_NAME);
        for (int which = 0; which < 2; ++which)
            for (bool guest : {true, false})
                for (int variant = 0; variant < 3; ++variant)
                {
                    const bool set = which == 0;
                    // 0: guard allows 0x40 and the current word permits the change; 1: guard lacks it (nothing written by the
                    // callee); 2: the current word blocks the change (set: flag present; clear: flag absent)
                    uint32_t guard = 0x40u | 0x10000u;
                    uint32_t current = set ? 0x40000u : (0x40u | 0x40000u);
                    if (variant == 1)
                        guard = 0x10000u;
                    if (variant == 2)
                        current = set ? (0x40u | 0x40000u) : 0x40000u;
                    const auto prime = [&]() {
                        std::memset(mem(kSelf), 0x5A, 0x1000u);
                        put32(kData_Ptr_2cca6c_t114, kSelf);
                        put32(kSelf + kGuard, guard);
                        put32(kSelf + kCurrent, current);
                        put32(kSelf + kStateWord, 0xA5A5A5A5u);
                    };
                    std::vector<uint8_t> viaWrapper, viaReference;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        prime();
                        const uint64_t got = runWrapper(which, env, guest);
                        viaWrapper = image(kSelf, 0x1000u);
                        GA2T_CHECK(got == 0u);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x10u) == pattern(16)); // sd s0, 0($sp)
                        GA2T_CHECK(get64(kStack - 0x8u) == kReturn);       // sd ra, 8($sp)
                        GA2T_CHECK(get32(kSelf + kStateWord) == (set ? 0u : 1u));
                    }
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        prime();
                        if (set)
                            (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(kSelf), 0x40u);
                        else
                            (void)Game_ClearFlagAndRunHandlers_C01665(gptr<void>(kSelf), 0x40u);
                        put32(kSelf + kStateWord, set ? 0u : 1u);
                        viaReference = image(kSelf, 0x1000u);
                    }
                    GA2T_CHECK(viaWrapper == viaReference);
                    if (variant == 0)
                    {
                        // the flag change really happened in the passing case
                        std::vector<uint8_t> untouched(0x1000u, 0x5A);
                        GA2T_CHECK(viaWrapper != untouched);
                    }
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134FlagStateWrappers);

    int runW134SceneInit()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134SceneInit\n", GA2_DISC_NAME);
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            constexpr uint32_t root = kSelf, childA = 0x00910000u, childB = 0x00911000u, nodeA = 0x00920000u, nodeB = 0x00920200u,
                               object = 0x00930000u, manager = 0x00940000u;
            put32(kData_Ptr_2cca6c_t114, root);
            put32(root + kFirst, childA);
            put32(root + kSecond, childB);
            for (const uint32_t offset : {0x458u, 0x460u, 0x500u})
                put32(root + offset, manager);
            put32(childA + 0x10u, nodeA);
            put32(nodeA, nodeB);
            put32(nodeB, 0u);
            std::memset(mem(nodeA + 4u), 0x5A, 0x100);
            std::memset(mem(nodeB + 4u), 0x5A, 0x100);
            put32(childB + 0x160u, object);
            put32(childB + 0x16Cu, 0x77u);
            put32(object + 8u, 3u);
            put32(object + 0x10u, 0xFFFFFFFFu);
            const uint64_t got = invoke<&Game_RunInitSceneChildren_C02894>(env, guest, kAddr_Game_RunInitSceneChildren_C02894);
            GA2T_CHECK(got == 0u);
            GA2T_CHECK(env.preserved() && entered(env, guest));
            GA2T_CHECK(get32(nodeA + 0x6Cu) == 6u && get32(nodeA + 0x7Cu) == 1u);
            GA2T_CHECK(get32(nodeB + 0x6Cu) == 6u && get32(nodeB + 0x7Cu) == 1u);
            GA2T_CHECK(get32(object + 0x10u) == 0xDFFFFFFFu);
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra, 0($sp)
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134SceneInit);
}
GA2_END_DISC_NS
