// Art-free independent checks for milestone-b1 standalone leaf translations.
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
        constexpr uint32_t kObj = 0x00100000u;
        uint32_t read32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), 4u);
            return value;
        }
        void write32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, 4u);
        }
        void write16(uint32_t address, uint16_t value)
        {
            std::memcpy(mem(address), &value, 2u);
        }
        void writeFloat(uint32_t address, float value)
        {
            std::memcpy(mem(address), &value, 4u);
        }
        uint64_t low64(__m128i value)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(value));
        }
        float readFloat(uint32_t address)
        {
            float value;
            std::memcpy(&value, mem(address), 4u);
            return value;
        }

        void testSceneBytesAndBit()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installArena();
            auto &store = installContext();
            store.pc = kAddr_Game_InitializeSceneBytes_C01567;
            Game_InitializeSceneBytes_C01567(gptr<void>(kObj));
            GA2T_CHECK(mem(kObj)[7] == 3u && mem(kObj)[3] == 1u && mem(kObj)[2] == 1u);
            GA2T_CHECK(mem(kObj)[4] == 3u && mem(kObj)[5] == 3u && mem(kObj)[6] == 3u);
            GA2T_CHECK(low64(store.r[2]) == 3u && low64(store.r[3]) == 1u);
            GA2T_CHECK(store.branch_pc == kAddr_Game_InitializeSceneBytes_C01567 + 0x1cu);
#endif
            installArena();
            const uint32_t bits = kObj + 0x100u;
            write32(bits + 8u + 4u, 1u << 5);
            auto &hit = installContext();
            hit.pc = kAddr_Game_TestIndexedBit_C01572;
            GA2T_CHECK(Game_TestIndexedBit_C01572(gptr<void>(bits), 0x25u) == 1u);
            GA2T_CHECK(low64(hit.r[2]) == 1u);
            GA2T_CHECK(low64(hit.r[5]) == 1u && low64(hit.r[1]) == 0u);
            GA2T_CHECK(hit.branch_pc == kAddr_Game_TestIndexedBit_C01572 + 0x20u);

            auto &miss = installContext();
            miss.pc = kAddr_Game_TestIndexedBit_C01572;
            GA2T_CHECK(Game_TestIndexedBit_C01572(gptr<void>(bits), UINT64_C(0xffffffffffffffff)) == 0u);
            GA2T_CHECK(low64(miss.r[2]) == 0u);
            GA2T_CHECK(low64(miss.r[5]) == 0u && low64(miss.r[1]) == 0u);
            GA2T_CHECK(low64(miss.r[6]) == UINT64_MAX);
        }

        void testEmptyAndConditionalLinks()
        {
            installArena();
            auto &empty = installContext();
            empty.pc = kAddr_Game_Empty_C01863;
            empty.branch_pc = 0xdecafbad;
            Game_Empty_C01863();
            GA2T_CHECK(empty.branch_pc == 0xdecafbad);

            constexpr uint32_t candidate = kObj + 0x1000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t active = 0x364u, count = 0x1d0u, target = 0x2fcu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t active = 0x3ecu, count = 0x208u, target = 0x360u;
#else
            constexpr uint32_t active = 0x3bcu, count = 0x204u, target = 0x340u;
#endif
            write32(candidate + active, 1u);
            write32(candidate + count, 2u);
            auto &link = installContext();
            link.pc = kAddr_Game_LinkPositiveResource_C01934;
            Game_LinkPositiveResource_C01934(gptr<void>(kObj), gptr<void>(candidate));
            GA2T_CHECK(read32(kObj + target) == candidate);
            GA2T_CHECK(link.branch_pc == kAddr_Game_LinkPositiveResource_C01934 + 0x18u);

            write32(candidate + count, 0xffffffffu);
            auto &negative = installContext();
            negative.pc = kAddr_Game_LinkPositiveResourceNext_C01935;
            negative.branch_pc = 0xdecafbad;
            Game_LinkPositiveResourceNext_C01935(gptr<void>(kObj), gptr<void>(candidate));
            GA2T_CHECK(read32(kObj + target + 4u) == 0u);
            GA2T_CHECK(negative.branch_pc == 0xdecafbad);

            auto &nullCandidate = installContext();
            nullCandidate.pc = kAddr_Game_LinkPositiveResource_C01934;
            nullCandidate.branch_pc = 0xdecafbad;
            Game_LinkPositiveResource_C01934(gptr<void>(kObj), gptr<void>(0u));
            GA2T_CHECK(nullCandidate.branch_pc == 0xdecafbad);
        }

        void testModeFloatCopiesAndInitializers()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t selector = GA2_DISC_IS(EIGOU_1) ? 0x14u : 0xau;
            constexpr uint32_t recordOff = GA2_DISC_IS(EIGOU_1) ? 0x790u : 0x6b0u;
            installArena();
            write32(kObj + 0x16cu, selector);
            writeFloat(kObj + recordOff + 0x50u, -2.25f);
            writeFloat(kObj + recordOff + 0x54u, 9.5f);
            auto &copy = installContext();
            copy.pc = kAddr_Game_CopySelectedFloatPair_C02219;
            Game_CopySelectedFloatPair_C02219(gptr<void>(kObj), gptr<void>(kObj + 0x300u), gptr<void>(kObj + 0x304u));
            GA2T_CHECK(readFloat(kObj + 0x300u) == -2.25f);
            GA2T_CHECK(readFloat(kObj + 0x304u) == 9.5f);
            GA2T_CHECK(copy.branch_pc == kAddr_Game_CopySelectedFloatPair_C02219 + 8u);
            write32(kObj + 0x16cu, 0u);
            write32(kObj + 0x300u, 0xdeadbeefu);
            Game_CopySelectedFloatPair_C02219(gptr<void>(kObj), gptr<void>(kObj + 0x300u), gptr<void>(kObj + 0x304u));
            GA2T_CHECK(read32(kObj + 0x300u) == 0xdeadbeefu);
