// Art-free checks for src/game/w_t34_small.cpp (static-init stub, Cg show/hide pair, weighted post-effect pick).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/abi.h"
#include "ga2/bits.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace ::ga2test;

    namespace
    {
        uint32_t t34R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void t34W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void t34W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void t34Sp(R5900Context &ctx) { ctx.r[29] = _mm_set_epi64x(0, 0x00f00000); }
    }

    int runW34StaticBlendCtor()
    {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        installArena();
        installContext();
        t34W32(kData_GlobalData_C02729, 0x12345678);
        uint32_t expect;
#if GA2_DISC_IS(MUGEN_1)
        expect = 0x5092B0;
#elif GA2_DISC_IS(EIGOU_1)
        expect = 0x517B38;
#else
        expect = 0x50A730;
#endif
        const int before = counters().failures;
        GA2T_CHECK(Game_GlobalCtor_StaticBlendData_C02735() == expect);
        GA2T_CHECK(t34R32(kData_GlobalData_C02729) == 0u);
        GA2T_CHECK(t34R32(kData_GlobalData_C02729 + 0x08) == 0u);
        GA2T_CHECK(t34R32(kData_GlobalData_C02729 + 0x0C) == 0x3E4104F8u);
        GA2T_CHECK(t34R32(kData_GlobalData_C02729 + 0x48) == 0x3D0EFA34u);
        GA2T_CHECK(t34R32(kData_GlobalData_C02729 + 0x54) == 0x3C8EFA34u);
        return counters().failures - before;
#else
        return 0;
#endif
    }
    GA2T_REGISTER(runW34StaticBlendCtor);

    int runW34CgVisibleTime()
    {
        constexpr uint32_t self = 0x00810000u, mgr = 0x00860000u, obj = 0x00880000u, tab = 0x00890000u;
        const int before = counters().failures;
        for (int64_t flag : std::initializer_list<int64_t>{1, -1, 0x100000000ll, INT64_MIN, 2})
        {
            installArena();
            t34Sp(installContext());
            t34W32(self + 0x80, mgr);
            t34W32(self + 0x84, obj);
            t34W32(obj + 8, 4u);          // kind 4
            t34W32(obj + 0x10, 0x100u);   // bit 0x100 set
            t34W32(obj + 0x28, tab);      // descriptor
            t34W32(tab + 0x14, 0u);       // no parts
            t34W32(tab + 0xC, 120u | (240u << 16)); // halfwords +0xC = 120 (120 / 60 s = 2.0), +0xE = 240 (the bound)
            GA2T_CHECK(Game_SetCgVisibleAndResetTime_C03864(gptr<void>(self), flag) == 1u);
            GA2T_CHECK(t34R32(obj + 0x10) == 0x20000800u); // visible (29), kind 4 bit 11, bit 8 cleared by C00595
            // expected: Cg_GetDuration = float(120) * 0x3c888888 (the listing's constant), kept by Cg_SetTime as the time (below its
            // bound float(240) * 0x3c888888); compared as raw bits
            const float unit = ::ga2::floatFromBits(0x3c888888u);
            const float durationF = static_cast<float>(120) * unit;
            uint32_t expectBits, gotBits = t34R32(obj + 0x30);
            std::memcpy(&expectBits, &durationF, 4);
            if (gotBits != expectBits)
                std::fprintf(stderr, "C03864 time bits: got %08x expected %08x\n", gotBits, expectBits);
            GA2T_CHECK(gotBits == expectBits);
        }
        // flag == 0: Cg_SetVisible(0) clears bit 29 and returns 1 for an existing object
        installArena();
        t34Sp(installContext());
        t34W32(self + 0x80, mgr);
        t34W32(self + 0x84, obj);
        t34W32(obj + 0x10, 0x20000100u);
        GA2T_CHECK(Game_SetCgVisibleAndResetTime_C03864(gptr<void>(self), 0) == 1u);
        GA2T_CHECK(t34R32(obj + 0x10) == 0x00000100u);
        // a null object: nothing happens, the result is 0
        t34W32(self + 0x84, 0u);
        GA2T_CHECK(Game_SetCgVisibleAndResetTime_C03864(gptr<void>(self), 0) == 0u);
        // flag != 0 with a kind 0 object: bit 29 set, bit 0x100 kept, Unknown_C00595 returns 0
        t34W32(self + 0x84, obj);
        t34W32(obj + 8, 0u);
        t34W32(obj + 0x10, 0x100u);
        GA2T_CHECK(Game_SetCgVisibleAndResetTime_C03864(gptr<void>(self), 1) == 0u);
        GA2T_CHECK(t34R32(obj + 0x10) == 0x20000100u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34CgVisibleTime);

    int runW34AppendWord()
    {
        constexpr uint32_t self = 0x00810000u, vec = 0x00820000u;
        const int before = counters().failures;
        // room left: the word is stored and the end moves up by 4; +0x10 != -1 selects nothing
        installArena();
        t34Sp(installContext());
        t34W32(self + 4, vec);
        t34W32(self + 8, vec + 4);
        t34W32(self + 0xC, vec + 16);
        t34W32(self + 0x10, 5);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self), 0x89ABCDEFu);
        GA2T_CHECK(t34R32(vec + 4) == 0x89ABCDEFu);
        GA2T_CHECK(t34R32(self + 8) == vec + 8 && t34R32(self + 0xC) == vec + 16 && t34R32(self + 0x10) == 5u);
        // a null end pointer is advanced without a store at address 0
        installArena();
        t34Sp(installContext());
        t34W32(self + 8, 0);
        t34W32(self + 0xC, 0x100);
        t34W32(self + 0x10, 0);
        t34W32(0, 0x13572468u);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self), 0x55u);
        GA2T_CHECK(t34R32(0) == 0x13572468u && t34R32(self + 8) == 4u);
        // selected index -1: Game_SelectCgListEntry(self, 0) selects entry 0 (a null object here) and stores 0 at +0x10
        installArena();
        t34Sp(installContext());
        t34W32(self + 4, vec);
        t34W32(self + 8, vec);
        t34W32(self + 0xC, vec + 16);
        t34W32(self + 0x10, 0xFFFFFFFFu);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self), 0u);
        GA2T_CHECK(t34R32(self + 8) == vec + 4 && t34R32(vec) == 0u && t34R32(self + 0x10) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34AppendWord);


    namespace
    {
        constexpr uint32_t kPool = 0x900000u; // allocator pool, as in tests/w_call_m1_tests.cpp

        // The runtime-backed fixture of tests/w_call_m1_tests.cpp: a real memory map and scheduler context, and the default heap of the
        // disc reseeded with one free block at kPool + 0x200 by `seed`. body(ctx, seed) runs inside it.
        template <class F>
        int withAllocator(F body)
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
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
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

    int runW34InitMovieSequence()
    {
        constexpr uint32_t self = 0x00810000u;
        // the generated data addresses against the listings' lui / addiu pairs
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_C02830 == 0x2D0000u - 0x29B8u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_C02830 == 0x2F0000u - 0x6498u && kData_Words_C02830 == 0x510000u - 0x6D18u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_C02830 == 0x2D0000u - 0xE98u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_C02830 == 0x2F0000u + 0x7C18u && kData_Words_C02830 == 0x510000u + 0x7B70u);
#else
        GA2T_CHECK(kData_Vtbl_C02830 == 0x2F0000u - 0x53E8u && kData_Words_C02830 == 0x510000u - 0x5898u);
#endif
        return withAllocator([&](R5900Context *, auto &&) {
            for (uint32_t off = 0; off < 0x100; off += 4)
                ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            ::ga2::store<uint32_t>(kData_Words_C02830, 0x01234567u);
            ::ga2::store<uint32_t>(kData_Words_C02830 + 4, 0x7777777u);
#endif
            Game_InitMovieSequenceObject_C02830(gptr<void>(self));
            // +0x00 / +0x04 belong to Common_InitMovieSequence (the pointer to its allocation, the table); +0x08 .. +0x6C are cleared
            GA2T_CHECK(::ga2::load<uint32_t>(self) != 0x5A5A5A5Au && ::ga2::load<uint32_t>(self) != 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 4) != 0x5A5A5A5Au);
            for (uint32_t off = 8; off <= 0x6C; off += 4)
                GA2T_CHECK(::ga2::load<uint32_t>(self + off) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x70) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x74) == 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xAC) == 0x5A5A5A5Au);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xB0) == 0x01234567u && ::ga2::load<uint32_t>(self + 0xB4) == 0x01234567u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xB8) == 0x5A5A5A5Au);
#elif GA2_DISC_IS(EIGOU_1)
            for (uint32_t off = 0xB0; off <= 0xDC; off += 4)
                GA2T_CHECK(::ga2::load<uint32_t>(self + off) == 0x01234567u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xE0) == 0u && ::ga2::load<uint32_t>(self + 0xE4) == 0x5A5A5A5Au);
#else
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xB0) == 0x5A5A5A5Au);
#endif
        });
    }
    GA2T_REGISTER(runW34InitMovieSequence);

    int runW34HeapObjects()
    {
        constexpr uint32_t self = 0x00810000u, global = 0x00A00000u, owner = 0x00A00100u, sentinel = 0x00A00200u, nameStr = 0x00A00300u;
        // listings' lui / addiu pairs (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_RepallocHeap_C03880 == 0x2B0000u + 0x6420u && kData_RepallocName_C03880 == 0x2D0000u - 0x24E0u);
        GA2T_CHECK(kData_RepallocFile_C03880 == 0x2E0000u + 0x5928u);
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj_C01905 == 0x2D0000u + 0x3F28u && kData_Word_C01905 == 0x2B0000u + 0x6640u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_RepallocHeap_C03880 == 0x2D0000u + 0x2920u && kData_RepallocName_C03880 == 0x2F0000u - 0x5EB0u);
        GA2T_CHECK(kData_RepallocFile_C03880 == 0x300000u + 0x3028u);
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj_C01905 == 0x2F0000u + 0x528u && kData_Word_C01905 == 0x2D0000u + 0x2B40u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_RepallocHeap_C03880 == 0x2B0000u + 0x7F20u && kData_RepallocName_C03880 == 0x2D0000u - 0x9C0u);
        GA2T_CHECK(kData_RepallocFile_C03880 == 0x2E0000u + 0x75C8u);
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj_C01905 == 0x2D0000u + 0x5A28u && kData_Word_C01905 == 0x2C0000u - 0x7EC0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_RepallocHeap_C03880 == 0x2E0000u + 0x9A0u && kData_RepallocName_C03880 == 0x300000u - 0x7DB0u);
        GA2T_CHECK(kData_RepallocFile_C03880 == 0x310000u + 0x1868u);
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj_C01905 == 0x300000u - 0x19D8u && kData_Word_C01905 == 0x2E0000u + 0xBC0u);
#else
        GA2T_CHECK(kData_RepallocHeap_C03880 == 0x2D0000u + 0x39A0u && kData_RepallocName_C03880 == 0x2F0000u - 0x4E00u);
        GA2T_CHECK(kData_RepallocFile_C03880 == 0x300000u + 0x44A8u);
        GA2T_CHECK(kData_Vtbl_CCallbackDrawObj_C01905 == 0x2F0000u + 0x15E8u && kData_Word_C01905 == 0x2D0000u + 0x3BC0u);
