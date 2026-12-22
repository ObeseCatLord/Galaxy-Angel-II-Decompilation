// t198: the effect object constructors. Heap, handle tables, the draw record list and the model pools are synthetic; the
// expected handler, routine and vtable words are the listings' per disc numbers.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kBigHeap = 0x00a00000u, kGame = 0x00b00000u, kObjects = 0x00c00000u, kAtoms = 0x00d00000u;
        constexpr uint32_t kTable = 0x00600000u, kDescs = 0x00601000u, kMotions = 0x00603000u, kClump = 0x00609000u;
        constexpr uint32_t kFrames = 0x0060a000u, kMaterials = 0x0060b000u, kAtomics = 0x0060c000u, kKeys = 0x0060d000u;
        constexpr uint32_t kElements = 0x0060e000u, kState = 0x0060f000u;
        constexpr uint32_t kOwner = 0x00610000u, kList = 0x00610100u, kSentinel = 0x00610200u;
        constexpr uint32_t kSource = 0x00620000u, kParams = 0x00622000u, kPlace = 0x00623000u, kSide = 0x00624000u;

        constexpr uint32_t kHeaps198[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t kSerial[]{0x2bceb8u, 0x2d93b8u, 0x2be9b8u, 0x2e7438u, 0x2da460u};
        struct Vt198
        {
            uint32_t at8, at2c, at24, record;
        };
        constexpr Vt198 kVt198[]{{0x2d4e90u, 0x2d4eb8u, 0x2d4ed0u, 0x2d3f28u},
                                 {0x2f1588u, 0x2f15b0u, 0x2f15c8u, 0x2f0528u},
                                 {0x2d69d8u, 0x2d6a00u, 0x2d6a18u, 0x2d5a28u},
                                 {0x2ff718u, 0x2ff740u, 0x2ff758u, 0x2fe628u},
                                 {0x2f2648u, 0x2f2670u, 0x2f2688u, 0x2f15e8u}};

        uint32_t bitsOf198(float f)
        {
            uint32_t bits;
            std::memcpy(&bits, &f, 4u);
            return bits;
        }
        uint32_t motion198(uint32_t slot) { return kMotions + 0x40u * slot; }

        // `slots` model descriptions, told apart by their motion data; the pools sit at `pools`
        void seedModels198(uint32_t pools, uint32_t slots)
        {
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(pools), kObjects, 110 * 0x400, 0x400);
            AxlFixedMemPool_Init(gptr<void>(pools + 0x18u), kAtoms, 220 * 0x800, 0x800);
            for (uint32_t i = 0; i < slots; ++i)
            {
                put32(kDescs + 0x40u * i + 0xcu, kClump);
                put32(kDescs + 0x40u * i + 0x1cu, motion198(i));
                put32(motion198(i) + 0x10u, 0x5f544d41u);
                put32(motion198(i) + 0x14u, 1u);
                put32(motion198(i) + 0x20u, 100u); // frames: an update at time 0 keeps the state word
            }
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 1u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 1u);
            put32(kClump + 0x20u, kState);
            put32(kFrames, 1u);
            put32(kFrames + 0x1cu, 2u);
            put32(kMaterials, 0xaa01u);
            put32(kMaterials + 0x50u, kElements + 0x10u);
            put32(kMaterials + 0x54u, kElements + 0x10u);
            put32(kMaterials + 0x58u, 1u);
            put32(kElements + 0x10u, kMaterials + 0x50u);
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            put32(kAtomics + 0x10u, kKeys);
            put32(kAtomics + 0x14u, kKeys + 4u);
        }

        void seedObjects198()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            seedHeap(kHeaps198[GA2_DISC], kBigHeap, 0x40000u);
            put32(kData_Ptr_SlgListOwner_t198, kOwner);
            put32(kOwner + 4u, kList);
            put32(kList + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Ptr_SlgGame_t198, kGame);
            put32(kSerial[GA2_DISC], 0x40u);
        }

        // the object and record words every constructor sets
        uint32_t expectEffect198(uint32_t obj, uint32_t handler, uint32_t tick, uint32_t draw)
        {
            const Vt198 &v = kVt198[GA2_DISC];
            GA2T_CHECK(obj >= kBigHeap && obj < kBigHeap + 0x40000u);
            GA2T_CHECK(get32(obj + 8u) == v.at8 && get32(obj + 0x2cu) == v.at2c && get32(obj + 0x24u) == v.at24);
            GA2T_CHECK(get32(kSerial[GA2_DISC]) == 0x41u);
            GA2T_CHECK(get32(obj + 0x4cu) == handler && get32(obj + 0x50u) == tick);
            const uint32_t record = get32(obj + 0x60u);
            GA2T_CHECK(get32(record) == 3u && get32(record + 4u) == 0u && get32(record + 8u) == 0u);
            GA2T_CHECK(get32(record + 0xcu) == 0u && get32(record + 0x1cu) == v.record);
            GA2T_CHECK(get32(record + 0x10u) == 1u && get32(record + 0x14u) == 0u && get32(record + 0x18u) == 1u);
            GA2T_CHECK(get32(record + 0x20u) == draw && get32(record + 0x24u) == obj);
            const uint32_t node = get32(kSentinel + 4u);
            GA2T_CHECK(node != kSentinel && get32(node + 8u) == record);
            return record;
        }
        // a cloned model made from description `slot`: its float +4 and word +0 of the anim block
        void expectModel198(uint32_t model, uint32_t slot, float value, int word)
        {
            GA2T_CHECK(model >= kObjects && model < kObjects + 110u * 0x400u);
            const uint32_t anim = get32(model + 4u);
            GA2T_CHECK(get32(anim + 0x1cu) == motion198(slot));
            GA2T_CHECK(get32(anim + 4u) == bitsOf198(value));
            if (word >= 0)
                GA2T_CHECK(get32(anim) == static_cast<uint32_t>(word));
        }

        template <class Body>
        void onEffect198(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                body(c, rt);
            });
        }

        void seedWords198(uint32_t at, uint32_t count, uint32_t base)
        {
            for (uint32_t i = 0; i < count; ++i)
                put32(at + 4u * i, bitsOf198(static_cast<float>(base + i)));
        }
        bool identityAt198(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                if (get32(at + 4u * i) != (i % 5u == 0u ? 0x3f800000u : 0u))
                    return false;
            return true;
        }

        // ---------------------------------------------------------------- C03034
        void ownedCases198()
        {
            constexpr uint32_t kHandler[]{0x1c58f0u, 0x1c9fa8u, 0x1c7390u, 0x1d15f8u, 0x1cab40u};
            constexpr uint32_t kTick[]{0x1c64d0u, 0x1cab50u, 0x1c7f70u, 0x1d21b0u, 0x1cb6e8u};
            constexpr uint32_t kDraw[]{0x1c5c38u, 0x1ca2e8u, 0x1c76d8u, 0x1d1948u, 0x1cae80u};
            constexpr uint32_t kBudget[]{0x1dcu, 0x210u, 0x1dcu, 0x21cu, 0x210u};
            constexpr uint32_t kFrame[]{0x7eb8b8u, 0x509340u, 0x7ed548u, 0x517bc8u, 0x50a7c0u};
            World world;
            seedObjects198();
            seedWords198(kPlace, 16u, 1u); // rows (1..4) (5..8) (9..12) (13..16)
            put32(kSource + 0xcu, bitsOf198(2.0f));
            put32(kSource + 0x18u, 0x1818u);
            put32(kSource + 0x1cu, 30u);
            put32(kSide + kBudget[GA2_DISC], 100u);
            put32(kFrame[GA2_DISC], 0x7777u);
            uint64_t result = 0u;
            onEffect198(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = enter<&Game_NewOwnedEffect_C03034>(kAddr_Game_NewOwnedEffect_C03034, c, rt, {kSource, kSide, kPlace});
            });
            const uint32_t obj = static_cast<uint32_t>(result);
            (void)expectEffect198(obj, kHandler[GA2_DISC], kTick[GA2_DISC], kDraw[GA2_DISC]);
            const float want[]{13.0f, 14.0f, 15.0f, 9.0f * 2.0f + 13.0f, 10.0f * 2.0f + 14.0f, 11.0f * 2.0f + 15.0f};
            for (uint32_t i = 0; i < 6u; ++i)
                GA2T_CHECK(get32(obj + 0x68u + 4u * i) == bitsOf198(want[i]));
            GA2T_CHECK(get32(obj + 0x64u) == kSource && get32(obj + 0x80u) == kSide && get32(obj + 0x84u) == 0x1818u);
            GA2T_CHECK(get32(obj + 0x88u) == kPlace && get32(obj + 0x8cu) == 1u && get32(obj + 0x90u) == 0x7777u);
            GA2T_CHECK(get32(kSide + kBudget[GA2_DISC]) == 70u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ---------------------------------------------------------------- C07064
        void modelSetCases198()
        {
            constexpr uint32_t kHandler[]{0x1b0e88u, 0u, 0x1b2928u, 0u, 0u};
            constexpr uint32_t kTick[]{0x1b1b30u, 0u, 0x1b35d0u, 0u, 0u};
            constexpr uint32_t kDraw[]{0x1b1768u, 0u, 0x1b3208u, 0u, 0u};
            struct Case
            {
                uint64_t flag;
                uint32_t type, state, mark, newState;
            };
            const Case cases[] = {{1u, 0x23f0u, 0u, 0u, 1u},           {1u, 0x23f0u, 1u, 0u, 1u},
                                  {1u, 0x23f1u, 5u, 0u, 5u},           {0u, 0x23f1u, 5u, 1u, 5u},
                                  {0u, 0x23f0u, 5u, 0u, 1u},           {0u, 7u, 5u, 0u, 5u},
                                  {0x100000000ull, 0x23f1u, 5u, 0u, 5u}};
            for (const Case &k : cases)
            {
                World world;
                seedObjects198();
                seedModels198(kGame + 0x5c0u, 32u);
                put32(kGame + 0x5b4u, kTable);
                for (uint32_t i = 0; i < 32u; ++i)
                    put32(kTable + 4u * i, kDescs + 0x40u * i);
                put32(kGame + 0x448u, 0x1234u);
                seedWords198(kSource + 0x710u, 16u, 100u);
                seedWords198(kSource + 0x180u, 3u, 200u);
                seedWords198(kPlace, 16u, 300u);
                put32(kSource + 0x1dcu, 1000u);
                put32(kSource + 0x280u, bitsOf198(2.5f));
                put32(kSource + 0x338u, k.state);
                put32(kParams + 4u, k.type);
                put32(kParams + 8u, kPlace);
                put32(kParams + 0x1cu, 0x1c1cu);
                put32(kParams + 0x28u, 7u);
                uint64_t result = 0u;
                onEffect198(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&Game_NewModelSetEffect_C07064>(kAddr_Game_NewModelSetEffect_C07064, c, rt,
                                                                   {kSource, kParams, k.flag});
                });
                const uint32_t obj = static_cast<uint32_t>(result);
                (void)expectEffect198(obj, kHandler[GA2_DISC], kTick[GA2_DISC], kDraw[GA2_DISC]);
                const bool on = k.flag != 0u;
                if (on && (k.type == 0x23f0u || k.type == 0x23f1u))
                {
                    const uint32_t first = get32(obj + 0x64u);
                    expectModel198(first, k.type == 0x23f0u ? 0xeu : 0xfu, 0.0f, 1);
                    GA2T_CHECK(std::memcmp(mem(first + 0x10u), mem(kSource + 0x710u), 0x30u) == 0);
                    GA2T_CHECK(std::memcmp(mem(first + 0x40u), mem(kSource + 0x180u), 0xcu) == 0);
                }
                else if (!on)
                    GA2T_CHECK(get32(obj + 0x64u) == 0u);
                const uint32_t second = get32(obj + 0x68u), third = get32(obj + 0x6cu);
                expectModel198(second, 0x12u, on ? 0.0f : 1.0f, on ? 1 : 0);
                expectModel198(third, 0x13u, 0.0f, -1);
                GA2T_CHECK(std::memcmp(mem(second + 0x10u), mem(kPlace), 0x40u) == 0);
                GA2T_CHECK(std::memcmp(mem(third + 0x10u), mem(kPlace), 0x40u) == 0);
                GA2T_CHECK(get32(obj + 0x70u) == kSource && get32(obj + 0x74u) == kParams);
                GA2T_CHECK(identityAt198(obj + 0x80u));
                GA2T_CHECK(std::memcmp(mem(obj + 0xc0u), mem(kPlace + 0x30u), 0xcu) == 0);
                GA2T_CHECK(get32(obj + 0xdcu) == 0u && get32(obj + 0xe0u) == 0x1c1cu);
                GA2T_CHECK(get32(obj + 0xe4u) == static_cast<uint32_t>(k.flag) && get32(obj + 0xe8u) == 0u);
                GA2T_CHECK(get32(obj + 0xecu) == 0u && get32(obj + 0xf0u) == 0u && get32(obj + 0xf4u) == k.mark);
                GA2T_CHECK(get32(obj + 0xf8u) == 0x1234u && get32(obj + 0xfcu) == 0u && get32(obj + 0x100u) == 0u);
                GA2T_CHECK(get32(kSource + 0x1dcu) == 983u && get32(kSource + 0x1e8u) == 0u);
                GA2T_CHECK(get32(kSource + 0x338u) == k.newState);
            }
        }
