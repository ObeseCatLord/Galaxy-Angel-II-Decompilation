// t295: synthetic background cache cancellation.
#include "ga2gen.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t caches295 = 0x00950000u, first295 = 0x00951000u;
        constexpr uint32_t second295 = 0x00952000u, name295 = 0x00953000u;

        void seed295()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            for (uint32_t a : {first295, second295})
            {
                std::memset(mem(a), 0, 0x100u);
                put32(a + 0x78u, a + 0x78u);
                put32(a + 0x7cu, a + 0x78u);
            }
            put32(caches295, first295);
            put32(caches295 + 4u, second295);
            std::memcpy(mem(name295), "entry", 6u);
        }
        void cachesTest295(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            seed295();
            (void)invoke<&Game_CancelBackgroundCaches_C03253>(env, guest,
                kAddr_Game_CancelBackgroundCaches_C03253, gptr<void>(caches295));
            GA2T_CHECK(get32(first295 + 0x78u) == first295 + 0x78u);
            GA2T_CHECK(get32(second295 + 0x78u) == second295 + 0x78u);
        }
        void entryTest295(bool guest)
        {
            for (int32_t index = 0; index != 2; ++index)
            {
                Env env;
                if (!env.ok) return;
                env.prepare();
                seed295();
                const uint64_t result = invoke<&Game_CancelBackgroundCacheEntry_C03255>(env, guest,
                    kAddr_Game_CancelBackgroundCacheEntry_C03255, gptr<void>(caches295), index,
                    gptr<const char>(name295));
                GA2T_CHECK(result == 0u);
                GA2T_CHECK(get32(first295 + 0x78u) == first295 + 0x78u);
                GA2T_CHECK(get32(second295 + 0x78u) == second295 + 0x78u);
            }
        }
        void marked295(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            seed295();
            constexpr uint32_t nodes[] = {0x956000u, 0x957000u};
            const uint32_t caches[] = {first295, second295};
            for (unsigned i = 0; i < 2u; ++i)
            {
                const uint32_t node = nodes[i], sentinel = caches[i] + 0x78u;
                std::memset(mem(node), 0, 0xb0u);
                put32(sentinel, node + 0x88u);
                put32(sentinel + 4u, node + 0x88u);
                put32(node + 0x88u, sentinel);
                put32(node + 0x8cu, sentinel);
                put32(node + 0x90u, 4u);
                put32(node + 0xa0u, stubAddress(0));
                put32(node + 0x9cu, 0x1234u);
            }
            stubs().reset();
            stubs().results[0] = {0u, 1u};
            (void)invoke<&Game_CancelBackgroundCaches_C03253>(env, guest,
                kAddr_Game_CancelBackgroundCaches_C03253, gptr<void>(caches295));
            GA2T_CHECK(get32(nodes[0] + 0x90u) == 0u && get32(nodes[1] + 0x90u) == 4u);
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 2u);
            if (seen.size() == 2u)
            {
                GA2T_CHECK(static_cast<uint32_t>(seen[0].a1) == nodes[0] && seen[0].a2 == 1u);
                GA2T_CHECK(static_cast<uint32_t>(seen[1].a1) == nodes[1] && seen[1].a2 == 1u);
            }
        }
        void named295(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            seed295();
            t181test::seedNodePool();
            seedHeap(first295, 0xb00000u, 0x400u);
            const uint32_t node = C00022(gptr<void>(first295), 0xb0u, 16u,
                gptr<const char>(name295), gptr<const char>(name295), 1u).addr;
            GA2T_CHECK(node != 0u);
            if (node == 0u) return;
            std::memset(mem(node), 0, 0xb0u);
            std::memcpy(mem(node), "entry", 6u);
            const uint32_t sentinel = first295 + 0x78u, link = node + 0x88u;
            put32(sentinel, link);
            put32(sentinel + 4u, link);
            put32(first295 + 0x80u, 1u);
            put32(link, sentinel);
            put32(link + 4u, sentinel);
            put32(node + 0xa0u, stubAddress(0));
            stubs().reset();
            const uint64_t result = invoke<&Game_CancelBackgroundCacheEntry_C03255>(env, guest,
                kAddr_Game_CancelBackgroundCacheEntry_C03255, gptr<void>(caches295), 0,
                gptr<const char>(name295));
            GA2T_CHECK(result == 1u && get32(sentinel) == sentinel && get32(first295 + 0x80u) == 0u);
            GA2T_CHECK(stubs().seen.size() == 1u);
            if (stubs().seen.size() == 1u) GA2T_CHECK(stubs().seen[0].a2 == 2u);
        }
        int runW295Cache()
        {
            cachesTest295(false);
            cachesTest295(true);
            entryTest295(false);
            entryTest295(true);
            marked295(false);
            marked295(true);
            named295(false);
            named295(true);
            return 0;
        }
        GA2T_REGISTER(runW295Cache);
    }
}
GA2_END_DISC_NS
