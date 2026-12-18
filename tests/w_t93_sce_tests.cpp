// Art-free tests of the SDK natives of wave t93 (compiled once per disc): sceCdPOffCallback C05202, Sce_mceIntrReadFixAlign_C05349 C05349,
// Sce_mceStorePwd_C05356 C05356 (the last two signal a real semaphore of a runtime scheduler, as tests/w_t88_sce_tests.cpp), and the bus clock
// conversions C06020 and C06022. Expected values are worked out from the instruction listings with models written in a different
// shape from the natives; the callees run for real. The per-disc addresses are the generated t93 header's (checked against every
// listing by tools/audit_fn.py and a scan of each listing's lui/addiu/ori/lw/sw operands).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t93.h"
#include "w_t93_literals.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kEie = 0x00010000u;

        // A runtime scheduler whose RDRAM is the arena: the semaphore natives reach it through the call environment.
        struct Scope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            Scope()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                uint8_t *ram = runtime.memory().getRDRAM();
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                ctx = scheduler.currentContext();
                if (!ctx)
                    return;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_arena = ram;
            }
            ~Scope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void patch(std::vector<uint8_t> &image, uint32_t base, uint32_t address, const void *bytes, uint32_t n)
        {
            std::memcpy(&image[address - base], bytes, n);
        }
    }

    // ------------------------------------------------------------------------------------------------ C05202
    int runW93CdPOffCallback()
    {
        const int before = counters().failures;
        const auto oldCtx = ::ga2::g_env.ctx;
        const auto oldRdram = ::ga2::g_env.rdram;
        constexpr uint32_t kSys = 0x00900000u, kUser = 0x00901000u, kGp = 0x007a1234u;
        struct Case
        {
            uint32_t flag, oldFunc, func, data;
        };
        const Case cases[] = {
            {0x00000000u, 0x00123450u, 0x00400100u, 0x00001111u}, {0x00000001u, 0u, 0x00400200u, 0u},
            {0x7FFFFFFFu, 0x80000000u, 0x80000004u, 0xFFFFFFFFu}, {0xFFFFFFFFu, 0x00123450u, 0x00400300u, 0x00002222u},
            {0x80000000u, 0xFFFFFFF0u, 0u, 0x12345678u},          {0x80000001u, 0u, 0x00400400u, 0x00003333u},
        };
        for (const bool interrupts : {true, false})
            for (const Case &c : cases)
            {
                installArena();
                R5900Context &cpu = installContext();
                cpu.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(kGp));
                cpu.cop0_status = interrupts ? (cpu.cop0_status | kEie) : (cpu.cop0_status & ~kEie);
                W32(kData_SifCmdTableSys_t81, kSys);
                W32(kData_SifCmdTableUser_t81, kUser);
                std::memset(mem(kSys - 0x100u), 0x5a, 0x400);
                std::memset(mem(kUser - 0x100u), 0x5a, 0x200);
                W32(kData_Word_2cfdc8_t93, c.flag);
                W32(kData_Word_2cfda4_t85, 0x13572468u);
                W32(kData_Word_825a48_t93, c.oldFunc);
                W32(kData_Word_825a4c_t93, 0xdeadbeefu);
                W32(kData_Word_825a50_t93, 0xcafef00du);
                auto sys = snap(kSys - 0x100u, 0x400);
                const auto user = snap(kUser - 0x100u, 0x200);
                const auto page = snap(0x00825a00u, 0x100);
                const int32_t got = sceCdPOffCallback(c.func, c.data);
                GA2T_CHECK(got == static_cast<int32_t>(c.oldFunc));
                GA2T_CHECK(R32(kData_Word_825a48_t93) == c.func);
                GA2T_CHECK(R32(kData_Word_825a4c_t93) == kGp);
                GA2T_CHECK(R32(kData_Word_825a50_t93) == c.data);
                if (static_cast<int32_t>(c.flag) < 0)
                {
                    // PowerOffCB ran: command 0x80000012 is entry 0x12 of the system table (handler, data 0, gp); words 2cfda4 = 0,
                    // 2cfdc8 = 1
                    const uint32_t entry = kSys + 0x12u * 12u;
                    const uint32_t words[3] = {kAddr_PowerOffCB - 0x58u, 0u, kGp};
                    patch(sys, kSys - 0x100u, entry, words, 12);
                    GA2T_CHECK(R32(kData_Word_2cfdc8_t93) == 1u);
                    GA2T_CHECK(R32(kData_Word_2cfda4_t85) == 0u);
                }
                else
                {
                    GA2T_CHECK(R32(kData_Word_2cfdc8_t93) == c.flag);
                    GA2T_CHECK(R32(kData_Word_2cfda4_t85) == 0x13572468u);
                }
                GA2T_CHECK(snap(kSys - 0x100u, 0x400) == sys);
                GA2T_CHECK(snap(kUser - 0x100u, 0x200) == user);
                (void)page;
                GA2T_CHECK(((cpu.cop0_status & kEie) != 0u) == interrupts);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93CdPOffCallback);

    // ------------------------------------------------------------------------------------------------ C05349
    int runW93MceIntrReadFixAlign()
    {
        const int before = counters().failures;
        Scope scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        constexpr uint32_t kBlock = 0x00900000u, kDest1 = 0x00910000u, kDest2 = 0x00911000u;
        struct Case
        {
            int32_t count1, count2;
            uint32_t dest1, dest2;
            bool uncachedArg;     // buf passed with bit 29 already set
            uint8_t firstByte;    // source byte 0 of area 1
        };
        const Case cases[] = {
            {3, 2, kDest1, kDest2, false, 9},           {0, 4, kDest1, kDest2, false, 9},         {5, 0, kDest1, kDest2, true, 9},
            {0, 0, kDest1, kDest2, false, 9},           {-1, 5, kDest1, kDest2, false, 9},        {6, -3, kDest1, kDest2, true, 9},
            {-2, -2, kDest1, kDest2, false, 9},         {1, 1, kDest1 + 1u, kDest2 + 3u, false, 9}, {0x40, 0x40, kDest1, kDest2, false, 9},
            {3, 4, kBlock, kDest2, false, 1},            // the first destination is the count word itself: the count is re-read per byte
            {4, 3, kDest1, kBlock + 4u, false, 9},       // the second destination is the second count
            {2, 5, kDest1, kBlock + 0x20u, false, 9},    // the second destination overlaps the block
        };
        for (const Case &c : cases)
        {
            const int sema = scheduler.createSemaphore(0, 4, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return counters().failures - before;
            std::memset(mem(kBlock), 0x77, 0x100);
            std::memset(mem(kDest1 - 0x20u), 0xC3, 0x100);
            std::memset(mem(kDest2 - 0x20u), 0xC3, 0x100);
            W32(kBlock, static_cast<uint32_t>(c.count1));
            W32(kBlock + 4u, static_cast<uint32_t>(c.count2));
            W32(kBlock + 8u, c.dest1);
            W32(kBlock + 12u, c.dest2);
            for (uint32_t i = 0; i < 0x40u; ++i)
            {
                *mem(kBlock + 0x10u + i) = static_cast<uint8_t>(0x10u + i);
                *mem(kBlock + 0x50u + i) = static_cast<uint8_t>(0xA0u + i);
            }
            *mem(kBlock + 0x10u) = c.firstByte;
            W32(kData_Word_2d1bd8_t93, static_cast<uint32_t>(sema));
            // the model: a flat copy of the guest memory, the two sections of the listing with every count read again after each byte
            auto model = snap(0, 0x01000000u);
            const auto rd32 = [&](uint32_t a) { uint32_t v; std::memcpy(&v, &model[a & 0xffffffu], 4); return v; };
            const auto section = [&](uint32_t countAt, uint32_t area, uint32_t destField) {
                const int32_t first = static_cast<int32_t>(rd32(countAt));
                if (first == 0)
                    return;
                uint32_t dest = rd32(destField);
                if (first < 0)
                    return;
                int32_t i = 0;
                do
                {
                    const uint8_t b = model[(area + static_cast<uint32_t>(i)) & 0xffffffu];
                    ++i;
                    model[dest & 0xffffffu] = b;
                    ++dest;
                } while (i < static_cast<int32_t>(rd32(countAt)));
            };
            section(kBlock, kBlock + 0x10u, kBlock + 8u);
            section(kBlock + 4u, kBlock + 0x50u, kBlock + 12u);
            const int32_t got = Sce_mceIntrReadFixAlign_C05349(c.uncachedArg ? (kBlock | 0x20000000u) : kBlock);
            GA2T_CHECK(scheduler.semaphore(sema) != nullptr);
            if (scheduler.semaphore(sema) == nullptr)
                return counters().failures - before;
            GA2T_CHECK(scheduler.semaphore(sema)->count == 1);
            GA2T_CHECK(got == sema);
            GA2T_CHECK(std::memcmp(mem(0x00800000u), &model[0x00800000u], 0x00200000u) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93MceIntrReadFixAlign);

    // ------------------------------------------------------------------------------------------------ C05356
    int runW93MceStorePwd()
    {
        const int before = counters().failures;
        Scope scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        constexpr uint32_t kDest = 0x00900000u;
        const uint64_t dests[] = {kDest, 0xAB00000000000000ull | kDest, 0u, kDest + 3u};
        for (const uint32_t length : {0u, 1u, 5u, 0x3feu, 0x3ffu, 0x400u, 0x401u, 0x500u})
            for (const uint64_t dest : dests)
            {
                const int sema = scheduler.createSemaphore(0, 4, 0u, 0u);
                GA2T_CHECK(sema > 0);
                if (sema <= 0)
                    return counters().failures - before;
                // the string lives in the cached buffer; the native reads it through the uncached mirror
                std::memset(mem(kData_Buf_827640_t93), 0x41, 0x600);
                for (uint32_t i = 0; i < length; ++i)
                    *mem(kData_Buf_827640_t93 + i) = static_cast<uint8_t>('a' + i % 26u);
                *mem(kData_Buf_827640_t93 + length) = 0;
                std::memset(mem(kDest - 0x10u), 0xC3, 0x600);
                W32(kData_Word_2d1bd8_t93, static_cast<uint32_t>(sema));
                const auto source = snap(kData_Buf_827640_t93, 0x600);
                auto expect = snap(kDest - 0x10u, 0x600);
                const uint32_t copied = length < 0x400u ? length : 0x3ffu;
                if (dest != 0u)
                {
                    const uint32_t at = static_cast<uint32_t>(dest) - (kDest - 0x10u);
                    for (uint32_t i = 0; i < copied; ++i)
                        expect[at + i] = static_cast<uint8_t>('a' + i % 26u);
                    expect[at + copied] = 0;
                }
                const int32_t got = Sce_mceStorePwd_C05356(dest);
                GA2T_CHECK(scheduler.semaphore(sema) != nullptr);
                if (scheduler.semaphore(sema) == nullptr)
                    return counters().failures - before;
                GA2T_CHECK(scheduler.semaphore(sema)->count == 1);
                GA2T_CHECK(got == sema);
                GA2T_CHECK(snap(kDest - 0x10u, 0x600) == expect);
                GA2T_CHECK(snap(kData_Buf_827640_t93, 0x600) == source);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93MceStorePwd);

    // ------------------------------------------------------------------------------------------------ C06020
    int runW93SplitBusClockTicks()
    {
        const int before = counters().failures;
        const auto oldCtx = ::ga2::g_env.ctx;
        const auto oldRdram = ::ga2::g_env.rdram;
        constexpr uint64_t kClock = 147456000u;
        constexpr uint32_t kSec = 0x00900000u, kUsec = 0x00900100u;
        const uint64_t tickValues[] = {0u, 1u, kClock - 1u, kClock, kClock + 1u, 3u * kClock + 12345u, 0x12345678ABCDull, 0xFFFFFFFFull,
                                       0x100000000ull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull,
                                       kClock << 32, (kClock << 32) + 5u, 0x1234567890ABCDEFull};
        struct Out
        {
            uint64_t sec, usec;
        };
        const Out outs[] = {{kSec, kUsec}, {0u, kUsec}, {kSec, 0u}, {0u, 0u}, {0xDEAD000000000000ull | kSec, 0xBEEF000000000000ull | kUsec},
                            {0x100000000ull, kUsec}};
        for (const uint64_t ticks : tickValues)
            for (const Out &o : outs)
            {
                installArena();
                installContext();
                std::memset(mem(kSec - 0x10u), 0x6B, 0x200);
                auto expect = snap(kSec - 0x10u, 0x200);
                // the model: one 128 bit reference for the quotient and the scaled remainder
                const uint64_t quotient = ticks / kClock;
                const uint32_t seconds = static_cast<uint32_t>(quotient);
                const uint64_t remainder = ticks - static_cast<uint64_t>(seconds) * kClock;
                const uint32_t micro = static_cast<uint32_t>((remainder * 1000000u) / kClock);
                if (o.sec != 0u)
                    std::memcpy(&expect[static_cast<uint32_t>(o.sec) - (kSec - 0x10u) < 0x200u ? static_cast<uint32_t>(o.sec) - (kSec - 0x10u) : 0u], &seconds, 4);
                if (o.usec != 0u)
                    std::memcpy(&expect[static_cast<uint32_t>(o.usec) - (kSec - 0x10u)], &micro, 4);
                const bool secInWindow = o.sec == 0u || static_cast<uint32_t>(o.sec) - (kSec - 0x10u) < 0x200u;
                if (!secInWindow)
                    continue; // (the 0x100000000 pointer is the address 0: outside the window; it is covered below)
                Sce_SplitBusClockTicks_C06020(ticks, o.sec, o.usec);
                GA2T_CHECK(snap(kSec - 0x10u, 0x200) == expect);
            }
        // a seconds pointer whose low word is 0 but whose register is not: the store goes to address 0
        installArena();
        installContext();
        std::memset(mem(0), 0x6B, 0x20);
        Sce_SplitBusClockTicks_C06020(5u * kClock + 7u, 0x100000000ull, 0u);
        uint32_t zeroWord;
        std::memcpy(&zeroWord, mem(0), 4);
        GA2T_CHECK(zeroWord == 5u);
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93SplitBusClockTicks);

    // ------------------------------------------------------------------------------------------------ C06022
    int runW93BusClockOverTicks()
    {
        const int before = counters().failures;
        const auto oldCtx = ::ga2::g_env.ctx;
        const auto oldRdram = ::ga2::g_env.rdram;
        installArena();
        installContext();
        const auto bits = [](float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; };
        const auto fromBits = [](uint32_t u) { float f; std::memcpy(&f, &u, 4); return f; };
        const float clock = fromBits(0x4D0CA000u);
        GA2T_CHECK(clock == 147456000.0f);
        // exactly representable counts: the host's conversion is the reference
        for (const uint64_t ticks : {1ull, 2ull, 3ull, 7ull, 1000ull, 147456000ull, 0xFFFFFFull, 0x1000000ull})
            GA2T_CHECK(bits(Sce_BusClockOverTicks_C06022(ticks)) == bits(clock / static_cast<float>(ticks)));
        // a zero count: DIV.S by zero gives the largest float of the quotient's sign
        GA2T_CHECK(bits(Sce_BusClockOverTicks_C06022(0u)) == 0x7F7FFFFFu);
        // large counts, with and without bit 63: the program's own conversion (Libgcc_floatdisf) as the reference
        for (const uint64_t ticks : {0x7FFFFFFFFFFFFFFFull, 0x123456789ABCDEFull, 0x100000001ull, 0x8000000000000000ull, 0x8000000000000001ull,
                                     0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFF00000000ull, 0xC000000000000003ull, 0x8000000000000000ull + 0x1234567ull})
        {
            float count;
            if (static_cast<int64_t>(ticks) < 0)
            {
                const float half = Libgcc_floatdisf((ticks & 1u) | (ticks >> 1));
                count = half + half;
            }
            else
                count = Libgcc_floatdisf(ticks);
            GA2T_CHECK(bits(Sce_BusClockOverTicks_C06022(ticks)) == bits(clock / count));
        }
        // the halved path doubles the converted half (a count of 2^63 is the float 2^63)
        GA2T_CHECK(bits(Sce_BusClockOverTicks_C06022(0x8000000000000000ull)) == bits(clock / 9223372036854775808.0f));
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93BusClockOverTicks);
}
GA2_END_DISC_NS
