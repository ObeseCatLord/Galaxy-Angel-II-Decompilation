#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kA = 0x00100000u;
        constexpr uint32_t kB = 0x00110000u;
        constexpr uint32_t kC = 0x00120000u;
        constexpr uint32_t kReturn = 0x001fffc0u;

        uint64_t readReg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        void writeReg(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }

        uint64_t sx(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        template <class T>
        void put(uint32_t address, T value)
        {
            std::memcpy(::ga2test::mem(address), &value, sizeof(value));
        }

        template <class T>
        T get(uint32_t address)
        {
            T value{};
            std::memcpy(&value, ::ga2test::mem(address), sizeof(value));
            return value;
        }

        R5900Context &enter(uint32_t entry)
        {
            R5900Context &ctx = ::ga2test::installContext();
            ctx.pc = entry;
            ctx.branch_pc = 0xdeadbeefu;
            ctx.in_delay_slot = true;
            ctx.r[31] = _mm_cvtsi64_si128(kReturn);
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0xfedcba9876543210ull;
            return ctx;
        }

        void checkRet(const R5900Context &ctx, uint32_t entry, uint32_t jr)
        {
            GA2T_CHECK(ctx.branch_pc == entry + jr);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx.lo == 0xfedcba9876543210ull);
        }

        void checkRetPreservingBranch(const R5900Context &ctx)
        {
            GA2T_CHECK(ctx.branch_pc == 0xdeadbeefu);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx.lo == 0xfedcba9876543210ull);
        }
    }

    int runShortC6()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        const auto previous = ::ga2::g_env;
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ::ga2test::installContext());
        ::ga2::g_env.runtime = &runtime;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t objectOffset = 0x158u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t objectOffset = 0x180u;
#else
        constexpr uint32_t objectOffset = 0x190u;
#endif
        put<uint32_t>(kA + objectOffset, 0x11223344u);
        R5900Context &storeCtx = enter(kAddr_Common_C06284);
        writeReg(storeCtx, 4u, kA);
        writeReg(storeCtx, 5u, 0x89abcdefu);
        Common_C06284(::ga2::gptr<void>(kA), 0x89abcdefu);
        GA2T_CHECK(get<uint32_t>(kA + objectOffset) == 0x89abcdefu);
        checkRet(storeCtx, kAddr_Common_C06284, 0u);

#if GA2_DISC_IS(MUGEN_1)
        put<uint32_t>(kA + 0xb8u, 0x80000031u);
        R5900Context &getB8Ctx = enter(kAddr_Common_C07338);
        writeReg(getB8Ctx, 4u, kA);
        GA2T_CHECK(Common_C07338(::ga2::gptr<const void>(kA)) == 0x80000031u);
        GA2T_CHECK(readReg(getB8Ctx, 2u) == sx(0x80000031u));
        checkRet(getB8Ctx, kAddr_Common_C07338, 0u);
#endif

        put<uint32_t>(kA + 4u, 0xf1234567u);
        R5900Context &maskCtx = enter(kAddr_Common_C06125);
        writeReg(maskCtx, 4u, kA);
        writeReg(maskCtx, 5u, 0xffffffff80000000ull);
        GA2T_CHECK(Common_C06125(::ga2::gptr<const void>(kA), 0x80000000u) == 0x80000000u);
        GA2T_CHECK(readReg(maskCtx, 2u) == 0xffffffff80000000ull);
        checkRet(maskCtx, kAddr_Common_C06125, 4u);

        put<uint32_t>(kA + 0x1cu, 0xdeadbeefu);
        R5900Context &wordCtx = enter(kAddr_Common_C06304);
        writeReg(wordCtx, 4u, kA);
        GA2T_CHECK(Common_C06304(::ga2::gptr<const void>(kA)) == 0xdeadbeefu);
        GA2T_CHECK(readReg(wordCtx, 2u) == sx(0xdeadbeefu));
        checkRet(wordCtx, kAddr_Common_C06304, 0u);

        R5900Context &addrCtx = enter(kAddr_Common_C06460);
        writeReg(addrCtx, 4u, 0xfffffff0u);
        writeReg(addrCtx, 5u, 0x10000001u);
        const uint32_t addrResult = 0xfffffff0u + (0x10000001u << 4u) +
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                                    0x980u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                                    0xa60u;
#else
                                    0xb60u;
