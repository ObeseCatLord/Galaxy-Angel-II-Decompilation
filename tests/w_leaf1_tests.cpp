// Art-free independent checks for the literal leaf1 instruction bodies.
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
        constexpr uint32_t kObj = 0x00900000u;
        uint32_t read32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        void write32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        void write64(uint32_t address, uint64_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        uint32_t floatBits(float value)
        {
            uint32_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }
        uint64_t low64(__m128i value) { return static_cast<uint64_t>(_mm_cvtsi128_si64(value)); }
        uint64_t high64(__m128i value)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(value, value)));
        }

        void testAddressLuiStores()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t off56 = 0x8b58u, off57 = 0x8b5cu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t off56 = 0x9db8u, off57 = 0x9db4u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t off56 = 0x8b60u, off57 = 0x8b64u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off56 = 0xaec4u, off57 = 0xaec8u;
#else
            constexpr uint32_t off56 = 0x9db8u, off57 = 0x9dbcu;
#endif
            auto &ctx56 = installContext();
            ctx56.pc = kAddr_Game_StoreWord_C01556;
            ctx56.branch_pc = 0xdecafbad;
            ctx56.r[1] = _mm_set_epi64x(0x123456789abcdef0ll, 0x0badf00d);
            Game_StoreWord_C01556(gptr<void>(kObj), 0xdeadbeefu);
            GA2T_CHECK(read32(kObj + off56) == 0xdeadbeefu);
            GA2T_CHECK(low64(ctx56.r[1]) == static_cast<int64_t>(static_cast<int32_t>(kObj + 0x10000u)));
            GA2T_CHECK(high64(ctx56.r[1]) == 0x123456789abcdef0ull);
            GA2T_CHECK(ctx56.branch_pc == 0xdecafbad);

            auto &ctx57 = installContext();
            ctx57.pc = kAddr_Game_StoreWord_C01557;
            ctx57.branch_pc = 0xdecafbad;
            Game_StoreWord_C01557(gptr<void>(kObj), 0x81234567u);
            GA2T_CHECK(read32(kObj + off57) == 0x81234567u);
            GA2T_CHECK(ctx57.branch_pc == 0xdecafbad);
#if GA2_DISC_IS(EIGOU_1)
            auto &ctx58 = installContext();
            ctx58.pc = kAddr_Game_StoreWord_C01558;
            ctx58.branch_pc = 0xdecafbad;
            Game_StoreWord_C01558(gptr<void>(kObj), 0x55667788u);
            GA2T_CHECK(read32(kObj + 0xaeccu) == 0x55667788u);
            GA2T_CHECK(ctx58.branch_pc == 0xdecafbad);
#endif
        }

        void testQuadwordLoadsAndStores()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t off = 0xa80u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t off = 0xb60u;
#else
            constexpr uint32_t off = 0xc60u;
