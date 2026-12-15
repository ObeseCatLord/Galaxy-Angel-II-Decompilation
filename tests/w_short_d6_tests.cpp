#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kObject = 0x00800000u;
        constexpr uint32_t kNode = 0x00810000u;
        constexpr uint32_t kPrevious = 0x00811000u;
        constexpr uint32_t kNext = 0x00812000u;
        constexpr uint32_t kHead = 0x00813000u;
        constexpr uint32_t kSource = 0x00900003u;
        constexpr uint32_t kDestination = 0x00910005u;
        constexpr uint32_t kReturn = 0x001fffc0u;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGlobals04965 = 0x002cf840u;
        constexpr uint32_t kGlobals04653 = 0x007f9640u;
        constexpr uint32_t kGlobals04796X = 0x002cf360u, kGlobals04796Y = 0x002cf364u, kOutput04796 = 0x002cf4a0u, kLui04796 = 0x002d0000u;
        constexpr uint32_t kCursor04978 = 0x002cf93cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kGlobals04965 = 0x002ebe40u;
        constexpr uint32_t kGlobals04653 = 0x00517180u;
        constexpr uint32_t kGlobals04796X = 0x002eb960u, kGlobals04796Y = 0x002eb964u, kOutput04796 = 0x002ebaa0u, kLui04796 = 0x002f0000u;
        constexpr uint32_t kCursor04978 = 0x002ebf3cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGlobals04965 = 0x002d1340u;
        constexpr uint32_t kGlobals04653 = 0x007fb2c0u;
        constexpr uint32_t kGlobals04796X = 0x002d0e60u, kGlobals04796Y = 0x002d0e64u, kOutput04796 = 0x002d0fa0u, kLui04796 = 0x002d0000u;
        constexpr uint32_t kCursor04978 = 0x002d143cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGlobals04965 = 0x002f9f40u;
        constexpr uint32_t kGlobals04653 = 0x00525a00u;
        constexpr uint32_t kGlobals04796X = 0x002f9a60u, kGlobals04796Y = 0x002f9a64u, kOutput04796 = 0x002f9ba0u, kLui04796 = 0x00300000u;
        constexpr uint32_t kCursor04978 = 0x002fa03cu;
#else
        constexpr uint32_t kGlobals04965 = 0x002ecf00u;
        constexpr uint32_t kGlobals04653 = 0x00518600u;
        constexpr uint32_t kGlobals04796X = 0x002eca20u, kGlobals04796Y = 0x002eca24u, kOutput04796 = 0x002ecb60u, kLui04796 = 0x002f0000u;
        constexpr uint32_t kCursor04978 = 0x002ecffcu;
#endif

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
            for (unsigned i = 1; i < 32; ++i)
                writeReg(ctx, i, 0x1234567800000000ull | (0x100u + i));
            ctx.pc = entry;
            ctx.branch_pc = 0xdeadbeefu;
            ctx.in_delay_slot = true;
            writeReg(ctx, 31u, kReturn);
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0xfedcba9876543210ull;
            return ctx;
        }

        void checkExit(const R5900Context &ctx, uint32_t branchPc)
        {
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(ctx.branch_pc == branchPc);
            GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx.lo == 0xfedcba9876543210ull);
        }

        void testC04965()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t values[] = {0u, 0x7fu, 0x80u, 0x81u, 0x12345600u, 0x12345680u};
            for (uint32_t value : values)
            {
                const uint32_t state = (value & 0x80u) == 0u ? 1u : 2u;
                put<uint32_t>(kGlobals04965 + 4u, 0xaaaaaaaa);
                put<uint32_t>(kGlobals04965 + 8u, 0xbbbbbbbb);
                R5900Context &ctx = enter(kAddr_Common_C04965);
                writeReg(ctx, 4u, 0xabcdef0100000000ull | value);
                GA2T_CHECK(Common_C04965(value) == 0u);
                GA2T_CHECK(get<uint32_t>(kGlobals04965 + 4u) == value);
                GA2T_CHECK(get<uint32_t>(kGlobals04965 + 8u) == state);
                GA2T_CHECK(readReg(ctx, 2u) == 0u);
                GA2T_CHECK(readReg(ctx, 3u) == sx(kGlobals04965));
                GA2T_CHECK(readReg(ctx, 4u) == (0xabcdef0100000000ull | value));
                GA2T_CHECK(readReg(ctx, 5u) == 1u);
                GA2T_CHECK(readReg(ctx, 6u) == (value & 0x80u));
                checkExit(ctx, kAddr_Common_C04965 + 0x20u);
            }