#endif
        GA2T_CHECK(static_cast<uint32_t>(Common_C06460(-16, 0x10000001)) == addrResult);
        GA2T_CHECK(readReg(addrCtx, 5u) == sx(0x10u));
        GA2T_CHECK(readReg(addrCtx, 2u) == sx(addrResult));
        checkRet(addrCtx, kAddr_Common_C06460, 8u);

        const auto checkCopy8 = [&](auto function, uint32_t entry) {
            put<uint64_t>(kB, 0x0123456789abcdefull);
            put<uint64_t>(kB + 8u, 0xfedcba9876543210ull);
            put<uint64_t>(kC, 0u);
            put<uint64_t>(kC + 8u, 0u);
            R5900Context &ctx = enter(entry);
            writeReg(ctx, 4u, kC);
            writeReg(ctx, 5u, kC + 16u);
            writeReg(ctx, 6u, kB);
            writeReg(ctx, 2u, 0xabcdef9988776655ull);
            function(::ga2::gptr<void>(kC), ::ga2::gptr<void>(kC + 16u),
                     ::ga2::gptr<const void>(kB));
            GA2T_CHECK(get<uint64_t>(kC) == 0x0123456789abcdefull);
            GA2T_CHECK(get<uint64_t>(kC + 8u) == 0x0123456789abcdefull);
            GA2T_CHECK(readReg(ctx, 2u) == 0x0123456789abcdefull);
            GA2T_CHECK(readReg(ctx, 4u) == sx(kC + 16u));
            checkRetPreservingBranch(ctx);

            R5900Context &empty = enter(entry);
            writeReg(empty, 4u, kC);
            writeReg(empty, 5u, kC);
            writeReg(empty, 6u, kB);
            writeReg(empty, 2u, 0x8877665544332211ull);
            function(::ga2::gptr<void>(kC), ::ga2::gptr<void>(kC),
                     ::ga2::gptr<const void>(kB));
            GA2T_CHECK(readReg(empty, 2u) == 0x8877665544332211ull);
            GA2T_CHECK(readReg(empty, 4u) == kC);
            checkRetPreservingBranch(empty);
        };
        checkCopy8(Common_C06230, kAddr_Common_C06230);
        checkCopy8(Common_C06531, kAddr_Common_C06531);
        checkCopy8(Common_C06623, kAddr_Common_C06623);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        put<uint64_t>(kB, 0x0102030405060708ull);
        put<uint64_t>(kB + 8u, 0x1112131415161718ull);
        put<uint32_t>(kB + 16u, 0x87654321u);
        R5900Context &copy20Ctx = enter(kAddr_Common_C06227);
        writeReg(copy20Ctx, 4u, kC);
        writeReg(copy20Ctx, 5u, kC + 20u);
        writeReg(copy20Ctx, 6u, kB);
        Common_C06227(::ga2::gptr<void>(kC), ::ga2::gptr<void>(kC + 20u),
                      ::ga2::gptr<const void>(kB));
        GA2T_CHECK(get<uint64_t>(kC) == 0x0102030405060708ull);
        GA2T_CHECK(get<uint64_t>(kC + 8u) == 0x1112131415161718ull);
        GA2T_CHECK(get<uint32_t>(kC + 16u) == 0x87654321u);
        GA2T_CHECK(readReg(copy20Ctx, 2u) == 0x0102030405060708ull);
        GA2T_CHECK(readReg(copy20Ctx, 3u) == 0x1112131415161718ull);
        GA2T_CHECK(readReg(copy20Ctx, 7u) == sx(0x87654321u));
        GA2T_CHECK(readReg(copy20Ctx, 4u) == sx(kC + 20u));
        checkRetPreservingBranch(copy20Ctx);
