// Art-free synthetic tests for wave t39; expected values are derived from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t39.h"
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

    namespace
    {
        uint32_t t39Rd(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), 4);
            return v;
        }
        void t39Wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t t39Reg(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }

        constexpr uint32_t kPool39 = 0x900000u;

        // The runtime-backed fixture of w_t34_small_tests.cpp: a real memory map and scheduler context with the default
        // heap of the disc reseeded with one free block at kPool39 + 0x200.
        template <class F>
        int withAllocator39(F body)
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
                        const uint32_t base = kPool39;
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

    int runWT39Leaves()
    {
        installArena();
        R5900Context &ctx = installContext();
        const int before = counters().failures;
        constexpr uint32_t obj = 0x00c40000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        t39Wr(obj + 0x164u, 0x80000001u);
        GA2T_CHECK(Game_GetWord164_C06350(gptr<void>(obj)) == static_cast<int32_t>(0x80000001u));
        t39Wr(obj + 0x164u, 0x7fffffffu);
        GA2T_CHECK(Game_GetWord164_C06350(gptr<void>(obj)) == 0x7fffffff);
        t39Wr(obj + 0x164u, 0x80000001u);
        ctx.pc = kAddr_Game_GetWord164_C06350;
        ::ga2::abi::setScalarReg(ctx.r[2], 0x1111111111111111ull);
        GA2T_CHECK(Game_GetWord164_C06350(gptr<void>(obj)) == static_cast<int32_t>(0x80000001u));
        GA2T_CHECK(t39Reg(ctx, 2) == 0xffffffff80000001ull);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetWord164_C06350);
        ctx.pc = 0u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        t39Wr(obj + 0x754u, 0x7fffffffu);
        GA2T_CHECK(Game_AddToWord754_C06438(gptr<void>(obj), 1) == static_cast<int32_t>(0x80000000u));
        GA2T_CHECK(t39Rd(obj + 0x754u) == 0x80000000u);
        GA2T_CHECK(Game_AddToWord754_C06438(gptr<void>(obj), -1) == 0x7fffffff);
        GA2T_CHECK(t39Rd(obj + 0x754u) == 0x7fffffffu);
        t39Wr(obj + 0x754u, 5u);
        ctx.pc = kAddr_Game_AddToWord754_C06438;
        GA2T_CHECK(Game_AddToWord754_C06438(gptr<void>(obj), -9) == -4);
        GA2T_CHECK(t39Reg(ctx, 2) == 0xfffffffffffffffcull && t39Rd(obj + 0x754u) == 0xfffffffcu);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_AddToWord754_C06438 + 8u);
        ctx.pc = 0u;
#endif
        (void)obj;
        (void)ctx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT39Leaves);

    int runWT39TypeInfo()
    {
        installArena();
        R5900Context &ctx = installContext();
        const int before = counters().failures;
        // the lui + addiu pairs of each listing
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Obj_C05613_node == 0x2d0000u + 0x1d18u && kData_Str_C05613_name == 0x4e0000u + 0x50a8u);
        GA2T_CHECK(kData_Obj_C05613_vtable == 0x2d0000u + 0x6808u);
        GA2T_CHECK(kData_Obj_C06317_vtable == 0x2d0000u + 0x4e60u && kData_Obj_C06319_vtable == 0x2d0000u + 0x4e48u);
        GA2T_CHECK(kData_Ptr_C06317_name == 0x2b0000u + 0x6630u && kData_Str_C06317_file == 0x2e0000u - 0x1198u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Obj_C05613_node == 0x2f0000u - 0x1ce8u && kData_Str_C05613_name == 0x500000u + 0x2c78u);
        GA2T_CHECK(kData_Obj_C05613_vtable == 0x2f0000u + 0x3020u);
        GA2T_CHECK(kData_Obj_C06317_vtable == 0x2f0000u + 0x1558u && kData_Obj_C06319_vtable == 0x2f0000u + 0x1540u);
        GA2T_CHECK(kData_Ptr_C06317_name == 0x2d0000u + 0x2b30u && kData_Str_C06317_file == 0x300000u - 0x4428u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Obj_C05613_node == 0x2d0000u + 0x3818u && kData_Str_C05613_name == 0x4e0000u + 0x6d48u);
        GA2T_CHECK(kData_Obj_C05613_vtable == 0x2e0000u - 0x7cb0u);
        GA2T_CHECK(kData_Obj_C06317_vtable == 0x2d0000u + 0x69a8u && kData_Obj_C06319_vtable == 0x2d0000u + 0x6990u);
        GA2T_CHECK(kData_Ptr_C06317_name == 0x2c0000u - 0x7ed0u && kData_Str_C06317_file == 0x2e0000u + 0xb08u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Obj_C05613_node == 0x300000u - 0x3be8u && kData_Str_C05613_name == 0x510000u + 0x14e8u);
        GA2T_CHECK(kData_Obj_C05613_vtable == 0x300000u + 0x1260u);
        GA2T_CHECK(kData_Obj_C06317_vtable == 0x300000u - 0x918u && kData_Obj_C06319_vtable == 0x300000u - 0x930u);
        GA2T_CHECK(kData_Ptr_C06317_name == 0x2e0000u + 0xbb0u && kData_Str_C06317_file == 0x310000u - 0x6020u);
