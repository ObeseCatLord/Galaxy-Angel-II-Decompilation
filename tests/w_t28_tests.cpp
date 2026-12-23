// Synthetic coverage for the simple Wave 7 stores and flag branches.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/data_addr_n5_b.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObj = 0x00800000;
        uint32_t rd(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void wordPair()
        {
            installArena();
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_SetWordPair_C01501;
            Game_SetWordPair_C01501(gptr<void>(kObj), 0x11223344, 0x55667788);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(rd(kObj + 0xB4) == 0x55667788 && rd(kObj + 0xB0) == 0x11223344);
#else
            GA2T_CHECK(rd(kObj + 0x1A4) == 0x55667788 && rd(kObj + 0x1A0) == 0x11223344);
#endif
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_SetWordPair_C01501 + 4u);
            ctx.pc = 0;
            ctx.branch_pc = 0x12345678u;
            Game_SetWordPair_C01501(gptr<void>(kObj), 0, 0);
            GA2T_CHECK(ctx.branch_pc == 0x12345678u);
        }
        void memberStores()
        {
            installArena();
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_SetWordMember_C01697;
            ctx.r[2] = _mm_set_epi64x(0, 0x1234);
            Game_SetWordMember_C01697(gptr<void>(kObj), 0xdeadbeef);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(rd(kObj + 0x454) == 0xdeadbeef);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(rd(kObj + 0x4F4) == 0xdeadbeef);
#else
            GA2T_CHECK(rd(kObj + 0x44C) == 0xdeadbeef);
#endif
            GA2T_CHECK(ctx.branch_pc == ctx.pc && _mm_cvtsi128_si64(ctx.r[2]) == 0x1234);
            ctx.pc = kAddr_CSLGMapViewManager_vfn_7_C06491;
            wr(kObj + 4, 0xffffffffu);
            CSLGMapViewManager_vfn_7_C06491(gptr<void>(kObj));
            GA2T_CHECK(rd(kObj + 4) == 0 && ctx.branch_pc == ctx.pc);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == 0x1234);
            ctx.pc = kAddr_Game_StoreFloatConstants_C02717;
            Game_StoreFloatConstants_C02717(gptr<void>(kObj));
            GA2T_CHECK(rd(kObj) == 0x4016CBE3 && rd(kObj + 4) == 0xBF490FDA && rd(kObj + 8) == 0x40200000);
            GA2T_CHECK(ctx.branch_pc == ctx.pc + 0x28u && _mm_cvtsi128_si64(ctx.r[1]) == 0x40200000);
            ctx.pc = kAddr_Game_StoreConvertedWords_C02280;
            Game_StoreConvertedWords_C02280(gptr<void>(kObj), -7, 12345);
            GA2T_CHECK(rd(kObj + 0x7c) == 0xc0e00000u && rd(kObj + 0x80) == 0x4640e400u);
            GA2T_CHECK(ctx.f[0] == -7.0f && ctx.f[1] == 12345.0f);
            GA2T_CHECK(ctx.branch_pc == ctx.pc + 0x18u && _mm_cvtsi128_si64(ctx.r[4]) == kObj + 0x60);
            ctx.pc = 0;
        }
        void mapAndBlend()
        {
            installArena();
            constexpr uint32_t obj = 0x00820000, halves = 0x00830000, blend = 0x00850000;
            wr(kObj, obj); wr(obj + 8, halves);
            uint16_t h0 = 0x12, h1 = 0x34, h2 = 0x56;
            std::memcpy(mem(halves + 2), &h0, 2); std::memcpy(mem(halves + 4), &h1, 2); std::memcpy(mem(halves + 6), &h2, 2);
            // Both lookups use obj+8 as their table base: halfwords are at +2/+4/+6,
            // and Common_GetTableFloat(self, 1) reads the float at +4+(1*4) = +8.
            float t = 0.25f; std::memcpy(mem(halves + 8), &t, 4);
            wr(kData_GlobalColorObject_C02885, blend);
            GA2T_CHECK(Game_SetColorBlendFromTable_C02885(gptr<void>(kObj)) == 0);
            GA2T_CHECK(rd(blend) == 1 && rd(blend + 4) == 1 && rd(blend + 8) == 0x80123456 && rd(blend + 0x10) == 0);
            float actualT; std::memcpy(&actualT, mem(blend + 0xC), 4);
            GA2T_CHECK(actualT == 0.25f);
            const uint32_t ptr = Game_InitializeMapViewManager_C02565(gptr<void>(kObj));
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t expected = 0x2D58B8;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t expected = 0x2F2090;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t expected = 0x2D7400;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t expected = 0x3002D0;
#else
            constexpr uint32_t expected = 0x2F3150;
#endif
            GA2T_CHECK(ptr == expected && rd(kObj) == expected);
            GA2T_CHECK(rd(kObj + 4) == 0 && rd(kObj + 0x28) == 0 && rd(kObj + 0x30) == 1);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(rd(kObj + 0x34) == 0xB && rd(kObj + 0x38) == 0xB && rd(kObj + 0x3C) == 0x3F800000);
#else
            GA2T_CHECK(rd(kObj + 0x34) == 0 && rd(kObj + 0x38) == 0x3F800000);
#endif
        }
        void smallStores()
        {
            installArena();
            Game_SetWordPair_C01501(gptr<void>(kObj), 0x11223344, 0x55667788);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(rd(kObj + 0xB4) == 0x55667788 && rd(kObj + 0xB0) == 0x11223344);
#else
            GA2T_CHECK(rd(kObj + 0x1A4) == 0x55667788 && rd(kObj + 0x1A0) == 0x11223344);
#endif
            Game_SetWordMember_C01697(gptr<void>(kObj), 0xdeadbeef);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(rd(kObj + 0x454) == 0xdeadbeef);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(rd(kObj + 0x4F4) == 0xdeadbeef);
#else
            GA2T_CHECK(rd(kObj + 0x44C) == 0xdeadbeef);
#endif
            Game_ResetWordPairs_C01825(gptr<void>(kObj));
            for (uint32_t i = 0; i < 16; ++i) GA2T_CHECK(rd(kObj + 0x78 - i * 8) == 0xfffffffe);
            GA2T_CHECK(rd(kObj + 0x84) == 0 && rd(kObj + 0x80) == 0);
            CSLGMapViewManager_vfn_7_C06491(gptr<void>(kObj));
            GA2T_CHECK(rd(kObj + 4) == 0);
            std::memset(mem(kObj), 0xA5, 0x140);
            GA2T_CHECK(Game_ClearBlock100And20_C01604(gptr<void>(kObj)).addr == kObj + 0x100);
            GA2T_CHECK(R8(kObj) == 0 && R8(kObj + 0xFF) == 0 && R8(kObj + 0x100) == 0 && R8(kObj + 0x11F) == 0);
            GA2T_CHECK(R8(kObj + 0x120) == 0xA5);
            Game_StoreFloatConstants_C02717(gptr<void>(kObj));
            GA2T_CHECK(rd(kObj) == 0x4016CBE3 && rd(kObj + 4) == 0xBF490FDA && rd(kObj + 8) == 0x40200000);
        }
        void flagStores()
        {
            installArena();
            wr(kObj + 0x16B0, 0xffffffff); wr(kObj + 0x16A8, 0xabcdef01);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(kObj), 0x100000000LL);
            GA2T_CHECK(rd(kObj + 0x16B0) == 0 && rd(kObj + 0x16A8) == 0xabcdef01);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(kObj), 0);
            GA2T_CHECK(rd(kObj + 0x16B0) == 0 && rd(kObj + 0x16A8) == 0);
            wr(kObj + 0x48, 0x12345678);
            Game_SetBit0OfWord48_C03657(gptr<void>(kObj), 0x100000000LL);
            GA2T_CHECK(rd(kObj + 0x48) == 0x12345679);
            Game_SetBit0OfWord48_C03657(gptr<void>(kObj), 0);
            GA2T_CHECK(rd(kObj + 0x48) == 0x12345678);
        }
        void bitArray()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t base = 0x88;
            constexpr uint64_t limit = 0x80;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t base = 0x48;
            constexpr uint64_t limit = 0x60;
