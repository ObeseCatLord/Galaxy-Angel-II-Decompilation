// t128: art-free tests of SetTimerHandler (C06019, src/sdk/w_t128_sce.cpp) and __eh_free (C05526, src/lib/w_t128_eh_free.cpp).
// SetTimerHandler is checked through iSetTimerHandler's observable results (error words, the record it fills) and the interrupt
// enable bit before and after. __eh_free runs on a context block served by a stub of __get_eh_context (the pointer variable of
// C05519 names it), as a guest entry through the call-in thunk and as a C++ call; the tail call of Libc_Free frees a real chunk (the
// fixture of tests/w_t99_free_tests.cpp).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_heap_lock.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t27.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        struct EnvGuard128
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            PS2Runtime *runtime = ::ga2::g_env.runtime;
            uint8_t *arena = ::ga2::g_arena;
            decltype(::ga2::abi::g_checkpointService) service = ::ga2::abi::g_checkpointService;
            ~EnvGuard128()
            {
                ::ga2::abi::g_checkpointService = service;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
                ::ga2::g_env.runtime = runtime;
                ::ga2::g_arena = arena;
            }
        };
        bool noCheckpoint128(PS2Runtime &, R5900Context *) { return true; }

        // A runtime with a scheduler context bound as the call being served (as the t113 tests).
        struct Scope128
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            bool ready = false;
            Scope128()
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
                ::ga2::abi::g_checkpointService = &noCheckpoint128;
            }
        };
        uint64_t reg128(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set128(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint32_t rd32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t rd64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void wr64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        constexpr uint32_t kTimer2Count = 0x10001000u, kTimer2Mode = 0x10001010u;
        constexpr uint32_t kCounter = kData_Data_D01288_t27;
        constexpr uint32_t kCur = kData_Word_2d358c_t106, kHead = kData_Word_2d3588_t106;
        constexpr uint32_t kRecord = 0x00c50000u, kTag = 0x15u;
        constexpr int64_t kId = static_cast<int64_t>(((kRecord >> 6) << 10) | kTag);
        constexpr uint32_t kGp = 0x00bb1230u;
    }

    int runW128SetTimerHandler()
    {
        EnvGuard128 guard;
        const int before = counters().failures;
        Scope128 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        R5900Context &ctx = *scope.ctx;
        constexpr uint64_t compare = 0x1122334455667788ull;
        constexpr uint32_t common = 0x12345678u;
        const auto fresh = [&](uint32_t mode, int32_t current, bool interrupts) {
            std::memset(::ga2::g_arena, 0, 0x2000000);
            wr32(kRecord + 8u, kTag);
            wr32(kRecord + 0xcu, mode);
            wr64(kRecord + 0x10u, 0x1000ull);
            wr64(kRecord + 0x18u, 0x10ull);
            wr64(kRecord + 0x20u, 0xaaaabbbbccccddddull);
            wr32(kRecord + 0x28u, 0x5a5a5a5au);
            wr32(kRecord + 0x2cu, 0x6b6b6b6bu);
            wr32(kRecord + 0x30u, 0x7c7c7c7cu);
            wr32(kCur, static_cast<uint32_t>(current));
            ctx.pc = 0x00100000u; // a C++ call
            set128(ctx, 28u, kGp);
            ctx.cop0_status = interrupts ? (ctx.cop0_status | 0x10000u) : (ctx.cop0_status & ~0x10000u);
        };
        for (const bool interrupts : {true, false})
        {
            // the id's tag differs (also with the sign bit): iSetTimerHandler's error 0x80008002; the record is untouched
            for (const int64_t id : {kId + 1, kId ^ 0x200, kId | (int64_t{1} << 63)})
            {
                fresh(0u, 5, interrupts);
                GA2T_CHECK(SetTimerHandler(id, compare, 0x2000u, common) == static_cast<int32_t>(0x80008002u));
                GA2T_CHECK(rd64(kRecord + 0x20u) == 0xaaaabbbbccccddddull && rd32(kRecord + 0x28u) == 0x5a5a5a5au && rd32(kRecord + 0xcu) == 0u);
                GA2T_CHECK(((ctx.cop0_status & 0x10000u) != 0u) == interrupts);
            }
            // the id equals the current id word: 0x80000010
            fresh(2u, static_cast<int32_t>(kId), interrupts);
            GA2T_CHECK(SetTimerHandler(kId, compare, 0x2000u, common) == static_cast<int32_t>(0x80000010u));
            GA2T_CHECK(((ctx.cop0_status & 0x10000u) != 0u) == interrupts);
            // a handler (also one whose low word is zero but whose whole register is not): the arguments reach the record in order
            for (const uint64_t handler : {0x2000ull, 0x0000000100000000ull, 0xfedcba9876543210ull})
                for (const uint32_t mode : {0u, 0x81u})
                {
                    fresh(mode, 5, interrupts);
                    GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Mode, 0xc00u));
                    GA2T_CHECK(scope.runtime.memory().writeIORegister(kTimer2Count, 0x4444u));
                    wr64(kCounter, 0x30ull);
                    GA2T_CHECK(SetTimerHandler(kId, compare, handler, common) == 0);
                    GA2T_CHECK(rd64(kRecord + 0x20u) == compare && rd32(kRecord + 0x28u) == static_cast<uint32_t>(handler));
                    GA2T_CHECK(rd32(kRecord + 0xcu) == (mode | 2u) && rd32(kRecord + 0x2cu) == kGp && rd32(kRecord + 0x30u) == common);
                    GA2T_CHECK(rd64(kRecord + 0x10u) == 0x1000ull && rd64(kRecord + 0x18u) == 0x10ull);
                    if ((mode & 1u) != 0u)
                        GA2T_CHECK(rd32(kHead) == kRecord);
                    else
                        GA2T_CHECK(rd32(kHead) == 0u);
                    GA2T_CHECK(((ctx.cop0_status & 0x10000u) != 0u) == interrupts); // EIntr only when DIntr found them enabled
                }
        }
        // the whole call as the call-in thunk serves it (a guest entry)
        fresh(0u, 5, true);
        set128(ctx, 4u, static_cast<uint64_t>(kId + 1));
        set128(ctx, 5u, compare);
        set128(ctx, 6u, 0x2000u);
        set128(ctx, 7u, common);
        set128(ctx, 29u, 0x00180000u);
        set128(ctx, 31u, 0x00123450u);
        ctx.pc = kAddr_SetTimerHandler;
        ::ga2::abi::callin<&SetTimerHandler, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
        GA2T_CHECK(ctx.pc == 0x00123450u && reg128(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0x80008002u))));
        GA2T_CHECK(reg128(ctx, 29u) == 0x00180000u && reg128(ctx, 31u) == 0x00123450u && (ctx.cop0_status & 0x10000u) != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128SetTimerHandler);

    namespace
    {
        constexpr uint32_t kStack = 0x01fe0000u;
        constexpr uint32_t kReturn = 0x00101000u;
        constexpr uint32_t kReent = 0x007a0000u;
        constexpr uint64_t kSeed = 0x4545000000000000ull;
        constexpr uint32_t kAllocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState = kAllocator[GA2_DISC];
        constexpr uint32_t kChunk = 0x006fff00u, kTop = 0x00700000u; // chunk (size 0x100) below the top chunk (size 0x1000)
        constexpr uint32_t kStub = 0x002bff00u, kContext = 0x00940000u;
        uint64_t g_contextResult = 0;

        void ehContextStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set128(*ctx, 2u, g_contextResult);
            ctx->pc = static_cast<uint32_t>(reg128(*ctx, 31u));
        }
        void seedCall(R5900Context &ctx, uint32_t pc, uint64_t payload)
        {
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kSeed + reg), reg);
            set128(ctx, 4u, payload);
            set128(ctx, 29u, kStack);
            set128(ctx, 31u, kReturn);
            ctx.pc = pc;
            ctx.branch_pc = 0x00100990u;
            ctx.in_delay_slot = false;
        }
        void seedHeapState(int semaId)
        {
            ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
            ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
            ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(semaId));
            wr32(kData_ReentVar, kReent);
            wr32(kChunk + 4u, 0x101u);
            wr32(kTop + 4u, 0x1001u);
            wr32(kState + 8u, kTop);
            wr32(kState + 0x408u, 0x00100000u);
            wr32(kState + 0x40cu, 0u);
        }
        void checkFreed(bool freed)
        {
            GA2T_CHECK(rd32(kState + 8u) == (freed ? kChunk : kTop));
            GA2T_CHECK(rd32(kChunk + 4u) == (freed ? 0x1101u : 0x101u));
        }
        // the bitmap word after toggling bit `bit` of `word` with the carry upward (bit by bit: a set bit above is cleared and the
        // carry goes on, the first clear one ends it)
        uint32_t toggled(uint32_t word, unsigned bit)
        {
            uint32_t v = word ^ (1u << bit);
            for (unsigned k = bit + 1u; k < 32u; ++k)
            {
                if (((v >> k) & 1u) == 0u)
                    break;
                v ^= 1u << k;
            }
            return v;
        }
    }

    int runW128EhFree()
    {
        EnvGuard128 guard;
        const int before = counters().failures;
        Scope128 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        R5900Context &active = *scope.ctx;
        auto &runtime = scope.runtime;
        const int semaId = runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
        GA2T_CHECK(semaId > 0);
        if (semaId <= 0)
            return counters().failures - before;
        struct StubScope
        {
            PS2Runtime &runtime;
            PS2Runtime::RecompiledFunction old;
            bool ok;
            explicit StubScope(PS2Runtime &r)
                : runtime(r), old(r.hasFunction(kStub) ? r.lookupFunction(kStub) : PS2Runtime::RecompiledFunction{}), ok(r.registerFunction(kStub, &ehContextStub))
            {
            }
            ~StubScope() { runtime.registerFunction(kStub, old); }
        } stub(runtime);
        GA2T_CHECK(stub.ok);
        constexpr uint32_t entry = kAddr___eh_free;
        const uint32_t words[] = {0u, 0xFFFFFFFFu, 0x0000000Eu, 0x000008F0u, 0x80000000u, 0x00000FFFu, 0xAAAAAAAAu, 0x7FFFFFFFu};
        const uint32_t distances[] = {0x10u, 0x1Fu, 0x20u, 0x7Au, 0xCFu, 0x15u, 0x40u, 0x90u};
        // a context pointer with garbage in the upper word (only the low word is a base), payloads with garbage as well
        for (const bool guest : {true, false})
            for (const uint32_t word : words)
                for (const uint32_t d : distances)
                {
                    for (const bool garbage : {false, true})
                    {
                        seedHeapState(semaId);
                        wr32(kData_Ptr_2d1cfc_t113, kStub);
                        g_contextResult = garbage ? (0xFFFF0000ull << 32 | kContext) : kContext;
                        wr32(kContext + 0xD0u, word);
                        const uint64_t payload = garbage ? (0x0000BEEF00000000ull | (kContext + d)) : static_cast<uint64_t>(kContext + d);
                        seedCall(active, guest ? entry : 0x00400100u, payload);
                        if (guest)
                            ::ga2::abi::callin<&__eh_free, 0u>(::ga2::g_arena, &active, &runtime);
                        else
                            __eh_free(payload);
                        const unsigned bit = ((d - 0x10u) >> 4) & 31u;
                        GA2T_CHECK(rd32(kContext + 0xD0u) == toggled(word, bit));
                        GA2T_CHECK(rd32(kContext + 0xD0u + 4u) == 0u && rd32(kContext + 0xCCu) == 0u);
                        checkFreed(false);
                        GA2T_CHECK(reg128(active, 29u) == kStack && reg128(active, 31u) == kReturn);
                        GA2T_CHECK(reg128(active, 16u) == 16u && reg128(active, 17u) == 17u);
                        if (guest)
                            GA2T_CHECK(active.pc == kReturn && active.branch_pc == entry + 0x78u && !active.in_delay_slot);
                        else
                            GA2T_CHECK(active.pc == 0x00400100u);
                        // the frame: s0 at +0, ra at +8 of the 0x10 byte frame below the entry sp
                        GA2T_CHECK(rd64(kStack - 0x10u) == 16u && rd64(kStack - 8u) == kReturn);
                    }
                }
        // outside the block: the distance minus 0x10 is not below 0xC0 as an unsigned word -> Libc_Free(payload) frees the chunk
        const uint32_t outside[] = {0xD0u, 0x0Fu, 0xFFFFFFF0u, 0x1000u, 0x80000000u, 0u};
        for (const bool guest : {true, false})
            for (const uint32_t d : outside)
            {
                seedHeapState(semaId);
                wr32(kData_Ptr_2d1cfc_t113, kStub);
                const uint32_t payloadLow = kChunk + 8u;
                const uint32_t context = payloadLow - d;
                g_contextResult = 0x1234ull << 32 | context;
                seedCall(active, guest ? entry : 0x00400100u, payloadLow);
                if (guest)
                    ::ga2::abi::callin<&__eh_free, 0u>(::ga2::g_arena, &active, &runtime);
                else
                    __eh_free(payloadLow);
                checkFreed(true);
                GA2T_CHECK(reg128(active, 29u) == kStack && reg128(active, 31u) == kReturn);
                GA2T_CHECK(reg128(active, 16u) == 16u && reg128(active, 17u) == 17u);
                if (guest)
                    GA2T_CHECK(active.pc == kReturn && !active.in_delay_slot);
                GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == 0u && ::ga2::load<uint32_t>(kData_HeapLockOwner) == 0xffffffffu);
                GA2T_CHECK(runtime.eeScheduler().semaphore(semaId)->count == 1);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128EhFree);
}
GA2_END_DISC_NS
