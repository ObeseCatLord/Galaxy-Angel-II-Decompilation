// t204 tests: the task object constructors and the shot object. Expected values from the instruction listings.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t65.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t154.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t204.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace obj204
    {
        constexpr uint32_t kHolder = 0x00601000u, kOwner = 0x00602000u, kSentinel = 0x00603000u, kSelf = 0x00600000u,
                           kView = 0x00604000u, kTable = 0x00605000u, kEntry = 0x00606000u, kColour = 0x00607000u;

        void words(uint32_t at, std::initializer_list<uint32_t> list)
        {
            for (const uint32_t w : list)
            {
                put32(at, w);
                at += 4u;
            }
        }
        // handle tables with free slots, the default heap, the object serial and the scene's draw list
        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            words(kPool + 4u, {kSlots, kSlots + 0x10u});
            words(kPool + 0x14u, {kTags, kTags + 0x10u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_ObjSerial_t195, 0x100u);
            put32(kHolder + 4u, kOwner);
            put32(kHolder + 8u, kView);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }
        // whether the scene's draw list holds `record` (a shot's effect may append its own after it)
        bool listed(uint32_t record)
        {
            uint32_t node = get32(kSentinel);
            for (unsigned i = 0; i < 8u && node != kSentinel; ++i, node = get32(node))
                if (get32(node + 8u) == record)
                    return true;
            return false;
        }
        void clean(Env &env)
        {
            clearArena();
            stubs().reset();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        }
        float getF(uint32_t at) { return floatOf(get32(at)); }
        void putF(uint32_t at, float v) { put32(at, floatBitsOf(v)); }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kHandlers[][2] = {{0x188248u, 0x188540u}, {0x1a23b0u, 0x1a2400u}, {0x1a3498u, 0x1a3808u},
                                             {0x1a62b0u, 0x1a6d30u}, {0x18b720u, 0x18bfa0u}, {0x1a3000u, 0x1a3440u},
                                             {0x1889f0u, 0x1892c0u}, {0x189980u, 0x189990u}, {0x1c3a70u, 0x1c46d0u}};
        constexpr uint32_t kDraw2275 = 0x188e38u, kDraw2285 = 0x189398u, kDraw3022 = 0x1c4270u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kHandlers[][2] = {{0x195738u, 0x195a30u}, {0x1afe68u, 0x1afe98u}, {0x1b0f18u, 0x1b1250u},
                                             {0x1b3c78u, 0x1b4688u}, {0x198ce8u, 0x1994f8u}, {0x1b0aa8u, 0x1b0ec0u},
                                             {0x196028u, 0x1968f0u}, {0x196fb0u, 0x196fc0u}, {0x1c80d8u, 0x1c8db0u}};
        constexpr uint32_t kDraw2275 = 0x196468u, kDraw2285 = 0x1969c8u, kDraw3022 = 0x1c8958u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHandlers[][2] = {{0x189ce8u, 0x189fe0u}, {0x1a3e50u, 0x1a3ea0u}, {0x1a4f38u, 0x1a52a8u},
                                             {0x1a7d50u, 0x1a87d0u}, {0x18d1c0u, 0x18da40u}, {0x1a4aa0u, 0x1a4ee0u},
                                             {0x18a490u, 0x18ad60u}, {0x18b420u, 0x18b430u}, {0x1c5510u, 0x1c6170u}};
        constexpr uint32_t kDraw2275 = 0x18a8d8u, kDraw2285 = 0x18ae38u, kDraw3022 = 0x1c5d10u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kHandlers[][2] = {{0x19ade8u, 0x19b0e0u}, {0x1b5930u, 0x1b5960u}, {0x1b69e0u, 0x1b6d18u},
                                             {0x1b9730u, 0x1ba140u}, {0x19e448u, 0x19ec58u}, {0x1b6570u, 0x1b6988u},
                                             {0x19b6d8u, 0x19bfa0u}, {0x19c660u, 0x19c670u}, {0x1cf700u, 0x1d03e8u}};
        constexpr uint32_t kDraw2275 = 0x19bb18u, kDraw2285 = 0x19c078u, kDraw3022 = 0x1cff90u;
#else
        constexpr uint32_t kHandlers[][2] = {{0x196298u, 0x196590u}, {0x1b0a00u, 0x1b0a30u}, {0x1b1ab0u, 0x1b1de8u},
                                             {0x1b4810u, 0x1b5220u}, {0x199870u, 0x19a080u}, {0x1b1640u, 0x1b1a58u},
                                             {0x196b88u, 0x197450u}, {0x197b10u, 0x197b20u}, {0x1c8c70u, 0x1c9948u}};
        constexpr uint32_t kDraw2275 = 0x196fc8u, kDraw2285 = 0x197528u, kDraw3022 = 0x1c94f0u;
#endif

        void checkTask(uint32_t object, uint32_t group, unsigned which)
        {
            GA2T_CHECK(get32(object + 8u) == kData_Vtbl_ModelSpriteBase_t195);
            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_ModelSpriteSecond_t195);
            GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_ModelSpriteThird_t195);
            GA2T_CHECK(get32(object + 0x34u) == group);
            GA2T_CHECK(get32(object + 0x4cu) == kHandlers[which][0]);
            GA2T_CHECK(get32(object + 0x50u) == kHandlers[which][1]);
            GA2T_CHECK(get32(kData_Word_ObjSerial_t195) == 0x101u);
        }
        // the heap's blocks are filled beforehand, so that cleared words are seen
        void dirtyHeap() { std::memset(mem(0x00b00100u), 0x5a, 0x4000u); }

        void plainCases(Env &env)
        {
            using Make = gptr<void> (*)();
            const auto run = [&](gptr<void> object, uint32_t group, unsigned which,
                                 std::initializer_list<std::pair<uint32_t, uint32_t>> fields) {
                GA2T_CHECK(env.preserved());
                checkTask(object.addr, group, which);
                for (const auto &[offset, value] : fields)
                    GA2T_CHECK(get32(object.addr + offset) == value);
            };
            const auto start = [&] {
                clean(env);
                seedScene();
            };
            start();
            run(Game_NewTask89_C02259(), 0x89u, 0u, {});
            start();
            run(Game_NewTask88_C02575(), 0x88u, 1u, {});
            start();
            dirtyHeap();
            run(Game_NewTask95_C02596(), 0x95u, 2u, {{0x84u, 0u}, {0x88u, 0u}, {0x8cu, 0u}, {0x90u, 0u}, {0x94u, 0u}});
            start();
            dirtyHeap();
            run(Game_NewTask8C_C02646(), 0x8cu, 3u, {{0x114u, 0u}, {0x118u, 0u}, {0x11cu, 0u}, {0x124u, 0u}});
            start();
            dirtyHeap();
            run(Game_NewTask8C_C02312(), 0x8cu, 4u,
                {{0x84u, 1u}, {0x88u, 0u}, {0x8cu, 1u}, {0x90u, 5u}, {0x94u, 0u}, {0x98u, 0u}, {0x9cu, 0u}, {0xa4u, 1u}});
            // C02589: 0x100 / (int)(value * 0.3f), the zero divisor included
            for (const float value : {1.0f, 10.0f, 100.0f, -10.0f})
            {
                start();
                dirtyHeap();
                putF(kData_Float_2ceef0, value);
                const int32_t divisor = static_cast<int32_t>(value * floatOf(0x3e999999u));
                const int32_t quotient = divisor == 0 ? -1 : 0x100 / divisor;
                run(Game_NewTask94_C02589(), 0x94u, 5u,
                    {{0x84u, 1u},
                     {0x88u, 0x43a00000u},
                     {0x8cu, 0x43700000u},
                     {0x9cu, static_cast<uint32_t>(-quotient)},
                     {0xa0u, static_cast<uint32_t>(quotient)}});
            }
        }

        void inPlaceCases(Env &env)
        {
            // C01887
            clean(env);
            seedScene();
            std::memset(mem(kSelf), 0x5a, 0x200u);
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            Game_ConstructResHolder_C01887(gptr<void>(kSelf));
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(get32(kSelf + 8u) == kData_Vtbl_ResHolderBase_t204);
            GA2T_CHECK(get32(kSelf + 0x2cu) == kData_Vtbl_ResHolderSecond_t204);
            GA2T_CHECK(get32(kSelf + 0x24u) == kData_Vtbl_ResHolderThird_t204);
            GA2T_CHECK(get32(kSelf + 0x34u) == 0x9au);
            GA2T_CHECK(get32(kSelf + 0x164u) >= 0x00b00000u && get32(kSelf + 0x164u) < 0x00b40000u);
            for (const uint32_t offset : {0x160u, 0x168u, 0x16cu, 0x170u, 0x17cu, 0x180u, 0x184u, 0x188u})
                GA2T_CHECK(get32(kSelf + offset) == 0u);
            GA2T_CHECK(get32(kSelf + 0x178u) == 2u);
            GA2T_CHECK(get32(kSelf + 0x18cu) == 0x5a5a5a5au);

            // C01830
            clean(env);
            seedScene();
            std::memset(mem(kSelf), 0x5a, 0x200u);
            env.prepare();
            Game_ConstructBaseObject_C01830(gptr<void>(kSelf));
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(get32(kSelf + 8u) == kData_Vtbl_FlipBase_t204);
            GA2T_CHECK(get32(kSelf + 0x2cu) == kData_Vtbl_FlipSecond_t204);
            GA2T_CHECK(get32(kSelf + 0x24u) == kData_Vtbl_FlipThird_t204);
            GA2T_CHECK(get32(kSelf + 0x160u) == 0u && get32(kSelf + 0x164u) == 0u && get32(kSelf + 0x168u) == 0u);
            GA2T_CHECK(get32(kSelf + 0x16cu) == 0x5a5a5a5au);

            // C02525
            clean(env);
            seedScene();
            std::memset(mem(kSelf), 0x5a, 0x200u);
            dirtyHeap();
            put32(kData_Label_Tree_C06484_t154, 0x00608000u);
            std::memcpy(mem(0x00608000u), "tree", 5u);
            std::memcpy(mem(kData_Str_File_C06484_t154), "file", 5u);
            env.prepare();
            Game_ConstructTreeOwner_C02525(gptr<void>(kSelf));
            GA2T_CHECK(env.preserved());
            const uint32_t head = get32(kSelf + 0x164u);
            GA2T_CHECK(head >= 0x00b00000u && head < 0x00b40000u);
            GA2T_CHECK(get32(kSelf + 8u) == kData_Vtbl_ListBase_t204);
            GA2T_CHECK(get32(kSelf + 0x2cu) == kData_Vtbl_ListSecond_t204);
            GA2T_CHECK(get32(kSelf + 0x24u) == kData_Vtbl_ListThird_t204);
            GA2T_CHECK(get32(head) == 0u && get32(head + 4u) == 0u && get32(head + 8u) == head &&
                       get32(head + 0xcu) == head);
            GA2T_CHECK(get32(kSelf + 0x16cu) == 0x5a5a5a00u);
            for (const uint32_t offset : {0x168u, 0x170u, 0x174u, 0x178u, 0x17cu, 0x184u, 0x188u})
                GA2T_CHECK(get32(kSelf + offset) == 0u);
            GA2T_CHECK(get32(kSelf + 0x180u) == 0x5a5a5a5au);
        }

        void checkRecord(uint32_t object, uint32_t draw, uint32_t word10, uint32_t word18)
        {
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(listed(record));
            const uint32_t want[] = {3u, 0u, 0u, 0u, word10, 0u, word18, kData_Vtbl_DrawRecord_t195, draw, object};
            for (uint32_t i = 0; i < 10u; ++i)
                if (i != 1u && i != 2u) // the list's links
                    GA2T_CHECK(get32(record + 4u * i) == want[i]);
        }

        void drawTaskCases(Env &env)
        {
            // C02275
            for (const float scale : {1.0f, -3.0f})
            {
                clean(env);
                seedScene();
                dirtyHeap();
                putF(kView, 3.0f * scale);
                putF(kView + 4u, 4.0f);
                putF(kView + 8u, -12.0f);
                env.prepare();
                const uint32_t object = Game_NewViewFacingObject_C02275().addr;
                GA2T_CHECK(env.preserved());
                checkTask(object, 0x89u, 6u);
                checkRecord(object, kDraw2275, 1u, 1u);
                const float x = -(3.0f * scale), y = -4.0f, z = 12.0f;
                const float length = sqrtf((x * x + y * y) + z * z);
                GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf((x / length) * 10000.0f));
                GA2T_CHECK(get32(object + 0x70u) == floatBitsOf((y / length) * 10000.0f));
                GA2T_CHECK(get32(object + 0x74u) == floatBitsOf((z / length) * 10000.0f));
                for (const uint32_t offset : {0x64u, 0x68u, 0x78u, 0x7cu, 0x80u, 0x84u, 0x88u, 0x8cu, 0x90u, 0x94u, 0x98u})
                    GA2T_CHECK(get32(object + offset) == 0u);
            }
            // C02285
            clean(env);
            seedScene();
            dirtyHeap();
            env.prepare();
            const uint32_t object = Game_NewScreenCentreObject_C02285().addr;
            GA2T_CHECK(env.preserved());
            checkTask(object, 0x89u, 7u);
            checkRecord(object, kDraw2285, 0u, 1u);
            // the words +0x64..+0x7C: 320, 240 and the white colour last
            const uint32_t want[] = {0u, 0u, 0u, 0u, 0x43a00000u, 0x43700000u, 0x00ffffffu};
            for (uint32_t i = 0u; i < 7u; ++i)
                GA2T_CHECK(get32(object + 0x64u + 4u * i) == want[i]);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void colourCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kUpdate = 0x1870e8u, kRelease = 0x187e00u, kDraw = 0x187978u, kRefresh = 0x7eb554u;
