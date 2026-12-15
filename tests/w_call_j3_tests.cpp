#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t base = 0x00900000u;
        constexpr uint32_t aux = 0x00b00000u;
        constexpr uint32_t dst = 0x00c00000u;
        constexpr uint32_t stack = 0x01fe0000u;
        constexpr uint32_t ret = 0x00100300u;

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        uint32_t get32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        uint64_t sx(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }
        void set(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }
        uint64_t get(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        struct RuntimeScope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;
            RuntimeScope()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                auto *ram = runtime.memory().getRDRAM();
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                ctx = scheduler.currentContext();
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_arena = ram;
            }
            ~RuntimeScope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };


        void testC04972()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t globals = 0x002cf88cu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t globals = 0x002ebe8cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t globals = 0x002d138cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t globals = 0x002f9f8cu;
#else
            constexpr uint32_t globals = 0x002ecf4cu;
#endif
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            auto &ctx = *scope.ctx;
            put32(globals, 0x200u);
            put32(base + 0x100u, 0xdead0000u);
            put32(globals + 4u, 0x100u);
            put32(aux, 0u);
            put32(dst, 0x1212u);
            put32(dst + 4u, 0x456u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, aux - 0x100u);
            set(ctx, 6u, dst - 0x200u);
            set(ctx, 7u, dst + 4u - 0x200u);
            set(ctx, 31u, ret);
            ctx.pc = kAddr_C04972;
            ctx.branch_pc = 0x1abcdeu;
            uint64_t before = scope.runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(C04972(base, aux - 0x100u, dst - 0x200u, dst + 4u - 0x200u) == 1);
            GA2T_CHECK(ctx.branch_pc == kAddr_C04972 + 0x3cu && ctx.pc == ret && !ctx.in_delay_slot);
            GA2T_CHECK(get(ctx, 2u) == 1u && get(ctx, 3u) == sx(dst));
            GA2T_CHECK(get(ctx, 4u) == sx(base + 0x100u) && get(ctx, 5u) == 0u && get(ctx, 8u) == 0x200u);
            GA2T_CHECK(get32(base + 0x100u) == 0xdead0000u);
            // The continuation block's one dispatch charge is the spin(8) in
            // the implementation; serving a scheduler checkpoint must not add
            // a second virtual-pass charge.
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - before == 8u);

            const uint32_t value = 0x80001234u;
            const uint32_t correction = 0x7fffff00u;
            put32(aux, value);
            put32(dst, correction);
            put32(dst + 4u, 0x123u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, aux - 0x100u);
            set(ctx, 6u, dst - 0x200u);
            set(ctx, 7u, dst + 4u - 0x200u);
            set(ctx, 31u, ret);
            ctx.pc = kAddr_C04972;
            const uint32_t expected = value - 0x123u + correction;
            before = scope.runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(C04972(base, aux - 0x100u, dst - 0x200u, dst + 4u - 0x200u) == 1);
            GA2T_CHECK(get32(base + 0x100u) == expected);
            GA2T_CHECK(get(ctx, 2u) == 1u && get(ctx, 3u) == sx(expected));
            GA2T_CHECK(get(ctx, 4u) == sx(base + 0x100u) && get(ctx, 5u) == sx(value));
            GA2T_CHECK(ctx.branch_pc == kAddr_C04972 + 0x3cu && ctx.pc == ret);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - before == 8u);
        }