#else
            constexpr uint32_t base = 0x28;
            constexpr uint64_t limit = 0x60;
#endif
            const uint64_t indices[] = {0u, 31u, 32u, limit - 1};
            for (uint64_t index : indices)
            {
                const uint32_t off = base + static_cast<uint32_t>(index >> 5) * 4;
                wr(kObj + off, 0x80000001u);
                const uint32_t bit = 1u << (static_cast<uint32_t>(index) & 31u);
                const uint32_t set = 0x80000001u | bit;
                Game_SetOrClearFlagBit_C01573(gptr<void>(kObj), index, 0x100000000LL);
                GA2T_CHECK(rd(kObj + off) == set);
                const uint32_t cleared = set & ~bit;
                Game_SetOrClearFlagBit_C01573(gptr<void>(kObj), index, 0);
                GA2T_CHECK(rd(kObj + off) == cleared);
            }
            const uint32_t preserved = rd(kObj + base);
            Game_SetOrClearFlagBit_C01573(gptr<void>(kObj), 0x100000060ull, 1);
            GA2T_CHECK(rd(kObj + base) == preserved);
            Game_SetOrClearFlagBit_C01573(gptr<void>(kObj), UINT64_MAX, 0);
            GA2T_CHECK(rd(kObj + base) == preserved);
        }
        void floats()
        {
            installArena();
            Game_StoreConvertedWords_C02280(gptr<void>(kObj), -7, 12345);
            float a, b; std::memcpy(&a, mem(kObj + 0x7c), 4); std::memcpy(&b, mem(kObj + 0x80), 4);
            GA2T_CHECK(a == -7.0f && b == 12345.0f);
        }
        void cgFlagsAndString()
        {
            installArena();
            constexpr uint32_t mgr = 0x00810000, obj = 0x00820000;
            wr(kObj, mgr); wr(kObj + 4, obj); wr(kObj + 8, 0);
            wr(obj + 0x10, 0);
            GA2T_CHECK(Game_TestTwoCgFlags_C03738(gptr<void>(kObj)) == 0);
            wr(obj + 0x10, 1);
            GA2T_CHECK(Game_TestTwoCgFlags_C03738(gptr<void>(kObj)) == 1);
            wr(obj + 0x10, 2);
            GA2T_CHECK(Game_TestTwoCgFlags_C03738(gptr<void>(kObj)) == 1);
            wr(kObj + 8, 1);
            GA2T_CHECK(Game_TestTwoCgFlags_C03738(gptr<void>(kObj)) == 1);

            GA2T_CHECK(Game_SetMaterialName_C04057(gptr<void>(kObj), 0x1234, 0x5678, 0) == 1);
            GA2T_CHECK(rd(kObj + 0x54) == 0x1234 && rd(kObj + 0x58) == 0x5678 && R8(kObj + 0x5C) == 0);
            const char s[] = "mira-test";
            std::memcpy(mem(kObj + 0x2000), s, sizeof(s));
            GA2T_CHECK(Game_SetMaterialName_C04057(gptr<void>(kObj), 9, 10, kObj + 0x2000) == 1);
            GA2T_CHECK(std::memcmp(mem(kObj + 0x5C), s, sizeof(s)) == 0 && R8(kObj + 0x9B) == 0);
            GA2T_CHECK(rd(kObj + 0x54) == 9 && rd(kObj + 0x58) == 10);
        }
        void eventHandlers()
        {
            installArena();
#if !GA2_DISC_IS(ZETTAI)
            wr(kData_GlobalEventClear_C01439, 0xABCDEF01);
            GA2T_CHECK(Game_ClearEventWord_C01439(1, 0x10000FFFFLL) == 1);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0xABCDEF01);
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t r14 = 0x007F0000;
#else
            constexpr uint32_t r14 = 0x00510000;
