// t206: the panel destructor C01149, the constructors C03048, C01860 and C06831, the ripple model draw C01299, the CG
// colour setters C02604 and C02613 and the quad builder C02199. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t206.h"
#include "w_t183_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kObj206 = 0x00900000u, kOwner206 = 0x00901000u, kParts206 = 0x00902000u,
                           kVtable206 = 0x00903000u, kRoot206 = 0x00904000u, kTable206 = 0x00905000u;

        void readOnly206()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // ------------------------------------------------------------------------------------------- C01299
        void rippleCases()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kModel = 0xe6cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kModel = 0x970u;
#else
            constexpr uint32_t kModel = 0xe38u;
#endif
            World w;
            readOnly206();
            w.env.prepare();
            // a model object whose model word is 0 draws nothing; every other word of self would lead into a model
            // word that is not 0
            std::memset(mem(kObj206), 0, 0x1000u);
            put32(kObj206 + kModel, kParts206);
            std::memset(mem(kParts206), 0, 0x40u);
            put32(0u, 0x00906000u);
            const std::vector<uint8_t> before(mem(0x00800000u), mem(0x00800000u) + 0x200000u);
            Common_DrawOwnRippleModel_C01299(gptr<void>(kObj206));
            GA2T_CHECK(std::memcmp(before.data(), mem(0x00800000u), before.size()) == 0);
            put32(0u, 0u);
        }

        // ------------------------------------------------------------------------------------------- C01149
        void panelCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kChildren = 0x30u, kCount = 6u, kPair = 0x48u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kChildren = 0x2cu, kCount = 3u, kPair = 0x38u;
#else
            constexpr uint32_t kChildren = 0x2cu, kCount = 4u, kPair = 0x3cu;