#endif
        constexpr uint32_t callback[]{0x170000u - 0x2A80u, 0x180000u - 0x7D08u, 0x170000u - 0xFE0u, 0x180000u - 0x4040u, 0x180000u - 0x71E8u};
        return withAllocator([&](R5900Context *, auto &&seed) {
            // ---- C01905
            for (uint32_t off = 0; off < 0x200; off += 4)
                ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
            ::ga2::store<uint32_t>(kData_Word_C01905, global);
            ::ga2::store<uint32_t>(global + 4, owner);
            ::ga2::store<uint32_t>(owner + 0x2c, sentinel);
            ::ga2::store<uint32_t>(sentinel, sentinel);
            ::ga2::store<uint32_t>(sentinel + 4, sentinel);
            Game_CreateCallbackDrawRecord_C01905(gptr<void>(self));
            const uint32_t rec = ::ga2::load<uint32_t>(self + 0x160);
            GA2T_CHECK(rec != 0u && rec != 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(rec) == 3u);
            for (uint32_t off : {4u, 8u, 0xCu, 0x14u})
                GA2T_CHECK(::ga2::load<uint32_t>(rec + off) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(rec + 0x10) == 1u && ::ga2::load<uint32_t>(rec + 0x18) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(rec + 0x1C) == kData_Vtbl_CCallbackDrawObj_C01905);
            GA2T_CHECK(::ga2::load<uint32_t>(rec + 0x20) == callback[GA2_DISC]);
            GA2T_CHECK(::ga2::load<uint32_t>(rec + 0x24) == self);
            // C00422 linked a node holding the record after the sentinel
            const uint32_t node = ::ga2::load<uint32_t>(sentinel + 4);
            GA2T_CHECK(node != sentinel && ::ga2::load<uint32_t>(node + 8) == rec);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x15C) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x164) == 0x5A5A5A5Au);

            // ---- C03880: the list object becomes an empty ring on a 0x118 byte header node
            seed();
            ::ga2::store<uint32_t>(kData_RepallocName_C03880, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            for (uint32_t off = 0; off < 0x20; off += 4)
                ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
            Game_InitHeapListObject_C03880(gptr<void>(self));
            const uint32_t head = ::ga2::load<uint32_t>(self + 4);
            GA2T_CHECK(head != 0u && head != 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 8) == 0u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 0xC) == 0u && ::ga2::load<uint8_t>(self + 0xD) == 0x5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(self) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x10) == 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(head) == 0u && ::ga2::load<uint32_t>(head + 4) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(head + 8) == head && ::ga2::load<uint32_t>(head + 0xC) == head);

            // ---- C03881 on the same object, flag bit 0 clear: a non-zero count at +8 resets the header node, which is then released
            ::ga2::store<uint32_t>(self + 8, 7u);
            ::ga2::store<uint32_t>(head + 8, 0x11111111u);
            ::ga2::store<uint32_t>(head + 0xC, 0x22222222u);
            GA2T_CHECK(Game_DestroyHeapListObject_C03881(gptr<void>(self), 0xFFFFFFFEu) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 8) == 0u);
            // count zero: the header node is released without touching its fields again
            seed();
            ::ga2::store<uint32_t>(kData_RepallocName_C03880, nameStr);
            Game_InitHeapListObject_C03880(gptr<void>(self));
            const uint32_t head2 = ::ga2::load<uint32_t>(self + 4);
            (void)head2;
            GA2T_CHECK(Game_DestroyHeapListObject_C03881(gptr<void>(self), 2u) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 8) == 0u); // the count was zero: untouched
        });
    }
    GA2T_REGISTER(runW34HeapObjects);

    int runW34ListWalks()
    {
        constexpr uint32_t self = 0x00810000u, n0 = 0x00820000u, n1 = 0x00820200u, n2 = 0x00820400u;
        const int before = counters().failures;
        struct Case
        {
            uint32_t flag;
            uint64_t key;
            bool hit[3];
        };
        const uint32_t words[3] = {0xFFFFFFFFu, 7u, 0x80000000u};
        const Case cases[] = {
            {0, 7ull, {false, true, false}},
            {0, 0xFFFFFFFFFFFFFFFFull, {true, false, false}},   // lw sign-extends the node word: -1 matches the 64-bit -1 ...
            {0, 0xFFFFFFFFull, {false, false, false}},          // ... not the zero-extended value
            {0, 0xFFFFFFFF80000000ull, {false, false, true}},
            {0, 0x100000007ull, {false, false, false}},          // the upper half takes part in the compare
            {1, 7ull, {false, true, false}},
            {1, 0xFFFFFFFFFFFFFFFFull, {true, false, false}},
            {5, 0x100000007ull, {false, false, false}},
        };
        for (const Case &c : cases)
        {
            installArena();
            installContext();
            t34W32(self + 0x10, n0);
            t34W32(self + 0x188, c.flag);
            const uint32_t nodes[3] = {n0, n1, n2};
            for (int i = 0; i < 3; ++i)
            {
                t34W32(nodes[i], i < 2 ? nodes[i + 1] : 0u);
                t34W32(nodes[i] + 0x90, words[i]);
                t34W32(nodes[i] + 0x6C, 0x5A5A5A5Au);
                t34W32(nodes[i] + 0x7C, 0x5A5A5A5Au);
            }
            Game_InitListNodesWithWord90_C02537(gptr<void>(self), c.key);
            for (int i = 0; i < 3; ++i)
            {
                if (c.hit[i])
                {
                    GA2T_CHECK(t34R32(nodes[i] + 0x6C) == (c.flag == 0 ? 6u : 5u));
                    GA2T_CHECK(t34R32(nodes[i] + 0x7C) == 1u);
                }
                else
                {
                    GA2T_CHECK(t34R32(nodes[i] + 0x6C) == 0x5A5A5A5Au && t34R32(nodes[i] + 0x7C) == 0x5A5A5A5Au);
                }
            }
        }
        // an empty list does nothing
        installArena();
        installContext();
        t34W32(self + 0x10, 0u);
        Game_InitListNodesWithWord90_C02537(gptr<void>(self), 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34ListWalks);

    int runW34ResetLodModelList()
    {
        constexpr uint32_t self = 0x00810000u, list = 0x00820000u, e0 = 0x00830000u, e1 = 0x00831000u, o0 = 0x00840000u,
                           tab = 0x00850000u, ent = 0x00860000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t scaleOff = 0xD8;
#else
        constexpr uint32_t scaleOff = 0xC0;
#endif
        return withAllocator([&](R5900Context *ctx, auto &&) {
            auto fill = [&](uint32_t a, uint32_t bytes, uint32_t v) {
                for (uint32_t o = 0; o < bytes; o += 4) ::ga2::store<uint32_t>(a + o, v);
            };
            fill(self, 0x200, 0x5A5A5A5Au);
            ctx->vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            // empty list: only the header words change
            for (unsigned r = 4; r < 8; ++r) ctx->vu0_vf[r] = _mm_set1_ps(9.0f);
            ::ga2::store<uint32_t>(self + 8, list);
            ::ga2::store<uint32_t>(self + 0xC, list);
            Game_ResetLodModelList_C02330(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + scaleOff) == 0x40000000u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x68) == 1u && ::ga2::load<uint32_t>(self + 0x64) == 0xFFFFFFFFu);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x5C) == 1u && ::ga2::load<uint32_t>(self + 0x60) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x58) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x6C) == 0x5A5A5A5Au);
            for (unsigned r = 4; r < 8; ++r)
            {
                float lanes[4];
                std::memcpy(lanes, &ctx->vu0_vf[r], 16);
                GA2T_CHECK(lanes[0] == 9.0f && lanes[3] == 9.0f);
            }
            // two elements: e0 has one entry (Game_GetCountOfList40 = 1), e1 has none
            fill(self, 0x200, 0x5A5A5A5Au);
            fill(e0, 0x100, 0x5A5A5A5Au);
            fill(e1, 0x100, 0x5A5A5A5Au);
            fill(o0, 0x120, 0x5A5A5A5Au);
            ::ga2::store<uint32_t>(self + 8, list);
            ::ga2::store<uint32_t>(self + 0xC, list + 8);
            ::ga2::store<uint32_t>(list, e0);
            ::ga2::store<uint32_t>(list + 4, e1);
            ::ga2::store<uint32_t>(e0 + 8, o0);          // Game_GetCountOfList40(e0 + 4): the object at e0 + 8 ...
            ::ga2::store<uint32_t>(o0 + 0x44, tab);      // ... its list at +0x40: begin tab, end tab + 4: one entry
            ::ga2::store<uint32_t>(o0 + 0x48, tab + 4);
            ::ga2::store<uint32_t>(tab, ent);
            ::ga2::store<uint32_t>(ent + 4, 0xFFFFFFFFu); // negative state: Common_SelectEntryByIndex stops after storing the index
            ::ga2::store<uint32_t>(e1 + 8, 0u);
            ::ga2::store<uint32_t>(e0 + 0x90, 0x11111111u);
            ::ga2::store<uint32_t>(e1 + 0x90, 0x22222222u);
            ::ga2::abi::setScalarReg(ctx->r[5], 1u); // the index of vfn_5 is the native's 0, not what a1 held
            Game_ResetLodModelList_C02330(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + scaleOff) == 0x40000000u);
            for (uint32_t e : {e0, e1})
            {
                GA2T_CHECK(::ga2::load<uint32_t>(e + 0x94) == 0u && ::ga2::load<uint32_t>(e + 0xC0) == 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(e + 0x9C) == 0u && ::ga2::load<uint32_t>(e + 0xBC) == 0u && ::ga2::load<uint32_t>(e + 0xE4) == 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(e + 0xAC) == 1u && ::ga2::load<uint32_t>(e + 0x98) == 1u);
                GA2T_CHECK(::ga2::load<uint32_t>(e + 0x8C) == ::ga2::load<uint32_t>(e + 0x90));
                const uint32_t one = 0x3F800000u;
                for (uint32_t row = 0; row < 4; ++row)
                    for (uint32_t col = 0; col < 4; ++col)
                        GA2T_CHECK(::ga2::load<uint32_t>(e + 0x40 + row * 16 + col * 4) == (row == col ? one : 0u));
                GA2T_CHECK(::ga2::load<uint32_t>(e + 0x44) == 0u && ::ga2::load<uint32_t>(e + 0x88) == 0x5A5A5A5Au);
            }
            GA2T_CHECK(::ga2::load<uint32_t>(e0 + 0x8C) == 0x11111111u && ::ga2::load<uint32_t>(e1 + 0x8C) == 0x22222222u);
            // vfn_5 ran for e0 only: it stored index 0 at +0x50 and cleared +0x100 of the object at e0 + 8
            GA2T_CHECK(::ga2::load<uint32_t>(o0 + 0x50) == 0u && ::ga2::load<uint32_t>(o0 + 0x100) == 0u);
            // the vf registers hold the identity rows (vf4 = (0,0,0,1) ... vf7 = (1,0,0,0))
            const float rows[4][4] = {{0, 0, 0, 1}, {0, 0, 1, 0}, {0, 1, 0, 0}, {1, 0, 0, 0}};
            for (unsigned r = 0; r < 4; ++r)
            {
                float lanes[4];
                std::memcpy(lanes, &ctx->vu0_vf[4 + r], 16);
                for (int l = 0; l < 4; ++l)
                    GA2T_CHECK(lanes[l] == rows[r][l]);
            }
        });
    }
    GA2T_REGISTER(runW34ResetLodModelList);

    int runW34StaticInitAndDestroy()
    {
        const int before = counters().failures;
        auto *oldCtx = ::ga2::g_env.ctx;
        ::ga2::g_env.ctx = nullptr; // the plain (guest-free) paths of the callees
        installArena();
        const uint32_t objs[3] = {kData_Obj0_C01239, kData_Obj1_C01239, kData_Obj2_C01239};
        // the generated addresses against the listings' lui / addiu pairs (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
        constexpr uint32_t first[]{0x2C0000u - 0x3100u, 0x2E0000u - 0x6C00u, 0x2C0000u - 0x1600u, 0x2E0000u + 0x7480u, 0x2E0000u - 0x5B58u};
        constexpr uint32_t word[]{0x7F0000u - 0x4C58u, 0x510000u - 0x7110u, 0x7F0000u - 0x2FD8u, 0x510000u + 0x7770u, 0x510000u - 0x5C90u};
        GA2T_CHECK(objs[0] == first[GA2_DISC] && objs[1] == first[GA2_DISC] + 8 && objs[2] == first[GA2_DISC] + 0x10);
        GA2T_CHECK(kData_Word_C01239 == word[GA2_DISC]);
        struct Case
        {
            int64_t initialize, priority;
            int mode; // 0 nothing, 1 initialised, 2 destroyed
        };
        const Case cases[] = {
            {1, 0xFFFF, 1},          {0, 0xFFFF, 2},          {2, 0xFFFF, 0},         {-1, 0xFFFF, 0},
            {0x100000001ll, 0xFFFF, 0}, {0x100000000ll, 0xFFFF, 0}, {1, 0x1FFFF, 0},       {1, 0xFFFE, 0},
            {0, 0xFFFE, 0},          {0, 0x100000000ll + 0xFFFF, 0}, {1, -1, 0},
        };
        for (const Case &c : cases)
        {
            installArena();
            t34W32(kData_Word_C01239, 0xAAAAAAAAu);
            for (uint32_t o : objs)
                t34W32(o, 0x10u); // an index of 8 or more: C00219 finds no record, the slot is reset to -1
            Game_StaticInitAndDestroy_C01239(c.initialize, c.priority);
            GA2T_CHECK(t34R32(kData_Word_C01239) == (c.mode == 1 ? 0u : 0xAAAAAAAAu));
            for (uint32_t o : objs)
                GA2T_CHECK(t34R32(o) == (c.mode == 0 ? 0x10u : 0xFFFFFFFFu));
        }
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34StaticInitAndDestroy);

    int runW34IdxIntTriples()
    {
        constexpr uint32_t text = 0x00600000u, sections = 0x00610000u, keys = 0x00620000u, data = 0x00630000u, reader = 0x00640000u,
                           outCount = 0x00650000u, reent = 0x00500000u;
        return withAllocator([&](R5900Context *, auto &&seed) {
            // newlib's character class table for strtol
            uint8_t *table = mem(kData_CtypeTable - 1);
            table[0] = 0;
            for (int c = 0; c < 256; ++c)
            {
                uint8_t f = 0;
                if (c < 32 || c == 127) f = 0x20;
                if (c >= 9 && c <= 13) f = 0x28;
                if (c == ' ') f = 0x88;
                if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126)) f = 0x10;
                if (c >= '0' && c <= '9') f = 0x04;
                if (c >= 'A' && c <= 'Z') f = (c <= 'F') ? 0x41 : 0x01;
                if (c >= 'a' && c <= 'z') f = (c <= 'f') ? 0x42 : 0x02;
                table[1 + c] = f;
            }
            ::ga2::store<uint32_t>(kData_ReentVar, reent);
            ::ga2::store<uint32_t>(kData_EmptyStringVar, kData_EmptyString);
            ::ga2::store<uint8_t>(kData_EmptyString, 0);

            // one section whose keys 0 .. n-1 carry the ids 0 .. n-1; the reader has the section selected (flags 3)
            auto build = [&](const std::vector<std::string> &values, uint32_t firstKey, uint32_t keyCount) {
                uint32_t at = text;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    std::memcpy(mem(at), values[i].c_str(), values[i].size() + 1);
                    ::ga2::store<uint32_t>(keys + 20 * i + 0, 0);
                    ::ga2::store<int32_t>(keys + 20 * i + 4, static_cast<int32_t>(i));
                    ::ga2::store<uint32_t>(keys + 20 * i + 8, text + 0x1000);
                    ::ga2::store<uint32_t>(keys + 20 * i + 12, at);
                    ::ga2::store<int32_t>(keys + 20 * i + 16, static_cast<int32_t>(values[i].size()));
                    at += static_cast<uint32_t>(values[i].size()) + 1;
                }
                ::ga2::store<uint32_t>(sections + 0, 0);
                ::ga2::store<uint32_t>(sections + 4, text + 0x1000);
                ::ga2::store<uint32_t>(sections + 8, firstKey);
                ::ga2::store<int32_t>(data + 0, 1);
                ::ga2::store<uint32_t>(data + 4, text);
                ::ga2::store<uint32_t>(data + 8, sections);
                ::ga2::store<uint32_t>(data + 12, keys);
                ::ga2::store<uint32_t>(data + 16, 1);
                ::ga2::store<int32_t>(data + 20, static_cast<int32_t>(keyCount));
                ::ga2::store<uint32_t>(reader + 0, 0);
                ::ga2::store<uint32_t>(reader + 4, 3);
                ::ga2::store<uint32_t>(reader + 8, 0);
                ::ga2::store<uint32_t>(reader + 12, data);
            };
            // three of five triples are kept: a negative first int, a short list and a long list (cut to three) are the cases
            build({"1,2,3", "-1,5,6", "4,5", "7,8,9", "10,11,12,13"}, 0, 5);
            ::ga2::store<int32_t>(outCount, 0x5555);
            const gptr<int32_t> got = Game_ReadIdxIntTriples_C01000(gptr<CIdxRead>(reader), gptr<int32_t>(outCount));
            GA2T_CHECK(got.addr != 0u && static_cast<int32_t>(::ga2::load<uint32_t>(outCount)) == 3);
            if (got.addr != 0u)
            {
                const int32_t expect[9] = {1, 2, 3, 7, 8, 9, 10, 11, 12};
                for (uint32_t i = 0; i < 9; ++i)
                    GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(got.addr + 4 * i)) == expect[i]);
            }
            // nothing kept: the buffer is released, the count is stored as 0 and 0 is returned
            seed();
            build({"-1,2,3", "1,2"}, 0, 2);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxIntTriples_C01000(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(outCount) == 0u);
            // a key count that is not positive is stored as it is (end - first = 3 - 5)
            build({"1,2,3"}, 5, 3);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxIntTriples_C01000(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(outCount)) == -2);
            // no section selected: count 0
            ::ga2::store<uint32_t>(reader + 4, 1);
            ::ga2::store<int32_t>(outCount, 0x5555);
            GA2T_CHECK(Game_ReadIdxIntTriples_C01000(gptr<CIdxRead>(reader), gptr<int32_t>(outCount)).addr == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(outCount) == 0u);
        });
    }
    GA2T_REGISTER(runW34IdxIntTriples);

    int runW34FixString30Lookup()
    {
        constexpr uint32_t self = 0x00810000u, entries = 0x00820000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t mask = 0x3FFFu;
#else
        constexpr uint32_t mask = 0xFFFFu;
#endif
        const int before = counters().failures;
        struct Fn
        {
            uint32_t listOffset;
            gptr<void> (*fn)(gptr<void>, uint32_t, uint64_t);
        };
        const Fn fns[] = {{0x140u, &Game_FindFixString30ByKey_C03218}, {0x150u, &Game_FindFixString30ByKey_C03219}};
        for (const Fn &f : fns)
        {
            for (uint32_t count : {0u, 3u})
            {
                installArena();
                t34Sp(installContext());
                t34W32(self + f.listOffset + 4, entries);
                t34W32(self + f.listOffset + 8, entries + count * 0x2C);
                const uint32_t keys[3] = {5, 10, 20};
                for (uint32_t i = 0; i < count; ++i)
                    t34W32(entries + i * 0x2C, keys[i]);
                const uint64_t fallbacks[] = {0, 1, 0x100000000ull, 0xFFFFFFFFFFFFFFFFull};
                for (uint32_t key : {5u, 10u, 20u, 7u, 25u, 0u, 0x10000u | 5u, 0x4000u | 10u, 0x10000u | 20u, 0x80000000u | 10u})
                {
                    // the entry the masked key selects, if any
                    const uint32_t masked = key & mask;
                    uint32_t foundEntry = 0;
                    for (uint32_t i = 0; i < count; ++i)
                        if (keys[i] == masked)
                            foundEntry = entries + i * 0x2C + 4;
                    for (uint64_t fb : fallbacks)
                    {
                        uint32_t expect = foundEntry;
                        if (!expect && fb != 0 && count != 0)
                            expect = entries + 4;
                        GA2T_CHECK(f.fn(gptr<void>(self), key, fb).addr == expect);
                    }
                    GA2T_CHECK(f.fn(gptr<void>(self), key, 0).addr == foundEntry);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34FixString30Lookup);

    int runW34ResourceDB()
    {
        constexpr uint32_t self = 0x00810000u, nameStr = 0x00A00300u;
        // the generated addresses against the listings' lui / addiu / lw pairs (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
        constexpr uint32_t vtbl[]{0x2D0000u + 0x5BC8u, 0x2F0000u + 0x23E0u, 0x2D0000u + 0x7710u, 0x300000u + 0x620u, 0x2F0000u + 0x34A0u};
        constexpr uint32_t name[]{0x2D0000u - 0x2664u, 0x2F0000u - 0x6040u, 0x2D0000u - 0xB44u, 0x300000u - 0x7F50u, 0x2F0000u - 0x4F90u};
        constexpr uint32_t file[]{0x2E0000u + 0x43D0u, 0x300000u + 0x1AA0u, 0x2E0000u + 0x6070u, 0x310000u + 0x110u, 0x300000u + 0x2ED0u};
        constexpr uint32_t name2[]{0x2D0000u - 0x2654u, 0x2F0000u - 0x602Cu, 0x2D0000u - 0xB34u, 0x300000u - 0x7F3Cu, 0x2F0000u - 0x4F7Cu};
        constexpr uint32_t file2[]{0x2E0000u + 0x4560u, 0x300000u + 0x1C30u, 0x2E0000u + 0x6200u, 0x310000u + 0x2A0u, 0x300000u + 0x3060u};
        GA2T_CHECK(kData_Vtbl_AdvModeCResourceDB_C03221 == vtbl[GA2_DISC] && kData_RepallocName_C03221 == name[GA2_DISC]);
        GA2T_CHECK(kData_RepallocFile_C03221 == file[GA2_DISC]);
        GA2T_CHECK(kData_RepallocName_C03256 == name2[GA2_DISC] && kData_RepallocFile_C03256 == file2[GA2_DISC]);
        return withAllocator([&](R5900Context *, auto &&) {
            for (uint32_t off = 0; off < 0x200; off += 4)
                ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
            ::ga2::store<uint32_t>(kData_RepallocName_C03221, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            Game_InitAdvModeResourceDB_C03221(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self) == kData_Vtbl_AdvModeCResourceDB_C03221);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 4) == 0x5A5A5A5Au);
            const uint32_t node = ::ga2::load<uint32_t>(self + 8);
            GA2T_CHECK(node != 0u && node != 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 0x10) == 0u && ::ga2::load<uint8_t>(self + 0x11) == 0x5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xC) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(node) == 0u && ::ga2::load<uint32_t>(node + 4) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(node + 8) == node && ::ga2::load<uint32_t>(node + 0xC) == node);
            for (uint32_t i = 0; i < 5; ++i)
            {
                const uint32_t r = self + 0x14 + 0x38 * i;
                GA2T_CHECK(::ga2::load<uint8_t>(r) == 0u && ::ga2::load<uint8_t>(r + 1) == 0x5Au);
                GA2T_CHECK(::ga2::load<uint16_t>(r + 0x20) == 0u && ::ga2::load<uint32_t>(r + 0x24) == kData_VtblFixString30);
                GA2T_CHECK(::ga2::load<uint32_t>(r + 0x28) == 0x5A5A5A5Au);
                GA2T_CHECK(::ga2::load<uint32_t>(r + 0x2C) == 0u && ::ga2::load<uint32_t>(r + 0x30) == 0u && ::ga2::load<uint32_t>(r + 0x34) == 0u);
            }
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x12C) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x13C) == 0x5A5A5A5Au);
            for (uint32_t off : {0x130u, 0x134u, 0x138u, 0x140u, 0x144u, 0x148u, 0x14Cu, 0x150u})
                GA2T_CHECK(::ga2::load<uint32_t>(self + off) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x154) == 0x5A5A5A5Au);
        });
    }
    GA2T_REGISTER(runW34ResourceDB);

    int runW34ChapFlowVectors()
    {
        constexpr uint32_t self = 0x00810000u, nameStr = 0x00A00300u;
        return withAllocator([&](R5900Context *, auto &&seed) {
            auto clear = [&]() {
                for (uint32_t off = 0; off < 0x80; off += 4)
                    ::ga2::store<uint32_t>(self + off, 0u);
            };
            auto word = [&](uint32_t off) { return ::ga2::load<uint32_t>(self + off); };
            ::ga2::store<uint32_t>(kData_RepallocName_C03256, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            // empty vectors: the first and the second grow (2 and 3 records), the third (0) does not
            for (uint32_t which = 0; which < 2; ++which)
            {
                seed();
                clear();
                Game_ReserveChapFlowVectors_C03256(gptr<void>(self), which == 0 ? 2u : 0u, which == 0 ? 0u : 3u, 0u);
                const uint32_t base = which == 0 ? 0xCu : 0x1Cu, records = which == 0 ? 2u : 3u;
                const uint32_t b = word(base);
                GA2T_CHECK(b != 0u && word(base + 4) == b && word(base + 8) == b + records * 0x24u);
                const uint32_t other = which == 0 ? 0x1Cu : 0xCu;
                GA2T_CHECK(word(other) == 0u && word(other + 4) == 0u && word(other + 8) == 0u);
                GA2T_CHECK(word(0x2C) == 0u && word(0x30) == 0u && word(0x34) == 0u);
            }
            // a vector holding one record in a block of its own: growing to two copies the record and releases the old block
            seed();
            clear();
            const uint32_t old = C00022(gptr<void>(kData_RepallocHeap_C03880), 0x24u, 0x10u, gptr<const char>(nameStr),
                                        gptr<const char>(kData_RepallocFile_C03256), 0x7Bu).addr;
            GA2T_CHECK(old != 0u);
            for (uint32_t i = 0; i < 9; ++i)
                ::ga2::store<uint32_t>(old + 4 * i, 0x11000000u * (i + 1) + i);
            ::ga2::store<uint32_t>(self + 0x2C, old);
            ::ga2::store<uint32_t>(self + 0x30, old + 0x24);
            ::ga2::store<uint32_t>(self + 0x34, old + 0x24);
            Game_ReserveChapFlowVectors_C03256(gptr<void>(self), 0u, 0u, 1u); // 1 record fit: nothing changes
            GA2T_CHECK(word(0x2C) == old && word(0x30) == old + 0x24 && word(0x34) == old + 0x24);
            Game_ReserveChapFlowVectors_C03256(gptr<void>(self), 0u, 0u, 2u);
            const uint32_t grown = word(0x2C);
            GA2T_CHECK(grown != 0u && grown != old && word(0x30) == grown + 0x24 && word(0x34) == grown + 0x48);
            for (uint32_t i = 0; i < 9; ++i)
                GA2T_CHECK(::ga2::load<uint32_t>(grown + 4 * i) == 0x11000000u * (i + 1) + i);
            // a wanted size with non-zero upper bits and a zero low half: no allocation (size 0), the old block is released
            Game_ReserveChapFlowVectors_C03256(gptr<void>(self), 0u, 0u, 0x100000000ull);
            GA2T_CHECK(word(0x2C) == 0u && word(0x30) == 0x24u && word(0x34) == 0u);
            // the registers the listing leaves after the last block: v0 = new end, v1 = new capacity end (empty old vector, 3 records)
            seed();
            clear();
            {
                auto *c = ::ga2::g_env.ctx;
                c->pc = kAddr_Game_ReserveChapFlowVectors_C03256;
                Game_ReserveChapFlowVectors_C03256(gptr<void>(self), 0u, 0u, 3u);
                const uint32_t b = word(0x2C);
                GA2T_CHECK(b != 0u && word(0x30) == b && word(0x34) == b + 3 * 0x24);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[2])) == b);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[3])) == b + 3 * 0x24);
                c->pc = 0;
            }
            // a capacity that reads as a negative count never grows (the compare is unsigned over 64 bits)
            clear();
            ::ga2::store<uint32_t>(self + 0xC, 0x00A10000u);
            ::ga2::store<uint32_t>(self + 0x10, 0x00A10000u);
            ::ga2::store<uint32_t>(self + 0x14, 0x00A10000u - 0x24u);
            Game_ReserveChapFlowVectors_C03256(gptr<void>(self), 5u, 0u, 0u);
            GA2T_CHECK(word(0xC) == 0x00A10000u && word(0x10) == 0x00A10000u && word(0x14) == 0x00A10000u - 0x24u);
        });
    }
    GA2T_REGISTER(runW34ChapFlowVectors);

    int runW34DestroyChapFlowDB()
    {
        constexpr uint32_t nameStr = 0x00A00300u;
        return withAllocator([&](R5900Context *, auto &&seed) {
            ::ga2::store<uint32_t>(kData_RepallocName_C03256, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            const uint32_t heap = kData_RepallocHeap_C03880;
            auto alloc = [&](uint32_t bytes) {
                return C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(nameStr), gptr<const char>(kData_RepallocFile_C03256), 0x7Bu).addr;
            };
            // the heap state: the debug header below the heap object, the pool and the objects built in the arena
            auto grab = [&]() {
                std::vector<uint8_t> v(mem(heap - 0x20), mem(heap - 0x20) + 0xC0);
                v.insert(v.end(), mem(kPool), mem(kPool) + 0x1000);
                return v;
            };
            // which vector of the one record is filled: 0x2C, 0x1C, 0xC (a bit set), the record count (0 or 1) and the flags
            for (uint32_t filled = 0; filled < 8; ++filled)
            {
                for (uint32_t records : {0u, 1u})
                {
                    for (uint32_t flags : {0u, 1u, 2u, 0xFFFFFFFEu, 0xFFFFFFFFu})
                    {
                        seed();
                        uint32_t block[3] = {0, 0, 0};
                        uint32_t blocks = 0;
                        const uint32_t self = alloc(0x10);
                        const uint32_t array = alloc(0x38);
                        for (uint32_t v = 0; v < 3; ++v)
                            if (records && (filled >> v & 1u))
                                block[v] = alloc(0x24), ++blocks;
                        for (uint32_t off = 0; off < 0x38; off += 4)
                            ::ga2::store<uint32_t>(array + off, 0u);
                        if (records)
                        {
                            ::ga2::store<uint32_t>(array + 0x2C, block[0]);
                            ::ga2::store<uint32_t>(array + 0x30, block[0] ? block[0] + 0x24 : 0u);
                            ::ga2::store<uint32_t>(array + 0x1C, block[1]);
                            ::ga2::store<uint32_t>(array + 0x20, block[1] ? block[1] + 0x24 : 0u);
                            ::ga2::store<uint32_t>(array + 0xC, block[2]);
                            ::ga2::store<uint32_t>(array + 0x10, block[2] ? block[2] + 0x24 : 0u);
                        }
                        ::ga2::store<uint32_t>(self + 4, array);
                        ::ga2::store<uint32_t>(self + 8, array + records * 0x38u);
                        const auto before = grab();
                        const uint64_t got = Game_DestroyChapFlowDB_C03258(gptr<void>(self), flags);
                        const auto mine = grab();
                        // the same releases in the listing's order, on the restored state
                        std::memcpy(mem(heap - 0x20), before.data(), 0xC0);
                        std::memcpy(mem(kPool), before.data() + 0xC0, 0x1000);
                        for (uint32_t r = 0; r < records; ++r)
                            for (uint32_t v : {0u, 1u, 2u})
                                if (block[v])
                                    (void)C00024(gptr<void>(heap), gptr<void>(block[v]), kData_RepallocFile_C03256, 0x86u);
                        (void)C00024(gptr<void>(heap), gptr<void>(array), kData_RepallocFile_C03256, 0x86u);
                        if (flags & 1u)
                            (void)C00060(gptr<void>(self)); // its result is the hardware timer word: not comparable between runs
                        const auto reference = grab();
                        GA2T_CHECK(mine == reference);
                        if (!(flags & 1u))
                            GA2T_CHECK(got == 0u);
                    }
                }
            }
        });
    }
    GA2T_REGISTER(runW34DestroyChapFlowDB);

    int runW34InitCamera()
    {
        constexpr uint32_t self = 0x00810000u;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CSLGCamera_C01835 == 0x2D0000u + 0x50A0u && kData_Counter_C01835 == 0x2D0000u - 0x34E0u);
        GA2T_CHECK(kData_WordA_C01835 == 0x2D0000u - 0x34E8u && kData_WordB_C01835 == 0x2D0000u - 0x34E4u);
        GA2T_CHECK(kData_SlotA_C01835 == 0x4E0000u + 0x6598u && kData_SlotB_C01835 == 0x4E0000u + 0x659Cu);
        constexpr uint32_t firstBytes = 0x58u, firstCount = 5u;
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CSLGCamera_C01835 == 0x2F0000u + 0x1798u && kData_Counter_C01835 == 0x2F0000u - 0x6F90u);
        GA2T_CHECK(kData_WordA_C01835 == 0x2F0000u - 0x6F98u && kData_WordB_C01835 == 0x2F0000u - 0x6F94u);
        GA2T_CHECK(kData_SlotA_C01835 == 0x500000u + 0x4120u && kData_SlotB_C01835 == 0x500000u + 0x4124u);
        constexpr uint32_t firstBytes = 0x68u, firstCount = 6u;
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CSLGCamera_C01835 == 0x2D0000u + 0x6BE8u && kData_Counter_C01835 == 0x2D0000u - 0x19C0u);
        GA2T_CHECK(kData_WordA_C01835 == 0x2D0000u - 0x19C8u && kData_WordB_C01835 == 0x2D0000u - 0x19C4u);
        GA2T_CHECK(kData_SlotA_C01835 == 0x4F0000u - 0x7DE8u && kData_SlotB_C01835 == 0x4F0000u - 0x7DE4u);
        constexpr uint32_t firstBytes = 0x58u, firstCount = 5u;
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CSLGCamera_C01835 == 0x300000u - 0x6D8u && kData_Counter_C01835 == 0x2F0000u + 0x7120u);
        GA2T_CHECK(kData_WordA_C01835 == 0x2F0000u + 0x7118u && kData_WordB_C01835 == 0x2F0000u + 0x711Cu);
        GA2T_CHECK(kData_SlotA_C01835 == 0x510000u + 0x29A0u && kData_SlotB_C01835 == 0x510000u + 0x29A4u);
        constexpr uint32_t firstBytes = 0x68u, firstCount = 6u;