#endif
            GA2T_CHECK(Game_ClearEventWord_C01439(0x100000002LL, 0xFFFF) == r14);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0xABCDEF01);
            GA2T_CHECK(Game_ClearEventWord_C01439(1, 0xFFFF) == r14);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0);
#endif
#if !GA2_DISC_IS(EIGOU_1)
            wr(kData_GlobalEventClear_C06918, 0x76543210);
            GA2T_CHECK(Game_ClearEventWord_C06918(1, 0x10000FFFFLL) == 1);
            GA2T_CHECK(rd(kData_GlobalEventClear_C06918) == 0x76543210);
            uint32_t r69;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            r69 = 0x007F0000;
#else
            r69 = 0x00510000;
#endif
            GA2T_CHECK(Game_ClearEventWord_C06918(2, 0xFFFF) == r69);
            GA2T_CHECK(Game_ClearEventWord_C06918(1, 0xFFFF) == r69);
            GA2T_CHECK(rd(kData_GlobalEventClear_C06918) == 0);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalEventClear_C02777, 0x12345678);
            GA2T_CHECK(Game_ClearEventWord_C02777(0, 9) == 1);
            GA2T_CHECK(Game_ClearEventWord_C02777(0, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C02777) == 0x12345678);
            GA2T_CHECK(Game_ClearEventWord_C02777(1, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C02777) == 0);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalEventClear_C03074_First, 0x11111111);
            wr(kData_GlobalEventClear_C03074_Second, 0x22222222);
            GA2T_CHECK(Game_ClearEventWords_C03074(1, 0x10000) == 0xFFFF);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0x11111111);
            GA2T_CHECK(Game_ClearEventWords_C03074(0x100000002LL, 0xFFFF) == 0xFFFF);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0x11111111 && rd(kData_GlobalEventClear_C03074_Second) == 0x22222222);
            GA2T_CHECK(Game_ClearEventWords_C03074(0x100000001LL, 0xFFFF) == 0xFFFF);
            GA2T_CHECK(Game_ClearEventWords_C03074(1, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0 && rd(kData_GlobalEventClear_C03074_Second) == 0);
#endif
        }
        void staticBlendData()
        {
            installArena();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalData_C02729, 0x12345678);
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(1, 0x10000) == 0xFFFF);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0x12345678);
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(0x100000002LL, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0x12345678);
            uint32_t result;
