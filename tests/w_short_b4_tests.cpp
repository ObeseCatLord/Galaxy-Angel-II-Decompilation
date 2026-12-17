// Synthetic register, memory, and branch coverage for short milestone-B group 4 leaves.
#include "ga2gen.h"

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
        constexpr uint32_t kSelf = 0x00c00000u;
        constexpr uint32_t kTable = 0x00c10000u;
        constexpr uint32_t kArray = 0x00c20000u;

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, 4);
        }
        uint32_t get32(uint32_t address)
        {
            uint32_t v;
            std::memcpy(&v, mem(address), 4);
            return v;
        }
        void put16(uint32_t address, uint16_t value)
        {
            std::memcpy(mem(address), &value, 2);
        }
        void putFloat(uint32_t address, float value)
        {
            std::memcpy(mem(address), &value, 4);
        }
        uint32_t floatBits(float value)
        {
            uint32_t bits;
            std::memcpy(&bits, &value, 4);
            return bits;
        }
        uint64_t reg(const R5900Context &ctx, unsigned i)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
        }
        void setReg(R5900Context &ctx, unsigned i, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[i], value);
        }
        R5900Context &entry(uint32_t pc)
        {
            auto &ctx = installContext();
            ctx.pc = pc;
            ctx.branch_pc = 0xdeadbeefu;
            ctx.in_delay_slot = false;
            setReg(ctx, 31, 0x00123450u);
            return ctx;
        }

        void testC01552()
        {
            auto &ctx = entry(kAddr_C01552);
            setReg(ctx, 4, kSelf);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t o2 = 0x8b54u, o3 = 0x8b50u, o5 = 0x8b5cu, o0 = 0x8b58u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t o2 = 0x9db0u, o3 = 0x9dacu, o5 = 0x9db8u, o0 = 0x9db4u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t o2 = 0x8b5cu, o3 = 0x8b58u, o5 = 0x8b64u, o0 = 0x8b60u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t o2 = 0xaec4u, o3 = 0xaec0u, o5 = 0xaeccu, o0 = 0xaec8u;
#else
            constexpr uint32_t o2 = 0x9db4u, o3 = 0x9db0u, o5 = 0x9dbcu, o0 = 0x9db8u;
#endif
            put32(kSelf + o2, 0xfffffffdu);
            put32(kSelf + o3, 7u);
            put32(kSelf + o5, 0x80000001u);
            put32(kSelf + o0, 10u);
            GA2T_CHECK(C01552(gptr<void>(kSelf)) == static_cast<int32_t>(0x8000000fu));
            GA2T_CHECK(reg(ctx, 6) == 0xfffffffffffffffdull && reg(ctx, 3) == 0xffffffff80000008ull);
            GA2T_CHECK(reg(ctx, 5) == 0xffffffff80000001ull && reg(ctx, 2) == 0xffffffff8000000full);
            GA2T_CHECK(ctx.branch_pc == kAddr_C01552 + 0x38u && ctx.pc == 0x00123450u && !ctx.in_delay_slot);
        }

        void testC01554()
        {
            auto &ctx = entry(kAddr_C01554);
            setReg(ctx, 4, kSelf);
            ctx.f[12] = 2.25f;
            C01554(2.25f, gptr<void>(kSelf));
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t offset = 0x8b50u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t offset = 0x9dacu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t offset = 0x8b58u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t offset = 0xaec0u;
#else
            constexpr uint32_t offset = 0x9db0u;
#endif
            GA2T_CHECK(get32(kSelf + offset) == 300u);
            GA2T_CHECK(reg(ctx, 1) == 0x10000u + kSelf && reg(ctx, 3) == 3u && reg(ctx, 2) == 300u);
            uint32_t f0;
            std::memcpy(&f0, &ctx.f[0], 4);
            GA2T_CHECK(f0 == 3u && ctx.f[12] > 3.24f && ctx.f[12] < 3.25f);
            GA2T_CHECK(ctx.branch_pc == 0xdeadbeefu && ctx.pc == 0x00123450u);
        }