#else
        GA2T_CHECK(kData_Vtbl_CSLGCamera_C01835 == 0x2F0000u + 0x2858u && kData_Counter_C01835 == 0x2F0000u - 0x5EE0u);
        GA2T_CHECK(kData_WordA_C01835 == 0x2F0000u - 0x5EE8u && kData_WordB_C01835 == 0x2F0000u - 0x5EE4u);
        GA2T_CHECK(kData_SlotA_C01835 == 0x500000u + 0x55A0u && kData_SlotB_C01835 == 0x500000u + 0x55A4u);
        constexpr uint32_t firstBytes = 0x68u, firstCount = 6u;
#endif
        (void)firstBytes;
        return withAllocator([&](R5900Context *ctx, auto &&seed) {
            ctx->vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            for (uint32_t used : {0u, 1u, 7u})
            {
                seed();
                for (uint32_t off = 0; off < 0x200; off += 4)
                    ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
                ::ga2::store<uint32_t>(kData_Counter_C01835, used);
                ::ga2::store<uint32_t>(kData_WordA_C01835, 0x11111111u);
                ::ga2::store<uint32_t>(kData_WordB_C01835, 0x22222222u);
                ::ga2::store<uint32_t>(kData_SlotA_C01835, 0x33333333u);
                ::ga2::store<uint32_t>(kData_SlotB_C01835, 0x44444444u);
                for (unsigned r = 4; r < 8; ++r) ctx->vu0_vf[r] = _mm_set1_ps(9.0f);
                Game_InitCamera_C01835(gptr<void>(self));
                // Common_InitViewParams writes its own fields (not checked here); the cleared words and the identity matrix
                for (uint32_t off : {0u, 4u, 8u, 0x10u, 0x14u, 0x18u, 0x120u, 0x124u, 0x128u, 0x130u, 0x134u, 0x138u, 0x140u})
                    GA2T_CHECK(::ga2::load<uint32_t>(self + off) == 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(self + 0xC8) == kData_Vtbl_CSLGCamera_C01835);
                for (uint32_t row = 0; row < 4; ++row)
                    for (uint32_t col = 0; col < 4; ++col)
                        GA2T_CHECK(::ga2::load<uint32_t>(self + 0xD0 + row * 16 + col * 4) == (row == col ? 0x3F800000u : 0u));
                GA2T_CHECK(::ga2::load<uint32_t>(self + 0xCC) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(self + 0x110) == 0x5A5A5A5Au);
                GA2T_CHECK(::ga2::load<uint32_t>(kData_WordA_C01835) == 0u && ::ga2::load<uint32_t>(kData_WordB_C01835) == 0u);
                GA2T_CHECK(::ga2::load<uint32_t>(kData_Counter_C01835) == used + 1u);
                const float rows[4][4] = {{0, 0, 0, 1}, {0, 0, 1, 0}, {0, 1, 0, 0}, {1, 0, 0, 0}};
                for (unsigned r = 0; r < 4; ++r)
                {
                    float lanes[4];
                    std::memcpy(lanes, &ctx->vu0_vf[4 + r], 16);
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(lanes[l] == rows[r][l]);
                }
                if (used != 0u)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kData_SlotA_C01835) == 0x33333333u && ::ga2::load<uint32_t>(kData_SlotB_C01835) == 0x44444444u);
                    continue;
                }
                const uint32_t a = ::ga2::load<uint32_t>(kData_SlotA_C01835), b = ::ga2::load<uint32_t>(kData_SlotB_C01835);
                GA2T_CHECK(a > 8u && b > 8u && a != b);
                GA2T_CHECK(::ga2::load<uint32_t>(a - 8) == firstCount && ::ga2::load<uint32_t>(b - 8) == 5u);
                for (uint32_t i = 0; i < firstCount; ++i)
                    for (uint32_t off : {4u, 8u, 0xCu})
                        GA2T_CHECK(::ga2::load<uint32_t>(a + 0x10 * i + off) == 0u);
                for (uint32_t i = 0; i < 5; ++i)
                    for (uint32_t off : {4u, 8u, 0xCu})
                        GA2T_CHECK(::ga2::load<uint32_t>(b + 0x10 * i + off) == 0u);
            }
        });
    }
    GA2T_REGISTER(runW34InitCamera);

    int runW34InitMapDataGrid()
    {
        constexpr uint32_t self = 0x00810000u, nameStr = 0x00A00300u;
        // listings' lui / addiu / lw pairs (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
        constexpr uint32_t name[]{0x2D0000u - 0x3500u, 0x2F0000u - 0x6FB0u, 0x2D0000u - 0x19E0u, 0x2F0000u + 0x7100u, 0x2F0000u - 0x5F00u};
        constexpr uint32_t file[]{0x2E0000u + 0x140u, 0x300000u - 0x2BD0u, 0x2E0000u + 0x1DE0u, 0x310000u - 0x45A0u, 0x300000u - 0x17A0u};
        GA2T_CHECK(kData_RepallocName_C01763 == name[GA2_DISC] && kData_RepallocFile_C01763 == file[GA2_DISC]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t blocksOff = 0x14u, cellsOff = 0x24u;
        constexpr bool storesCounts = false;
#else
        constexpr uint32_t blocksOff = 0x1Cu, cellsOff = 0x2Cu;
        constexpr bool storesCounts = true;
#endif
        return withAllocator([&](R5900Context *, auto &&seed) {
            struct Case
            {
                int32_t width, height;
            };
            const Case cases[] = {{0, 0}, {7, 7}, {8, 0}, {0, 8}, {-8, 0}, {-16, -16}, {-16, 5}};
            for (const Case &c : cases)
            {
                seed();
                ::ga2::store<uint32_t>(kData_RepallocName_C01763, nameStr);
                ::ga2::store<uint32_t>(nameStr, 0u);
                for (uint32_t off = 0; off < 0x40; off += 4)
                    ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
                // the generator: the k-th call returns state word (index + 1 + k) >> 1
                ::ga2::store<int32_t>(kData_RandomIndex, 10);
                const uint32_t pattern[] = {0u, 2u, 8u, 0xFFFFFFFFu, 4u, 0x80000000u, 6u, 1u};
                for (uint32_t k = 0; k < 8; ++k)
                    ::ga2::store<uint32_t>(kData_RandomState + 4 * (11 + k), pattern[k]);
                auto cellsFor = [](int32_t v) { int32_t t = v + 7; if (t < 0) t = v + 14; return (t >> 3) + 1; };
                const int32_t wc = cellsFor(c.width), hc = cellsFor(c.height);
                Game_InitMapDataGrid_C01763(gptr<void>(self), c.width, c.height);
                GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(self + 4)) == c.width);
                GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(self + 8)) == c.height);
                GA2T_CHECK(::ga2::load<uint32_t>(self) == 0u);
                if (storesCounts)
                {
                    GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(self + 0xC)) == wc);
                    GA2T_CHECK(static_cast<int32_t>(::ga2::load<uint32_t>(self + 0x10)) == hc);
                    for (uint32_t off : {0x14u, 0x18u, 0x20u, 0x24u, 0x28u})
                        GA2T_CHECK(::ga2::load<uint32_t>(self + off) == 0u);
                }
                else
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(self + 0x10) == 0u && ::ga2::load<uint32_t>(self + 0xC) == 0x5A5A5A5Au);
                }
                if (wc <= 0 || hc <= 0)
                    continue;
                const uint32_t blocks = ::ga2::load<uint32_t>(self + blocksOff), cells = ::ga2::load<uint32_t>(self + cellsOff);
                GA2T_CHECK(blocks != 0u && cells != 0u);
                if (blocks == 0u || cells == 0u)
                    continue;
                uint32_t k = 0;
                for (int32_t x = 0; x < wc; ++x)
                {
                    const uint32_t entries = ::ga2::load<uint32_t>(blocks + 4 * x);
                    GA2T_CHECK(entries > 8u && static_cast<int32_t>(::ga2::load<uint32_t>(entries - 8)) == hc);
                    for (int32_t y = 0; y < hc; ++y)
                    {
                        const uint32_t node = ::ga2::load<uint32_t>(entries + 8 * y + 4);
                        GA2T_CHECK(node != 0u && ::ga2::load<uint32_t>(node) == node && ::ga2::load<uint32_t>(node + 4) == node);
                    }
                    const uint32_t row = ::ga2::load<uint32_t>(cells + 4 * x);
                    GA2T_CHECK(row != 0u);
                    for (int32_t y = 0; y < hc; ++y, ++k)
                        GA2T_CHECK(::ga2::load<uint32_t>(row + 4 * y) == (((pattern[k % 8] >> 1) & 3u) == 0u ? 1u : 0u));
                }
            }
        });
    }
    GA2T_REGISTER(runW34InitMapDataGrid);

    int runW34CgSlotVisibility()
    {
        constexpr uint32_t self = 0x00810000u, mgr = 0x00860000u, objs = 0x00880000u, global = 0x00890000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t modeOff = 0x8Cu, idOff = 0x88u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t modeOff = 0xB4u, idOff = 0xB0u;
#else
        constexpr uint32_t modeOff = 0x88u, idOff = 0x84u;
#endif
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Word_C03593 == 0x2B0000u + 0x68E0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Word_C03593 == 0x2D0000u + 0x2DE0u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Word_C03593 == 0x2C0000u - 0x7C20u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Word_C03593 == 0x2E0000u + 0xE60u);
#else
        GA2T_CHECK(kData_Word_C03593 == 0x2D0000u + 0x3E60u);