#if GA2_DISC_IS(MUGEN_1)
            result = 0x5092B0;
#elif GA2_DISC_IS(EIGOU_1)
            result = 0x517B38;
#else
            result = 0x50A730;
#endif
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(1, 0xFFFF) == result);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0);
            constexpr uint32_t words[] = {
                0x00000000, 0x3E4104F8, 0x3EB2B8C1, 0xBDC104F8,
                0x3FC90FD9, 0x3E4104F8, 0xBEB2B8C1, 0x3DC104F8,
                0xBFC90FD9, 0xBE4104F8, 0x3EB2B8C1, 0xBDC104F8,
                0x40490FD9, 0xBE4104F8, 0xBEB2B8C1, 0x3DC104F8,
            };
            for (uint32_t i = 0; i < 16; ++i) GA2T_CHECK(rd(kData_GlobalData_C02729 + 8 + i * 4) == words[i]);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x48) == 0x3D0EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x4C) == 0xBC8EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x50) == 0xBD0EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x54) == 0x3C8EFA34);
#endif
        }
        void combinedHelpers()
        {
            installArena();
            constexpr uint32_t obj = 0x00820000, halves = 0x00830000, blend = 0x00850000;
            wr(kObj, obj); wr(obj + 8, halves);
            uint16_t h0 = 0x12, h1 = 0x34, h2 = 0x56;
            std::memcpy(mem(halves + 2), &h0, 2); std::memcpy(mem(halves + 4), &h1, 2); std::memcpy(mem(halves + 6), &h2, 2);
            // Both lookups use obj+8 as their table base: halfwords are at +2/+4/+6,
            // and Common_GetTableFloat(self, 1) reads the float at +4+(1*4) = +8.
            float t = 0.25f; std::memcpy(mem(halves + 8), &t, 4);
            wr(kData_GlobalColorObject_C02885, blend);
            GA2T_CHECK(Game_SetColorBlendFromTable_C02885(gptr<void>(kObj)) == 0);
            GA2T_CHECK(rd(blend) == 1 && rd(blend + 4) == 1 && rd(blend + 8) == 0x80123456 && rd(blend + 0x10) == 0);
            float actualT; std::memcpy(&actualT, mem(blend + 0xC), 4);
            GA2T_CHECK(actualT == 0.25f);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_RandomIndex, 0xFFFFFFFFu);
            wr(kData_RandomState, 0x40000000u);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t scaleOff = 0xD7C, biasOff = 0xD78;
#else
            const uint32_t scaleOff = 0xB90, biasOff = 0xB8C;
#endif
            float scale = 2.0f, bias = 3.5f;
            std::memcpy(mem(kObj + scaleOff), &scale, 4); std::memcpy(mem(kObj + biasOff), &bias, 4);
            const float expected = bias + (scale * 536870912.0f) / 2147483520.0f;
            GA2T_CHECK(Game_AddRandomScaledFloat_C01728(gptr<void>(kObj)) == expected);
            GA2T_CHECK(rd(kData_RandomIndex) == 0);