#endif
        }

        void testC04653()
        {
            const uint32_t states[] = {0u, 1u, 0x10u, 0x11u, 0xfffffff0u, 0x80000000u};
            const uint32_t values[] = {0u, 0x7fffffffu, 0x80000000u, 0xffffffffu, 0x12345678u, 0x89abcdefu};
            for (unsigned i = 0; i < 6; ++i)
            {
                put<uint32_t>(kGlobals04653 + 0x50u, states[i]);
                put<uint32_t>(kGlobals04653 + 0x84u, values[i]);
                R5900Context &ctx = enter(kAddr_Common_C04653);
                const uint32_t expected = (states[i] & 0x10u) != 0u ? 0u : values[i];
                GA2T_CHECK(Common_C04653() == expected);
                GA2T_CHECK(readReg(ctx, 2u) == sx(expected));
                GA2T_CHECK(readReg(ctx, 3u) == (states[i] & 0x10u));
                GA2T_CHECK(readReg(ctx, 4u) == sx(kGlobals04653));
                GA2T_CHECK(readReg(ctx, 7u) == (0x1234567800000000ull | 0x107u));
                checkExit(ctx, kAddr_Common_C04653 + 0x10u);
            }
        }

        void testC04922()
        {
            const uint32_t sentinel = kObject + 0x24u;
            put<uint32_t>(kObject + 0x24u, sentinel);
            put<uint32_t>(kObject + 4u, 4u);
            R5900Context &empty = enter(kAddr_Common_C04922);
            writeReg(empty, 4u, kObject);
            Common_C04922(::ga2::gptr<void>(kObject));
            GA2T_CHECK(get<uint32_t>(kObject + 0x24u) == sentinel);
            GA2T_CHECK(get<uint32_t>(kObject + 4u) == 4u);
            GA2T_CHECK(readReg(empty, 2u) == sx(sentinel));
            GA2T_CHECK(readReg(empty, 5u) == sx(sentinel));
            GA2T_CHECK(readReg(empty, 6u) == kObject);
            checkExit(empty, 0xdeadbeefu);

            put<uint32_t>(kObject + 0x24u, kNode);
            put<uint32_t>(kObject + 0x20u, kHead);
            put<uint32_t>(kObject + 4u, 9u);
            put<uint32_t>(kNode, kPrevious);
            put<uint32_t>(kNode + 4u, kNext);
            put<uint32_t>(kPrevious, 0x00814000u);
            put<uint32_t>(kNext, 0x00815000u);
            put<uint32_t>(kHead, 0x00816000u);
            R5900Context &moved = enter(kAddr_Common_C04922);
            writeReg(moved, 4u, kObject);
            Common_C04922(::ga2::gptr<void>(kObject));
            GA2T_CHECK(get<uint32_t>(kNext) == kPrevious);
            GA2T_CHECK(get<uint32_t>(kPrevious + 4u) == kNext);
            GA2T_CHECK(get<uint32_t>(kNode) == kObject + 0x1cu);
            GA2T_CHECK(get<uint32_t>(kNode + 4u) == kHead);
            GA2T_CHECK(get<uint32_t>(kHead) == kNode);
            GA2T_CHECK(get<uint32_t>(kObject + 0x20u) == kNode);
            GA2T_CHECK(get<uint32_t>(kObject + 4u) == 8u);
            GA2T_CHECK(readReg(moved, 2u) == sx(8u));
            GA2T_CHECK(readReg(moved, 3u) == sx(kHead));
            GA2T_CHECK(readReg(moved, 4u) == sx(kObject + 0x1cu));
            GA2T_CHECK(readReg(moved, 5u) == sx(kNode));
            GA2T_CHECK(readReg(moved, 6u) == kObject);
            checkExit(moved, 0xdeadbeefu);
        }

        void testC04796()
        {
            put<uint32_t>(kGlobals04796X, 0x80000005u);
            put<uint32_t>(kGlobals04796Y, 0xfffffffeu);
            const int16_t inputs[] = {-32768, -1, 0, 1};
            const uint32_t tag = 0xfedcba98u;
            R5900Context &ctx = enter(kAddr_Common_C04796);
            writeReg(ctx, 4u, static_cast<uint64_t>(static_cast<int64_t>(inputs[0])));
            writeReg(ctx, 5u, static_cast<uint64_t>(static_cast<int64_t>(inputs[1])));
            writeReg(ctx, 6u, static_cast<uint64_t>(static_cast<int64_t>(inputs[2])));
            writeReg(ctx, 7u, static_cast<uint64_t>(static_cast<int64_t>(inputs[3])));
            writeReg(ctx, 8u, 0xabcdef0100000000ull | tag);
            const auto transform = [](int16_t value, uint32_t half) {
                return (static_cast<uint32_t>(static_cast<int32_t>(value)) - half + 0x800u) << 4u;
            };
            const uint32_t halfX = 0x80000005u >> 1u;
            const uint32_t halfY = 0xfffffffeu >> 1u;
            Common_C04796(inputs[0], inputs[1], inputs[2], inputs[3], tag);
            const uint32_t expected[] = {transform(inputs[0], halfX), transform(inputs[1], halfY),
                                         transform(inputs[2], halfX), transform(inputs[3], halfY)};
            GA2T_CHECK(get<uint32_t>(kOutput04796 + 0x3cu) == tag);
            GA2T_CHECK(get<uint16_t>(kOutput04796 + 0x28u) == static_cast<uint16_t>(expected[0]));
            GA2T_CHECK(get<uint16_t>(kOutput04796 + 0x2au) == static_cast<uint16_t>(expected[1]));
            GA2T_CHECK(get<uint16_t>(kOutput04796 + 0x38u) == static_cast<uint16_t>(expected[2]));
            GA2T_CHECK(get<uint16_t>(kOutput04796 + 0x3au) == static_cast<uint16_t>(expected[3]));
            GA2T_CHECK(readReg(ctx, 2u) == sx(halfY));
            GA2T_CHECK(readReg(ctx, 3u) == sx(kOutput04796));
            GA2T_CHECK(readReg(ctx, 4u) == sx(expected[0]));
            GA2T_CHECK(readReg(ctx, 5u) == sx(expected[1]));
            GA2T_CHECK(readReg(ctx, 6u) == sx(expected[2]));
            GA2T_CHECK(readReg(ctx, 7u) == sx(expected[3]));
            GA2T_CHECK(readReg(ctx, 8u) == (0xabcdef0100000000ull | tag));
            GA2T_CHECK(readReg(ctx, 9u) == sx(halfX));
            GA2T_CHECK(readReg(ctx, 10u) == sx(kLui04796));
            checkExit(ctx, kAddr_Common_C04796 + 0x60u);
        }

        void testC04978()
        {
            put<uint32_t>(kCursor04978, kDestination);
            for (uint32_t i = 0; i < 64u; ++i)
                put<uint8_t>(kSource + i, static_cast<uint8_t>(i * 37u + 11u));
            std::memset(::ga2test::mem(kDestination), 0xcc, 80u);
            R5900Context &ctx = enter(kAddr_Common_C04978);
            writeReg(ctx, 4u, kSource);
            Common_C04978(::ga2::gptr<const uint64_t>(kSource));
            for (uint32_t i = 0; i < 64u; ++i)
                GA2T_CHECK(get<uint8_t>(kDestination + i) == static_cast<uint8_t>(i * 37u + 11u));
            GA2T_CHECK(get<uint32_t>(kCursor04978) == kDestination + 0x40u);
            GA2T_CHECK(readReg(ctx, 2u) == sx(kCursor04978));
            GA2T_CHECK(readReg(ctx, 3u) == sx(kDestination + 0x40u));
            GA2T_CHECK(readReg(ctx, 4u) == kSource);
            GA2T_CHECK(readReg(ctx, 5u) == sx(kDestination));
            GA2T_CHECK(readReg(ctx, 6u) == get<uint64_t>(kSource + 40u));
            GA2T_CHECK(readReg(ctx, 7u) == get<uint64_t>(kSource + 48u));
            GA2T_CHECK(readReg(ctx, 8u) == get<uint64_t>(kSource + 56u));
            checkExit(ctx, kAddr_Common_C04978 + 0x94u);
        }
    }

    int runShortD6()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        testC04965();
        testC04653();
        testC04796();
        testC04922();
        testC04978();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runShortD6);
} // namespace tests
GA2_END_DISC_NS
