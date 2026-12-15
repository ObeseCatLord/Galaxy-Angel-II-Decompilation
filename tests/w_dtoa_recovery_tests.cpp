#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "ps2_runtime.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kInfinity = 0x004e55e0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kInfinity = 0x005031b0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kInfinity = 0x004e7280u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kInfinity = 0x00511a20u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kInfinity = 0x00504640u;
#endif
        constexpr uint32_t kNaN = kInfinity + 0x10u;
        constexpr uint32_t kZero = kInfinity + 0x18u;
        constexpr uint32_t kReent = 0x00900000u;
        constexpr uint32_t kStack = 0x001ff000u;
        constexpr uint32_t kReturn = 0x002b0000u;
        constexpr uint32_t kDecimal = 0x00904000u;
        constexpr uint32_t kSign = 0x00905000u;
        constexpr uint32_t kEnd = 0x00906000u;
        constexpr uint32_t kLength = 0x00907000u;

        struct Fixture
        {
            uint8_t *oldArena = ::ga2::g_arena;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *oldContext = ::ga2::g_env.ctx;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime runtime;
            R5900Context *ctx{};
            uint8_t *ram{};

            Fixture()
            {
                GA2T_CHECK(runtime.memory().initialize());
                ram = runtime.memory().getRDRAM();
                if (!ram)
                    return;
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.runtime = &runtime;
                R5900Context seed{};
                runtime.eeScheduler().reset(ram, seed);
                runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
                ctx = runtime.eeScheduler().currentContext();
                if (!ctx)
                    return;
                ::ga2::g_env.ctx = ctx;
                std::memcpy(ram + kInfinity, "Infinity", 9u);
                std::memcpy(ram + kNaN, "NaN", 4u);
                std::memcpy(ram + kZero, "0", 2u);
                ::ga2::store<uint32_t>(kReent + 0x40u, 0u);
                ::ga2::store<uint32_t>(kReent + 0x44u, 0u);
            }

            ~Fixture()
            {
                ::ga2::g_arena = oldArena;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.ctx = oldContext;
                ::ga2::g_env.runtime = oldRuntime;
            }

            void set(unsigned index, uint64_t value)
            {
                ::ga2::abi::setScalarReg(ctx->r[index], static_cast<int64_t>(value));
            }
            uint64_t get(unsigned index) const
            {
                return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[index]));
            }
            void enter(uint32_t entry)
            {
                *ctx = R5900Context{};
                for (unsigned r = 1u; r < 32u; ++r)
                    set(r, 0x1234000000000000ull + r);
                set(29u, kStack);
                set(31u, kReturn);
                ctx->pc = entry;
                ctx->branch_pc = 0x00dec0deu;
                ctx->in_delay_slot = true;
                ::ga2::store<uint32_t>(kDecimal, 0xccccccccu);
                ::ga2::store<uint32_t>(kSign, 0xccccccccu);
                ::ga2::store<uint32_t>(kEnd, 0xccccccccu);
                ::ga2::store<uint32_t>(kLength, 0xccccccccu);
            }
            void setDtoaArgs(uint64_t bits, int32_t mode, int32_t digits)
            {
                set(4u, kReent);
                set(5u, bits);
                set(6u, static_cast<uint32_t>(mode));
                set(7u, static_cast<uint32_t>(digits));
                set(8u, kDecimal);
                set(9u, kSign);
                set(10u, kEnd);
            }
            void checkReturn(uint32_t branch)
            {
                GA2T_CHECK(ctx->pc == kReturn);
                GA2T_CHECK(ctx->branch_pc == branch);
                GA2T_CHECK(!ctx->in_delay_slot);
                GA2T_CHECK(get(29u) == kStack && get(31u) == kReturn);
            }
        };

        void checkText(uint32_t address, const char *expected)
        {
            for (uint32_t i = 0u;; ++i)
            {
                const uint8_t got = ::ga2::load<uint8_t>(address + i);
                GA2T_CHECK(got == static_cast<uint8_t>(expected[i]));
                if (!expected[i])
                    return;
            }
        }
    }

    int runDtoaRecoverySpecials()
    {
        const int before = counters().failures;
        Fixture f;
        if (!f.ctx)
            return counters().failures - before;

        struct DtoaCase
        {
            uint64_t bits;
            uint32_t text;
            uint32_t end;
            int32_t decimal;
            uint32_t sign;
            uint64_t cycles;
        };
        constexpr DtoaCase cases[]{
            {0x7ff0000000000000ull, kInfinity, kInfinity + 8u, 9999, 0u, 0u},
            {0xfff8000000000100ull, kNaN, kNaN + 3u, 9999, 1u, 0u},
            // cmpdf2 dispatches two unpack calls and a comparison, four calls including cmpdf2.
            {0x0000000000000000ull, kZero, kZero + 1u, 1, 0u, 32u},
        };
        for (const DtoaCase &test : cases)
        {
            f.enter(kAddr_Libc_dtoa_r);
            f.setDtoaArgs(test.bits, 2, 6);
            const uint64_t cycles = f.runtime.eeScheduler().eeCycleCount();
            const gptr<char> result = Libc_dtoa_r(gptr<void>(kReent), test.bits, 2, 6,
                                                   gptr<int32_t>(kDecimal), gptr<int32_t>(kSign),
                                                   gptr<uint32_t>(kEnd));
            GA2T_CHECK(result.addr == test.text && f.get(2u) == test.text);
            GA2T_CHECK(::ga2::load<uint32_t>(kDecimal) == static_cast<uint32_t>(test.decimal));
            GA2T_CHECK(::ga2::load<uint32_t>(kSign) == test.sign);
            GA2T_CHECK(::ga2::load<uint32_t>(kEnd) == test.end);
            GA2T_CHECK(f.runtime.eeScheduler().eeCycleCount() - cycles == test.cycles);
            f.checkReturn(kAddr_Libc_dtoa_r + 0x125cu);
        }

        struct PrintfCase
        {
            uint64_t bits;
            uint32_t text;
            uint32_t sign;
            uint32_t decimal;
            uint32_t length;
        };
        constexpr PrintfCase printfCases[]{
            {0x7ff0000000000000ull, kInfinity, 0u, 9999u, 8u},
            {0xfff0000000000000ull, kInfinity, static_cast<uint32_t>('-'), 9999u, 8u},
            {0x0000000000000000ull, kZero, 0u, 1u, 1u},
        };
        for (const PrintfCase &test : printfCases)
        {
            f.enter(kAddr_Libc_PrintfConvertFloat_C05687);
            f.set(4u, kReent);
            f.set(5u, test.bits);
            f.set(6u, 6u);
            f.set(7u, 0u);
            f.set(8u, kSign);
            f.set(9u, kDecimal);
            f.set(10u, static_cast<uint64_t>('g'));
            f.set(11u, kLength);
            const gptr<char> result = Libc_PrintfConvertFloat_C05687(
                gptr<void>(kReent), test.bits, 6, 0u, gptr<char>(kSign),
                gptr<int32_t>(kDecimal), 'g', gptr<int32_t>(kLength));
            GA2T_CHECK(result.addr == test.text && f.get(2u) == test.text);
            GA2T_CHECK(::ga2::load<uint8_t>(kSign) == static_cast<uint8_t>(test.sign));
            GA2T_CHECK(::ga2::load<uint32_t>(kDecimal) == test.decimal);
            GA2T_CHECK(::ga2::load<uint32_t>(kLength) == test.length);
            f.checkReturn(kAddr_Libc_PrintfConvertFloat_C05687 + 0x1b8u);
        }
        checkText(kInfinity, "Infinity");
        checkText(kNaN, "NaN");
        checkText(kZero, "0");
        return counters().failures - before;
    }
    GA2T_REGISTER(runDtoaRecoverySpecials);
}
GA2_END_DISC_NS
