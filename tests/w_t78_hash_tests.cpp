// Art-free synthetic tests for the five prime-table constructors of wave t78 (C07234..C07236, C07238, C07239). Expected values
// come from the listings: the vtable-like word, the bucket count (first entry, or the first entry whose limit 8 << k exceeds the
// request compared as a whole signed register) and the zeroed bucket array.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t78.h"
#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    namespace
    {
        uint32_t t78Rd(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), 4);
            return v;
        }
        void t78Wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t t78Reg(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }

        constexpr uint32_t kPool78 = 0x900000u;

        // The runtime-backed fixture of w_t39_tests.cpp: a real memory map and scheduler context with the default heap of the
        // disc reseeded with one free block at kPool78 + 0x200.
        template <class F>
        int withAllocator78(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        ctx->pc = 0u;
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool78;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) ::ga2::store<uint32_t>(h + o, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC], UINT32_MAX);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 4u, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 8u, 0u);
                        ::ga2::store<uint32_t>(h + 0x20u, base + 0x200u);
                        ::ga2::store<uint32_t>(h + 0x24u, 0x1a0u);
                        ::ga2::store<uint32_t>(h + 0x28u, base + 0x210u);
                        ::ga2::store<uint32_t>(h + 0x2cu, 1u);
                        ::ga2::store<uint32_t>(h + 0x3cu, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x40u, 0x190u);
                        ::ga2::store<uint32_t>(h + 0x44u, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x48u, 1u);
                        ::ga2::store<uint32_t>(h + 0x5cu, 0xffffu);
                        ::ga2::store<uint32_t>(h + 0x60u, 0xffffu);
                        ::ga2::store<uint32_t>(base + 0x200u, 0u);
                        ::ga2::store<uint32_t>(base + 0x204u, 0u);
                        ::ga2::store<uint32_t>(base + 0x208u, 3u);
                        ::ga2::store<uint32_t>(base + 0x20cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x210u, 0u);
                        ::ga2::store<uint32_t>(base + 0x214u, 0u);
                        ::ga2::store<uint32_t>(base + 0x218u, 0u);
                        ::ga2::store<uint32_t>(base + 0x21cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x390u, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x398u, 1u);
                        ::ga2::store<uint32_t>(base + 0x39cu, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }
    }
#endif

    int runWT78PrimeTables()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // The words the listings build (lui 0x2d + addiu): C07236 uses the word of C07237, C07238 / C07239 the next one.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t primes = 0x2d0000u - 0x1338u, wordA = 0x2d0000u - 0x1348u, wordB = 0x2d0000u - 0x1340u;
        constexpr uint32_t entries[5] = {0x21b328u, 0x21b3c8u, 0x21b470u, 0x21b5c0u, 0x21b668u};
#else
        constexpr uint32_t primes = 0x2d0000u + 0x7c8u, wordA = 0x2d0000u + 0x7b8u, wordB = 0x2d0000u + 0x7c0u;
        constexpr uint32_t entries[5] = {0x21cdd8u, 0x21ce78u, 0x21cf20u, 0x21d070u, 0x21d118u};
#endif
        static_assert(kData_Obj_C07237_primes == primes && kData_Obj_C07237_vtable == wordA && kData_Obj_C07238_vtable == wordB);
        static_assert(kAddr_Common_NewPrimeTableVtable_C07234 == entries[0] && kAddr_Common_NewPrimeTableVtable_C07235 == entries[1] &&
                      kAddr_Common_NewPrimeTableFirst_C07236 == entries[2] && kAddr_Common_NewPrimeTableFirst_C07238 == entries[3] &&
                      kAddr_Common_NewPrimeTable_C07239 == entries[4]);
        return withAllocator78([&](R5900Context *ctx, auto &&seed) {
            // entry k is k + 3 in the low word; entries 0, 5 and 9 carry garbage in the upper word (DSLL32/DSRA32 drops it)
            auto fill = [&]() {
                for (uint32_t k = 0; k < 29u; ++k)
                {
                    t78Wr(primes + k * 8u, k + 3u);
                    t78Wr(primes + k * 8u + 4u, (k == 0u || k == 5u || k == 9u) ? 0x12345678u : 0u);
                }
            };
            // 0: C07234, 1: C07235, 2: C07236, 3: C07238, 4: C07239
            const int64_t requests[] = {-5, 0, 7, 8, 15, 16, 31, 32, 127, 128, 1000, int64_t{1} << 29, (int64_t{1} << 30) - 1,
                                        INT64_MIN, -(int64_t{1} << 32) + 3};
            constexpr uint32_t vtableArg = 0xcafe0001u;
            for (int which = 0; which < 5; ++which)
            {
                const bool hasRequest = which == 1 || which == 4;
                for (int guest = 0; guest < 2; ++guest)
                {
                    for (const int64_t request : requests)
                    {
                        if (!hasRequest && request != requests[0])
                            continue;
                        seed();
                        fill();
                        uint32_t k = 0;
                        if (hasRequest)
                            while (!(request < (int64_t{8} << k)))
                                ++k;
                        for (uint32_t o = 0x220u; o < 0x380u; o += 4u)
                            t78Wr(kPool78 + o, 0xaaaaaaaau);
                        if (guest)
                            ctx->pc = entries[which];
                        gptr<void> table(0);
                        switch (which)
                        {
                        case 0: table = Common_NewPrimeTableVtable_C07234(vtableArg); break;
                        case 1: table = Common_NewPrimeTableVtable_C07235(vtableArg, request); break;
                        case 2: table = Common_NewPrimeTableFirst_C07236(); break;
                        case 3: table = Common_NewPrimeTableFirst_C07238(); break;
                        default: table = Common_NewPrimeTable_C07239(request); break;
                        }
                        const uint32_t buckets = k + 3u;
                        const uint32_t word = which < 2 ? vtableArg : which == 2 ? wordA : wordB;
                        GA2T_CHECK(table.addr != 0u);
                        GA2T_CHECK(t78Rd(table.addr) == word && t78Rd(table.addr + 4u) == buckets);
                        GA2T_CHECK(t78Rd(table.addr + 8u) == 0u);
                        const uint32_t block = t78Rd(table.addr + 0xcu);
                        GA2T_CHECK(block != 0u);
                        bool clear = true;
                        for (uint32_t o = 0; o < buckets * 4u; ++o)
                            clear = clear && *mem(block + o) == 0u;
                        GA2T_CHECK(clear);
                        if (guest)
                        {
                            GA2T_CHECK(t78Reg(*ctx, 2) == table.addr && t78Reg(*ctx, 29) == 0x1fc0000u);
                            GA2T_CHECK(ctx->pc == 0x12345678u);
                            ctx->pc = 0u;
                        }
                    }
                }
            }
        });
#else
        return 0;
#endif
    }
    GA2T_REGISTER(runWT78PrimeTables);
} // namespace tests
GA2_END_DISC_NS