#if GA2_DISC_IS(EIGOU_1)
        void testC02522()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            auto &ctx = *scope.ctx;
            constexpr uint32_t globalObject = aux + 0x800u;
            put32(0x002f7070u, globalObject);
            put32(globalObject + 0x4f0u, 0xa0252200u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 31u, ret);
            ctx.r[8] = _mm_set_epi64x(0x12345678, 0xfeed0008);
            ctx.r[9] = _mm_set_epi64x(0x12345679, 0xfeed0009);
            put32(base + 0x64u, 0u);
            ctx.pc = kAddr_C02522;
            ctx.branch_pc = 0x123400u;
            const uint64_t beforeNull = scope.runtime.eeScheduler().eeCycleCount();
            C02522(::ga2::gptr<void>(base));
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_C02522 + 0x3cu && !ctx.in_delay_slot);
            GA2T_CHECK(get(ctx, 2u) == sx(0x002f0000u) && get(ctx, 3u) == sx(globalObject));
            GA2T_CHECK(get(ctx, 4u) == sx(0xa0252200u) && get(ctx, 5u) == sx(base + 0x60u));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[8]) == 0xfeed0008 && _mm_cvtsi128_si64(ctx.r[9]) == 0xfeed0009);
            GA2T_CHECK(get32(base + 0xb0u) == 0xa0252200u);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - beforeNull == 8u);

            put32(globalObject + 0x4f0u, 0xb0252200u);
            put32(base + 0x64u, aux + 4u); // LQ rounds the source down to its 16-byte boundary.
            for (unsigned q = 0; q < 16u; ++q)
                put32(aux + q * 4u, 0xc0252200u + q);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 31u, ret);
            ctx.pc = kAddr_C02522;
            const uint64_t beforeCopy = scope.runtime.eeScheduler().eeCycleCount();
            C02522(::ga2::gptr<void>(base));
            GA2T_CHECK(ctx.branch_pc == kAddr_C02522 + 0x3cu && ctx.pc == ret);
            GA2T_CHECK(get(ctx, 2u) == sx(0x002f0000u) && get(ctx, 3u) == sx(globalObject));
            GA2T_CHECK(get(ctx, 4u) == sx(0xb0252200u) && get(ctx, 5u) == sx(base + 0x60u));
            for (unsigned q = 0; q < 16u; ++q)
                GA2T_CHECK(get32(base + 0x70u + q * 4u) == 0xc0252200u + q);
            GA2T_CHECK(get32(base + 0xb0u) == 0xb0252200u);
            GA2T_CHECK(std::memcmp(&ctx.r[8], mem(aux), 16u) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[9], mem(aux + 0x10u), 16u) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[10], mem(aux + 0x20u), 16u) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[11], mem(aux + 0x30u), 16u) == 0);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - beforeCopy == 8u);
        }

        void testC03266()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            auto &ctx = *scope.ctx;
            constexpr uint32_t chars[] = {'0', '9', 'a', 'f', 'A', 'F', 'g', 'G'};
            constexpr uint32_t results[] = {0u, 9u, 10u, 15u, 10u, 15u, 0u, 0u};
            // One 8-cycle charge per crossed generated block; checkpoint
            // service from spin(8) is not a second dispatcher entry.
            constexpr uint64_t cycles[] = {16u, 16u, 32u, 32u, 40u, 40u, 40u, 40u};
            for (unsigned i = 0; i < 8u; ++i)
            {
                put32(aux, 0xdeadbeefu);
                ctx = R5900Context{};
                set(ctx, 4u, chars[i]);
                set(ctx, 5u, aux);
                set(ctx, 31u, ret);
                ctx.pc = kAddr_C03266;
                ctx.branch_pc = 0x123400u;
                const uint64_t before = scope.runtime.eeScheduler().eeCycleCount();
                GA2T_CHECK(C03266(chars[i], ::ga2::gptr<uint32_t>(aux)) == (i < 6u ? 1u : 0u));
                const uint32_t out = get32(aux);
                GA2T_CHECK(out == (i < 6u ? results[i] : 0xdeadbeefu));
                GA2T_CHECK(get(ctx, 2u) == (i < 6u ? 1u : 0u));
                GA2T_CHECK(get(ctx, 3u) == sx(i < 2u ? 1u : i < 4u ? results[i] : i < 6u ? results[i] : chars[i] - 0x37u));
                GA2T_CHECK(get(ctx, 6u) == sx(chars[i] - 0x30u));
                GA2T_CHECK(ctx.pc == ret && !ctx.in_delay_slot);
                GA2T_CHECK(ctx.branch_pc == kAddr_C03266 + (i < 2u ? 0x18u : i < 6u ? 0x40u : 0x48u));
                GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - before == cycles[i]);
            }
        }

#endif


        void testSemaphoreCaller(uint32_t entry, bool second)
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            auto &scheduler = scope.runtime.eeScheduler();
            const int sema = scheduler.createSemaphore(1, 1, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return;
            auto &ctx = *scope.ctx;
            constexpr uint32_t self = base;
            constexpr uint64_t upper = 0x1234567800000000ull;
            put32(self + 0x40u, static_cast<uint32_t>(sema));
            put32(self + 0x44u, 0x81234567u);
            put32(self + 0x10u, 0xfffffffdu);
            put32(self + 0x14u, 0x12345u);
            for (unsigned r = 1; r < 32u; ++r)
                ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(0x55550000u + r), static_cast<int64_t>(upper + r));
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ret);
            ctx.pc = entry;
            ctx.branch_pc = 0x123400u;
            const uint64_t cycles = scheduler.eeCycleCount();
            const int32_t result = second ? C05089(::ga2::gptr<void>(self)) : C05088(::ga2::gptr<void>(self));
            const uint32_t want = second ? (static_cast<uint32_t>(0xfffffffdu) << 10) + 0x12345u : 0x81234567u;
            GA2T_CHECK(static_cast<uint32_t>(result) == want && get(ctx, 2u) == sx(want));
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == entry + (second ? 0x44u : 0x38u) && !ctx.in_delay_slot);
            GA2T_CHECK(get(ctx, 16u) == upper + 16u && get(ctx, 17u) == upper + 17u);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[16], 8)) == 0x55550010ll);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[17], 8)) == 0x55550011ll);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == ret);
            GA2T_CHECK(get(ctx, 3u) == 0x42u && get(ctx, 4u) == sx(static_cast<uint32_t>(sema)));
            GA2T_CHECK(scheduler.eeCycleCount() - cycles == 16u && scheduler.semaphore(sema)->count == 1);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x20u) == upper + 16u);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x18u) == upper + 17u);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ret);
        }
    }

    int runCallJ3Tests()
    {
        installArena();
        const int before = counters().failures;
        testC04972();
#if GA2_DISC_IS(EIGOU_1)
        testC02522();
        testC03266();
#endif
        testSemaphoreCaller(kAddr_C05088, false);
        testSemaphoreCaller(kAddr_C05089, true);
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallJ3Tests);
}
GA2_END_DISC_NS