#endif
            // children only: each non null one is deleted through its vtable, in order, with flags 3 and itself in a2
            {
                World w;
                readOnly206();
                w.env.prepare();
                std::memset(mem(kObj206), 0, 0x80u);
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    const uint32_t child = kParts206 + 0x40u * i;
                    if (i == 1u)
                        continue;
                    put32(kObj206 + kChildren + 4u * i, child);
                    put32(child + 0x10u, kVtable206 + 0x20u * i);
                    put16(kVtable206 + 0x20u * i + 8u, static_cast<uint16_t>(i == 2u ? -8 : 4 * static_cast<int>(i)));
                    put32(kVtable206 + 0x20u * i + 0xcu, stubAddress(i % kStubs));
                }
                const uint64_t got = Game_DestroyOmakePanel_C01149(gptr<void>(kObj206), 2u);
                GA2T_CHECK(got == 0u);
                uint32_t call = 0u;
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    GA2T_CHECK(get32(kObj206 + kChildren + 4u * i) == 0u);
                    if (i == 1u)
                        continue;
                    const uint32_t child = kParts206 + 0x40u * i;
                    GA2T_CHECK(call < stubs().seen.size());
                    if (call >= stubs().seen.size())
                        return;
                    const Seen &seen = stubs().seen[call++];
                    GA2T_CHECK(seen.stub == i % kStubs);
                    GA2T_CHECK(seen.a0 == child + static_cast<uint32_t>(i == 2u ? -8 : 4 * static_cast<int>(i)));
                    GA2T_CHECK(seen.a1 == 3u);
                    GA2T_CHECK(seen.a2 == child);
                }
                GA2T_CHECK(stubs().seen.size() == call);
            }
            // the pair, the CG node list and self, all released through the heap and the node pool
            {
                World w;
                readOnly206();
                seedDefaultHeap();
                seedPushPool();
                const std::vector<uint32_t> empty = heapState();
                const uint32_t self = heapBlock(0x80u), pair = heapBlock(0x10u), list = heapBlock(0x20u);
                std::memset(mem(self), 0, 0x80u);
                std::memset(mem(list), 0, 0x20u);
                put32(pair, 0x00911110u);
                put32(pair + 4u, 0x00922220u);
                put32(self + kPair, pair);
                put32(self + 4u, list);
                w.env.prepare();
                (void)Game_DestroyOmakePanel_C01149(gptr<void>(self), 1u);
                GA2T_CHECK(pushed() == (std::vector<uint32_t>{0x00911110u, 0x00922220u}));
                GA2T_CHECK(heapState() == empty);
            }
        }

        // ------------------------------------------------------------------------------------------- C03048
        void clawCases()
        {
            World w;
            readOnly206();
            w.env.prepare();
            std::memset(mem(kObj206), 0xcc, 0x200u);
            std::memset(mem(kOwner206), 0xcc, 0x100u);
            put32(kData_Float_ClawScale_t206, 0x3fabcdefu);
            Game_ConstructKungFuClaw_C03048(gptr<void>(kObj206), 0x11111111u, 0x22222222u, gptr<void>(kOwner206),
                                            0x33333333u);
            const uint32_t s = kObj206;
            GA2T_CHECK(get32(s + 0x8u) == kData_Vtbl_ClawA_t206);
            GA2T_CHECK(get32(s + 0x24u) == kData_Vtbl_ClawB_t206);
            GA2T_CHECK(get32(s + 0x2cu) == kData_Vtbl_ClawC_t206);
            GA2T_CHECK(get32(s + 0x34u) == 0x82u); // the task group
            GA2T_CHECK(get32(s + 0x48u) == 0x11111111u && get32(s + 0x50u) == 0x22222222u);
            GA2T_CHECK(get32(s + 0x54u) == kOwner206 && get32(s + 0xb0u) == 0x33333333u);
            for (const uint32_t at : {0x4cu, 0x58u, 0xa0u, 0xa8u, 0xacu, 0xb4u, 0xb8u})
                GA2T_CHECK(get32(s + at) == 0u);
            GA2T_CHECK(get32(s + 0xa4u) == 0x3fabcdefu);
            for (uint32_t row = 0; row < 4u; ++row)
                for (uint32_t column = 0; column < 4u; ++column)
                {
                    GA2T_CHECK(get32(s + 0x60u + 16u * row + 4u * column) == (row == column ? 0x3f800000u : 0u));
                    GA2T_CHECK(get32(s + 0xc0u + 16u * row + 4u * column) == (column == 3u ? 0x3f800000u : 0u));
                }
            GA2T_CHECK(get32(kOwner206 + 0xdcu) == 1u && get32(kOwner206 + 0xd0u) == 0u);
            GA2T_CHECK(get32(kOwner206 + 0xd4u) == 0xccccccccu);
        }

        // ------------------------------------------------------------------------------------------- C01860, C06831
        void slgModelCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kWord = 0x4f0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kWord = 0x450u;
#else
            constexpr uint32_t kWord = 0x448u;
#endif
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kTask = 0x0016bc28u, kHandler = 0x0016c008u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTask = 0x001765f0u, kHandler = 0x001769d0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTask = 0x0016d6c8u, kHandler = 0x0016daa8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTask = 0x0017a2b0u, kHandler = 0x0017a690u;
#else
            constexpr uint32_t kTask = 0x00177110u, kHandler = 0x001774f0u;