#endif
        return withAllocator([&](R5900Context *, auto &&) {
            const uint32_t modes[] = {0u, 0xAu, 0xBu, 0xCu, 0xDu, 0xEu, 0xFu, 0x10u, 0x12u, 0x13u, 0x80000000u, 0xFFFFFFF5u};
            int shown = 0, hidden = 0;
            for (uint32_t word48 = 0; word48 < 0x200; ++word48)
            {
                if ((word48 & ~0x14Bu) != 0)
                    continue; // only bits 0, 1, 3, 6 and 8 matter (+ a few others are covered by the mask test below)
                for (uint32_t w4C : {3u, 2u})
                    for (uint32_t mode : modes)
                        for (uint32_t id : {0u, 0x10u})
                            for (uint32_t visible = 0; visible < 8; ++visible)
                            {
                                for (uint32_t off = 0; off < 0x100; off += 4)
                                    ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
                                ::ga2::store<uint32_t>(self + 0x48, word48);
                                ::ga2::store<uint32_t>(self + 0x4C, w4C);
                                ::ga2::store<uint32_t>(self + 0x54, mgr);
                                ::ga2::store<uint32_t>(self + modeOff, mode);
                                ::ga2::store<uint32_t>(self + idOff, id);
                                ::ga2::store<uint32_t>(kData_Word_C03593, global);
                                for (uint32_t off = 0; off < 0x100; off += 4)
                                    ::ga2::store<uint32_t>(global + off, 0u);
                                for (uint32_t i = 0; i < 3; ++i)
                                {
                                    const uint32_t o = objs + i * 0x100u;
                                    ::ga2::store<uint32_t>(self + 0x58 + 4 * i, o);
                                    ::ga2::store<uint32_t>(o + 8, 0u);
                                    ::ga2::store<uint32_t>(o + 0x10, (visible >> i & 1u) ? 0x20000000u : 0x00000002u);
                                    ::ga2::store<uint32_t>(o + 0x38, 0x12345678u);
                                }
                                Game_UpdateCgSlotVisibility_C03593(gptr<void>(self));
                                // the model of the listing (the classifier returns 0 for these ids: no record matches)
                                uint32_t selected;
                                if ((word48 & 1u) == 0 && (word48 & 2u) != 0)
                                    selected = 2u;
                                else
                                {
#if GA2_DISC_IS(EIGOU_1)
                                    selected = (mode - 0xDu) < 6u ? 1u : 0u;
#else
                                    selected = (mode - 0xBu) < 4u ? 1u : 0u;
#endif
                                }
                                const bool bit8 = (word48 & 0x100u) != 0;
                                const bool classified = (word48 & 1u) == 0 && (word48 & 2u) != 0 && bit8;
                                const bool hideAll = w4C != 3u || (word48 & 8u) != 0 || (word48 & 0x40u) != 0 || classified;
                                for (uint32_t i = 0; i < 3; ++i)
                                {
                                    const uint32_t o = objs + i * 0x100u;
                                    const uint32_t before = (visible >> i & 1u) ? 0x20000000u : 0x00000002u;
                                    uint32_t expect;
                                    if (hideAll || i != selected)
                                        expect = before & ~0x20000000u;
                                    else if (before & 0x20000000u)
                                        expect = before;
                                    else
                                        expect = (before & ~2u) | 0x20000001u;
                                    GA2T_CHECK(::ga2::load<uint32_t>(o + 0x10) == expect);
                                    hideAll || i != selected ? ++hidden : ++shown;
                                }
                            }
            }
            GA2T_CHECK(shown > 100 && hidden > 100);
        });
    }
    GA2T_REGISTER(runW34CgSlotVisibility);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    int runW34StepSceneState()
    {
        constexpr uint32_t self = 0x00810000u, game = 0x00840000u, obj = 0x00830000u, record = 0x00850000u;
        const int before = counters().failures;
        Rng rng(7298);
        auto pick = [&](std::initializer_list<int32_t> values) { return *(values.begin() + rng.below(static_cast<uint32_t>(values.size()))); };
        int cleared = 0, states[8] = {};
        for (int iter = 0; iter < 6000; ++iter)
        {
            installArena();
            installContext();
            const int32_t phase = pick({0, 1, 2, 2, 2, 3, 3, 3, 4});
            const int32_t f168 = pick({5, 6}), g554 = pick({5, 6, -1, 0, 1, 2}), f170 = pick({0, 3, 3, 0xE, 5});
            const int32_t g450 = pick({0, 1, 2, 3, 7}), f21C = pick({-1, 0, 1}), f218 = pick({-1, 0, 1}), f220 = pick({0, 5});
            const int32_t f378 = pick({0, 1}), f210 = pick({0, 1}), f20C = pick({0, 1}), o200 = pick({0, 1}), o204 = pick({0, 1});
            const int32_t w16Cself = pick({0, 1, 0x32, 0x33, 5}), w16Cobj = pick({0, 1, 0x32, 0x33, 5});
            const int32_t globalWord = pick({0, 1, INT32_MIN});
            const int32_t recordWord = pick({0, 7});
            const bool hasRecord = rng.below(3) != 0;
            for (uint32_t off = 0; off < 0x400; off += 4)
                t34W32(self + off, 0x5A5A5A5Au);
            t34W32(self + 0x33C, static_cast<uint32_t>(phase));
            t34W32(self + 0x168, static_cast<uint32_t>(f168));
            t34W32(self + 0x16C, static_cast<uint32_t>(w16Cself));
            t34W32(self + 0x170, static_cast<uint32_t>(f170));
            t34W32(self + 0x21C, static_cast<uint32_t>(f21C));
            t34W32(self + 0x218, static_cast<uint32_t>(f218));
            t34W32(self + 0x220, static_cast<uint32_t>(f220));
            t34W32(self + 0x378, static_cast<uint32_t>(f378));
            t34W32(self + 0x210, static_cast<uint32_t>(f210));
            t34W32(self + 0x20C, static_cast<uint32_t>(f20C));
            t34W32(self + 0x340, obj);
            t34W32(obj + 0x16C, static_cast<uint32_t>(w16Cobj));
            t34W32(obj + 0x200, static_cast<uint32_t>(o200));
            t34W32(obj + 0x204, static_cast<uint32_t>(o204));
            t34W32(kData_GameObjPtr_2cca6c_t30, game);
            t34W32(game + 0x554, static_cast<uint32_t>(g554));
            t34W32(game + 0x450, static_cast<uint32_t>(g450));
            t34W32(kData_SceneSaveLoadGlobalWord_t30, static_cast<uint32_t>(globalWord));
            t34W32(game + 0x178 + 4u * 1u, hasRecord ? record : 0u);
            t34W32(game + 0x178 + 4u * 2u, hasRecord ? record : 0u);
            t34W32(record + 0xAA4, static_cast<uint32_t>(recordWord));

            // the model: the structure of the Ghidra output of the original
            auto isZeroOrLimit = [&](int32_t w) { return (w == 0 || w == 0x32) ? 1 : 0; };
            auto isOneOrConst = [&](int32_t w) { return (w == 1 || w == 0x33) ? 1 : 0; };
            const int32_t unset = static_cast<int32_t>(0x5A5A5A5Au);
            int32_t state = unset;
            bool store344 = false;
            auto ca4 = [&](int32_t v) { return v == 0 ? 2 : 3; };
            const bool b4 = f170 == 3 || f170 == 0xE;
            if (phase != 2)
            {
                if (phase != 3)
                {
                    if (phase == 1) state = 1;
                }
                else
                {
                    store344 = true;
                    int32_t u;
                    if (b4)
                    {
                        if (isZeroOrLimit(w16Cobj) == 0 || (u = 6, f210 == f20C))
                        {
                            u = 4;
                            if (isOneOrConst(w16Cobj) != 0 && (u = 7, o204 == o200))
                                u = 4;
                        }
                    }
                    else if (isZeroOrLimit(w16Cself) == 0)
                    {
                        u = 4;
                        if (isZeroOrLimit(w16Cobj) == 1 && (u = 6, f210 == f20C))
                            u = 4;
                    }
                    else
                        u = 4;
                    state = u;
                }
            }
            else if (f168 == g554)
            {
                int32_t u = 2;
                bool done = false;
                int32_t v;
                bool viaCompare = true;
                if (g450 == 0 || g450 == 3)
                {
                    if (f170 == 3 && globalWord == 0)
                    {
                        state = 2;
                        done = true;
                    }
                }
                else if (g450 == 1)
                {
                    u = ca4(f378);
                    viaCompare = false;
                }
                else
                {
                    viaCompare = false;
                }
                if (!done)
                {
                    if (viaCompare && f218 <= f21C)
                    {
                        v = f220;
                        u = ca4(v);
                    }
                    state = u;
                }
            }
            else
            {
                if (b4 && (f170 != 3 || globalWord == 0))
                    state = 2;
                else
                {
                    int32_t u = 2;
                    if (f218 <= f21C)
                        u = ca4(f220);
                    state = u;
                }
            }
            const bool clear = g554 > 0 && hasRecord && (g554 == 1 || g554 == 2) && f170 == 3 && recordWord != 0;
            Game_StepSceneState_C07298(gptr<void>(self));
            GA2T_CHECK(static_cast<int32_t>(t34R32(self + 0x334)) == state);
            GA2T_CHECK(t34R32(self + 0x344) == (store344 ? obj : 0x5A5A5A5Au));
            GA2T_CHECK(t34R32(record + 0xAA4) == (clear ? 0u : static_cast<uint32_t>(recordWord)));
            if (clear) ++cleared;
            if (state >= 0 && state < 8) ++states[state];
        }
        GA2T_CHECK(cleared > 50);
        for (int s : {1, 2, 3, 4, 6, 7})
            GA2T_CHECK(states[s] > 20);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34StepSceneState);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW34StepSceneStateZ()
    {
        constexpr uint32_t self = 0x00810000u, game = 0x00840000u, obj = 0x00830000u, record = 0x00850000u;
        const int before = counters().failures;
        Rng rng(6889);
        auto pick = [&](std::initializer_list<int32_t> values) { return *(values.begin() + rng.below(static_cast<uint32_t>(values.size()))); };
        // Game_RangeBaseOfWord168: 0 -> 0, 1..5 -> 1, 10..49 -> 10, 50 -> 50, 51..56 -> 51, 60..69 -> 60, 70..79 -> 70, else -1
        auto rangeBase = [](int32_t w) {
            if (w == 0) return 0;
            if (w >= 1 && w <= 5) return 1;
            if (w >= 10 && w <= 49) return 10;
            if (w == 50) return 50;
            if (w >= 51 && w <= 56) return 51;
            if (w >= 60 && w <= 69) return 60;
            if (w >= 70 && w <= 79) return 70;
            return -1;
        };
        int cleared = 0, states[8] = {};
        for (int iter = 0; iter < 8000; ++iter)
        {
            installArena();
            installContext();
            const int32_t phase = pick({0, 1, 2, 2, 2, 3, 3, 3, 3, 4});
            const int32_t w168 = pick({0, 3, 3, 0x37, 0x37, 5, 0x32, 0x33, 60, 99, 1});
            const int32_t g544 = pick({0, 3, 0x37, 5, 0x32, 60, 99, 1, 2, 3});
            const int32_t g448 = pick({0, 1, 2, 3, 3, 7});
            const int32_t w338 = pick({0, 1}), w1E8 = pick({0, 1}), w1E4 = pick({0, 1}), w1EC = pick({0, 1}), w1DC = pick({0, 1}), w1D8 = pick({0, 1});
            const int32_t o168 = pick({0, 1, 0x32, 0x33, 5, 0x34, 10, 51, 99}), o1D0 = pick({0, 1}), o1CC = pick({0, 1});
            const int32_t globalWord = pick({0, 1, INT32_MIN});
            const int32_t recordWord = pick({0, 9});
            for (uint32_t off = 0; off < 0x400; off += 4)
                t34W32(self + off, 0x5A5A5A5Au);
            t34W32(self + 0x2F8, static_cast<uint32_t>(phase));
            t34W32(self + 0x168, static_cast<uint32_t>(w168));
            t34W32(self + 0x338, static_cast<uint32_t>(w338));
            t34W32(self + 0x1E8, static_cast<uint32_t>(w1E8));
            t34W32(self + 0x1E4, static_cast<uint32_t>(w1E4));
            t34W32(self + 0x1EC, static_cast<uint32_t>(w1EC));
            t34W32(self + 0x1DC, static_cast<uint32_t>(w1DC));
            t34W32(self + 0x1D8, static_cast<uint32_t>(w1D8));
            t34W32(self + 0x2FC, obj);
            t34W32(obj + 0x168, static_cast<uint32_t>(o168));
            t34W32(obj + 0x1D0, static_cast<uint32_t>(o1D0));
            t34W32(obj + 0x1CC, static_cast<uint32_t>(o1CC));
            t34W32(kData_GameObjPtr_2cca6c_t30, game);
            t34W32(game + 0x544, static_cast<uint32_t>(g544));
            t34W32(game + 0x448, static_cast<uint32_t>(g448));
            t34W32(kData_SceneSaveLoadGlobalWord_t30, static_cast<uint32_t>(globalWord));
            for (int32_t idx : {0, 1, 2, 3, 5, 0x32, 0x37, 60, 99})
                t34W32(game + 0x174 + 4u * static_cast<uint32_t>(idx), record);
            t34W32(record + 0x9B4, static_cast<uint32_t>(recordWord));

            // the model: the Ghidra output of the original, goto for goto
            const int32_t unset = static_cast<int32_t>(0x5A5A5A5Au);
            int32_t state = unset;
            bool store300 = false;
            int32_t iVar1, iVar3, uVar4;
            long lVar2;
            bool bVar5;
            auto c06846self = [&]() { return static_cast<long>(rangeBase(w168)); };
            auto c06846obj = [&]() { return static_cast<long>(rangeBase(o168)); };
            auto c06822 = [&]() { return static_cast<long>(g448); };
            auto c01970 = [&]() { return static_cast<long>(globalWord); };
            if (phase != 2)
            {
                if (phase != 3)
                {
                    if (phase != 1)
                    {
                        iVar1 = w168;
                        goto LAB_efe0;
                    }
                    state = 1;
                LAB_efdc:
                    iVar1 = w168;
                    goto LAB_efe0;
                }
                store300 = true;
                if (w168 == 3 || (bVar5 = false, w168 == 0x37))
                    bVar5 = true;
                if (bVar5)
                {
                    lVar2 = c06846obj();
                    if (lVar2 == 0)
                    {
                        iVar1 = w1DC;
                    LAB_ef78:
                        uVar4 = 6;
                        if (iVar1 == w1D8)
                            goto LAB_ef84;
                    }
                    else
                    {
                        lVar2 = c06846obj();
                        if (lVar2 == 0x32)
                        {
                            iVar1 = w1DC;
                            goto LAB_ef78;
                        }
                    LAB_ef84:
                        lVar2 = c06846obj();
                        if (lVar2 == 1)
                        {
                            iVar1 = 1;
                        }
                        else
                        {
                            lVar2 = c06846obj();
                            uVar4 = 4;
                            if (lVar2 != 0x33)
                                goto LAB_efc4;
                            iVar1 = 1;
                        }
                        uVar4 = 7;
                        if (o1D0 == o1CC)
                            goto LAB_efc0;
                    }
                LAB_efc4:
                    iVar1 = w168;
                }
                else
                {
                    bVar5 = false;
                    lVar2 = c06846self();
                    if (lVar2 != 0 && (lVar2 = c06846self(), lVar2 != 0x32))
                    {
                        lVar2 = c06846obj();
                        if (lVar2 == 0)
                        {
                            iVar1 = w1DC;
                        }
                        else
                        {
                            lVar2 = c06846obj();
                            if (lVar2 != 0x32)
                                goto LAB_ef40;
                            iVar1 = w1DC;
                        }
                        bVar5 = iVar1 != w1D8;
                    }
                LAB_ef40:
                    uVar4 = 6;
                    if (!bVar5)
                    {
                    LAB_efc0:
                        uVar4 = 4;
                        goto LAB_efc4;
                    }
                    iVar1 = w168;
                }
                state = uVar4;
                goto LAB_efe0;
            }
            iVar1 = w168;
            if (iVar1 == g544)
            {
                lVar2 = c06822();
                if (lVar2 == 0)
                {
                    iVar1 = w168;
                }
                else
                {
                    lVar2 = c06822();
                    if (lVar2 != 3)
                    {
                        lVar2 = c06822();
                        uVar4 = 2;
                        if (lVar2 == 1 && (uVar4 = 3, w338 == 0))
                            uVar4 = 2;
                        state = uVar4;
                        goto LAB_efdc;
                    }
                    iVar1 = w168;
                }
                if (iVar1 == 3)
                {
                    lVar2 = c01970();
                    if (lVar2 == 0)
                    {
                        state = 2;
                        goto LAB_efdc;
                    }
                    iVar1 = w168;
                    goto LAB_ee60;
                }
                iVar3 = w1E8;
            }
            else
            {
                if (iVar1 == 3 || (bVar5 = false, iVar1 == 0x37))
                    bVar5 = true;
                if (bVar5)
                {
                    if (iVar1 == 3)
                    {
                        lVar2 = c01970();
                        iVar1 = w168;
                        if (lVar2 != 0)
                            goto LAB_ee60;
                    }
                    state = 2;
                    goto LAB_efe0;
                }
            LAB_ee60:
                iVar3 = w1E8;
            }
            uVar4 = 2;
            if (iVar3 == w1E4 && (uVar4 = 3, w1EC == 0))
                uVar4 = 2;
            state = uVar4;
        LAB_efe0:
            const bool clear = iVar1 == 3 && recordWord != 0;
            Game_StepSceneState_C06889(gptr<void>(self));
            GA2T_CHECK(static_cast<int32_t>(t34R32(self + 0x2F4)) == state);
            GA2T_CHECK(t34R32(self + 0x300) == (store300 ? obj : 0x5A5A5A5Au));
            GA2T_CHECK(t34R32(record + 0x9B4) == (clear ? 0u : static_cast<uint32_t>(recordWord)));
            if (clear) ++cleared;
            if (state >= 0 && state < 8) ++states[state];
        }
        GA2T_CHECK(cleared > 50);
        for (int s : {1, 2, 3, 4, 6, 7})
            GA2T_CHECK(states[s] > 20);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34StepSceneStateZ);