#else
        GA2T_CHECK(kData_Obj_C05613_node == 0x2f0000u - 0xc28u && kData_Str_C05613_name == 0x500000u + 0x4108u);
        GA2T_CHECK(kData_Obj_C05613_vtable == 0x2f0000u + 0x40e0u);
        GA2T_CHECK(kData_Obj_C06317_vtable == 0x2f0000u + 0x2618u && kData_Obj_C06319_vtable == 0x2f0000u + 0x2600u);
        GA2T_CHECK(kData_Ptr_C06317_name == 0x2d0000u + 0x3bb0u && kData_Str_C06317_file == 0x300000u - 0x3018u);
#endif
        const uint32_t node = kData_Obj_C05613_node;
        GA2T_CHECK(Common_TypeInfo_C05613().addr == node);
        GA2T_CHECK(t39Rd(node) == kData_Str_C05613_name && t39Rd(node + 4) == kData_Obj_C05613_vtable);
        // an initialised node is left alone
        t39Wr(node, 0x1234u);
        t39Wr(node + 4, 0x5678u);
        GA2T_CHECK(Common_TypeInfo_C05613().addr == node);
        GA2T_CHECK(t39Rd(node) == 0x1234u && t39Rd(node + 4) == 0x5678u);
        // guest entry: v0 = a1 = node, v1 = the first word (init) or the stored word, a0 = vtable on init
        t39Wr(node, 0u);
        t39Wr(node + 4, 0u);
        ctx.pc = kAddr_Common_TypeInfo_C05613;
        ::ga2::abi::setScalarReg(ctx.r[31], 0x00123456u);
        GA2T_CHECK(Common_TypeInfo_C05613().addr == node);
        GA2T_CHECK(t39Reg(ctx, 2) == node && t39Reg(ctx, 5) == node && t39Reg(ctx, 3) == kData_Str_C05613_name);
        GA2T_CHECK(t39Reg(ctx, 4) == kData_Obj_C05613_vtable && ctx.pc == 0x00123456u);
        ctx.pc = kAddr_Common_TypeInfo_C05613;
        GA2T_CHECK(Common_TypeInfo_C05613().addr == node && t39Reg(ctx, 3) == kData_Str_C05613_name);
        ctx.pc = 0u;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT39TypeInfo);

    int runWT39ReferCtors()
    {
        constexpr uint32_t self = 0x00810000u, nameStr = 0x00A00300u;
        return withAllocator39([&](R5900Context *ctx, auto &&seed) {
            for (int which = 0; which < 2; ++which)
            {
                for (int guest = 0; guest < 2; ++guest)
                {
                    seed();
                    for (uint32_t o = 0; o < 0x20u; o += 4u)
                        t39Wr(self + o, 0xdeadbeefu);
                    t39Wr(self + 0x10u, 0xaabbccddu);
                    t39Wr(kData_Ptr_C06317_name, nameStr);
                    t39Wr(nameStr, 0u);
                    if (guest)
                        ctx->pc = which == 0 ? kAddr_CReferManager_CIdxReadObj_Ctor_C06317
                                             : kAddr_CReferManager_CSLGModelColData_Ctor_C06319;
                    if (which == 0)
                        CReferManager_CIdxReadObj_Ctor_C06317(gptr<void>(self));
                    else
                        CReferManager_CSLGModelColData_Ctor_C06319(gptr<void>(self));
                    const uint32_t node = t39Rd(self + 8u);
                    GA2T_CHECK(t39Rd(self) == (which == 0 ? kData_Obj_C06317_vtable : kData_Obj_C06319_vtable));
                    GA2T_CHECK(node != 0u && node != 0xdeadbeefu);
                    GA2T_CHECK(t39Rd(self + 0xcu) == 0u);
                    GA2T_CHECK(t39Rd(self + 0x10u) == 0xaabbcc00u); // only the byte is cleared
                    GA2T_CHECK(t39Rd(self + 0x14u) == 0xdeadbeefu);
                    GA2T_CHECK(t39Rd(node) == 0u && t39Rd(node + 4u) == 0u);
                    GA2T_CHECK(t39Rd(node + 8u) == node && t39Rd(node + 0xcu) == node);
                    if (guest)
                    {
                        GA2T_CHECK(t39Reg(*ctx, 2) == node && t39Reg(*ctx, 3) == node);
                        GA2T_CHECK(t39Reg(*ctx, 29) == 0x1fc0000u && ctx->pc == 0x12345678u);
                        ctx->pc = 0u;
                    }
                }
            }
        });
    }
    GA2T_REGISTER(runWT39ReferCtors);

    int runWT39PrimeTables()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t primes = kData_Obj_C07237_primes, vtable = kData_Obj_C07237_vtable;
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Obj_C07237_primes == 0x2d0000u - 0x1338u && kData_Obj_C07237_vtable == 0x2d0000u - 0x1348u);
#else
        static_assert(kData_Obj_C07237_primes == 0x2d0000u + 0x7c8u && kData_Obj_C07237_vtable == 0x2d0000u + 0x7b8u);