#else
            constexpr uint32_t kUpdate = 0x188b88u, kRelease = 0x1898a0u, kDraw = 0x189418u, kRefresh = 0x7ed1e4u;
#endif
            for (const uint32_t index : {2u, 0u})
            {
                clean(env);
                seedScene();
                dirtyHeap();
                put32(kTable + 0x984u + 4u * index, kEntry);
                std::memset(mem(kEntry), 0x5a, 0x100u);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kColour + 4u * i, 0x11110000u + i);
                put32(kRefresh, 9u);
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint32_t object =
                    Game_NewModelColourObject_C06937(gptr<void>(kTable), gptr<const void>(kColour + 4u), index).addr;
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get32(object + 8u) == kData_Vtbl_ModelSpriteBase_t195);
                GA2T_CHECK(get32(object + 0x34u) == 0x82u);
                GA2T_CHECK(get32(object + 0x4cu) == kUpdate && get32(object + 0x50u) == kRelease);
                checkRecord(object, kDraw, 1u, 1u);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kEntry + 0x90u + 4u * i) == (i % 5u == 0u ? 0x3f800000u : 0u));
                GA2T_CHECK(get32(kEntry + 0x8cu) == 0x5a5a5a5au && get32(kEntry + 0xd0u) == 0x5a5a5a5au);
                GA2T_CHECK(get32(object + 0x68u) == kTable);
                // the quadword load ignores the low address bits
                for (uint32_t i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(object + 0x70u + 4u * i) == 0x11110000u + i);
                GA2T_CHECK(get32(object + 0x80u) == index);
                GA2T_CHECK(get32(object + 0xb0u) == 0u && get32(object + 0xb8u) == 0u);
                GA2T_CHECK(get32(object + 0xbcu) == floatBitsOf(static_cast<float>(index)));
                GA2T_CHECK(get32(object + 0xc0u) == 0u && get32(object + 0xc4u) == 0x3f800000u &&
                           get32(object + 0xc8u) == 0u && get32(object + 0xccu) == 0x3f800000u);
                GA2T_CHECK(get32(kRefresh) == 0u);
            }
        }