#endif
        }
        void initializers()
        {
            installArena();
            Game_SetFourWordsOne_C01747(gptr<void>(kObj));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t b47 = 0xC68;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t b47 = 0xE54;
#else
            constexpr uint32_t b47 = 0x7B0;
#endif
            for (uint32_t i = 0; i < 4; ++i) GA2T_CHECK(rd(kObj + b47 - i * 4) == 1);
            Game_SetFourWordsOne_C01751(gptr<void>(kObj));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t b51 = 0xC78;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t b51 = 0xE64;
#else
            constexpr uint32_t b51 = 0x7C0;
#endif
            for (uint32_t i = 0; i < 4; ++i) GA2T_CHECK(rd(kObj + b51 - i * 4) == 1);
#if !GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(Game_InitializeAdvObject_C06761(gptr<void>(kObj)) == kData_SceneAdvVtable_C06761);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t adv = 0x2D4880;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t adv = 0x2F0ED0;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t adv = 0x2D6380;
#else
            constexpr uint32_t adv = 0x2F1F90;
#endif
            GA2T_CHECK(rd(kObj + 4) == adv && rd(kObj + 8) == 0 && rd(kObj + 0x14) == 0 && rd(kObj + 0x18) == 0);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t title = 0x2F0998;
            constexpr uint32_t titleResult = 0x14;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t title = 0x2D5E98;
            constexpr uint32_t titleResult = 0x1C;
#else
            constexpr uint32_t title = 0x2F1A58;
            constexpr uint32_t titleResult = 0x14;
#endif
            GA2T_CHECK(Game_InitializeSceneTitle_C07284(gptr<void>(kObj)).addr == kObj + titleResult);
            GA2T_CHECK(rd(kObj + 4) == title && rd(kObj + 8) == 1 && rd(kObj + 0xC) == 0);
            GA2T_CHECK(rd(kObj + 0x10) == 0 && rd(kObj + 0x14) == 0 && rd(kObj + 0x18) == 0 && rd(kObj + 0x1C) == 0);
#endif
            const uint32_t ptr = Game_InitializeMapViewManager_C02565(gptr<void>(kObj));
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t expected = 0x2D58B8;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t expected = 0x2F2090;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t expected = 0x2D7400;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t expected = 0x3002D0;
#else
            constexpr uint32_t expected = 0x2F3150;
#endif
            GA2T_CHECK(ptr == expected && rd(kObj) == expected);
            GA2T_CHECK(rd(kObj + 4) == 0 && rd(kObj + 0x28) == 0 && rd(kObj + 0x30) == 1);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(rd(kObj + 0x34) == 0xB && rd(kObj + 0x38) == 0xB && rd(kObj + 0x3C) == 0x3F800000);
#else
            GA2T_CHECK(rd(kObj + 0x34) == 0 && rd(kObj + 0x38) == 0x3F800000);
#endif
        }
        void largeInitializer()
        {
            installArena();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            std::memset(mem(kObj), 0xA5, 0x4000);
            GA2T_CHECK(Game_InitializePostEffectState_C01560(gptr<void>(kObj)) == 0);
            GA2T_CHECK(rd(kObj) == 0 && rd(kObj + 4) == 0);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t groupOffset = 4, tableOffset = 0x1830, vecOffset = 0x1A70;
#else
            constexpr uint32_t groupOffset = 0xC, tableOffset = 0x14F0, vecOffset = 0x1730;
#endif
            for (uint32_t group = 0; group < 3; ++group)
            {
                for (uint32_t i : {0u, 31u})
                {
                    const uint32_t table = kObj + groupOffset + group * 0x80 + tableOffset + i * 4;
                    const uint32_t vec = kObj + groupOffset + group * 0x40 + vecOffset + i * 2;
                    GA2T_CHECK(rd(table - 0x300) == 0 && rd(table) == 0xFFFFFFFFu);
                    GA2T_CHECK(R16(vec - 0x3C0) == 1 && R16(vec - 0xC0) == 1);
                    GA2T_CHECK(R16(vec - 0x300) == 0 && R16(vec) == 0);
                }
            }
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R8(kObj + 0x20) == 0 && R8(kObj + 0xA0) == 0 && R8(kObj + 0xC0) == 0);
#else
            GA2T_CHECK(R8(kObj + 0x20) == 0 && R8(kObj + 0x50) == 0 && R8(kObj + 0x70) == 0);
#endif
#endif
        }
    }
    int runW28SimpleStores() { wordPair(); memberStores(); mapAndBlend(); smallStores(); flagStores(); floats(); cgFlagsAndString(); eventHandlers(); staticBlendData(); combinedHelpers(); initializers(); largeInitializer(); bitArray(); return 0; }
    GA2T_REGISTER(runW28SimpleStores);
}
GA2_END_DISC_NS