#else
        // ---------------------------------------------------------------- C02438
        void scaledCases198()
        {
            constexpr uint32_t kHandler[]{0u, 0x1a7f08u, 0u, 0x1ad4a8u, 0x1a8a90u};
            constexpr uint32_t kTick[]{0u, 0x1a7c10u, 0u, 0x1ad1b0u, 0x1a8798u};
            constexpr uint32_t kDraw[]{0u, 0x1a7820u, 0u, 0x1acdc0u, 0x1a83a8u};
            const uint32_t models = GA2_DISC == 3 ? 0x728u : 0x664u, pools = GA2_DISC == 3 ? 0x734u : 0x670u;
            struct Case
            {
                uint32_t objects, atoms, random;
                bool made;
            };
            // 0x80000001 takes the halved conversion of a word with the top bit set
            const Case cases[] = {{99u, 200u, 1u, false}, {100u, 199u, 1u, false},  {100u, 200u, 0u, true},
                                  {110u, 220u, 1u, true}, {110u, 220u, 0x80000001u, true}};
            for (const Case &k : cases)
            {
                World world;
                seedObjects198();
                seedModels198(kGame + pools, 4u);
                put32(kGame + pools + 0xcu, k.objects);
                put32(kGame + pools + 0x24u, k.atoms);
                put32(kGame + models, kTable);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kTable + 4u * i, kDescs + 0x40u * i);
                seedWords198(kPlace, 4u, 50u);
                uint64_t result = 1u;
                // the global generator: index word, the next draw is the word at +8
                put32(kData_AxlBss + 0x1da0u, 0u);
                put32(kData_AxlBss + 0x1da8u, k.random);
                const float unit = k.random >= 0x80000000u
                                       ? 2.0f * static_cast<float>(static_cast<int32_t>((k.random >> 1) | (k.random & 1u)))
                                       : static_cast<float>(k.random);
                const float want = 2.0f + 8.0f * (unit / 4294967040.0f);
                onEffect198(world, [&](R5900Context &c, PS2Runtime &rt) {
                    c.f[12] = 2.0f;
                    c.f[13] = 10.0f;
                    result = enter<&Game_NewScaledModelEffect_C02438>(kAddr_Game_NewScaledModelEffect_C02438, c, rt,
                                                                      {kPlace, 2u, 0x8484u});
                });
                const uint32_t obj = static_cast<uint32_t>(result);
                if (!k.made)
                {
                    GA2T_CHECK(obj == 0u && get32(kSerial[GA2_DISC]) == 0x40u);
                    continue;
                }
                (void)expectEffect198(obj, kHandler[GA2_DISC], kTick[GA2_DISC], kDraw[GA2_DISC]);
                GA2T_CHECK(std::memcmp(mem(obj + 0x70u), mem(kPlace), 0x10u) == 0);
                GA2T_CHECK(get32(obj + 0x80u) == bitsOf198(want) && get32(obj + 0x84u) == 0x8484u);
                const uint32_t model = get32(obj + 0x64u);
                expectModel198(model, 2u, 0.0f, 1);
                GA2T_CHECK(std::memcmp(mem(model + 0x40u), mem(kPlace), 0x10u) == 0);
            }
        }

        // ---------------------------------------------------------------- C03134
        void mugenSetCases198()
        {
            constexpr uint32_t kHandler[]{0u, 0x1d82a8u, 0u, 0x1dfb78u, 0x1d8e40u};
            constexpr uint32_t kTick[]{0u, 0x1d9198u, 0u, 0x1e0a88u, 0x1d9d30u};
            constexpr uint32_t kDraw[]{0u, 0x1d8e18u, 0u, 0x1e0708u, 0x1d99b0u};
            const bool e1 = GA2_DISC == 3;
            const uint32_t models = e1 ? 0x728u : 0x664u, pools = e1 ? 0x734u : 0x670u, matrix = e1 ? 0x870u : 0x780u,
                           budget = e1 ? 0x21cu : 0x210u, clear = e1 ? 0x228u : 0x21cu, rate = e1 ? 0x2e0u : 0x2ccu,
                           state = e1 ? 0x398u : 0x378u, gameTick = e1 ? 0x4f0u : 0x450u;
            struct Case
            {
                uint64_t flag;
                uint32_t type, state, newState, marked, fc, f8, lone;
            };
            const Case cases[] = {
                {1u, 0x23f0u, 0u, 1u, 1u, 0x3fd55555u, 0u, 0u},
                {1u, 0x23f0u, 1u, 1u, 0u, 0x3fd55555u, 0u, 0u},
                {1u, 0x23f1u, 5u, 5u, 0u, 0x3fd55555u, 0x3f199999u, 0u},
                {0u, 0x23f1u, 5u, 5u, 0u, 0u, 0u, 1u},
                {0u, 0x23f0u, 5u, 1u, 1u, 0u, 0u, 0u},
                {0x100000000ull, 7u, 5u, 5u, 0u, 0x3fd55555u, 0u, 0u},
            };
            for (const Case &k : cases)
            {
                if (k.flag != 0u && k.type == 7u)
                    continue; // no first model is made and the fresh object holds none
                World world;
                seedObjects198();
                seedModels198(kGame + pools, 80u);
                put32(kGame + models, kTable);
                for (uint32_t i = 0; i < 80u; ++i)
                    put32(kTable + 4u * i, kDescs + 0x40u * i);
                put32(kGame + gameTick, 0x4321u);
                seedWords198(kSource + matrix, 16u, 100u);
                seedWords198(kSource + 0x190u, 3u, 200u);
                seedWords198(kPlace, 16u, 300u);
                put32(kSource + budget, 1000u);
                put32(kSource + rate, bitsOf198(2.5f));
                put32(kSource + state, k.state);
                put32(kSource + clear, 9u);
                put32(kParams + 4u, k.type);
                put32(kParams + 8u, kPlace);
                put32(kParams + 0x20u, 0x2020u);
                put32(kParams + 0x2cu, 7u);
                uint64_t result = 0u;
                onEffect198(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&Game_NewModelSetEffect_C03134>(kAddr_Game_NewModelSetEffect_C03134, c, rt,
                                                                   {kSource, 0x7c7cu, kParams, k.flag});
                });
                const uint32_t obj = static_cast<uint32_t>(result);
                (void)expectEffect198(obj, kHandler[GA2_DISC], kTick[GA2_DISC], kDraw[GA2_DISC]);
                const bool on = k.flag != 0u;
                if (on)
                {
                    const uint32_t first = get32(obj + 0x64u);
                    expectModel198(first, k.type == 0x23f0u ? 0xdu : 0xeu, 0.0f, 1);
                    GA2T_CHECK(std::memcmp(mem(first + 0x10u), mem(kPlace), 0x40u) == 0);
                    GA2T_CHECK(std::memcmp(mem(first + 0x40u), mem(kPlace + 0x30u), 0xcu) == 0);
                }
                else
                    GA2T_CHECK(get32(obj + 0x64u) == 0u);
                const uint32_t slots[]{0x10u, 0x48u, 0xfu};
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t model = get32(obj + 0x68u + 4u * i);
                    if (i < 2u)
                        expectModel198(model, slots[i], 0.0f, -1);
                    else
                        GA2T_CHECK(get32(get32(model + 4u) + 0x1cu) == motion198(slots[i]));
                    GA2T_CHECK(std::memcmp(mem(model + 0x10u), mem(kPlace), 0x40u) == 0);
                }
                GA2T_CHECK(get32(obj + 0x74u) == 0u && get32(obj + 0x78u) == kSource && get32(obj + 0x7cu) == 0x7c7cu);
                GA2T_CHECK(get32(obj + 0x80u) == 0u && get32(obj + 0x84u) == kParams);
                GA2T_CHECK(identityAt198(obj + 0x90u));
                GA2T_CHECK(std::memcmp(mem(obj + 0xd0u), mem(kPlace + 0x30u), 0xcu) == 0);
                GA2T_CHECK(get32(obj + 0xecu) == 0u && get32(obj + 0xf0u) == 0x2020u);
                GA2T_CHECK(get32(obj + 0xf4u) == static_cast<uint32_t>(k.flag) && get32(obj + 0xf8u) == k.f8);
                GA2T_CHECK(get32(obj + 0xfcu) == k.fc && get32(obj + 0x100u) == 1u && get32(obj + 0x104u) == 1u);
                GA2T_CHECK(get32(obj + 0x108u) == 0x3f5dddddu && get32(obj + 0x10cu) == 0u);
                GA2T_CHECK(get32(obj + 0x110u) == 0x3f800000u && get32(obj + 0x114u) == k.lone);
                GA2T_CHECK(get32(obj + 0x118u) == 0x4321u && get32(obj + 0x11cu) == 0u && get32(obj + 0x120u) == 0u);
                GA2T_CHECK(get32(obj + 0x124u) == k.marked);
                GA2T_CHECK(get32(kSource + budget) == 983u && get32(kSource + clear) == 0u);
                GA2T_CHECK(get32(kSource + state) == k.newState);
            }
        }
#endif
    }

    int runW198Effects()
    {
        const int before = counters().failures;
        ownedCases198();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        modelSetCases198();
#else
        scaledCases198();
        mugenSetCases198();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198Effects);
}
GA2_END_DISC_NS