#endif

#if GA2_DISC_IS(EIGOU_1)
    int runW34StepSceneStateE1()
    {
        constexpr uint32_t self = 0x00810000u, game = 0x00840000u, obj = 0x00830000u, record = 0x00850000u;
        const int before = counters().failures;
        Rng rng(2146);
        auto pick = [&](std::initializer_list<int32_t> values) { return *(values.begin() + rng.below(static_cast<uint32_t>(values.size()))); };
        int cleared = 0, states[8] = {};
        for (int iter = 0; iter < 8000; ++iter)
        {
            installArena();
            installContext();
            const int32_t phase = pick({0, 1, 2, 2, 2, 3, 3, 3, 3, 4});
            const int32_t w168 = pick({5, 6}), g5FC = pick({5, 6, 0, 1, 2, -3});
            const int32_t w170 = pick({0, 3, 3, 0xE, 0xE, 5}), w16C = pick({0, 1, 0x3C, 0x3D, 7});
            const int32_t g4F0 = pick({0, 1, 2, 3, 3, 9});
            const int32_t o170 = pick({0x3D, 0x3D, 0, 7}), objPresent = pick({1, 1, 1, 0}), gB85 = pick({4, 4, 0, 5});
            const int32_t w224 = pick({-1, 0, 1}), w228 = pick({-1, 0, 1}), w22C = pick({0, 5}), w398 = pick({0, 1});
            const int32_t w21C = pick({0, 1}), w218 = pick({0, 1}), o208 = pick({0, 1}), o200 = pick({0, 1}), o16C = pick({0, 1, 0x3C, 0x3D, 7});
            const int32_t globalWord = pick({0, 1, INT32_MIN});
            const int32_t recordWord = pick({0, 9});
            for (uint32_t off = 0; off < 0x400; off += 4)
                t34W32(self + off, 0x5A5A5A5Au);
            t34W32(self + 0x35C, static_cast<uint32_t>(phase));
            t34W32(self + 0x168, static_cast<uint32_t>(w168));
            t34W32(self + 0x16C, static_cast<uint32_t>(w16C));
            t34W32(self + 0x170, static_cast<uint32_t>(w170));
            t34W32(self + 0x224, static_cast<uint32_t>(w224));
            t34W32(self + 0x228, static_cast<uint32_t>(w228));
            t34W32(self + 0x22C, static_cast<uint32_t>(w22C));
            t34W32(self + 0x398, static_cast<uint32_t>(w398));
            t34W32(self + 0x21C, static_cast<uint32_t>(w21C));
            t34W32(self + 0x218, static_cast<uint32_t>(w218));
            t34W32(self + 0x360, objPresent ? obj : 0u);
            t34W32(obj + 0x170, static_cast<uint32_t>(o170));
            t34W32(obj + 0x208, static_cast<uint32_t>(o208));
            t34W32(obj + 0x200, static_cast<uint32_t>(o200));
            t34W32(obj + 0x16C, static_cast<uint32_t>(o16C));
            t34W32(kData_GameObjPtr_2cca6c_t30, game);
            t34W32(game + 0x5FC, static_cast<uint32_t>(g5FC));
            t34W32(game + 0x4F0, static_cast<uint32_t>(g4F0));
            mem(game + 0xB85)[0] = static_cast<uint8_t>(gB85);
            t34W32(kData_SceneSaveLoadGlobalWord_t30, static_cast<uint32_t>(globalWord));
            for (int32_t idx : {1, 2})
                t34W32(game + 0x178 + 4u * static_cast<uint32_t>(idx), record); // Game_GetTableWord174 reads +0x178 on Eigou-1
            t34W32(record + 0xBA4, static_cast<uint32_t>(recordWord));

            // the model: the Ghidra output of the original, goto for goto
            auto zeroOrLimit = [&](int32_t w) { return static_cast<long>((w == 0 || w == 0x3C) ? 1 : 0); };
            auto oneOrConst = [&](int32_t w) { return static_cast<long>((w == 1 || w == 0x3D) ? 1 : 0); };
            const int32_t unset = static_cast<int32_t>(0x5A5A5A5Au);
            int32_t state = unset;
            bool store364 = false;
            int32_t iVar1, uVar2 = 0;
            long lVar5;
            bool bVar4;
            auto c01970 = [&]() { return static_cast<long>(globalWord); };
            if (phase != 2)
            {
                if (phase != 3)
                {
                    if (phase == 1)
                        state = 1;
                    goto LAB_f11c;
                }
                store364 = true;
                if (w170 == 3 || (bVar4 = false, w170 == 0xE))
                    bVar4 = true;
                if (bVar4 && (w170 != 0xE || w16C == 0x3D))
                {
                    lVar5 = zeroOrLimit(objPresent ? o16C : 0);
                    if (lVar5 == 0 || (uVar2 = 6, w21C == w218))
                    {
                        lVar5 = oneOrConst(objPresent ? o16C : 0);
                        uVar2 = 4;
                        if (lVar5 != 0 && (uVar2 = 7, (objPresent ? o208 : 0) == (objPresent ? o200 : 0)))
                        {
                        LAB_f0fc:
                            uVar2 = 4;
                        }
                    }
                }
                else
                {
                    lVar5 = zeroOrLimit(w16C);
                    if (lVar5 == 0)
                    {
                        lVar5 = zeroOrLimit(objPresent ? o16C : 0);
                        uVar2 = 4;
                        if (lVar5 == 1 && (uVar2 = 6, w21C == w218))
                            goto LAB_f0fc;
                    }
                    else
                    {
                        uVar2 = 4;
                    }
                }
                state = uVar2;
                goto LAB_f11c;
            }
            if (w168 == g5FC)
            {
                iVar1 = g4F0;
                if (iVar1 == 0)
                {
                    iVar1 = objPresent ? obj : 0;
                LAB_efa0:
                    if (iVar1 == 0)
                    {
                        iVar1 = w170;
                    }
                    else if (o170 == 0x3D)
                    {
                        if (gB85 == 4)
                        {
                            state = 2;
                            goto LAB_f11c;
                        }
                        iVar1 = w170;
                    }
                    else
                    {
                        iVar1 = w170;
                    }
                    if (iVar1 == 3)
                    {
                        lVar5 = c01970();
                        if (lVar5 == 0)
                            goto LAB_eff0;
                        iVar1 = w228;
                    }
                    else
                    {
                        iVar1 = w228;
                    }
                    uVar2 = 2;
                    if (w224 <= iVar1)
                    {
                        iVar1 = w22C;
                        goto LAB_f01c;
                    }
                }
                else
                {
                    if (iVar1 == 3)
                    {
                        iVar1 = objPresent ? obj : 0;
                        goto LAB_efa0;
                    }
                    uVar2 = 2;
                    if (iVar1 == 1)
                    {
                        iVar1 = w398;
                        goto LAB_f01c;
                    }
                }
            }
            else
            {
                if (w170 == 3 || (bVar4 = false, w170 == 0xE))
                    bVar4 = true;
                if (bVar4)
                {
                    iVar1 = w170;
                    if (iVar1 != 3)
                    {
                    LAB_ef50:
                        if (iVar1 == 0xE && w16C != 0x3D)
                            goto LAB_ef68;
                    LAB_eff0:
                        state = 2;
                        goto LAB_f11c;
                    }
                    lVar5 = c01970();
                    if (lVar5 == 0)
                    {
                        iVar1 = w170;
                        goto LAB_ef50;
                    }
                    iVar1 = w228;
                }
                else
                {
                LAB_ef68:
                    iVar1 = w228;
                }
                uVar2 = 2;
                if (w224 <= iVar1)
                {
                    iVar1 = w22C;
                LAB_f01c:
                    uVar2 = 3;
                    if (iVar1 == 0)
                        uVar2 = 2;
                }
            }
            state = uVar2;
        LAB_f11c:
            const bool clear = (g5FC == 1 || g5FC == 2) && w170 == 3 && recordWord != 0;
            Game_StepSceneState_C02146(gptr<void>(self));
            GA2T_CHECK(static_cast<int32_t>(t34R32(self + 0x354)) == state);
            GA2T_CHECK(t34R32(self + 0x364) == (store364 ? (objPresent ? obj : 0u) : 0x5A5A5A5Au));
            GA2T_CHECK(t34R32(record + 0xBA4) == (clear ? 0u : static_cast<uint32_t>(recordWord)));
            if (clear) ++cleared;
            if (state >= 0 && state < 8) ++states[state];
        }
        GA2T_CHECK(cleared > 30);
        for (int s : {1, 2, 3, 4, 6, 7})
            GA2T_CHECK(states[s] > 20);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34StepSceneStateE1);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW34ResetIndexedGameState()
    {
        constexpr uint32_t self = 0x00810000u, inner = 0x00820000u, block = 0x00830000u, game = 0x00840000u, scaled = 0x00850000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t scaledOff = 0x5E0u, wordsOff = 0xDACu, flagBase = 0xE48u;
        constexpr uint32_t table = 0x310000u - 0xD1Cu;
#else
        constexpr uint32_t scaledOff = 0x540u, wordsOff = 0xBC0u, flagBase = 0xC5Cu;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t table = 0x300000u + 0xD44u;
#else
        constexpr uint32_t table = 0x300000u + 0x2174u;
#endif
#endif
#if GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_GameObjPtr_2cca6c_t30 == 0x2F0000u - 0x7044u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_GameObjPtr_2cca6c_t30 == 0x2F0000u + 0x7070u);
#else
        GA2T_CHECK(kData_GameObjPtr_2cca6c_t30 == 0x2F0000u - 0x5F94u);
#endif
        const int before = counters().failures;
        const int32_t values[] = {0, 1, 0x26, -1, -128, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x7F, 0x50};
        const uint32_t selectors[4] = {6, 7, 4, 5}; // the word table entries of 0x27 .. 0x2a
        for (int32_t value : values)
        {
            installArena();
            installContext();
            for (uint32_t off = 0; off < 0x1000; off += 4)
                t34W32(game + off, 0x5A5A5A5Au);
            for (uint32_t off = 0; off < 0x800; off += 4)
                t34W32(scaled + off, 0x5A5A5A5Au);
            t34W32(kData_GameObjPtr_2cca6c_t30, game);
            t34W32(game + scaledOff, scaled);
            t34W32(self, inner);
            t34W32(inner + 8, block);
            mem(block)[2] = static_cast<uint8_t>(value);
            for (uint32_t i = 0; i < 4; ++i)
                t34W32(table + 4 * (0x27 + i), selectors[i]);
            t34W32(kData_DeviceControllerFlagWords, 0xAAAAAAAAu);
            GA2T_CHECK(Game_ResetIndexedGameState_C02785(gptr<void>(self)) == 0u);
            GA2T_CHECK(t34R32(kData_DeviceControllerFlagWords) == 1u);
            auto gameWord = [&](uint32_t off) { return t34R32(game + off); };
            if (value < 0x27)
            {
                GA2T_CHECK(gameWord(wordsOff + static_cast<uint32_t>(value) * 4u) == 0u);
                GA2T_CHECK(t34R32(scaled + 0x3D0 + static_cast<uint32_t>(value) * 4u) == 0u);
            }
            for (uint32_t k = 0; k < 4; ++k)
            {
                // flagBase + 0/4/8/0xC: C01745 slots 6, 7, 4, 5; flagBase + 0x10/0x14/0x18/0x1C: C01749 selectors 6, 7, 4, 5
                const bool slot = value == 0x2B ? k < 2 : value == 0x2C ? (k == 2 || k == 3) : false;
                const bool attr = value >= 0x27 && value <= 0x2A && selectors[value - 0x27] == (k == 0 ? 6u : k == 1 ? 7u : k == 2 ? 4u : 5u);
                GA2T_CHECK(gameWord(flagBase + 4 * k) == (slot ? 0u : 0x5A5A5A5Au));
                GA2T_CHECK(gameWord(flagBase + 0x10 + 4 * k) == (attr ? 0u : 0x5A5A5A5Au));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34ResetIndexedGameState);
#endif

#if GA2_DISC_IS(EIGOU_1)
    int runW34PickPostEffect()
    {
        constexpr uint32_t self = 0x00810000u, base = 0x00830000u, out = 0x00840000u;
        const int before = counters().failures;
        Rng rng(34);
        const uint16_t weights[] = {0, 1, 50, 100, 300, 1000};
        int taken = 0, none = 0, forced = 0;
        for (int iter = 0; iter < 600; ++iter)
        {
            installArena();
            t34Sp(installContext());
            const uint32_t n = 1 + rng.below(4);
            t34W32(self, 0xCAFE0000u + iter);
            t34W32(self + 0xC, base);
            t34W32(self + 0x10, base + 0x24 * n);
            t34W32(kData_Thresholds_C01799 + 4, 4);
            t34W32(out, 0xDEADBEEF);
            uint32_t flags[4];
            uint32_t w[4];
            for (uint32_t i = 0; i < n; ++i)
            {
                flags[i] = rng.below(16);
                w[i] = weights[rng.below(6)];
                const uint32_t r = base + 0x24 * i;
                mem(r)[0x20] = static_cast<uint8_t>(flags[i]);
                mem(r)[0x1F] = 0; // score 0: the first record starts the range
                t34W16(r + 0x1C, static_cast<uint16_t>(w[i]));
                t34W32(r + 0x10, 7 + i);
            }
            const uint32_t r1 = (iter & 1) ? rng.below(2000) : rng.below(100);
            const uint32_t r2 = rng.next() & 0x7fffffffu;
            t34W32(kData_RngState_7fd890, 3);
            t34W32(kData_RngState_7fd890 + 4 * 5, r1 << 1);
            t34W32(kData_RngState_7fd890 + 4 * 6, r2 << 1);

            // model of the listing
            int64_t sumAll = 0, sumKept = 0;
            bool hasBit1 = false;
            for (uint32_t i = 0; i < n; ++i)
            {
                flags[i] &= 0xF7u; // Game_SelectPostEffectEntryRange_C01799 clears bit 3 of the range
                sumAll += w[i];
                if (!((flags[i] & 1u) && (flags[i] & 4u)))
                {
                    if (flags[i] & 2u) hasBit1 = true;
                    sumKept += w[i];
                }
            }
            const int64_t s0 = hasBit1 ? -1 : sumKept;
            uint32_t expectRecord = 0;
            uint32_t rngWord = 3;
            if (s0 != 0)
            {
                rngWord = 4;
                int32_t point = -1;
                if (s0 > 0 && static_cast<int32_t>(r1 % 1000) < sumAll)
                {
                    point = static_cast<int32_t>(r2 % static_cast<uint32_t>(s0));
                    rngWord = 5;
                }
                int32_t running = 0;
                for (uint32_t i = 0; i < n && !expectRecord; ++i)
                {
                    const uint32_t f = flags[i];
                    if ((f & 1u) && (f & 4u)) continue;
                    if (f & 2u) { expectRecord = base + 0x24 * i; break; }
                    if (point < running) { running += static_cast<int32_t>(w[i]); continue; }
                    if (point < running + static_cast<int32_t>(w[i])) { expectRecord = base + 0x24 * i; break; }
                    running += static_cast<int32_t>(w[i]);
                }
            }
            const gptr<void> got = Game_PickWeightedPostEffectEntry_C01800(gptr<void>(self), 1, gptr<uint32_t>(out), 0);
            GA2T_CHECK(got.addr == expectRecord);
            GA2T_CHECK(t34R32(kData_RngState_7fd890) == rngWord);
            if (expectRecord)
            {
                ++taken;
                GA2T_CHECK(t34R32(out) == 0xCAFE0000u + iter);
                for (uint32_t i = 0; i < n; ++i)
                    GA2T_CHECK(t34R32(base + 0x24 * i + 0x10) == 7 + i + (base + 0x24 * i == expectRecord ? 1u : 0u));
                if (hasBit1) ++forced;
            }
            else
            {
                ++none;
                GA2T_CHECK(t34R32(out) == 0xDEADBEEFu);
                for (uint32_t i = 0; i < n; ++i)
                    GA2T_CHECK(t34R32(base + 0x24 * i + 0x10) == 7 + i);
            }
        }
        GA2T_CHECK(taken > 50 && none > 50 && forced > 5);
        // selection >= 6: the callee returns 0 and no random number is drawn
        installArena();
        t34Sp(installContext());
        t34W32(kData_RngState_7fd890, 3);
        GA2T_CHECK(Game_PickWeightedPostEffectEntry_C01800(gptr<void>(self), 6, gptr<uint32_t>(out), 0).addr == 0u);
        GA2T_CHECK(t34R32(kData_RngState_7fd890) == 3u);
        GA2T_CHECK(Game_PickWeightedPostEffectEntry_C01800(gptr<void>(self), 0x100000001ull, gptr<uint32_t>(out), 0).addr == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW34PickPostEffect);
#endif
} // namespace tests
GA2_END_DISC_NS
