// t118 part E: C04406, the counted release-or-notify routine (src/lib/w_t118_free_hook.cpp). A zero hook word hands over to the
// real Libc_Free (set up as the C05518 test does: a chunk next to the top chunk behind the heap lock); a set hook is called through
// a stub registered in the test function table (tests/w_t115_support.h).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_heap_lock.h"
#include "ga2/data_addr_wave_t118.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack118 = 0x01fe0000u;
        constexpr uint32_t kReturn118 = 0x00101000u;
        constexpr uint32_t kReent118 = 0x007a0000u;
        constexpr uint64_t kSeed118 = 0x4545000000000000ull;
        constexpr uint32_t kAllocator118[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState118 = kAllocator118[GA2_DISC];
        constexpr uint32_t kChunk118 = 0x006fff00u, kTop118 = 0x00700000u;

        uint64_t low118(const R5900Context &ctx, unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
        uint64_t high118(const R5900Context &ctx, unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8))); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }

        void seedCall(R5900Context &ctx, uint32_t pc, uint64_t a0)
        {
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kSeed118 + reg), reg);
            ::ga2::abi::setScalarReg(ctx.r[4], a0);
            ::ga2::abi::setScalarReg(ctx.r[29], kStack118);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn118);
            ctx.pc = pc;
            ctx.branch_pc = 0x00100990u;
            ctx.in_delay_slot = false;
        }
        void seedHeap(int semaId)
        {
            ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
            ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
            ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(semaId));
            W32(kData_ReentVar, kReent118);
            W32(kChunk118 + 4u, 0x101u);
            W32(kTop118 + 4u, 0x1001u);
            W32(kState118 + 8u, kTop118);
            W32(kState118 + 0x408u, 0x00100000u);
            W32(kState118 + 0x40cu, 0u);
        }
        void checkFreed(bool freed)
        {
            GA2T_CHECK(R32(kState118 + 8u) == (freed ? kChunk118 : kTop118));
            GA2T_CHECK(R32(kChunk118 + 4u) == (freed ? 0x1101u : 0x101u));
        }
    } // namespace

    int runW118FreeOrCallHook()
    {
        const int before = counters().failures;
        struct EnvGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            PS2Runtime *runtime = ::ga2::g_env.runtime;
            uint8_t *arena = ::ga2::g_arena;
            ~EnvGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
                ::ga2::g_env.runtime = runtime;
                ::ga2::g_arena = arena;
            }
        } envGuard;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        uint8_t *const ram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        R5900Context initial{};
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        R5900Context *const active = scheduler.currentContext();
        GA2T_CHECK(active != nullptr);
        if (!active)
            return counters().failures - before;
        const int semaId = scheduler.createSemaphore(1, 1, 0u, 0u);
        GA2T_CHECK(semaId > 0);
        if (semaId <= 0)
            return counters().failures - before;
        ::ga2::g_arena = ram;
        constexpr uint32_t entry = kAddr_Libc_FreeOrCallHook_C04406;
        const auto bind = [&] {
            ::ga2::g_env.ctx = active;
            ::ga2::g_env.rdram = ram;
            ::ga2::g_env.runtime = &runtime;
        };

        // zero hook, guest entry, a payload: the counter drops, Libc_Free frees the chunk, the return is the caller's
        for (const uint32_t counter : {5u, 0u})
        {
            seedHeap(semaId);
            W32(kData_Word_2ce40c_t118, 0u);
            W32(kData_Word_2ce410_t118, counter);
            seedCall(*active, entry, kChunk118 + 8u);
            ::ga2::abi::callin<&Libc_FreeOrCallHook_C04406, 0u>(ram, active, &runtime);
            GA2T_CHECK(active->pc == kReturn118 && !active->in_delay_slot);
            GA2T_CHECK(low118(*active, 29) == kStack118 && low118(*active, 31) == kReturn118);
            GA2T_CHECK(low118(*active, 16) == 16u && low118(*active, 17) == 17u);
            GA2T_CHECK(R32(kData_Word_2ce410_t118) == counter - 1u);
            checkFreed(true);
            GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == 0u && ::ga2::load<uint32_t>(kData_HeapLockOwner) == 0xffffffffu);
            GA2T_CHECK(scheduler.semaphore(semaId)->count == 1);
        }

        // zero hook, C++ call: a0 is put in the context for Libc_Free
        seedHeap(semaId);
        W32(kData_Word_2ce40c_t118, 0u);
        W32(kData_Word_2ce410_t118, 9u);
        seedCall(*active, 0x00400100u, 0x5u);
        bind();
        (void)Libc_FreeOrCallHook_C04406(kChunk118 + 8u);
        GA2T_CHECK(R32(kData_Word_2ce410_t118) == 8u);
        checkFreed(true);

        // a set hook: jalr with a0 passed on whole, frame 0x10 with ra at +0, the callee's whole v0 returned
        for (bool guest : {true, false})
            for (const uint32_t counter : {5u, 0u})
            {
                t115test::stubs().reset();
                const auto old = runtime.hasFunction(t115test::stubAddress(0)) ? runtime.lookupFunction(t115test::stubAddress(0))
                                                                              : PS2Runtime::RecompiledFunction{};
                GA2T_CHECK(runtime.registerFunction(t115test::stubAddress(0), &t115test::stubHandler<0>));
                t115test::stubs().results[0] = {0x7766554433221100ull};
                seedHeap(semaId);
                W32(kData_Word_2ce40c_t118, t115test::stubAddress(0));
                W32(kData_Word_2ce410_t118, counter);
                constexpr uint64_t a0 = 0x1234567800000040ull;
                seedCall(*active, guest ? entry : 0x00400100u, a0);
                bind();
                uint64_t got;
                if (guest)
                {
                    ::ga2::abi::callin<&Libc_FreeOrCallHook_C04406, 0u>(ram, active, &runtime);
                    got = low118(*active, 2);
                    GA2T_CHECK(active->pc == kReturn118);
                }
                else
                    got = Libc_FreeOrCallHook_C04406(a0);
                GA2T_CHECK(got == 0x7766554433221100ull);
                const auto &seen = t115test::stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == a0);
                    GA2T_CHECK(seen[0].sp == kStack118 - 0x10u - t115test::kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == kReturn118);
                }
                GA2T_CHECK(R32(kData_Word_2ce410_t118) == counter - 1u);
                checkFreed(false);
                GA2T_CHECK(low118(*active, 29) == kStack118 && low118(*active, 31) == kReturn118);
                for (unsigned reg = 16; reg < 24; ++reg)
                    GA2T_CHECK(low118(*active, reg) == reg && high118(*active, reg) == kSeed118 + reg);
                runtime.registerFunction(t115test::stubAddress(0), old);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118FreeOrCallHook);
}
GA2_END_DISC_NS