#if GA2_DISC_IS(EIGOU_1)
        void testAxlBits()
        {
            for (uint32_t bit = 1; bit <= 4; ++bit)
            {
                auto &ctx = entry(kAddr_C01594 + (bit - 1u) * 0x48u);
                setReg(ctx, 4, kTable);
                setReg(ctx, 5, 2u);
                put32(kTable + 0x9344u + 6u, 1u << (bit));
                uint32_t got = 0;
                switch (bit)
                {
                case 1:
                    got = C01594(gptr<void>(kTable), 2);
                    break;
                case 2:
                    got = C01595(gptr<void>(kTable), 2);
                    break;
                case 3:
                    got = C01596(gptr<void>(kTable), 2);
                    break;
                default:
                    got = C01597(gptr<void>(kTable), 2);
                    break;
                }
                GA2T_CHECK(got == 1u && reg(ctx, 2) == 1u);
                GA2T_CHECK(ctx.branch_pc == kAddr_C01594 + (bit - 1u) * 0x48u + 0x1cu);
                GA2T_CHECK(ctx.pc == 0x00123450u);
            }
            auto &invalid = entry(kAddr_C01594);
            setReg(invalid, 4, kTable);
            setReg(invalid, 5, 8u);
            GA2T_CHECK(C01594(gptr<void>(kTable), 8) == 0u && reg(invalid, 2) == 0u);
            GA2T_CHECK(invalid.branch_pc == kAddr_C01594 + 0x1cu);
        }