#endif
            const uint32_t self = kObj + 3u;
            const uint32_t source = (self + off) & ~15u;
            const uint32_t out = (kObj + 0x507u) & ~15u;
            write64(source, 0x0123456789abcdefull);
            write64(source + 8u, 0xfedcba9876543210ull);
            std::memset(mem(out), 0xa5, 16);
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_CopyQuadwordToOutput_C02135;
            ctx.branch_pc = 0xdecafbad;
            Game_CopyQuadwordToOutput_C02135(gptr<void>(self), gptr<void>(kObj + 0x507u));
            GA2T_CHECK(read32(out) == 0x89abcdefu);
            GA2T_CHECK(read32(out + 4u) == 0x01234567u);
            GA2T_CHECK(read32(out + 8u) == 0x76543210u);
            GA2T_CHECK(read32(out + 12u) == 0xfedcba98u);
            GA2T_CHECK(low64(ctx.r[25]) == 0x0123456789abcdefull);
            GA2T_CHECK(high64(ctx.r[25]) == 0xfedcba9876543210ull);
            GA2T_CHECK(low64(ctx.r[4]) == static_cast<int64_t>(static_cast<int32_t>(self + off)));
            GA2T_CHECK(ctx.branch_pc == 0xdecafbad);

            const uint32_t input2 = (kObj + 0x903u) & ~15u;
            const uint32_t target2 = (kObj + 0x805u + 0x70u) & ~15u;
            write64(input2, 0x8877665544332211ull);
            write64(input2 + 8u, 0x1020304050607080ull);
            std::memset(mem(target2), 0x5a, 16);
            auto &ctx2 = installContext();
            ctx2.pc = kAddr_Game_CopyQuadwordToMember70_C02448;
            ctx2.branch_pc = 0xdecafbad;
            const uint32_t self2 = kObj + 0x805u;
            Game_CopyQuadwordToMember70_C02448(gptr<void>(self2), gptr<void>(kObj + 0x903u));
            GA2T_CHECK(read32(target2) == 0x44332211u && read32(target2 + 4u) == 0x88776655u);
            GA2T_CHECK(read32(target2 + 8u) == 0x50607080u && read32(target2 + 12u) == 0x10203040u);
            GA2T_CHECK(low64(ctx2.r[25]) == 0x8877665544332211ull);
            GA2T_CHECK(high64(ctx2.r[25]) == 0x1020304050607080ull);
            GA2T_CHECK(low64(ctx2.r[4]) == static_cast<int64_t>(static_cast<int32_t>(self2 + 0x70u)));
            GA2T_CHECK(ctx2.branch_pc == 0xdecafbad);
        }

        void testDelaySlotStore()
        {
            installArena();
            const uint32_t object = kObj + 0x600u;
            write32(kObj + 0x60u, object);
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_StoreWordViaPointer60_C02269;
            Game_StoreWordViaPointer60_C02269(gptr<void>(kObj), 0xa1b2c3d4u);
            GA2T_CHECK(read32(object + 0xe4u) == 0xa1b2c3d4u);
            GA2T_CHECK(low64(ctx.r[2]) == static_cast<int64_t>(static_cast<int32_t>(object)));
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreWordViaPointer60_C02269 + 4u);
        }

        void testStraightReturns()
        {
            installArena();
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_GetAddressPlus70_C02383;
            const auto address = Game_GetAddressPlus70_C02383(gptr<void>(kObj));
            GA2T_CHECK(address.addr == kObj + 0x70u);
            GA2T_CHECK(low64(ctx.r[2]) == kObj + 0x70u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetAddressPlus70_C02383);

            ctx = R5900Context{};
            ::ga2::g_env.ctx = &ctx;
            ctx.pc = kAddr_Game_GetConstantFloat_C02384;
            ctx.branch_pc = 0xdecafbad;
            const float constant = Game_GetConstantFloat_C02384();
            GA2T_CHECK(floatBits(constant) == 0x418d6b84u && floatBits(ctx.f[0]) == 0x418d6b84u);
            GA2T_CHECK(low64(ctx.r[1]) == 0x418d6b84u);
            GA2T_CHECK(ctx.branch_pc == 0xdecafbad);

            ctx = R5900Context{};
            ::ga2::g_env.ctx = &ctx;
            ctx.pc = kAddr_Game_Empty_C03366;
            ctx.branch_pc = 0xdecafbad;
            Game_Empty_C03366();
            GA2T_CHECK(ctx.branch_pc == 0xdecafbad);
        }

        void testFloatPairAndPredicate()
        {
            installArena();
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_StoreFloatPair68_C03389;
            Game_StoreFloatPair68_C03389(gptr<void>(kObj), 1.25f, -2.5f);
            GA2T_CHECK(read32(kObj + 0x68u) == 0x3fa00000u);
            GA2T_CHECK(read32(kObj + 0x6cu) == 0xc0200000u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreFloatPair68_C03389 + 4u);

            const int32_t cases[] = {0, 1, -1, static_cast<int32_t>(0x80000000u)};
            const uint32_t expects[] = {0u, 1u, 1u, 1u};
            for (unsigned i = 0; i < 4; ++i)
            {
                installArena();
                write32(kObj + 0x1cu, static_cast<uint32_t>(cases[i]));
                auto &call = installContext();
                call.pc = kAddr_AdvMode_CMatEffect_vfn_2;
                const uint32_t result = AdvMode_CMatEffect_vfn_2(gptr<void>(kObj));
                GA2T_CHECK(result == expects[i]);
                GA2T_CHECK(low64(call.r[2]) == expects[i]);
                GA2T_CHECK(call.branch_pc == kAddr_AdvMode_CMatEffect_vfn_2 + 4u);
            }
        }

        void testFloatLoads()
        {
            installArena();
            write32(kObj + 4u, 0xc2480000u);
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_GetFloat4_C03693;
            const float first = Game_GetFloat4_C03693(gptr<void>(kObj));
            GA2T_CHECK(floatBits(first) == 0xc2480000u && floatBits(ctx.f[0]) == 0xc2480000u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetFloat4_C03693);
        }

        void testLodModelGetters()
        {
            installArena();
            write32(kObj + 4u, 0xfffffff0u);
            auto &ctx = installContext();
            ctx.pc = kAddr_CLODModel_vfn_10;
            GA2T_CHECK(CLODModel_vfn_10(gptr<void>(kObj)).addr == 0x60u);
            GA2T_CHECK(low64(ctx.r[2]) == 0x60u && ctx.branch_pc == kAddr_CLODModel_vfn_10 + 4u);

            write32(kObj + 4u, 0xfffffff0u);
            ctx.pc = kAddr_CLODModel_vfn_11;
            GA2T_CHECK(CLODModel_vfn_11(gptr<void>(kObj)).addr == 0x70u);
            GA2T_CHECK(low64(ctx.r[2]) == 0x70u && ctx.branch_pc == kAddr_CLODModel_vfn_11 + 4u);

            write32(kObj + 4u, 0xfffffff0u);
            ctx.pc = kAddr_CLODModel_vfn_19;
            GA2T_CHECK(CLODModel_vfn_19(gptr<void>(kObj)).addr == 0xe4u);
            GA2T_CHECK(low64(ctx.r[2]) == 0xe4u && ctx.branch_pc == kAddr_CLODModel_vfn_19 + 4u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testNestedFloatLoad()
        {
            installArena();
            const uint32_t object = kObj + 0x1000u;
            write32(kObj + 0x60u, object);
            write32(object + 0xd4u, 0x41200000u);
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_GetFloatD4ThroughPointer60_C07012;
            const float result = Game_GetFloatD4ThroughPointer60_C07012(gptr<void>(kObj));
            GA2T_CHECK(floatBits(result) == 0x41200000u && floatBits(ctx.f[0]) == 0x41200000u);
            GA2T_CHECK(low64(ctx.r[2]) == object);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetFloatD4ThroughPointer60_C07012 + 4u);
        }
#endif
    }

    int runWLeaf1Tests()
    {
        testAddressLuiStores();
        testQuadwordLoadsAndStores();
        testDelaySlotStore();
        testStraightReturns();
        testFloatPairAndPredicate();
        testFloatLoads();
        testLodModelGetters();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testNestedFloatLoad();
#endif
        return 0;
    }
    GA2T_REGISTER(runWLeaf1Tests);
}
GA2_END_DISC_NS
