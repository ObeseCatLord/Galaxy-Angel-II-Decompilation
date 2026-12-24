// t286: synthetic path, intrusive cache, bank and controller tests.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t22.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t cache286 = 0x00900000u, name286 = 0x00910000u, other286 = 0x00910100u;
        constexpr uint32_t heapBlock286 = 0x00b00000u;
        constexpr uint32_t ready286[]{0x2cf960u, 0x2ebf60u, 0x2d1460u, 0x2fa060u, 0x2ed020u};

        void reset286()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }
        void paths286(bool guest)
        {
            for (unsigned test = 0; test < 3u; ++test)
            {
                Env env;
                if (!env.ok) return;
                env.prepare();
                reset286();
                std::memset(mem(kData_Table_MsNames_t237), 0, 16u * 0x84u);
                std::memcpy(mem(name286), test == 2u ? "dir/" : "target", test == 2u ? 5u : 7u);
                if (test != 2u)
                {
                    std::memcpy(mem(kData_Table_MsNames_t237), "target", 7u);
                    put32(kData_Table_MsNames_t237 + 0x80u, 0x10000u);
                }
                put32(kData_GlobalObjectPtr, 0u);
                put32(kData_Flag1CC, 0xffffffffu);
                put32(kData_Flag1D0, 0xffffffffu);
                // A zero length avoids issuing a real read. A trailing slash rejects before opening.
                const uint64_t result = invoke<&Common_ReadPathFile_C00161>(env, guest,
                    kAddr_Common_ReadPathFile_C00161, gptr<const char>(name286), gptr<void>(other286), 0u, 0ull);
                GA2T_CHECK(result == (test == 2u ? ~0ull : 0ull));
            }
        }

        void size286(bool guest)
        {
            for (unsigned test = 0; test < 3u; ++test)
            {
                Env env;
                if (!env.ok) return;
                env.prepare();
                reset286();
                std::memset(mem(kData_Table_MsNames_t237), 0, 16u * 0x84u);
                std::memcpy(mem(name286), test == 2u ? "dir/" : "target", test == 2u ? 5u : 7u);
                std::memcpy(mem(kData_Table_MsNames_t237), "target", 7u);
                const uint32_t handle = 0x10000u;
                put32(kData_Table_MsNames_t237 + 0x80u, handle);
                const uint32_t entry = 0x00920000u;
                std::memset(mem(entry), 0, 0xb8u);
                put32(kData_MsFileBlock_7f6400 + 0x1a8u, entry);
                put32(kData_MsFileBlock_7f6400 + 0x1acu, 1u);
                put32(entry + 0x84u, handle);
                put32(entry + 0x80u, test == 1u ? 1u : 3u);
                put32(entry + 0x8cu, 0x123456u);
                put32(kData_GlobalObjectPtr, 0u);
                put32(kData_Flag1CC, 0xffffffffu);
                put32(kData_Flag1D0, 0xffffffffu);
                const uint64_t result = invoke<&Common_GetPathFileSize_C00162>(env, guest,
                    kAddr_Common_GetPathFileSize_C00162, gptr<const char>(name286));
                GA2T_CHECK(result == (test == 2u ? ~0ull : test == 1u ? 0ull : 0x123456ull));
                GA2T_CHECK(get32(entry + 0x80u) == (test == 1u ? 1u : 3u));
            }
        }

        void list286(bool guest)
        {
            for (unsigned test = 0; test < 5u; ++test)
            {
                Env env;
                if (!env.ok) return;
                env.prepare();
                reset286();
                std::memset(mem(cache286), 0, 0x100u);
                const uint32_t node = 0x00930000u, sentinel = cache286 + 0x78u, link = node + 0x88u;
                std::memset(mem(node), 0, 0xb0u);
                std::memcpy(mem(node), "entry", 6u);
                std::memcpy(mem(name286), test == 3u ? "other" : "entry", test == 3u ? 6u : 6u);
                put32(sentinel, link);
                put32(sentinel + 4u, link);
                put32(cache286 + 0x80u, 1u);
                put32(link, sentinel);
                put32(link + 4u, sentinel);
                put32(node + 0x90u, test == 0u ? 4u : 0u);
                put32(node + 0xa0u, test == 0u ? stubAddress(0) : 0u);
                put32(node + 0x9cu, 0x1234u);
                put32(node + 0xa4u, 0x5678u);
                put32(node + 0xa8u, 0x89abcdefu);
                if (test == 0u) stubs().results[0] = {1u};
                if (test <= 1u)
                {
                    (void)invoke<&Common_CancelMarkedFiles_C00724>(env, guest,
                        kAddr_Common_CancelMarkedFiles_C00724, gptr<void>(cache286));
                    GA2T_CHECK(get32(cache286 + 0x80u) == 1u && get32(sentinel) == link);
                    GA2T_CHECK(get32(node + 0x90u) == (test == 0u ? 4u : 0u));
                    if (test == 0u)
                    {
                        const auto &s = stubs().seen;
                        GA2T_CHECK(s.size() == 1u);
                        if (!s.empty())
                            GA2T_CHECK(s[0].a0 == 0x1234u && s[0].a1 == node && s[0].a2 == 1u && s[0].a3 == 0x5678u);
                    }
                    else GA2T_CHECK(stubs().seen.empty());
                }
                else if (test == 3u)
                {
                    const auto r = invoke<&Common_CancelNamedFile_C00728>(env, guest,
                        kAddr_Common_CancelNamedFile_C00728, gptr<void>(cache286), gptr<const char>(name286));
                    GA2T_CHECK(r == 0u && get32(sentinel) == link && get32(cache286 + 0x80u) == 1u);
                }
                else
                {
                    // Allocate a real node from the cache's heap so the release path is valid.
                    t181test::seedNodePool();
                    seedHeap(cache286, heapBlock286, 0x40000u);
                    const uint32_t allocated = C00022(gptr<void>(cache286), 0xb0u, 16u,
                        gptr<const char>(name286), gptr<const char>(name286), 1u).addr;
                    GA2T_CHECK(allocated != 0u);
                    if (!allocated) continue;
                    std::memset(mem(allocated), 0, 0xb0u);
                    std::memcpy(mem(allocated), "entry", 6u);
                    put32(sentinel, allocated + 0x88u);
                    put32(sentinel + 4u, allocated + 0x88u);
                    put32(allocated + 0x88u, sentinel);
                    put32(allocated + 0x8cu, sentinel);
                    put32(allocated + 0xa0u, stubAddress(0));
                    if (test == 4u)
                    {
                        put32(allocated + 0x90u, 4u);
                        stubs().results[0] = {2u, 0u};
                        (void)invoke<&Common_CancelMarkedFiles_C00724>(env, guest,
                            kAddr_Common_CancelMarkedFiles_C00724, gptr<void>(cache286));
                    }
                    else
                    {
                        const auto r = invoke<&Common_CancelNamedFile_C00728>(env, guest,
                            kAddr_Common_CancelNamedFile_C00728, gptr<void>(cache286), gptr<const char>(name286));
                        GA2T_CHECK(r == 1u);
                    }
                    GA2T_CHECK(get32(cache286 + 0x80u) == 0u);
                    GA2T_CHECK(get32(sentinel) == sentinel && get32(sentinel + 4u) == sentinel);
                    GA2T_CHECK(stubs().seen.size() == (test == 4u ? 2u : 1u));
                    if (!stubs().seen.empty()) GA2T_CHECK(stubs().seen.back().a2 == 2u);
                    if (test == 4u && !stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a2 == 1u);
                }
            }
        }

        void bank286(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            reset286();
            std::memset(mem(cache286), 0, 0x50u);
            // Empty bank, no owner release.
            (void)invoke<&Common_ReleaseScreamBank_C00787>(env, guest,
                kAddr_Common_ReleaseScreamBank_C00787, gptr<void>(cache286), 0ull);
            GA2T_CHECK(get32(cache286 + 4u) == 0u && get32(cache286 + 8u) == 0u);
            // A single inactive record in the bank heap exercises the nonempty release.
            t181test::seedNodePool();
            constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
            const uint32_t heap = heaps[GA2_DISC];
            seedHeap(heap, heapBlock286, 0x40000u);
            const uint32_t record = C00022(gptr<void>(heap), 0x11cu, 16u,
                gptr<const char>(name286), gptr<const char>(name286), 1u).addr;
            GA2T_CHECK(record != 0u);
            if (!record) return;
            std::memset(mem(record), 0, 0x11cu);
            put32(record, 3u);
            put32(cache286 + 4u, record);
            put32(cache286 + 8u, record + 0x11cu);
            (void)invoke<&Common_ReleaseScreamBank_C00787>(env, guest,
                kAddr_Common_ReleaseScreamBank_C00787, gptr<void>(cache286), 0ull);
            GA2T_CHECK(get32(heap + 0x28u) != 0u);
        }

        void pads286(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            reset286();
            put32(ready286[GA2_DISC], 1u);
            const uint32_t flags = kData_SlotFlags_7fea00;
            std::memset(mem(flags), 0, 0x20u);
            put32(flags, 1u);
            put32(flags + 0x10u, 1u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            (void)invoke<&Common_InitControllerPads_C00630>(env, guest, kAddr_Common_InitControllerPads_C00630);
#else
            (void)invoke<&Common_InitControllerPads_C06695>(env, guest, kAddr_Common_InitControllerPads_C06695);
#endif
            GA2T_CHECK(get32(kData_SlotTable_2cf990) == 1u);
            GA2T_CHECK(get32(kData_SlotTable_2cf990 + 0x10u) == 1u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t block = kData_Obj_C00629_block + i * 0x20u;
                GA2T_CHECK(get32(block) == 0xffffffffu);
                for (uint32_t n = 4u; n < 8u; ++n) GA2T_CHECK(*mem(block + n) == 0x80u);
                for (uint32_t n = 8u; n < 0x20u; ++n) GA2T_CHECK(*mem(block + n) == 0u);
            }
        }
    }
    int runW286()
    {
        const int before = ::ga2test::counters().failures;
        for (bool guest : {false, true})
        {
            paths286(guest);
            size286(guest);
            list286(guest);
            bank286(guest);
            pads286(guest);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW286);
}
GA2_END_DISC_NS
