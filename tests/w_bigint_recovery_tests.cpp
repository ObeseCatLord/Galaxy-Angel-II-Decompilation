#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "ps2_runtime.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kStack = 0x001ff000u;
        constexpr uint32_t kReturn = 0x002b0000u;
        constexpr uint32_t kReent = 0x00900000u;
        constexpr uint32_t kBins = 0x00901000u;
        constexpr uint32_t kNode = 0x00902000u;
        constexpr uint32_t kNext = 0x00903000u;
        constexpr uint32_t kNumerator = 0x00904000u;
        constexpr uint32_t kDivisor = 0x00905000u;
        constexpr uint32_t kText = 0x00906000u;
        constexpr uint32_t kEnd = 0x00907000u;

        struct Fixture
        {
            R5900Context *oldContext = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            uint8_t *oldArena = ::ga2::g_arena;
            PS2Runtime runtime;
            R5900Context *ctx{};
            uint64_t seeded[32]{};

            Fixture()
            {
                installArena();
                ctx = &installContext();
                runtime.eeScheduler().reset(::ga2::g_arena, *ctx);
                runtime.eeScheduler().bindMainContextForSyscall(*ctx, ::ga2::g_arena);
                ::ga2::g_env.runtime = &runtime;
                for (unsigned i = 1; i < 32; ++i)
                {
                    seeded[i] = 0x1234000000000000ull + i;
                    ctx->r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull + i),
                                               static_cast<int64_t>(seeded[i]));
                }
                for (unsigned i = 0; i < 32; ++i)
                    ctx->f[i] = static_cast<float>(i) + 0.25f;
                ctx->hi = 0x1122334455667788ull;
                ctx->lo = 0x8877665544332211ull;
                ctx->fcr31 = 0x00800003u;
                set(29u, kStack);
                set(31u, kReturn);
                ctx->branch_pc = 0x00dec0deu;
                ctx->in_delay_slot = true;
            }

            ~Fixture()
            {
                ::ga2::g_env.ctx = oldContext;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_arena = oldArena;
            }

            void set(unsigned reg, uint64_t value)
            {
                seeded[reg] = value;
                ::ga2::abi::setScalarReg(ctx->r[reg], value);
            }
            uint64_t reg(unsigned reg) const
            {
                return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
            }
            uint64_t upper(unsigned reg) const
            {
                return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx->r[reg], 8)));
            }
            uint32_t read32(uint32_t address) const
            {
                uint32_t value{};
                std::memcpy(&value, mem(address), sizeof(value));
                return value;
            }
            void write32(uint32_t address, uint32_t value)
            {
                std::memcpy(mem(address), &value, sizeof(value));
            }
            uint64_t cycles() const { return runtime.eeScheduler().eeCycleCount(); }
            void enter(uint32_t pc)
            {
                ctx->pc = pc;
                ctx->branch_pc = 0x00dec0deu;
                ctx->in_delay_slot = true;
                set(29u, kStack);
                set(31u, kReturn);
            }
            void checkReturn(uint32_t branch, uint64_t cycleCount, uint64_t expectedCharge = 0u)
            {
                GA2T_CHECK(ctx->pc == kReturn);
                GA2T_CHECK(ctx->branch_pc == branch);
                GA2T_CHECK(!ctx->in_delay_slot);
                GA2T_CHECK(reg(29u) == kStack);
                GA2T_CHECK(reg(31u) == kReturn);
                GA2T_CHECK(cycles() - cycleCount == expectedCharge);
                GA2T_CHECK(ctx->fcr31 == 0x00800003u);
            }
            void seedBigint(uint32_t address, uint32_t length, uint32_t capacity)
            {
                write32(address + 4u, 3u);
                write32(address + 8u, capacity);
                write32(address + 0xcu, 0xccccccccu);
                write32(address + 0x10u, length);
                write32(address + 0x14u, 0xaaaaaaaa);
                write32(address + 0x18u, 0xbbbbbbbb);
            }
        };

        void checkCalleeSaved(Fixture &f, unsigned first, unsigned last)
        {
            for (unsigned r = first; r <= last; ++r)
            {
                GA2T_CHECK(f.upper(r) == 0xabc0000000000000ull + r);
                GA2T_CHECK(f.reg(r) == f.seeded[r]);
            }
        }

        int runBallocFreelist()
        {
            Fixture f;
            f.enter(kAddr_Libc_Balloc_C05707);
            constexpr int32_t sizeClass = 3;
            f.write32(kReent + 0x4cu, kBins);
            f.write32(kBins + static_cast<uint32_t>(sizeClass) * 4u, kNode);
            f.write32(kNode, kNext);
            f.write32(kNode + 4u, 0x11223344u);
            f.write32(kNode + 8u, 0x55667788u);
            f.write32(kNode + 0xcu, 0x12345678u);
            f.write32(kNode + 0x10u, 0x87654321u);
            f.write32(kNode + 0x14u, 0xdeadbeefu);
            f.set(4u, kReent);
            f.set(5u, static_cast<uint64_t>(sizeClass));
            f.set(16u, 0x16161616u);
            f.set(17u, 0x17171717u);
            const uint64_t cycleCount = f.cycles();

            const auto result = Libc_Balloc_C05707(gptr<void>(kReent), sizeClass);
            GA2T_CHECK(result.addr == kNode);
            GA2T_CHECK(f.reg(2u) == kNode);
            GA2T_CHECK(f.read32(kBins + static_cast<uint32_t>(sizeClass) * 4u) == kNext);
            GA2T_CHECK(f.read32(kNode + 0xcu) == 0u && f.read32(kNode + 0x10u) == 0u);
            GA2T_CHECK(f.read32(kNode + 4u) == 0x11223344u);
            GA2T_CHECK(f.read32(kNode + 8u) == 0x55667788u);
            GA2T_CHECK(f.read32(kNode + 0x14u) == 0xdeadbeefu);
            f.checkReturn(kAddr_Libc_Balloc_C05707 + 0x9cu, cycleCount);
            checkCalleeSaved(f, 16u, 17u);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            return 0;
        }
        GA2T_REGISTER(runBallocFreelist);

        int runI2bFreelist()
        {
            Fixture f;
            f.enter(kAddr_Libc_I2b_C05714);
            f.write32(kReent + 0x4cu, kBins);
            f.write32(kBins + 4u, kNode);
            f.write32(kNode, kNext);
            f.write32(kNode + 4u, 0x22222222u);
            f.write32(kNode + 8u, 0x33333333u);
            f.write32(kNode + 0xcu, 0x44444444u);
            f.write32(kNode + 0x10u, 0x55555555u);
            f.write32(kNode + 0x14u, 0x66666666u);
            f.set(4u, kReent);
            f.set(5u, static_cast<uint64_t>(static_cast<int64_t>(-17)));
            f.set(16u, 0x16161616u);
            const uint64_t cycleCount = f.cycles();

            const auto result = Libc_I2b_C05714(gptr<void>(kReent), -17);
            GA2T_CHECK(result.addr == kNode && f.reg(2u) == kNode);
            GA2T_CHECK(f.read32(kBins + 4u) == kNext);
            GA2T_CHECK(f.read32(kNode + 0xcu) == 0u);
            GA2T_CHECK(f.read32(kNode + 0x10u) == 1u);
            GA2T_CHECK(f.read32(kNode + 0x14u) == 0xffffffefu);
            f.checkReturn(kAddr_Libc_I2b_C05714 + 0x30u, cycleCount, 8u); // one JAL dispatch to native Balloc
            checkCalleeSaved(f, 16u, 16u);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            return 0;
        }
        GA2T_REGISTER(runI2bFreelist);

        int runMultaddSingleLimb()
        {
            Fixture f;
            f.enter(kAddr_Libc_Multadd_C05709);
            f.seedBigint(kNode, 1u, 2u);
            f.write32(kNode + 0x14u, 7u);
            f.set(4u, kReent);
            f.set(5u, kNode);
            f.set(6u, 3u);
            f.set(7u, 2u);
            for (unsigned r = 16u; r <= 20u; ++r)
                f.set(r, 0xface000000000000ull + r);
            const uint64_t cycleCount = f.cycles();

            const auto result = Libc_Multadd_C05709(gptr<void>(kReent), gptr<void>(kNode), 3, 2);
            GA2T_CHECK(result.addr == kNode && f.reg(2u) == kNode);
            GA2T_CHECK(f.read32(kNode + 0x10u) == 1u);
            GA2T_CHECK(f.read32(kNode + 0x14u) == 23u); // 7*3 + carry 2, no growth
            GA2T_CHECK(f.read32(kNode + 0x18u) == 0xbbbbbbbbu);
            f.checkReturn(kAddr_Libc_Multadd_C05709 + 0x100u, cycleCount);
            checkCalleeSaved(f, 16u, 20u);
            GA2T_CHECK(f.reg(4u) == 23u && f.reg(5u) == 0u && f.reg(6u) == 0u);
            GA2T_CHECK(f.reg(7u) == kNode + 0x18u);
            GA2T_CHECK(f.reg(8u) == 3u && f.reg(9u) == 1u);
            GA2T_CHECK(f.ctx->hi == 0u && f.ctx->lo == 0u);
            return 0;
        }
        GA2T_REGISTER(runMultaddSingleLimb);

        int runPow5ZeroExponent()
        {
            Fixture f;
            f.enter(kAddr_Libc_BigintPow5Mult_C05716);
            f.seedBigint(kNode, 2u, 4u);
            f.write32(kReent + 0x48u, 0x98765432u);
            f.set(4u, kReent);
            f.set(5u, kNode);
            f.set(6u, 0u);
            for (unsigned offset = 0u; offset < 0x1cu; offset += 4u)
                if (offset != 0x10u && offset != 0x14u && offset != 0x18u)
                    f.write32(kNode + offset, 0x6a000000u + offset);
            const uint64_t cycleCount = f.cycles();

            const auto result = Libc_BigintPow5Mult_C05716(gptr<void>(kReent), gptr<void>(kNode), 0);
            GA2T_CHECK(result.addr == kNode && f.reg(2u) == kNode);
            GA2T_CHECK(f.read32(kReent + 0x48u) == 0x98765432u);
            GA2T_CHECK(f.read32(kNode + 4u) == 0x6a000004u);
            GA2T_CHECK(f.read32(kNode + 8u) == 0x6a000008u);
            GA2T_CHECK(f.read32(kNode + 0x10u) == 2u);
            GA2T_CHECK(f.read32(kNode + 0x14u) == 0xaaaaaaaau);
            GA2T_CHECK(f.read32(kNode + 0x18u) == 0xbbbbbbbbu);
            f.checkReturn(kAddr_Libc_BigintPow5Mult_C05716 + 0xf4u, cycleCount);
            checkCalleeSaved(f, 16u, 19u);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            return 0;
        }
        GA2T_REGISTER(runPow5ZeroExponent);

        int runQuoremShortNumerator()
        {
            Fixture f;
            f.enter(kAddr_Libc_quorem);
            f.seedBigint(kNumerator, 1u, 3u);
            f.seedBigint(kDivisor, 2u, 3u);
            f.set(4u, kNumerator);
            f.set(5u, kDivisor);
            const uint64_t cycleCount = f.cycles();

            const int32_t quotient = Libc_quorem(gptr<void>(kNumerator), gptr<const void>(kDivisor));
            GA2T_CHECK(quotient == 0 && f.reg(2u) == 0u);
            GA2T_CHECK(f.read32(kNumerator + 0x10u) == 1u);
            GA2T_CHECK(f.read32(kNumerator + 0x14u) == 0xaaaaaaaau);
            GA2T_CHECK(f.read32(kDivisor + 0x10u) == 2u);
            GA2T_CHECK(f.read32(kDivisor + 0x14u) == 0xaaaaaaaau);
            f.checkReturn(kAddr_Libc_quorem + 0x224u, cycleCount);
            checkCalleeSaved(f, 16u, 22u);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            return 0;
        }
        GA2T_REGISTER(runQuoremShortNumerator);

        void seedNonnumericText(Fixture &f)
        {
            f.write32(kEnd, 0xdeadbeefu);
            *mem(kText) = static_cast<uint8_t>('x');
            *mem(kText + 1u) = 0u;
        }

        int runStrtodReentrantNoNumber()
        {
            Fixture f;
            f.enter(kAddr_Libc_strtod_r);
            seedNonnumericText(f);
            f.set(4u, kReent);
            f.set(5u, kText);
            f.set(6u, kEnd);
            const uint64_t cycleCount = f.cycles();

            const uint64_t result = Libc_strtod_r(gptr<void>(kReent), gptr<const char>(kText), gptr<uint32_t>(kEnd));
            GA2T_CHECK(result == 0u && f.reg(2u) == 0u);
            GA2T_CHECK(f.read32(kEnd) == kText);
            GA2T_CHECK(*mem(kText) == static_cast<uint8_t>('x') && *mem(kText + 1u) == 0u);
            f.checkReturn(kAddr_Libc_strtod_r + 0xf0cu, cycleCount);
            checkCalleeSaved(f, 16u, 23u);
            GA2T_CHECK(f.upper(30u) == 0xabc000000000001eull);
            GA2T_CHECK(f.reg(30u) == 0x123400000000001eull);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            GA2T_CHECK(f.ctx->f[0] == 0.25f && f.ctx->fcr31 == 0x00800003u);
            return 0;
        }
        GA2T_REGISTER(runStrtodReentrantNoNumber);

        int runStrtodWrapperNoNumber()
        {
            Fixture f;
            f.enter(kAddr_Libc_strtod);
            seedNonnumericText(f);
            f.write32(kData_ReentVar, kReent);
            f.set(4u, kText);
            f.set(5u, kEnd);
            const uint64_t cycleCount = f.cycles();

            const uint64_t result = Libc_strtod(gptr<const char>(kText), gptr<uint32_t>(kEnd));
            GA2T_CHECK(result == 0u && f.reg(2u) == 0u);
            GA2T_CHECK(f.read32(kEnd) == kText);
            GA2T_CHECK(f.read32(kData_ReentVar) == kReent);
            GA2T_CHECK(*mem(kText) == static_cast<uint8_t>('x') && *mem(kText + 1u) == 0u);
            f.checkReturn(kAddr_Libc_strtod_r + 0xf0cu, cycleCount);
            checkCalleeSaved(f, 16u, 23u);
            GA2T_CHECK(f.upper(30u) == 0xabc000000000001eull);
            GA2T_CHECK(f.reg(30u) == 0x123400000000001eull);
            GA2T_CHECK(f.ctx->hi == 0x1122334455667788ull && f.ctx->lo == 0x8877665544332211ull);
            GA2T_CHECK(f.ctx->f[0] == 0.25f && f.ctx->fcr31 == 0x00800003u);
            return 0;
        }
        GA2T_REGISTER(runStrtodWrapperNoNumber);
    }
}
GA2_END_DISC_NS