#endif

        put<uint64_t>(kB, 0x1122334455667788ull);
        put<uint64_t>(kB + 8u, 0x8877665544332211ull);
        R5900Context &copyIfCtx = enter(kAddr_Common_C06624);
        writeReg(copyIfCtx, 4u, kB);
        writeReg(copyIfCtx, 5u, kB + 16u);
        writeReg(copyIfCtx, 6u, kC);
        Common_C06624(::ga2::gptr<const void>(kB), ::ga2::gptr<const void>(kB + 16u),
                      ::ga2::gptr<void>(kC));
        GA2T_CHECK(get<uint64_t>(kC) == 0x1122334455667788ull);
        GA2T_CHECK(get<uint64_t>(kC + 8u) == 0x8877665544332211ull);
        GA2T_CHECK(readReg(copyIfCtx, 2u) == sx(kC + 16u));
        GA2T_CHECK(readReg(copyIfCtx, 3u) == 0x8877665544332211ull);
        GA2T_CHECK(readReg(copyIfCtx, 4u) == sx(kB + 16u));
        checkRet(copyIfCtx, kAddr_Common_C06624, 0x2cu);

        R5900Context &skipCtx = enter(kAddr_Common_C06624);
        writeReg(skipCtx, 4u, kB);
        writeReg(skipCtx, 5u, kB + 8u);
        writeReg(skipCtx, 6u, 0u);
        Common_C06624(::ga2::gptr<const void>(kB), ::ga2::gptr<const void>(kB + 8u),
                      ::ga2::gptr<void>(0u));
        GA2T_CHECK(readReg(skipCtx, 2u) == 8u);
        GA2T_CHECK(readReg(skipCtx, 4u) == sx(kB + 8u));
        checkRet(skipCtx, kAddr_Common_C06624, 0x2cu);

        R5900Context &emptyIfCtx = enter(kAddr_Common_C06624);
        writeReg(emptyIfCtx, 4u, kB);
        writeReg(emptyIfCtx, 5u, kB);
        writeReg(emptyIfCtx, 6u, kC);
        Common_C06624(::ga2::gptr<const void>(kB), ::ga2::gptr<const void>(kB),
                      ::ga2::gptr<void>(kC));
        GA2T_CHECK(readReg(emptyIfCtx, 2u) == kC);
        GA2T_CHECK(readReg(emptyIfCtx, 4u) == kB);
        checkRet(emptyIfCtx, kAddr_Common_C06624, 0u);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        put<uint64_t>(kB, 0x0123456789abcdefull);
        put<uint64_t>(kB + 8u, 0xfedcba9876543210ull);
        R5900Context &copy16Ctx = enter(kAddr_Common_C07272);
        writeReg(copy16Ctx, 4u, kB);
        writeReg(copy16Ctx, 5u, kB + 16u);
        writeReg(copy16Ctx, 6u, kC);
        Common_C07272(::ga2::gptr<const void>(kB), ::ga2::gptr<const void>(kB + 16u),
                      ::ga2::gptr<void>(kC));
        GA2T_CHECK(get<uint64_t>(kC) == 0x0123456789abcdefull);
        GA2T_CHECK(get<uint64_t>(kC + 8u) == 0xfedcba9876543210ull);
        GA2T_CHECK(readReg(copy16Ctx, 2u) == sx(kC + 16u));
        GA2T_CHECK(readReg(copy16Ctx, 3u) == 0x0123456789abcdefull);
        GA2T_CHECK(readReg(copy16Ctx, 6u) == 0xfedcba9876543210ull);
        checkRet(copy16Ctx, kAddr_Common_C07272, 0x3cu);

        R5900Context &empty16Ctx = enter(kAddr_Common_C07272);
        writeReg(empty16Ctx, 4u, kB);
        writeReg(empty16Ctx, 5u, kB);
        writeReg(empty16Ctx, 6u, kC);
        Common_C07272(::ga2::gptr<const void>(kB), ::ga2::gptr<const void>(kB),
                      ::ga2::gptr<void>(kC));
        GA2T_CHECK(readReg(empty16Ctx, 2u) == kC);
        GA2T_CHECK(readReg(empty16Ctx, 4u) == kB);
        checkRet(empty16Ctx, kAddr_Common_C07272, 0u);
