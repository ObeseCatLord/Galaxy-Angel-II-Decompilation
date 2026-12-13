// Synthetic arithmetic and global-memory checks for the supported Axl leaf instructions.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        int32_t signedWord(uint32_t bits)
        {
            int32_t value;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        uint64_t signExtendedWord(uint32_t bits)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(signedWord(bits)));
        }

        R5900Context &enterAt(uint32_t entry)
        {
            R5900Context &ctx = installContext();
            ctx.pc = entry;
            ctx.r[31] = _mm_cvtsi64_si128(0x001fffc0u);
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0xfedcba9876543210ull;
            return ctx;
        }

        void checkMultiplyState(const R5900Context &ctx, int32_t lhs, int32_t rhs)
        {
            const int64_t product = static_cast<int64_t>(lhs) * static_cast<int64_t>(rhs);
            const uint64_t bits = static_cast<uint64_t>(product);
            GA2T_CHECK(ctx.lo == signExtendedWord(static_cast<uint32_t>(bits)));
            GA2T_CHECK(ctx.hi == signExtendedWord(static_cast<uint32_t>(bits >> 32)));
        }

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint32_t readWord(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFlagAddress = 0x007fb7ccu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFlagAddress = 0x0051930cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlagAddress = 0x007fd44cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagAddress = 0x00527b8cu;
#else
        constexpr uint32_t kFlagAddress = 0x0051a78cu;
#endif
    }

    int runLeaf5Tests()
    {
        const int before = ::ga2test::counters().failures;
        installArena();

        struct Triple { uint32_t width; uint32_t height; };
        constexpr Triple cases[] = {
            {0u, 0u}, {1u, 1u}, {127u, 128u}, {128u, 129u},
            {0x7fffffffu, 0x80000000u}, {0xffffffffu, 0x80000000u},
            {0xffffff80u, 0xffffffffu}, {0x12345678u, 0x87654321u}
        };
        for (const Triple c : cases)
        {
            const uint32_t widthBlocks = (c.width + 0x7fu) >> 7;
            const uint32_t heightBlocks = (c.height + 0x7fu) >> 7;
            const int32_t lhs = signedWord(widthBlocks);
            const int32_t rhs = signedWord(heightBlocks);
            const uint32_t product = widthBlocks * heightBlocks;
            R5900Context &ctx = enterAt(kAddr_C04701);
            GA2T_CHECK(C04701(0xfedcba9876543210ull, signedWord(c.width), signedWord(c.height)) == signedWord(product));
            checkMultiplyState(ctx, lhs, rhs);
            GA2T_CHECK(reg(ctx, 3u) == signExtendedWord(widthBlocks));
            GA2T_CHECK(reg(ctx, 2u) == signExtendedWord(product));
            GA2T_CHECK(ctx.branch_pc == kAddr_C04701 + 0x10u && ctx.pc == 0x001fffc0u);
        }

#if !GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t products[][2] = {
            {0u, 0u}, {1u, 1u}, {0xffffffffu, 2u}, {0x80000000u, 3u},
            {0x12345678u, 0x76543210u}
        };
        for (const auto &p : products)
        {
            const uint32_t expected = (p[0] * p[1]) << 1;
            R5900Context &ctx = enterAt(kAddr_C04704);
            const int32_t lhs = signedWord(p[0]);
            const int32_t rhs = signedWord(p[1]);
            GA2T_CHECK(C04704(0x0123456789abcdefull, lhs, rhs) == signedWord(expected));
            checkMultiplyState(ctx, lhs, rhs);
            GA2T_CHECK(reg(ctx, 2u) == signExtendedWord(expected));
            GA2T_CHECK(ctx.branch_pc == kAddr_C04704 + 4u && ctx.pc == 0x001fffc0u);
        }