#endif
#else
        constexpr uint32_t primes = kData_Obj_C04466_primes, vtable = kData_Obj_C04466_vtable;
#if GA2_DISC_IS(MUGEN_1)
        static_assert(primes == 0x2f0000u - 0x4d38u && vtable == 0x2f0000u - 0x4d48u && kData_Str_C04466_file == 0x300000u + 0x6a88u);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(primes == 0x300000u - 0x6c38u && vtable == 0x300000u - 0x6c48u && kData_Str_C04466_file == 0x310000u + 0x52f8u);
#else
        static_assert(primes == 0x2f0000u - 0x3c78u && vtable == 0x2f0000u - 0x3c88u && kData_Str_C04466_file == 0x300000u + 0x7f18u);
#endif
#endif
        constexpr uint32_t out = 0x00820000u;
        (void)out;
        return withAllocator39([&](R5900Context *ctx, auto &&seed) {
            // entry k is k + 3 in the low word; entries 5 and 9 carry garbage in the upper word (DSLL32/DSRA32 drops it)
            auto fill = [&]() {
                for (uint32_t k = 0; k < 29u; ++k)
                {
                    t39Wr(primes + k * 8u, k + 3u);
                    t39Wr(primes + k * 8u + 4u, (k == 5u || k == 9u) ? 0x12345678u : 0u);
                }
            };
            // request, expected entry index: the first k with request < 8 << k
            const int64_t requests[] = {-5, 0, 7, 8, 15, 16, 31, 32, 127, 128, 1000, int64_t{1} << 29};
            for (int guest = 0; guest < 2; ++guest)
            {
                for (const int64_t request : requests)
                {
                    seed();
                    fill();
                    uint32_t k = 0;
                    while (!(request < (int64_t{8} << k)))
                        ++k;
                    for (uint32_t o = 0x220u; o < 0x380u; o += 4u)
                        t39Wr(kPool39 + o, 0xaaaaaaaau);
                    gptr<void> table(0);
                    if (guest)
                        ctx->pc =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                            kAddr_Common_NewPrimeTable_C07237;
#else
                            kAddr_Common_NewPrimeTable_C04466;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    table = Common_NewPrimeTable_C07237(request);
#else
                    table = Common_NewPrimeTable_C04466(request);
#endif
                    const uint32_t buckets = k + 3u;
                    GA2T_CHECK(table.addr != 0u);
                    GA2T_CHECK(t39Rd(table.addr) == vtable && t39Rd(table.addr + 4u) == buckets);
                    GA2T_CHECK(t39Rd(table.addr + 8u) == 0u);
                    const uint32_t block = t39Rd(table.addr + 0xcu);
                    GA2T_CHECK(block != 0u);
                    bool clear = true;
                    for (uint32_t o = 0; o < buckets * 4u; ++o)
                        clear = clear && *mem(block + o) == 0u;
                    GA2T_CHECK(clear);
                    if (guest)
                    {
                        GA2T_CHECK(t39Reg(*ctx, 2) == table.addr && t39Reg(*ctx, 29) == 0x1fc0000u);
                        GA2T_CHECK(ctx->pc == 0x12345678u);
                        ctx->pc = 0u;
                    }
                }
            }
        });
    }
    GA2T_REGISTER(runWT39PrimeTables);
} // namespace tests
GA2_END_DISC_NS