#endif

        const uint8_t encodings[2][5] = {{0xe5u, 0x8eu, 0x26u, 0u, 0u},
                                         {0xffu, 0xffu, 0xffu, 0xffu, 0x0fu}};
        const uint32_t expected[2] = {624485u, 0xffffffffu};
        for (unsigned which = 0; which < 2u; ++which)
        {
            const unsigned count = which == 0u ? 3u : 5u;
            for (unsigned j = 0; j < count; ++j)
                put<uint8_t>(kB + j, encodings[which][j]);
            put<uint32_t>(kC, 0xdeadbeefu);
            R5900Context &ulebCtx = enter(kAddr_Common_DecodeUleb128);
            writeReg(ulebCtx, 4u, kB);
            writeReg(ulebCtx, 5u, kC);
            const auto end = Common_DecodeUleb128(::ga2::gptr<const uint8_t>(kB),
                                                  ::ga2::gptr<uint32_t>(kC));
            GA2T_CHECK(end.addr == kB + count);
            GA2T_CHECK(get<uint32_t>(kC) == expected[which]);
            GA2T_CHECK(readReg(ulebCtx, 2u) == sx(kB + count));
            GA2T_CHECK(readReg(ulebCtx, 4u) == sx(kB + count));
            GA2T_CHECK(readReg(ulebCtx, 6u) == sx(expected[which]));
            GA2T_CHECK(readReg(ulebCtx, 7u) == sx((count - 1u) * 7u));
            checkRet(ulebCtx, kAddr_Common_DecodeUleb128, 0x3cu);
        }

        constexpr uint32_t tree = 0x00130000u;
        constexpr uint32_t root = tree + 0x100u;
        constexpr uint32_t first = tree + 0x200u;
        constexpr uint32_t second = tree + 0x300u;
        put<uint32_t>(tree + 4u, root);
        put<uint32_t>(root + 4u, 0u);
        R5900Context &emptyTreeCtx = enter(kAddr_Common_C06116);
        writeReg(emptyTreeCtx, 4u, kC);
        writeReg(emptyTreeCtx, 5u, tree);
        writeReg(emptyTreeCtx, 6u, kB);
        GA2T_CHECK(Common_C06116(::ga2::gptr<void>(kC), ::ga2::gptr<void>(tree),
                                 ::ga2::gptr<const uint32_t>(kB)).addr == kC);
        GA2T_CHECK(get<uint32_t>(kC) == root);
        GA2T_CHECK(readReg(emptyTreeCtx, 5u) == sx(root));
        checkRet(emptyTreeCtx, kAddr_Common_C06116, 0x40u);

        put<uint32_t>(root + 4u, first);
        put<uint32_t>(first + 0x10u, 10u);
        put<uint32_t>(first + 8u, 0u);
        put<uint32_t>(first + 0x0cu, second);
        put<uint32_t>(second + 0x10u, 30u);
        put<uint32_t>(second + 8u, 0u);
        put<uint32_t>(second + 0x0cu, 0u);
        put<uint32_t>(kB, 20u);
        R5900Context &treeCtx = enter(kAddr_Common_C06116);
        writeReg(treeCtx, 4u, kC);
        writeReg(treeCtx, 5u, tree);
        writeReg(treeCtx, 6u, kB);
        Common_C06116(::ga2::gptr<void>(kC), ::ga2::gptr<void>(tree),
                      ::ga2::gptr<const uint32_t>(kB));
        GA2T_CHECK(get<uint32_t>(kC) == second);
        GA2T_CHECK(readReg(treeCtx, 5u) == sx(second));
        GA2T_CHECK(readReg(treeCtx, 3u) == 0u);
        GA2T_CHECK(readReg(treeCtx, 6u) == sx(20u));
        checkRet(treeCtx, kAddr_Common_C06116, 0x40u);

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t table = 0x002dd078u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t table = 0x002f9898u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t table = 0x002dec18u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t table = 0x00307b18u;
#else
        constexpr uint32_t table = 0x002fabc8u;
#endif
        for (uint32_t i = 0; i < 256u; ++i)
        {
            put<uint8_t>(table + i, static_cast<uint8_t>((i * 73u + 19u) & 0xffu));
            put<uint32_t>(kB + i * 4u, 0xa5000000u | (i * 0x101u));
        }
        R5900Context &permuteCtx = enter(kAddr_Common_C00984);
        writeReg(permuteCtx, 4u, kC);
        writeReg(permuteCtx, 5u, kB);
        Common_C00984(::ga2::gptr<void>(kC), ::ga2::gptr<const uint32_t>(kB));
        for (uint32_t i = 0; i < 256u; ++i)
        {
            const uint32_t index = static_cast<uint8_t>((i * 73u + 19u) & 0xffu);
            GA2T_CHECK(get<uint32_t>(kC + index * 4u) == (0xa5000000u | (i * 0x101u)));
        }
        GA2T_CHECK(readReg(permuteCtx, 4u) == 0u);
        GA2T_CHECK(readReg(permuteCtx, 6u) == 0x100u);
        GA2T_CHECK(readReg(permuteCtx, 7u) == sx(kB + 0x400u));
        checkRet(permuteCtx, kAddr_Common_C00984, 0x48u);

        ::ga2::g_env = previous;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runShortC6);
} // namespace tests
GA2_END_DISC_NS