#endif

        constexpr uint32_t roundedCases[][2] = {
            {0u, 0u}, {1u, 1u}, {2u, 3u}, {0x7fffffffu, 7u},
            {0x80000000u, 0xffffffffu}, {0xffffffffu, 0x80000001u}
        };
        for (const auto &p : roundedCases)
        {
            const uint32_t half = (p[0] + 1u) >> 1;
            const uint32_t expected = ((half * p[1]) << 1) >> 1;
            R5900Context &ctx = enterAt(kAddr_C04705);
            const int32_t rhs = signedWord(p[1]);
            GA2T_CHECK(C04705(0xffffffffffffffffull, signedWord(p[0]), rhs) == expected);
            checkMultiplyState(ctx, static_cast<int32_t>(half), rhs);
            GA2T_CHECK(reg(ctx, 2u) == signExtendedWord(expected));
            GA2T_CHECK(ctx.branch_pc == kAddr_C04705 + 0x10u && ctx.pc == 0x001fffc0u);
        }

        constexpr uint32_t table = kData_BlockTable_7f96e8;
        ::ga2::store<int16_t>(table + 0x2004u, -32768);
        ::ga2::store<int16_t>(table + 0x2008u, 32767);
        R5900Context &boundsCtx = enterAt(kAddr_C04706);
        GA2T_CHECK(C04706() == 65535);
        GA2T_CHECK(reg(boundsCtx, 3u) == signExtendedWord(table));
        GA2T_CHECK(reg(boundsCtx, 4u) == signExtendedWord(static_cast<uint32_t>(-32768)));
        GA2T_CHECK(boundsCtx.branch_pc == kAddr_C04706 + 0x10u && boundsCtx.pc == 0x001fffc0u);
        ::ga2::store<int16_t>(table + 0x2004u, 32767);
        ::ga2::store<int16_t>(table + 0x2008u, -32768);
        GA2T_CHECK(C04706() == -65535);

        writeWord(kFlagAddress, 0xa5a55a5au);
        R5900Context &flagCtx = enterAt(kAddr_C04724);
        GA2T_CHECK(C04724() == 1u);
        GA2T_CHECK(readWord(kFlagAddress) == 1u);
        GA2T_CHECK(reg(flagCtx, 3u) == signExtendedWord(
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                   0x00800000u
#else
                   0x00520000u
#endif
                   ));
        GA2T_CHECK(reg(flagCtx, 2u) == 1u);
        GA2T_CHECK(flagCtx.branch_pc == kAddr_C04724 + 8u && flagCtx.pc == 0x001fffc0u);

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t vector = 0x00527eb0u + 0x1d40u;
        writeWord(vector, 0xdeadbeefu);
        writeWord(vector + 4u, 0xdeadbeefu);
        writeWord(vector + 8u, 0xdeadbeefu);
        writeWord(vector + 12u, 0xdeadbeefu);
        R5900Context &vectorCtx = enterAt(kAddr_C04767);
        vectorCtx.f[12] = -0.75f;
        vectorCtx.f[13] = -0.5f;
        vectorCtx.f[14] = -0.25f;
        C04767(vectorCtx.f[12], vectorCtx.f[13], vectorCtx.f[14]);
        GA2T_CHECK(readWord(vector) == 0xbf400000u);
        GA2T_CHECK(readWord(vector + 4u) == 0xbf000000u);
        GA2T_CHECK(readWord(vector + 8u) == 0xbe800000u);
        GA2T_CHECK(readWord(vector + 12u) == 0u);
        GA2T_CHECK(reg(vectorCtx, 2u) == 0x00527eb0u);
        GA2T_CHECK(vectorCtx.branch_pc == kAddr_C04767 + 0x14u && vectorCtx.pc == 0x001fffc0u);
#endif

        constexpr uint32_t object = 0x00100000u;
        writeWord(object + 4u, 0x7fc12345u);
        R5900Context &floatCtx = enterAt(kAddr_C04894);
        const float actualFloat = C04894(::ga2::gptr<void>(object));
        const uint32_t expectedBits = 0x7fc12345u;
        float expectedFloat;
        std::memcpy(&expectedFloat, &expectedBits, sizeof(expectedFloat));
        GA2T_CHECK(std::memcmp(&actualFloat, &expectedFloat, sizeof(float)) == 0);
        GA2T_CHECK(std::memcmp(&floatCtx.f[0], &expectedFloat, sizeof(float)) == 0);
        GA2T_CHECK(floatCtx.branch_pc == kAddr_C04894 && floatCtx.pc == 0x001fffc0u);

#if GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t singleProducts[][2] = {
            {0u, 0xffffffffu}, {1u, 1u}, {0x7fffffffu, 3u}, {0x80000000u, 2u},
            {0x12345678u, 0x76543210u}
        };
        for (const auto &p : singleProducts)
        {
            R5900Context &ctx = enterAt(kAddr_C07375);
            const int32_t lhs = signedWord(p[0]);
            const int32_t rhs = signedWord(p[1]);
            GA2T_CHECK(C07375(0x8877665544332211ull, lhs, rhs) == signedWord((p[0] * p[1]) << 1));
            checkMultiplyState(ctx, lhs, rhs);
            GA2T_CHECK(reg(ctx, 2u) == signExtendedWord((p[0] * p[1]) << 1));
            GA2T_CHECK(ctx.branch_pc == kAddr_C07375 + 4u && ctx.pc == 0x001fffc0u);
        }
#endif

        GA2T_CHECK(::ga2test::counters().failures == before);
        return 0;
    }

    GA2T_REGISTER(runLeaf5Tests);
}
GA2_END_DISC_NS
