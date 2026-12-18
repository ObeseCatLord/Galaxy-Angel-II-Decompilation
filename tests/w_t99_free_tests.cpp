// Art-free test of eh_context_free (C05518, wave t99): a whole-register zero argument returns at the listing's JR (v0 untouched), any
// other value is handed to Libc_Free (a real free of a chunk next to the top chunk behind the heap lock), entered as the call-in thunk
// does (ctx->pc at the entry, so the context is left as the J leaves it) and as a C++ call (no entry state). The newlib allocator
// state address is the free routine's listing number (C05639 / C05638 sources); the chunk layout is the one its listing reads (size word
// at +4 with bit 0 = previous chunk in use, the top pointer at state + 8, the trim threshold at state + 0x408).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_heap_lock.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack99 = 0x01fe0000u;
        constexpr uint32_t kReturn99 = 0x00101000u;
        constexpr uint32_t kReent99 = 0x007a0000u;
        constexpr uint64_t kSeed99 = 0x4545000000000000ull;
        constexpr uint32_t kAllocator99[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState99 = kAllocator99[GA2_DISC];
        // chunk C (size 0x100, previous chunk in use) directly below the top chunk T (size 0x1000)
        constexpr uint32_t kChunk99 = 0x006fff00u, kTop99 = 0x00700000u;

        uint64_t low99(const R5900Context &ctx, unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
        uint64_t high99(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }

        void seedCall(R5900Context &ctx, uint32_t pc, uint64_t payload)
        {
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kSeed99 + reg), reg);
            ::ga2::abi::setScalarReg(ctx.r[4], payload);
            ::ga2::abi::setScalarReg(ctx.r[29], kStack99);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn99);
            ctx.pc = pc;
            ctx.branch_pc = 0x00100990u;
            ctx.in_delay_slot = false;
        }
        void seedHeap99(int semaId)
        {
            ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
            ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
            ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(semaId));
            W32(kData_ReentVar, kReent99);
            W32(kChunk99 + 4u, 0x101u);          // size 0x100 | previous chunk in use
            W32(kTop99 + 4u, 0x1001u);           // the top chunk: size 0x1000
            W32(kState99 + 8u, kTop99);          // top pointer
            W32(kState99 + 0x408u, 0x00100000u); // trim threshold (u64 word, high half zero): far above the merged size
            W32(kState99 + 0x40cu, 0u);
        }
        // the effect of Libc_Free of the chunk's payload: the chunk becomes the top, size 0x100 + 0x1000 with bit 0 set
        void checkFreed(bool freed, uint32_t original)
        {
            GA2T_CHECK(R32(kState99 + 8u) == (freed ? kChunk99 : kTop99));
            GA2T_CHECK(R32(kChunk99 + 4u) == (freed ? 0x1101u : original));
        }
    } // namespace

    int runWT99EhContextFree()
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
        constexpr uint32_t entry = kAddr_Libc_eh_context_free_C05518;

        // guest entry, zero register: the JR at +0x1c with sp and ra restored; the registers (v0 included) are as the caller left them
        seedHeap99(semaId);
        seedCall(*active, entry, 0u);
        ::ga2::abi::callin<&Libc_eh_context_free_C05518, 0u>(ram, active, &runtime);
        GA2T_CHECK(active->pc == kReturn99 && active->branch_pc == entry + 0x1cu && !active->in_delay_slot);
        GA2T_CHECK(low99(*active, 29) == kStack99 && low99(*active, 31) == kReturn99 && low99(*active, 4) == 0u);
        GA2T_CHECK(low99(*active, 2) == 2u && low99(*active, 16) == 16u && low99(*active, 17) == 17u);
        for (unsigned reg = 1; reg < 32; ++reg)
            GA2T_CHECK(high99(*active, reg) == kSeed99 + reg);
        checkFreed(false, 0x101u);
        GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == 0u && scheduler.semaphore(semaId)->count == 1);

        // guest entry, a payload: Libc_Free frees the chunk (the payload is the chunk address + 8) and the return is the caller's
        seedHeap99(semaId);
        seedCall(*active, entry, kChunk99 + 8u);
        ::ga2::abi::callin<&Libc_eh_context_free_C05518, 0u>(ram, active, &runtime);
        GA2T_CHECK(active->pc == kReturn99 && !active->in_delay_slot);
        GA2T_CHECK(low99(*active, 29) == kStack99 && low99(*active, 31) == kReturn99);
        GA2T_CHECK(low99(*active, 16) == 16u && low99(*active, 17) == 17u);
        checkFreed(true, 0x101u);
        GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == 0u && ::ga2::load<uint32_t>(kData_HeapLockOwner) == 0xffffffffu);
        GA2T_CHECK(scheduler.semaphore(semaId)->count == 1); // taken by the lock, signalled by the unlock

        // C++ call, zero register: nothing happens at all
        seedHeap99(semaId);
        seedCall(*active, 0x00400100u, 0x5u);
        ::ga2::g_env.ctx = active;
        ::ga2::g_env.rdram = ram;
        ::ga2::g_env.runtime = &runtime;
        Libc_eh_context_free_C05518(0u);
        GA2T_CHECK(active->pc == 0x00400100u && low99(*active, 4) == 5u && low99(*active, 29) == kStack99);
        checkFreed(false, 0x101u);

        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99EhContextFree);
} // namespace tests
GA2_END_DISC_NS