#endif

        void shotCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kDesc = 0x5b4u, kPools = 0x5c0u, kName = 0xb4u, kCounter = 0x1dcu,
                               kSize18 = 0x40u, kSize1c = 0x10u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kDesc = 0x728u, kPools = 0x734u, kName = 0xa0u, kCounter = 0x21cu,
                               kSize18 = 0x20u, kSize1c = 0x20u;
#else
            constexpr uint32_t kDesc = 0x664u, kPools = 0x670u, kName = 0xa0u, kCounter = 0x210u,
                               kSize18 = 0x40u, kSize1c = 0x10u;
#endif
            constexpr uint32_t kSystem = 0x00640000u, kTableDesc = 0x00650000u, kModelDesc = 0x00800000u,
                               kClump = 0x00801000u, kMotion = 0x00808000u, kObjects = 0x00810000u,
                               kAtoms = 0x00820000u, kMatrix = 0x00660000u, kTarget = 0x00661000u,
                               kShooter = 0x00662000u, kOwnerUnit = 0x00663000u;
            for (const uint32_t value : {0x12345678u, 0u})
            {
                clean(env);
                seedScene();
                dirtyHeap();
                put32(kData_Word_2cf7a4, 0x21u);
                put32(kData_Word_2cf78c, 0x31u);
                put32(kData_Ptr_GameSystem_t196, kSystem);
                put32(kSystem + kDesc, kTableDesc);
                put32(kTableDesc + kName, kModelDesc);
                AxlFixedMemPool_Init(gptr<void>(kSystem + kPools), kObjects, 0x800, 0x400);
                AxlFixedMemPool_Init(gptr<void>(kSystem + kPools + 0x18u), kAtoms, 0x2000, 0x800);
                put32(kModelDesc + 0xcu, kClump);
                put32(kModelDesc + 0x1cu, kMotion);
                put32(kMotion + 0x10u, 0x5f544d41u);
                put32(kMotion + 0x14u, 1u);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kMatrix + 4u * i, 0x3f000000u + i);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kTarget + 4u * i, 0x22220000u + i);
                put32(kOwnerUnit + 0x1cu, 0x41200000u);
                put32(kOwnerUnit + 0x20u, 7u);
                put32(kShooter + kCounter, 100u);
                // the generator steps its index first: the two draws are the state words 1 and 2, halved
                put32(kData_RandomState + 4u, 0x00000209u);
                put32(kData_RandomState + 8u, value != 0u ? 2u : 4u);
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint32_t object =
                    Game_NewShotObject_C03022(gptr<void>(kOwnerUnit), gptr<void>(kShooter), value, gptr<void>(kMatrix),
                                              gptr<const void>(kTarget), 2.5f)
                        .addr;
                GA2T_CHECK(env.preserved());
                checkTask(object, 0x82u, 8u);
                checkRecord(object, kDraw3022, 0u, 0u);
                const uint32_t model = get32(object + 0x64u);
                GA2T_CHECK(model >= kObjects && model < kObjects + 0x800u);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(object + 0x70u + 4u * i) == 0x3f000000u + i);
                const uint32_t position[] = {0x3f00000cu, 0x3f00000du, 0x3f00000eu, 0x3f800000u};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    GA2T_CHECK(get32(object + 0xb0u + 4u * i) == position[i]);
                    GA2T_CHECK(get32(object + 0xc0u + 4u * i) == position[i]);
                    GA2T_CHECK(get32(object + 0xf0u + 4u * i) == 0x22220000u + i);
                }
                GA2T_CHECK(get32(object + 0xdcu) == kShooter && get32(object + 0xe0u) == value &&
                           get32(object + 0xe4u) == kOwnerUnit);
                const uint32_t effect = get32(object + 0xe8u);
                GA2T_CHECK(effect >= 0x00b00000u && effect < 0x00b40000u);
                const uint32_t params[] = {0x41a00000u, 0xa5u, 0xc1u, 0xfeu, 1u, 1u, kSize18, kSize1c,
                                           0x3d4cccccu, 1u, 6u, 0x44fa0000u, 0x41c80000u};
                for (uint32_t i = 0; i < 13u; ++i)
                    GA2T_CHECK(get32(effect + 0x164u + 4u * i) == params[i]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                GA2T_CHECK(get32(effect + 0x19cu) == kMatrix);
#else
                GA2T_CHECK(get32(effect + 0x198u) == 1u && get32(effect + 0x19cu) == 0u && get32(effect + 0x1a0u) == kMatrix);
#endif
                GA2T_CHECK(get32(object + 0xd0u) == 0x41200000u && get32(object + 0xd4u) == 0u &&
                           get32(object + 0xd8u) == 0x40200000u && get32(object + 0x100u) == 0u);
                GA2T_CHECK(get32(kShooter + kCounter) == 93u);
                const int32_t first = 0x104;
                float angle = 1.0f / (static_cast<float>(first % 255) + 1.0f);
                angle = (angle + angle) * floatOf(0x40490fdau);
                GA2T_CHECK(get32(object + 0x108u) == floatBitsOf(angle));
                GA2T_CHECK(get32(object + 0x104u) == (value != 0u ? 0x3f800000u : 0xbf800000u));
            }
        }
    }

    int runW204Objects()
    {
        using namespace obj204;
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        plainCases(env);
        inPlaceCases(env);
        drawTaskCases(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        colourCases(env);
#endif
        shotCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW204Objects);
}
GA2_END_DISC_NS
