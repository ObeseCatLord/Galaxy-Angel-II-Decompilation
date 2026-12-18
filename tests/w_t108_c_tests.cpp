// Art-free tests of the wave t108 natives (compiled once per disc), third group: the range gated word clear C06924 (zettai and mugen-2;
// src/game/w_t108_handles.cpp) and the tail forwarder C05099 (Game_C05083, every disc). C06924 runs the real Game_RangeBaseOfWord168 and
// Game_ClearWordArray_C02355 on a seeded range word; the expected words are written out from the listing. C05099 is compared with a
// direct call-in of Game_C05083 on an identical state (registers, memory, cycles, semaphore), because the listing is a pure tail jump.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW108ClearWordsIfRange10()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kSelf = 0x00800000u, kOut = 0x00810000u;
        const uint32_t words[] = {0u, 1u, 5u, 6u, 9u, 10u, 11u, 49u, 50u, 51u, 0xFFFFFFFFu, 0x8000000Au, 0x1000Au, 0x32u};
        const int64_t counts[] = {0, 1, 5, 17, -1, -5, INT64_MIN, static_cast<int64_t>(0xFFFFFFFF00000000ull), 0x100000003ll, 0x7FFFFFFF00000002ll};
        for (const uint32_t word : words)
            for (const int64_t count : counts)
            {
                env.reseed();
                for (uint32_t o = 0; o < 0x80; o += 4)
                {
                    uint32_t v = 0xA5A50000u + o;
                    std::memcpy(mem(kOut + o), &v, 4);
                }
                std::memcpy(mem(kSelf + 0x168), &word, 4);
                const auto selfBefore = std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x700);
                auto expected = std::vector<uint8_t>(mem(kOut), mem(kOut) + 0x80);
                const bool range10 = word - 0xAu < 0x28u; // C06846 gives 10 for the words 10 .. 49
                if (range10 && count > 0)
                    for (uint32_t i = 0; i < static_cast<uint32_t>(count) && i < 0x20u; ++i)
                        std::memset(expected.data() + 4u * i, 0, 4);
                Game_ClearWordsIfRange10_C06924(gptr<void>(kSelf), gptr<void>(kOut), count);
                GA2T_CHECK(std::vector<uint8_t>(mem(kOut), mem(kOut) + 0x80) == expected);
                GA2T_CHECK(std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x700) == selfBefore);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108ClearWordsIfRange10);
#endif

    namespace
    {
        struct ForwardScope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;
            ForwardScope()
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
            ~ForwardScope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        struct Outcome
        {
            uint64_t regs[32][2];
            uint32_t pc = 0, branchPc = 0;
            bool inDelay = false;
            uint32_t count = 0;
            uint64_t total = 0;
            uint64_t cycles = 0;
            int semaphoreCount = 0;
            uint64_t frame[4] = {};
        };

        // The state of the m3 test of C05083, with both call-in routes: wrapper (pc at the wrapper's entry) or direct
        Outcome run(bool wrapper, uint64_t amount, uint32_t initialCount, uint64_t initialTotal)
        {
            constexpr uint32_t base = 0x00900000u, stack = 0x01ff0000u;
            Outcome out{};
            ForwardScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return out;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;
            const int sema = scope.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return out;
            const uint32_t semaWord = static_cast<uint32_t>(sema);
            std::memcpy(mem(base + 0x40u), &semaWord, 4);
            std::memcpy(mem(base + 0x14u), &initialCount, 4);
            std::memcpy(mem(base + 0x48u), &initialTotal, 8);
            ctx = R5900Context{};
            ::ga2::abi::setScalarReg(ctx.r[4], base);
            ::ga2::abi::setScalarReg(ctx.r[5], amount);
            ::ga2::abi::setScalarReg(ctx.r[16], 0xaaaabbbbccccddddull);
            ::ga2::abi::setScalarReg(ctx.r[17], 0x1111222233334444ull);
            ::ga2::abi::setScalarReg(ctx.r[29], stack);
            ::ga2::abi::setScalarReg(ctx.r[31], 0xabcdef0000100400ull);
            ctx.branch_pc = 0x123400u;
            const uint64_t before = scope.runtime.eeScheduler().eeCycleCount();
            if (wrapper)
            {
                ctx.pc = kAddr_Game_C05083Forward_C05099;
                ::ga2::abi::callin<&Game_C05083Forward_C05099, 0u>(ram, &ctx, &scope.runtime);
            }
            else
            {
                ctx.pc = kAddr_Game_C05083;
                ::ga2::abi::callin<&Game_C05083, 0u>(ram, &ctx, &scope.runtime);
            }
            for (unsigned r = 0; r < 32; ++r)
            {
                out.regs[r][0] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
                out.regs[r][1] = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[r], ctx.r[r])));
            }
            out.pc = ctx.pc;
            out.branchPc = ctx.branch_pc;
            out.inDelay = ctx.in_delay_slot;
            std::memcpy(&out.count, mem(base + 0x14u), 4);
            std::memcpy(&out.total, mem(base + 0x48u), 8);
            out.cycles = scope.runtime.eeScheduler().eeCycleCount() - before;
            out.semaphoreCount = scope.runtime.eeScheduler().semaphore(sema)->count;
            for (unsigned i = 0; i < 4; ++i)
                std::memcpy(&out.frame[i], mem(stack - 0x20u + 8u * i), 8);
            return out;
        }
    } // namespace

    int runW108C05083Forward()
    {
        const int before = counters().failures;
        struct Case { uint64_t amount; uint32_t count; uint64_t total; };
        const Case cases[] = {{0x0000000200000005ull, 0xfffffffdu, 0x12345678fffffffeull}, {0ull, 0u, 0ull}, {1ull, 0xffffffffu, 0xffffffffffffffffull},
                              {0xffffffff00000000ull, 7u, 0x7fffffffffffffffull}};
        for (const Case &c : cases)
        {
            const Outcome direct = run(false, c.amount, c.count, c.total);
            const Outcome viaWrapper = run(true, c.amount, c.count, c.total);
            GA2T_CHECK(std::memcmp(direct.regs, viaWrapper.regs, sizeof(direct.regs)) == 0);
            GA2T_CHECK(direct.pc == viaWrapper.pc && direct.branchPc == viaWrapper.branchPc && direct.inDelay == viaWrapper.inDelay);
            GA2T_CHECK(direct.count == viaWrapper.count && direct.total == viaWrapper.total);
            GA2T_CHECK(direct.cycles == viaWrapper.cycles && direct.semaphoreCount == viaWrapper.semaphoreCount);
            GA2T_CHECK(std::memcmp(direct.frame, viaWrapper.frame, sizeof(direct.frame)) == 0);
            // the effect itself (the listing of C05083): the 32 bit count and the 64 bit total grow by the amount
            GA2T_CHECK(viaWrapper.count == c.count + static_cast<uint32_t>(c.amount) && viaWrapper.total == c.total + c.amount);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108C05083Forward);
} // namespace tests
GA2_END_DISC_NS