#endif
            installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t f0 = 0xa8u, f1 = 0xacu, enabled = 0xbcu;
#else
            constexpr uint32_t f0 = 0xe8u, f1 = 0xecu, enabled = 0xfcu;
#endif
            auto &init = installContext();
            init.pc = kAddr_Game_InitializeHalfScale_C02382;
            Game_InitializeHalfScale_C02382(gptr<void>(kObj));
            GA2T_CHECK(read32(kObj + f0) == 0x3f000000u && read32(kObj + f1) == 0x3f000000u);
            GA2T_CHECK(read32(kObj + enabled) == 1u);
            GA2T_CHECK(init.branch_pc == kAddr_Game_InitializeHalfScale_C02382 + 0x18u);
            Game_InitializeHalfScaleNext_C02386(gptr<void>(kObj + 0x100u));
            GA2T_CHECK(read32(kObj + 0x100u + enabled) == 1u);
        }

        void testCompareClearAndGlobalStores()
        {
            installArena();
            writeFloat(kObj + 0x80u, 2.0f);
            writeFloat(kObj + 0x84u, 1.0f);
            auto &less = installContext();
            less.pc = kAddr_Game_IsSecondFloatLess_C03390;
            GA2T_CHECK(Game_IsSecondFloatLess_C03390(gptr<void>(kObj)) == 1u);
            GA2T_CHECK((less.fcr31 & 0x800000u) != 0u);
            GA2T_CHECK(less.branch_pc == kAddr_Game_IsSecondFloatLess_C03390 + 0x0cu);
            writeFloat(kObj + 0x84u, 3.0f);
            auto &notLess = installContext();
            notLess.pc = kAddr_Game_IsSecondFloatLess_C03390;
            GA2T_CHECK(Game_IsSecondFloatLess_C03390(gptr<void>(kObj)) == 0u);
            GA2T_CHECK((notLess.fcr31 & 0x800000u) == 0u);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t pairOff = 0x80u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t pairOff = 0x90u;
#else
            constexpr uint32_t pairOff = 0xb0u;
#endif
            Game_ClearIndexedPair_C03455(gptr<void>(kObj), 3);
            GA2T_CHECK(read32(kObj + pairOff + 24u) == 0xffffffffu);
            GA2T_CHECK(read32(kObj + pairOff + 28u) == 0u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x002f8158u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t global = 0x002eb108u;
#else
            constexpr uint32_t global = 0x002ea058u;
#endif
            auto &globalCtx = installContext();
            globalCtx.pc = kAddr_Game_StoreGlobalArgument_C03583;
            Game_StoreGlobalArgument_C03583(0x89abcdefu);
            GA2T_CHECK(read32(global) == 0x89abcdefu);
            GA2T_CHECK(globalCtx.branch_pc == kAddr_Game_StoreGlobalArgument_C03583 + 4u);
#endif
        }

        void testSimpleFloatAndHalfwordLeaves()
        {
            installArena();
            auto &init = installContext();
            init.pc = kAddr_Game_InitializeFloatQuad_C03873;
            Game_InitializeFloatQuad_C03873(gptr<void>(kObj));
            GA2T_CHECK(read32(kObj + 0x110u) == 0u && read32(kObj + 0x114u) == 0u);
            GA2T_CHECK(read32(kObj + 0x118u) == 0u && read32(kObj + 0x11cu) == 0x3f800000u);
            GA2T_CHECK(init.branch_pc == kAddr_Game_InitializeFloatQuad_C03873 + 0x14u);

            write16(kObj + 0x0au, 1u);
            auto &match = installContext();
            match.pc = kAddr_Game_GetAddressWhenHalfwordOne_C04012;
            GA2T_CHECK(Game_GetAddressWhenHalfwordOne_C04012(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x20u));
            GA2T_CHECK(low64(match.r[3]) == 0u &&
                       match.branch_pc == kAddr_Game_GetAddressWhenHalfwordOne_C04012 + 0x14u);
            write16(kObj + 0x0au, 2u);
            GA2T_CHECK(Game_GetAddressWhenHalfwordOne_C04012(gptr<void>(kObj)) == 0);

            write32(kObj + 0x70u, 0xfffffffeu);
            auto &bit = installContext();
            bit.pc = kAddr_Game_GetBitZeroAt70_C04121;
            GA2T_CHECK(Game_GetBitZeroAt70_C04121(gptr<void>(kObj)) == 0u);
            GA2T_CHECK(bit.branch_pc == kAddr_Game_GetBitZeroAt70_C04121 + 4u);
            write32(kObj + 0x70u, 0xffffffffu);
            GA2T_CHECK(Game_GetBitZeroAt70_C04121(gptr<void>(kObj)) == 1u);

            auto &idx = installContext();
            idx.pc = kAddr_Game_StoreModeAndIndex_C04124;
            idx.r[5] = _mm_set_epi64x(0, 5);
            Game_StoreModeAndIndex_C04124(gptr<void>(kObj), 5u, 0xaabbccddu);
            GA2T_CHECK(read32(kObj + 0x80u) == 0xaabbccddu && read32(kObj + 0x7cu) == 5u);
            GA2T_CHECK(low64(idx.r[5]) == 5u);
            GA2T_CHECK(idx.branch_pc == kAddr_Game_StoreModeAndIndex_C04124 + 0x0cu);
            auto &badIdx = installContext();
            badIdx.pc = kAddr_Game_StoreModeAndIndex_C04124;
            Game_StoreModeAndIndex_C04124(gptr<void>(kObj), 0x100000000ull, 7u);
            GA2T_CHECK(read32(kObj + 0x7cu) == 0u && low64(badIdx.r[5]) == 0u);
        }

        void testBoundedFloatPaths()
        {
            installArena();
            write32(kObj + 4u, 0xffffffffu);
            writeFloat(kObj + 8u, 1.0f);
            auto &negative = installContext();
            negative.pc = kAddr_Game_AdvanceBoundedFloat_C04181;
            negative.branch_pc = 0xdecafbad;
            negative.f[0] = 17.0f;
            Game_AdvanceBoundedFloat_C04181(gptr<void>(kObj), 2.0f);
            GA2T_CHECK(readFloat(kObj + 8u) == 1.0f);
            GA2T_CHECK(negative.branch_pc == 0xdecafbad && negative.f[0] == 17.0f);

            write32(kObj + 4u, 0u);
            write32(kObj, 0u);
            writeFloat(kObj + 8u, 4.0f);
            writeFloat(kObj + 0xcu, 3.0f);
            auto &already = installContext();
            already.pc = kAddr_Game_AdvanceBoundedFloat_C04181;
            Game_AdvanceBoundedFloat_C04181(gptr<void>(kObj), 1.0f);
            GA2T_CHECK(read32(kObj) == 1u && readFloat(kObj + 8u) == 4.0f);
            GA2T_CHECK(already.branch_pc == kAddr_Game_AdvanceBoundedFloat_C04181 + 0x18u);

            write32(kObj, 0u);
            writeFloat(kObj + 8u, 1.0f);
            writeFloat(kObj + 0xcu, 5.0f);
            auto &below = installContext();
            below.pc = kAddr_Game_AdvanceBoundedFloat_C04181;
            Game_AdvanceBoundedFloat_C04181(gptr<void>(kObj), 1.0f);
            GA2T_CHECK(readFloat(kObj + 8u) == 2.0f && read32(kObj) == 0u);
            GA2T_CHECK(low64(below.r[2]) == 0u);
            GA2T_CHECK(below.branch_pc == kAddr_Game_AdvanceBoundedFloat_C04181 + 0x28u);

            write32(kObj, 0u);
            writeFloat(kObj + 8u, 4.0f);
            writeFloat(kObj + 0xcu, 5.0f);
            auto &clamp = installContext();
            clamp.pc = kAddr_Game_AdvanceBoundedFloat_C04181;
            Game_AdvanceBoundedFloat_C04181(gptr<void>(kObj), 2.0f);
            GA2T_CHECK(readFloat(kObj + 8u) == 5.0f && read32(kObj) == 0u);
            GA2T_CHECK(clamp.branch_pc == kAddr_Game_AdvanceBoundedFloat_C04181 + 0x30u);
        }

        void testIndexedAndByteLookups()
        {
            installArena();
#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t fallback = 3u;
#else
            constexpr uint32_t fallback = 4u;
#endif
            write32(kObj + 0x10u, 1u);
            write32(kObj + 12u, 0x80000001u);
            auto &indexed = installContext();
            indexed.pc = kAddr_Game_GetIndexedWordOrFallback_C06759;
            GA2T_CHECK(static_cast<uint32_t>(Game_GetIndexedWordOrFallback_C06759(gptr<void>(kObj))) == 0x80000001u);
            GA2T_CHECK(low64(indexed.r[3]) == kObj + 4u);
            GA2T_CHECK(indexed.branch_pc == kAddr_Game_GetIndexedWordOrFallback_C06759 + 0x10u);
            write32(kObj + 0x10u, 0xffffffffu);
            auto &negative = installContext();
            negative.pc = kAddr_Game_GetIndexedWordOrFallback_C06759;
            GA2T_CHECK(static_cast<uint32_t>(Game_GetIndexedWordOrFallback_C06759(gptr<void>(kObj))) == fallback);
            GA2T_CHECK(low64(negative.r[3]) == UINT64_C(0xfffffffffffffffc));
            GA2T_CHECK(negative.branch_pc == kAddr_Game_GetIndexedWordOrFallback_C06759 + 0x18u);
#endif

#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t delta1 = 0x761bu, delta2 = 0x761au;
            constexpr int32_t mappedIndex = 6;
#else
            constexpr uint32_t delta1 = 0x7aabu, delta2 = 0x7aaau;
            constexpr int32_t mappedIndex = 8;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr int32_t lower = 6;
#else
            constexpr int32_t lower = 8;
#endif
            const uint32_t table1 = 0x10000u + kObj + static_cast<uint32_t>(mappedIndex) * 3u - delta1;
            const uint32_t table2 = 0x10000u + kObj + static_cast<uint32_t>(mappedIndex) * 3u - delta2;
            const uint32_t direct1 = 0x10000u + kObj - delta1;
            const uint32_t direct2 = 0x10000u + kObj - delta2;
            mem(direct1)[0] = 0x81u;
            mem(direct2)[0] = 0x82u;
            mem(table1)[0] = 0x80u;
            mem(table2)[0] = 0x7fu;
            auto &directByte = installContext();
            directByte.pc = kAddr_Game_GetSelectedByte_C06801;
            GA2T_CHECK(Game_GetSelectedByte_C06801(gptr<void>(kObj), 0) == -127);
            GA2T_CHECK(low64(directByte.r[5]) == 0u && low64(directByte.r[3]) == kObj);
            auto &byte1 = installContext();
            byte1.pc = kAddr_Game_GetSelectedByte_C06801;
            GA2T_CHECK(Game_GetSelectedByte_C06801(gptr<void>(kObj), 0x33) == -128);
            GA2T_CHECK(byte1.branch_pc == kAddr_Game_GetSelectedByte_C06801 + 0x20u);
            auto &byte2 = installContext();
            byte2.pc = kAddr_Game_GetSelectedByteNext_C06802;
            GA2T_CHECK(Game_GetSelectedByteNext_C06802(gptr<void>(kObj), 0x33) == 127);
            GA2T_CHECK(byte2.branch_pc == kAddr_Game_GetSelectedByteNext_C06802 + 0x20u);
            auto &outside = installContext();
            outside.pc = kAddr_Game_GetSelectedByte_C06801;
            GA2T_CHECK(Game_GetSelectedByte_C06801(gptr<void>(kObj), lower) == 0);
            GA2T_CHECK(low64(outside.r[5]) == UINT64_MAX);
#endif
        }

        void testCounterAndGlobalState()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            installArena();
            write32(kObj + 0xab4u, 4u);
            auto &increment = installContext();
            increment.pc = kAddr_Game_IncrementCounterUnlessFive_C06869;
            Game_IncrementCounterUnlessFive_C06869(gptr<void>(kObj));
            GA2T_CHECK(read32(kObj + 0xab4u) == 5u);
            GA2T_CHECK(low64(increment.r[2]) == 5u &&
                       increment.branch_pc == kAddr_Game_IncrementCounterUnlessFive_C06869 + 0x18u);
            write32(kObj + 0xab4u, 5u);
            Game_IncrementCounterUnlessFive_C06869(gptr<void>(kObj));
            GA2T_CHECK(read32(kObj + 0xab4u) == 5u);
#endif
        }
    }

    int runWShortB1Tests()
    {
        testSceneBytesAndBit();
        testEmptyAndConditionalLinks();
        testModeFloatCopiesAndInitializers();
        testCompareClearAndGlobalStores();
        testSimpleFloatAndHalfwordLeaves();
        testBoundedFloatPaths();
        testIndexedAndByteLookups();
        testCounterAndGlobalState();
        return 0;
    }
    GA2T_REGISTER(runWShortB1Tests);
}
GA2_END_DISC_NS