#endif
            // entries: 20 bytes each
            for (const uint32_t entries : {0u, 1u, 7u, 100u})
            {
                World w;
                readOnly206();
                seedDefaultHeap();
                const int32_t index = entries == 7u ? 3 : 1;
                put32(kData_Ptr_SlgModelTable_t206, kTable206);
                put32(kTable206 + 16u * static_cast<uint32_t>(index) + 4u, 0x00700000u);
                put32(kTable206 + 16u * static_cast<uint32_t>(index) + 8u, 0x00700000u + 20u * entries);
                put32(kData_Ptr_Root_t206, kRoot206);
                put32(kRoot206 + kWord, 0x0badf00du);
                put32(kData_Word_SlgModelCount_t206, 41u);
                w.env.prepare();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                const uint32_t object = Game_NewSlgModel_C06831(index);
#else
                const uint32_t object = Game_NewSlgModel_C01860(index);
#endif
                GA2T_CHECK(object != 0u);
                GA2T_CHECK(get32(kData_Word_SlgModelCount_t206) == 42u);
                GA2T_CHECK(get32(object + 0x8u) == kData_Vtbl_SlgModelA_t206);
                GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_SlgModelB_t206);
                GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_SlgModelC_t206);
                GA2T_CHECK(get32(object + 0x34u) == 0x85u && get32(object + 0x4cu) == kTask);
                GA2T_CHECK(get32(object + 0x50u) == kHandler);
                GA2T_CHECK(get32(object + 0x60u) == static_cast<uint32_t>(index));
                GA2T_CHECK(get32(object + 0x64u) == 0u && get32(object + 0x68u) == 0u && get32(object + 0x6cu) == 0u);
                GA2T_CHECK(get32(object + 0x70u) == entries);
                GA2T_CHECK(get32(object + 0x74u) == 1u);
                GA2T_CHECK(get32(object + 0x78u) == 0x0badf00du);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------------- C02604, C02613
        void cgColorCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kManager = 0x500u;
#else
            constexpr uint32_t kManager = 0x460u;
#endif
            constexpr uint32_t kCg = 0x00906000u, kDesc = 0x00907000u, kColors = 0x00908000u;
            for (const bool second : {false, true})
            {
                World w;
                readOnly206();
                put32(kData_Ptr_Root_t206, kRoot206);
                put32(kRoot206 + kManager, kOwner206);
                put32(kObj206 + 0x60u, kCg);
                std::memset(mem(kCg), 0, 0x40u);
                put32(kCg + 8u, 2u);
                put32(kCg + 0x28u, kDesc);
                std::memset(mem(kDesc), 0, 0x100u);
                std::memset(mem(kColors), 0, 0x100u);
                put32(kDesc + 4u, 0u);
                put32(kDesc + 8u, 0u);     // no points to draw
                put32(kDesc + 0xcu, 4u);   // the count handed to the drawer
                put32(kDesc + 0x10u, kColors);
                put32(kDesc + 0x14u, kColors + 0x80u);
                // a point table whose minimum is above the count: the drawer sends nothing
                put32(kData_Obj_PointTables_t190 + 0x30u, 0x7fffu);
                w.env.prepare();
                if (second)
                    Game_SetMapCgColor_C02613(gptr<void>(kObj206), 0xff123456u);
                else
                    Game_SetMapCgColor_C02604(gptr<void>(kObj206), 0xff123456u);
                const uint32_t data = kDesc + 0x1cu;
                GA2T_CHECK(get32(data + 0x8u) == 0x00123456u && get32(data + 0x14u) == 0x00123456u);
                for (const uint32_t at : {0x20u, 0x2cu, 0x38u, 0x44u, 0x50u})
                    GA2T_CHECK(get32(data + at) == 0x80123456u);
                for (const uint32_t at : {0x0u, 0x4u, 0xcu, 0x10u, 0x18u, 0x1cu, 0x24u, 0x28u, 0x30u, 0x34u, 0x3cu, 0x40u,
                                          0x48u, 0x4cu, 0x54u})
                    GA2T_CHECK(get32(data + at) == 0u);
                GA2T_CHECK(get32(kDesc + 8u) == 4u);             // the drawer ran with the count
                GA2T_CHECK(mem(kDesc + 0x18u)[0] == 1u);          // and flipped the buffer
                GA2T_CHECK((get32(kCg + 0x10u) & 0x10000u) == 0u);
            }
        }
#endif
    }

    int runW206Objects()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        rippleCases();
        panelCases();
        clawCases();
        slgModelCases();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        cgColorCases();
#endif
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Objects);
}
GA2_END_DISC_NS
