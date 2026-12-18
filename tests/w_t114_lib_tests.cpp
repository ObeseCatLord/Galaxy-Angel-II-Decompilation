// t114: art-free tests of the lib natives C05511 (the static constructor runner: frame registration, a constructor table run
// backwards through ga2::call, then atexit as a tail jump) and C05656 (__sigtramp_r: the signal table and the handler call), in
// src/lib/w_t114_lib.cpp. The constructors and the handler are stubs registered in the test function table (tests/w_t80_table.cpp)
// at addresses with no function; the callee natives (Libgcc_RegisterFrameInfo, Libc_atexit, Libc_InitReentBuffer_C05653 and the
// allocator behind it) run for real on synthetic memory. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t114.h"
#include "runtime/ee_scheduler.h"
#include "w_d1_support.h"
#include "w_t114_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t114;

    namespace
    {
        constexpr uint32_t L114(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Table_2b6070_t114 == L114(0x2B, 0x6070) && kData_Data_2d6850_t114 == L114(0x2D, 0x6850) &&
                      kData_Data_82fb00_t114 == L114(0x83, -0x500));
        constexpr uint32_t kSema = 0x2d25fcu, kHead = 0x82fc98u, kExit = L114(0x26, -0x480);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Table_2b6070_t114 == L114(0x2D, 0x2530) && kData_Data_2d6850_t114 == L114(0x2F, 0x3068) &&
                      kData_Data_82fb00_t114 == L114(0x55, -0x29C0));
        constexpr uint32_t kSema = 0x2eebfcu, kHead = 0x54d7d8u, kExit = L114(0x28, -0x4918);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Table_2b6070_t114 == L114(0x2B, 0x7B80) && kData_Data_2d6850_t114 == L114(0x2E, -0x7C68) &&
                      kData_Data_82fb00_t114 == L114(0x83, 0x1780));
        constexpr uint32_t kSema = 0x2d40fcu, kHead = 0x831918u, kExit = L114(0x26, 0x1630);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Table_2b6070_t114 == L114(0x2E, 0x5A0) && kData_Data_2d6850_t114 == L114(0x30, 0x12A8) &&
                      kData_Data_82fb00_t114 == L114(0x56, -0x4140));
        constexpr uint32_t kSema = 0x2fccfcu, kHead = 0x55c058u, kExit = L114(0x29, -0x7B98);
#else
        static_assert(kData_Table_2b6070_t114 == L114(0x2D, 0x35B0) && kData_Data_2d6850_t114 == L114(0x2F, 0x4128) &&
                      kData_Data_82fb00_t114 == L114(0x55, -0x1540));
        constexpr uint32_t kSema = 0x2efcbcu, kHead = 0x54ec58u, kExit = L114(0x28, -0x38A8);