#endif

        void testC01601()
        {
            auto &early = entry(kAddr_C01601);
            setReg(early, 4, 0u);
            setReg(early, 5, 3u);
            GA2T_CHECK(C01601(0, 3) == -1 && reg(early, 4) == 3u);
            GA2T_CHECK(early.branch_pc == kAddr_C01601 + 4u);

            auto &likely = entry(kAddr_C01601);
            setReg(likely, 4, 2u);
            setReg(likely, 5, 0u);
            GA2T_CHECK(C01601(2, 0) == -1 && reg(likely, 4) == 0u);
            GA2T_CHECK(likely.branch_pc == kAddr_C01601 + 0x0cu);

            auto &valid = entry(kAddr_C01601);
            setReg(valid, 4, 2u);
            setReg(valid, 5, 3u);
            GA2T_CHECK(C01601(2, 3) == 5 && reg(valid, 4) == 1u && reg(valid, 5) == 0xffffffffffffffffull);
            GA2T_CHECK(valid.branch_pc == kAddr_C01601 + 0x2cu && reg(valid, 2) == 5u);

            auto &tooLarge = entry(kAddr_C01601);
            setReg(tooLarge, 4, 13u);
            setReg(tooLarge, 5, 4u);
            GA2T_CHECK(C01601(13, 4) == -1 && reg(tooLarge, 2) == 0xffffffffffffffffull);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC01997()
        {
            auto &ctx = entry(kAddr_C01997);
            setReg(ctx, 4, kSelf);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t offset = 0xc60u;
#else
            constexpr uint32_t offset = 0xb60u;
#endif
            put32(kSelf + offset, 0xffffffc0u);
            GA2T_CHECK(C01997(gptr<void>(kSelf)) == 1u && reg(ctx, 2) == 1u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C01997 + 8u);
        }
#endif

        void testC02000()
        {
            auto &ctx = entry(kAddr_C02000);
            setReg(ctx, 4, kSelf);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kSelf + 0xab4u, 4u);
            C02000(gptr<void>(kSelf));
            GA2T_CHECK(get32(kSelf + 0xab4u) == 3u && reg(ctx, 2) == 3u && reg(ctx, 3) == 5u && reg(ctx, 5) == 3u);
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t a = 0xd60u, b = 0xd6cu, c = 0xd54u, d = 0xd68u;
#else
            constexpr uint32_t a = 0xc60u, b = 0xc6cu, c = 0xc54u, d = 0xc68u;
#endif
            putFloat(kSelf + a, -3.5f);
            putFloat(kSelf + b, 8.25f);
            C02000(gptr<void>(kSelf));
            GA2T_CHECK(get32(kSelf + c) == 0xc0600000u && get32(kSelf + d) == 0x41040000u);
            GA2T_CHECK(ctx.f[0] == -3.5f && ctx.f[1] == 8.25f);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(ctx.branch_pc == kAddr_C02000 + 0x18u && ctx.pc == 0x00123450u);
#else
            GA2T_CHECK(ctx.branch_pc == kAddr_C02000 + 0x0cu && ctx.pc == 0x00123450u);
#endif
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testC02577()
        {
            auto &ctx = entry(kAddr_C02577);
            setReg(ctx, 4, kSelf);
            put32(kSelf + 0x60u, kTable);
            put32(kTable + 0xd4u, 0x80000001u);
            GA2T_CHECK(floatBits(C02577(gptr<void>(kSelf))) == 0x80000001u);
            GA2T_CHECK(reg(ctx, 2) == kTable && floatBits(ctx.f[0]) == 0x80000001u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C02577 + 4u);
            // readable path (not at the entry pc): the same float
            ctx.pc = 0x00123450u;
            GA2T_CHECK(floatBits(C02577(gptr<void>(kSelf))) == 0x80000001u);
        }
#endif

        void testFloatLeaves()
        {
            auto &a = entry(kAddr_C03526);
            setReg(a, 4, kSelf);
            putFloat(kSelf + 0x24u, 2.0f);
            putFloat(kSelf + 0x20u, 3.0f);
            put32(kSelf + 0x1cu, 0u);
            GA2T_CHECK(C03526(gptr<void>(kSelf)) == 1u && reg(a, 2) == 1u && reg(a, 3) == 0u);
            GA2T_CHECK((a.fcr31 & 0x800000u) == 0u && a.branch_pc == kAddr_C03526 + 0x10u);

            auto &b = entry(kAddr_C03526);
            setReg(b, 4, kSelf);
            putFloat(kSelf + 0x24u, -1.0f);
            putFloat(kSelf + 0x20u, 4.0f);
            put32(kSelf + 0x1cu, 0u);
            GA2T_CHECK(C03526(gptr<void>(kSelf)) == 0u && reg(b, 3) == 1u && (b.fcr31 & 0x800000u) != 0u);

            auto &c = entry(kAddr_C03527);
            setReg(c, 4, kSelf);
            putFloat(kSelf + 0x24u, -0.25f);
            GA2T_CHECK(C03527(gptr<void>(kSelf)) == 1u && reg(c, 2) == 1u && c.f[1] == -0.25f);
            GA2T_CHECK((c.fcr31 & 0x800000u) != 0u && c.branch_pc == kAddr_C03527 + 0x0cu);

            auto &d = entry(kAddr_C03527);
            setReg(d, 4, kSelf);
            putFloat(kSelf + 0x24u, 0.25f);
            GA2T_CHECK(C03527(gptr<void>(kSelf)) == 0u && reg(d, 2) == 0u && (d.fcr31 & 0x800000u) == 0u);
            GA2T_CHECK(d.branch_pc == kAddr_C03527 + 0x0cu);
        }

        void testC04013And15()
        {
            auto &yes = entry(kAddr_C04013);
            setReg(yes, 4, kSelf);
            put16(kSelf + 0xau, 2u);
            GA2T_CHECK(C04013(gptr<void>(kSelf)) == static_cast<int32_t>(kSelf + 0x20u));
            GA2T_CHECK(reg(yes, 4) == 2u && reg(yes, 3) == 0u && reg(yes, 2) == kSelf + 0x20u);
            GA2T_CHECK(yes.branch_pc == kAddr_C04013 + 0x14u);
            auto &no = entry(kAddr_C04013);
            setReg(no, 4, kSelf);
            put16(kSelf + 0xau, 3u);
            GA2T_CHECK(C04013(gptr<void>(kSelf)) == 0 && reg(no, 2) == 0u && reg(no, 3) == 1u);

            auto &one = entry(kAddr_C04015);
            setReg(one, 4, kSelf);
            put16(kSelf + 0xau, 1u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t half = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t half = 0x9eu;
#else
            constexpr uint32_t half = 0x5eu;
#endif
            put16(kSelf + half, static_cast<uint16_t>(-123));
            GA2T_CHECK(C04015(gptr<void>(kSelf)) == -123 &&
                       reg(one, 2) == static_cast<uint64_t>(static_cast<int64_t>(-123)));
            GA2T_CHECK(one.branch_pc == kAddr_C04015 + 0x30u);
            auto &small = entry(kAddr_C04015);
            setReg(small, 4, kSelf);
            put16(kSelf + 0xau, 3u);
            GA2T_CHECK(C04015(gptr<void>(kSelf)) == 1 && small.branch_pc == kAddr_C04015 + 0x24u);
            auto &zero = entry(kAddr_C04015);
            setReg(zero, 4, kSelf);
            put16(kSelf + 0xau, 4u);
            GA2T_CHECK(C04015(gptr<void>(kSelf)) == 0 && zero.branch_pc == kAddr_C04015 + 0x38u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testC07193()
        {
            auto &ctx = entry(kAddr_C07193);
            setReg(ctx, 4, kArray);
            setReg(ctx, 5, 2u);
            setReg(ctx, 6, kSelf + 0x100u);
            setReg(ctx, 7, kSelf + 0x104u);
            put32(kArray + 4u + 16u + 0x10u, 0x81234567u);
            put32(kArray + 4u + 16u + 0x14u, 0x76543210u);
            C07193(gptr<void>(kArray), 2u, gptr<uint32_t>(kSelf + 0x100u), gptr<uint32_t>(kSelf + 0x104u));
            GA2T_CHECK(get32(kSelf + 0x100u) == 0x81234567u && get32(kSelf + 0x104u) == 0x76543210u);
            GA2T_CHECK(reg(ctx, 2) == 0xffffffff81234567ull && reg(ctx, 3) == 0x76543210u &&
                       reg(ctx, 4) == kArray + 20u && reg(ctx, 5) == 1u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C07193 + 0x34u);

            auto &invalid = entry(kAddr_C07193);
            setReg(invalid, 4, kArray);
            setReg(invalid, 5, 4u);
            setReg(invalid, 6, kSelf + 0x100u);
            setReg(invalid, 7, kSelf + 0x104u);
            put32(kSelf + 0x100u, 1u);
            put32(kSelf + 0x104u, 2u);
            C07193(gptr<void>(kArray), 4u, gptr<uint32_t>(kSelf + 0x100u), gptr<uint32_t>(kSelf + 0x104u));
            GA2T_CHECK(get32(kSelf + 0x100u) == 0u && get32(kSelf + 0x104u) == 0u && reg(invalid, 2) == 32u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C07193 + 0x14u);
        }
#endif

#if GA2_DISC_IS(EIGOU_2)
        void testC07368()
        {
            auto &success = entry(kAddr_C07368);
            setReg(success, 4, kSelf);
            put32(kSelf, 0u);
            put32(kSelf + 4u, 0x41u);
            GA2T_CHECK(C07368(gptr<void>(kSelf)) == 0x27 && get32(kSelf + 4u) == 1u);
            GA2T_CHECK(reg(success, 2) == 0x27u && reg(success, 3) == 1u && reg(success, 5) == 0x41u);
            GA2T_CHECK(success.branch_pc == kAddr_C07368 + 0x24u);
            auto &failure = entry(kAddr_C07368);
            setReg(failure, 4, kSelf);
            put32(kSelf, 1u);
            put32(kSelf + 4u, 0x41u);
            GA2T_CHECK(C07368(gptr<void>(kSelf)) == -1 && get32(kSelf + 4u) == 0x41u);
            GA2T_CHECK(failure.branch_pc == kAddr_C07368 + 0x30u);
        }
#endif
    }

    int runShortB4Tests()
    {
        installArena();
        ::ga2::g_env.ctx = nullptr;
        const int before = counters().failures;
        testC01552();
        testC01554();
#if GA2_DISC_IS(EIGOU_1)
        testAxlBits();
#endif
        testC01601();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testC01997();
#endif
        testC02000();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testC02577();
#endif
        testFloatLeaves();
        testC04013And15();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testC07193();
#endif
#if GA2_DISC_IS(EIGOU_2)
        testC07368();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runShortB4Tests);
} // namespace tests
GA2_END_DISC_NS
