#include "ga2gen.h"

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
        constexpr uint32_t kObject = 0x00a00000u;
        constexpr uint64_t kReturnPc = 0x0000000000101200ull;
        constexpr uint64_t kUpperBase = 0xfeed000000000000ull;

        uint64_t low64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t high64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        }

        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint32_t readWord(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        void runCase(uint64_t objectBits, int32_t kind, uint32_t type, uint32_t initialWord, uint32_t initialA3,
                     uint64_t initialA0, uint64_t initialV1, bool accepted)
        {
            R5900Context &ctx = installContext();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpperBase + reg),
                                            static_cast<int64_t>(0xabcd000000000000ull + reg));
            ::ga2::abi::setScalarReg(ctx.r[4], initialA0);
            ::ga2::abi::setScalarReg(ctx.r[5], objectBits);
            ::ga2::abi::setScalarReg(ctx.r[6], type);
            ::ga2::abi::setScalarReg(ctx.r[7], initialA3);
            ::ga2::abi::setScalarReg(ctx.r[3], initialV1);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = kAddr_Common_SetTypeNibble_C00613;
            ctx.branch_pc = 0x001011f8u;
            ctx.in_delay_slot = true;

            constexpr uint32_t kNeighbor = 0x76543210u;
            writeWord(kObject + 8u, static_cast<uint32_t>(kind));
            writeWord(kObject + 0x10u, initialWord);
            writeWord(kObject + 0x14u, kNeighbor);
            const uint32_t result = Common_SetTypeNibble_C00613(static_cast<int64_t>(initialA0), objectBits, type);

            const uint32_t expectedWord = accepted
                                              ? ((initialWord & 0xffffff0fu) | ((type << 4u) & 0xf0u))
                                              : initialWord;
            GA2T_CHECK(result == (accepted ? 1u : 0u));
            GA2T_CHECK(readWord(kObject + 0x10u) == expectedWord);
            GA2T_CHECK(readWord(kObject + 0x14u) == kNeighbor);
            GA2T_CHECK(low64(ctx, 2u) == (accepted ? 1u : 0u));
            GA2T_CHECK(low64(ctx, 5u) == objectBits);
            GA2T_CHECK(low64(ctx, 6u) == type);
            GA2T_CHECK(ctx.pc == kReturnPc && !ctx.in_delay_slot);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_SetTypeNibble_C00613 + (objectBits == 0u ? 0u : 0x24u));
            GA2T_CHECK(low64(ctx, 7u) == (objectBits == 0u ? initialA3 : (accepted ? 0u : 1u)));
            GA2T_CHECK(low64(ctx, 4u) == (accepted ? ((type << 4u) & 0xf0u) : initialA0));

            if (objectBits == 0u)
                GA2T_CHECK(low64(ctx, 3u) == initialV1);
            else if (accepted)
                GA2T_CHECK(low64(ctx, 3u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expectedWord))));
            else
            {
                const uint64_t kindLane = static_cast<uint64_t>(static_cast<int64_t>(kind));
                GA2T_CHECK(low64(ctx, 3u) == (kindLane ^ 1u));
            }

            for (unsigned reg = 1u; reg < 32u; ++reg)
                GA2T_CHECK(high64(ctx, reg) == kUpperBase + reg);
        }
    }

    int runWC00613TypeNibble()
    {
        installArena();
        const int before = counters().failures;

        constexpr uint32_t kInitialWord = 0x89abcdefu;
        constexpr uint32_t kType = 0x12345678u;
        runCase(kObject, 0, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull, 0x8877665544332211ull, true);
        runCase(kObject, 1, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull, 0x8877665544332211ull, true);
        runCase(kObject, 2, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull, 0x8877665544332211ull, true);
        runCase(0x0000000100a00000ull, 2, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull,
                0x8877665544332211ull, true);
        runCase(kObject, 3, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull, 0x8877665544332211ull, false);
        runCase(kObject, static_cast<int32_t>(0x80000000u), kType, kInitialWord, 0xdeadbeefu,
                0x1122334455667788ull, 0x8877665544332211ull, false);
        runCase(0u, 0, kType, kInitialWord, 0xdeadbeefu, 0x1122334455667788ull, 0x8877665544332211ull, false);

        return counters().failures - before;
    }
    GA2T_REGISTER(runWC00613TypeNibble);
}
GA2_END_DISC_NS