#endif
        constexpr uint32_t kStack = 0x01fc0000u, kReent = 0x00960000u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kSaved[2] = {0x1111000000000010ull, 0x2222000000000020ull};
        constexpr uint32_t kOldHead = 0xAAAA0000u;

        void seed(R5900Context &ctx)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kSaved[0]);
            set(ctx, 17u, kSaved[1]);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
        }

        // ------------------------------------------------------------------------------------------- C05511
        struct CtorCase
        {
            std::vector<uint32_t> table;   // the words from the table's word 0 (kData_Table_2b6070_t114)
            std::vector<unsigned> expect;  // the stubs that run, in order
            bool replaceNext = false;      // the first constructor overwrites the next table word to be used with stub 3
        };

        void ctorOnce(const CtorCase &c, bool guest)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            scope.runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
            StubScope stubs(scope.runtime);
            const int32_t sema = scope.runtime.eeScheduler().createSemaphore(1, 1, 0, 0);
            GA2T_CHECK(sema > 0);
            w32(kSema, static_cast<uint32_t>(sema));
            w32(kHead, kOldHead);
            w32(kData_ReentVar, kReent);
            w32(kReent + 0x148u, 0u);
            w32(kReent + 0x14cu + 4u, 0u); // the static atexit block holds no entry yet
            for (size_t i = 0; i < c.table.size(); ++i)
                w32(kData_Table_2b6070_t114 + static_cast<uint32_t>(i) * 4u, c.table[i]);
            log().frameBase = kStack - 0x20u;
            if (c.replaceNext)
                log().hook = [&](unsigned, unsigned index) {
                    if (index == 0)
                        w32(kData_Table_2b6070_t114 + 4u * (static_cast<uint32_t>(c.expect.size()) - 1u), stubAddress(3));
                };
            seed(ctx);
            int32_t result;
            if (guest)
            {
                ctx.pc = kAddr_Libc_RunStaticConstructors_C05511;
                ::ga2::abi::callin<&Libc_RunStaticConstructors_C05511, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = Libc_RunStaticConstructors_C05511();
            }
            GA2T_CHECK(result == 0);
            const auto &seen = log().calls;
            GA2T_CHECK(seen.size() == c.expect.size());
            for (size_t i = 0; i < seen.size() && i < c.expect.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == c.expect[i]);
                GA2T_CHECK(static_cast<uint32_t>(seen[i].sp) == kStack - 0x30u); // below the 0x20 byte frame and the call-out's 0x10
                GA2T_CHECK(seen[i].frame[0] == kSaved[0] && seen[i].frame[1] == kSaved[1] && seen[i].frame[2] == kReturn);
            }
            // Libgcc_RegisterFrameInfo(2d6850, 82fb00): the node (initialised, linked in front of the old head) and the semaphore given back
            const uint32_t node = kData_Data_82fb00_t114;
            GA2T_CHECK(r32(kHead) == node && r32(node + 8u) == kData_Data_2d6850_t114 && r32(node + 0x14u) == kOldHead);
            GA2T_CHECK(r32(node) == 0u && r32(node + 4u) == 0u && r32(node + 0xCu) == 0u && r32(node + 0x10u) == 0u);
            GA2T_CHECK(scope.runtime.eeScheduler().semaphore(sema)->count == 1);
            // Libc_atexit(the function C05510): the static block of the reentrancy structure takes it
            GA2T_CHECK(r32(kReent + 0x148u) == kReent + 0x14cu);
            GA2T_CHECK(r32(kReent + 0x14cu + 4u) == 1u && r32(kReent + 0x14cu + 8u) == kExit);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kSaved[0] && get(ctx, 17u) == kSaved[1]);
        }

        // ------------------------------------------------------------------------------------------- C05656
        constexpr uint32_t kTable2 = 0x00961000u;

        struct SigCase
        {
            uint64_t signal;
            uint32_t slot;       // the table word of that signal (when the signal is below 0x20)
            int32_t want;
            bool call;           // the handler runs (the slot value is the stub address)
            bool noTable = false; // the +0x1d4 word is 0: the buffer is allocated and cleared first
        };

        void sigOnce(const SigCase &c, bool guest)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            scope.runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
            StubScope stubs(scope.runtime);
            constexpr uint32_t kTop = 0x00a00400u;
            if (c.noTable)
            {
                d1::seedNewlibHeap(kTop, 0x4000u);
                w32(kData_ReentVar, d1::kReentRecord);
                w32(kReent + 0x1d4u, 0u);
            }
            else
            {
                w32(kReent + 0x1d4u, kTable2);
                for (unsigned i = 0; i < 0x20u; ++i)
                    w32(kTable2 + i * 4u, 0x3C3C0000u + i);
                if (c.signal < 0x20u)
                    w32(kTable2 + static_cast<uint32_t>(c.signal) * 4u, c.slot);
            }
            uint32_t slotAtCall = 0xDEADBEEFu;
            log().frameBase = kStack - 0x20u;
            if (c.call)
                log().hook = [&](unsigned, unsigned) { slotAtCall = r32(kTable2 + static_cast<uint32_t>(c.signal) * 4u); };
            seed(ctx);
            int32_t result;
            if (guest)
            {
                set(ctx, 4u, kReent);
                set(ctx, 5u, c.signal);
                ctx.pc = kAddr_Libc_SigtrampR;
                ::ga2::abi::callin<&Libc_SigtrampR, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(c.want)));
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = Libc_SigtrampR(gptr<void>(kReent), c.signal);
            }
            GA2T_CHECK(result == c.want);
            if (c.noTable)
            {
                // the allocator carved the 0x80 byte buffer from the top: reent +0x1d4 points at it, and it is cleared
                const uint32_t buffer = r32(kReent + 0x1d4u);
                GA2T_CHECK(buffer == kTop + 8u);
                for (uint32_t i = 0; i < 0x80u; i += 4u)
                    GA2T_CHECK(r32(buffer + i) == 0u);
            }
            if (c.call)
            {
                GA2T_CHECK(log().calls.size() == 1u);
                if (!log().calls.empty())
                {
                    const auto &seen = log().calls[0];
                    GA2T_CHECK(seen.stub == 0u && seen.a0 == c.signal);
                    GA2T_CHECK(static_cast<uint32_t>(seen.sp) == kStack - 0x30u);
                    GA2T_CHECK(seen.frame[0] == kSaved[0] && seen.frame[1] == kSaved[1] && seen.frame[2] == kReturn);
                }
                GA2T_CHECK(slotAtCall == 0u); // cleared before the call
            }
            else
                GA2T_CHECK(log().calls.empty());
            // the slot: cleared when the handler ran, else as it was
            if (!c.noTable && c.signal < 0x20u)
                GA2T_CHECK(r32(kTable2 + static_cast<uint32_t>(c.signal) * 4u) == (c.call ? 0u : c.slot));
            if (!c.noTable)
                for (unsigned i = 0; i < 0x20u; ++i)
                    if (i != c.signal)
                        GA2T_CHECK(r32(kTable2 + i * 4u) == 0x3C3C0000u + i);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kSaved[0] && get(ctx, 17u) == kSaved[1]);
        }
    }

    int runW114StaticConstructors()
    {
        const int before = counters().failures;
        const uint32_t s0 = stubAddress(0), s1 = stubAddress(1), s2 = stubAddress(2);
        std::vector<CtorCase> cases;
        // an explicit count: the entries are called from the last to the first
        cases.push_back({{3u, s0, s1, s2}, {2u, 1u, 0u}});
        cases.push_back({{1u, s1}, {1u}});
        cases.push_back({{0u, s1, s2}, {}});
        // -1: the entries are counted up to the first zero word (word 1 non-zero, the scan starts at word 2)
        cases.push_back({{0xFFFFFFFFu, s0, s1, s2, 0u}, {2u, 1u, 0u}});
        cases.push_back({{0xFFFFFFFFu, s2, 0u}, {2u}});
        cases.push_back({{0xFFFFFFFFu, 0u, s1, s2}, {}});     // word 1 zero: count 0 (the scan is not started)
        cases.push_back({{0xFFFFFFFFu, s1, s0, 0u, s2}, {0u, 1u}});
        // each pointer is read just before its call: the first constructor changes the next word
        {
            CtorCase c{{3u, s0, s1, s2}, {2u, 3u, 0u}};
            c.replaceNext = true;
            cases.push_back(c);
        }
        for (const CtorCase &c : cases)
        {
            ctorOnce(c, true);
            ctorOnce(c, false);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114StaticConstructors);

    int runW114Sigtramp()
    {
        const int before = counters().failures;
        const uint32_t handler = stubAddress(0);
        std::vector<SigCase> cases;
        // 32 and more (the whole register) give -1 and touch nothing
        for (const uint64_t signal : {0x20ull, 0x21ull, 0xFFull, 0x100000000ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFFFFFFFFFFull, 0x8000000000000005ull})
            cases.push_back({signal, 0u, -1, false});
        // the three special values, in the first and the last slot too
        for (const uint64_t signal : {0ull, 1ull, 17ull, 31ull})
        {
            cases.push_back({signal, 0u, 1, false});
            cases.push_back({signal, 0xFFFFFFFFu, 2, false});
            cases.push_back({signal, 1u, 3, false});
            cases.push_back({signal, handler, 0, true});
        }
        for (const SigCase &c : cases)
        {
            sigOnce(c, true);
            sigOnce(c, false);
        }
        // no table yet: Libc_InitReentBuffer_C05653 allocates and clears it; the new (zero) slot gives 1
        for (const uint64_t signal : {0ull, 7ull, 31ull})
        {
            SigCase c{signal, 0u, 1, false, true};
            sigOnce(c, true);
            sigOnce(c, false);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114Sigtramp);
}
GA2_END_DISC_NS
