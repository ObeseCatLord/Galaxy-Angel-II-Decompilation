// t194: the constructors (C03540, C03560, C04212), the model object update (C03353), the display flip (C04649) and the
// movie input reset (C05030). Expected values come from the instruction listings; per disc numbers are the listings'.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t194_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u,
                           kFree = 0x00702200u, kBigHeap = 0x00a00000u;

        void seedHandleTables()
        {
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
        }

        struct Vtables
        {
            uint32_t first, second, third;
        };
        constexpr Vtables kV3540[]{{0x2d5ee8u, 0x2d5f28u, 0x2d5f10u},
                                   {0x2f2700u, 0x2f2740u, 0x2f2728u},
                                   {0x2d7a30u, 0x2d7a70u, 0x2d7a58u},
                                   {0x300940u, 0x300980u, 0x300968u},
                                   {0x2f37c0u, 0x2f3800u, 0x2f37e8u}};
        constexpr Vtables kV3560[]{{0x2d5f40u, 0x2d5f80u, 0x2d5f68u},
                                   {0x2f2758u, 0x2f2798u, 0x2f2780u},
                                   {0x2d7a88u, 0x2d7ac8u, 0x2d7ab0u},
                                   {0x300998u, 0x3009d8u, 0x3009c0u},
                                   {0x2f3818u, 0x2f3858u, 0x2f3840u}};
        constexpr Vtables kV4212[]{{0x2d6628u, 0x2d6668u, 0x2d6650u},
                                   {0x2f2e40u, 0x2f2e80u, 0x2f2e68u},
                                   {0x2d8170u, 0x2d81b0u, 0x2d8198u},
                                   {0x301080u, 0x3010c0u, 0x3010a8u},
                                   {0x2f3f00u, 0x2f3f40u, 0x2f3f28u}};
        constexpr uint32_t kDelegate3560[]{0x294468u, 0x2b0918u, 0x295f78u, 0x2be960u, 0x2b1998u};
        constexpr uint32_t kDelegate4212[]{0x2982e8u, 0x2b47a0u, 0x299df8u, 0x2c2810u, 0x2b5820u};
        void expectVtables(uint32_t self, const Vtables &v)
        {
            GA2T_CHECK(get32(self + 8u) == v.first);
            GA2T_CHECK(get32(self + 0x24u) == v.second);
            GA2T_CHECK(get32(self + 0x2cu) == v.third);
        }

        void test3540()
        {
            World world;
            seedHandleTables();
            std::memset(mem(kObj), 0xc3, 0x400u);
            uint64_t result = 0u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = enter<&Game_ConstructTask_C03540>(kAddr_Game_ConstructTask_C03540, c, rt, {kObj});
            });
            GA2T_CHECK(static_cast<uint32_t>(result) == kObj + 0x218u);
            expectVtables(kObj, kV3540[GA2_DISC]);
            GA2T_CHECK(get32(kObj + 0x34u) == 0x18u);
            for (uint32_t o = 0x48u; o < 0xa8u; o += 4u)
                GA2T_CHECK(get32(kObj + o) == 0u);
            for (uint32_t k = 0; k < 16u; ++k)
            {
                const uint32_t record = kObj + 0x18u * k;
                for (const uint32_t o : {0xa8u, 0xacu, 0xb0u, 0xb4u, 0xb8u})
                    GA2T_CHECK(get32(record + o) == 0u);
                GA2T_CHECK(get32(record + 0xbcu) == 0xbf800000u);
            }
            GA2T_CHECK(get32(kObj + 0x228u) == 0xffffffffu);
            GA2T_CHECK(allBytes(kObj + 0x22cu, 0x40u, 0xc3u));
            GA2T_CHECK(allBytes(kObj + 0x38u, 4u, 0xc3u));
        }

        // a fixed pool with three nodes and an empty sorted list at kList
        constexpr uint32_t kList = 0x00620000u, kNodes = 0x00621000u;
        void seedNodes()
        {
            put32(kData_FixedPool_2b6690 + 0xcu, 3u);
            put32(kData_FixedPool_2b6690 + 0x10u, kNodes);
            std::memset(mem(kNodes), 0xcc, 0x300u);
            put32(kNodes, kNodes + 0x100u);
            put32(kList, kList);
            put32(kList + 4u, kList);
        }
        void expectNode(uint32_t self, uint32_t stored, uint32_t function, uint32_t key)
        {
            GA2T_CHECK(stored == kNodes);
            GA2T_CHECK(get32(kList) == kNodes && get32(kList + 4u) == kNodes);
            GA2T_CHECK(get32(kNodes + 0x78u) == function && get32(kNodes + 0x7cu) == self);
            GA2T_CHECK(get32(kNodes + 0xcu) == key && get32(kNodes + 0x10u) == 0x60000000u);
        }
        constexpr uint32_t kHeaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t kHeap = kHeaps[GA2_DISC];
        void seedHeaps() { seedHeap(kHeap, kBigHeap, 0x40000u); }

        void test3560()
        {
            World world;
            seedHandleTables();
            seedNodes();
            seedHeaps();
            std::memset(mem(kObj), 0xc3, 0x400u);
            uint64_t result = 0u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = enter<&Game_ConstructTask_C03560>(kAddr_Game_ConstructTask_C03560, c, rt, {kObj, kList});
            });
            GA2T_CHECK(static_cast<uint32_t>(result) == kNodes);
            expectVtables(kObj, kV3560[GA2_DISC]);
            GA2T_CHECK(get32(kObj + 0x34u) == 0x19u);
            GA2T_CHECK(get32(kObj + 0x48u) == kList);
            expectNode(kObj, get32(kObj + 0x4cu), kDelegate3560[GA2_DISC], 0x5dcu);
            std::vector<uint32_t> made;
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const uint32_t object = get32(kObj + 0x50u + 0xa0u * i);
                GA2T_CHECK(object >= kBigHeap && object < kBigHeap + 0x40000u);
                for (const uint32_t other : made)
                    GA2T_CHECK(object >= other + 0x1c24u || other >= object + 0x1c24u);
                made.push_back(object);
                // C03268 ran on it
                GA2T_CHECK(get32(object + 0x1c00u) == 0u && get32(object + 0x1c10u) == 0x3e4cccccu);
                GA2T_CHECK(get32(kObj + 0x5cu + 0xa0u * i) == 0u);
                GA2T_CHECK(allBytes(kObj + 0x54u + 0xa0u * i, 8u, 0xc3u));
                GA2T_CHECK(allBytes(kObj + 0x60u + 0xa0u * i, 0x90u, 0xc3u));
            }
        }

        void test4212()
        {
            constexpr bool wide = GA2_DISC == 1 || GA2_DISC == 3 || GA2_DISC == 4;
            constexpr uint32_t top = wide ? 0x90u : 0x88u, lower = 0x74u, second = wide ? 0xb4u : 0xa4u,
                               size = wide ? 0x1000u : 0xe00u;
            World world;
            seedHandleTables();
            seedNodes();
            seedHeaps();
            std::memset(mem(kObj), 0xc3, 0x400u);
            const uint32_t used = get32(kHeap + 0x34u);
            uint64_t result = 0u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = enter<&Game_ConstructTask_C04212>(kAddr_Game_ConstructTask_C04212, c, rt, {kObj, kList});
            });
            const uint32_t buffer = static_cast<uint32_t>(result);
            GA2T_CHECK(buffer >= kBigHeap && buffer < kBigHeap + 0x40000u);
            const uint32_t now = get32(kHeap + 0x34u), taken = now > used ? now - used : used - now;
            GA2T_CHECK(taken >= size && taken < size + 0x40u);
            expectVtables(kObj, kV4212[GA2_DISC]);
            GA2T_CHECK(get32(kObj + 0x34u) == 0x1au);
            GA2T_CHECK(get32(kObj + 0x48u) == 0u && get32(kObj + 0x4cu) == kList);
            expectNode(kObj, get32(kObj + 0x50u), kDelegate4212[GA2_DISC], 0x41au);
            GA2T_CHECK(get32(kObj + 0x54u) == 0u && get32(kObj + 0x58u) == buffer);
            GA2T_CHECK(get32(kObj + 0x5cu) == 0x40u && get32(kObj + 0x60u) == 0u);
            GA2T_CHECK(get32(kObj + top) == 0u && get32(kObj + lower) == 0u);
            GA2T_CHECK(get32(kObj + 0x70u) == 0u && get32(kObj + second) == 0u);
            GA2T_CHECK(allBytes(kObj + 0x64u, 0xcu, 0xc3u));
            GA2T_CHECK(allBytes(kObj + 0x78u, top - 0x78u, 0xc3u));
            GA2T_CHECK(allBytes(kObj + second + 4u, 0x20u, 0xc3u));
        }

        // ------------------------------------------------------------------------------------------ C03353
        constexpr uint32_t kSelf = 0x00630000u, kRecords = 0x00631000u, kModel = 0x00632000u, kClump = 0x00632100u,
                           kNode = 0x00632200u, kAnim = 0x00633000u, kFrames = 0x00633100u, kData = 0x00634000u,
                           kObjects = 0x00635000u, kDest = 0x00636000u, kExpected = 0x00637000u;

        void identity(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                put32(at + 4u * i, i % 5u == 0u ? 0x3f800000u : 0u);
        }
        void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }

        void testModel()
        {
            struct Case
            {
                int32_t index;
                uint32_t count;
                uint32_t flags;
                float rate8, rate0, rate4;
                bool animate;
            };
            const Case cases[]{{0, 2u, 2u, 1.0f, 2.0f, 3.0f, true},
                               {1, 2u, 0xffffffffu, -40.0f, 0.0f, 0.25f, false},
                               {1, 2u, 2u, 0.0f, -0.0f, 0.0f, true},
                               {0, 2u, 0xfffffffdu, 1.0f, 2.0f, 3.0f, true},
                               {-1, 2u, 2u, 0.5f, 0.75f, 1.25f, false},
                               {2, 2u, 2u, 0.5f, 0.75f, 1.25f, false},
                               {5, 0x80000000u, 2u, 1.0f, 1.0f, 1.0f, false}};
            for (const Case &k : cases)
            {
                World world;
                std::memset(mem(kSelf), 0, 0x100u);
                std::memset(mem(kRecords), 0, 0x400u);
                std::memset(mem(kModel), 0, 0x400u);
                std::memset(mem(kAnim), 0, 0x200u);
                std::memset(mem(kData), 0, 0x200u);
                std::memset(mem(kObjects), 0, 0x200u);
                std::memset(mem(kDest), 0x77, 0x200u);
                uint8_t low[0x100];
                std::memcpy(low, mem(0u), sizeof low);
                put32(kData_Word_AnimCount_t194, k.count);
                put32(kData_Ptr_AnimRecords_t194, kRecords);
                const bool inside = k.index >= 0 && static_cast<uint32_t>(k.index) < k.count;
                // an index outside the table reads the record at address 0
                const uint32_t record = inside ? kRecords + 0xa0u * static_cast<uint32_t>(k.index) : 0u;
                putF(record, k.rate0);
                putF(record + 4u, k.rate4);
                putF(record + 8u, k.rate8);
                put32(record + 0x98u, k.flags);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kSelf + 4u * i, 0x40000000u + i); // replaced by the rebuilt matrix
                putF(kSelf + 0x40u, 0.5f);
                putF(kSelf + 0x44u, -0.25f);
                putF(kSelf + 0x48u, 3.0f);
                put32(kSelf + 0x54u, static_cast<uint32_t>(k.index));
                put32(kSelf + 0x58u, kModel);
                put32(kSelf + 0x5cu, k.animate ? 0x100u : 0u);
                put32(kSelf + 0x60u, kAnim);
                put32(kModel + 4u, kClump);
                put32(kClump + 0xcu, kNode);
                identity(kNode + 0x30u);
                // the animation object of C04885 and C04886: time 1.0, one object, one frame
                put32(kAnim, 2u);
                putF(kAnim + 4u, 1.0f);
                putHalf(kAnim + 8u, 1u);
                put32(kAnim + 0xcu, kFrames);
                put32(kAnim + 0x14u, kObjects);
                put32(kAnim + 0x1cu, kData);
                put32(kObjects + 4u, 0x12345678u);
                put32(kFrames + 4u, kDest);
                put32(kFrames + 8u, kDest);

                const float dt = 0.5f;
                const bool turns = (k.flags & 2u) != 0u;
                float a8 = 3.0f, a0 = 0.5f, a4 = -0.25f;
                uint32_t before[16];
                std::memcpy(before, mem(kSelf), sizeof before);
                int32_t result = 0;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    ::ga2::g_env.ctx = &c; // for the natives called directly below
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // the VU0 constant register
                    if (turns)
                    {
                        if (k.rate8 != 0.0f)
                            a8 = Axl_WrapAngle(a8 + k.rate8 * dt);
                        if (k.rate0 != 0.0f)
                            a0 = Axl_WrapAngle(a0 + k.rate0 * dt);
                        if (k.rate4 != 0.0f)
                            a4 = Axl_WrapAngle(a4 + k.rate4 * dt);
                        const gptr<float> m(kExpected);
                        sceVu0UnitMatrix(m);
                        sceVu0RotMatrixZ(m, m, a8);
                        sceVu0RotMatrixX(m, m, a0);
                        sceVu0RotMatrixY(m, m, a4);
                    }
                    set(c, 29u, kSp);
                    c.f[12] = dt;
                    c.f[20] = 20.5f;
                    c.f[21] = -21.25f;
                    result = static_cast<int32_t>(
                        enter<&Game_UpdateModelObject_C03353>(kAddr_Game_UpdateModelObject_C03353, c, rt, {kSelf}));
                });
                GA2T_CHECK(result == 1);
                // the callee saved float registers go to the 0x30 byte frame
                GA2T_CHECK(get32(kSp - 0x30u + 0x18u) == floatBitsOf(20.5f));
                GA2T_CHECK(get32(kSp - 0x30u + 0x20u) == floatBitsOf(-21.25f));
                GA2T_CHECK(get32(kSelf + 0x48u) == floatBitsOf(a8));
                GA2T_CHECK(get32(kSelf + 0x40u) == floatBitsOf(a0));
                GA2T_CHECK(get32(kSelf + 0x44u) == floatBitsOf(a4));
                if (turns)
                    GA2T_CHECK(std::memcmp(mem(kSelf), mem(kExpected), 0x40u) == 0);
                else
                    GA2T_CHECK(std::memcmp(mem(kSelf), before, 0x40u) == 0);
                GA2T_CHECK(std::memcmp(mem(kNode + 0x70u), mem(kSelf), 0x40u) == 0);
                GA2T_CHECK(get32(kAnim + 4u) == floatBitsOf(k.animate ? 1.5f : 1.0f));
                GA2T_CHECK(get32(kDest + 0xb0u) == (k.animate ? 0x12345678u : 0x77777777u));
                std::memcpy(mem(0u), low, sizeof low);
            }
        }

        // ------------------------------------------------------------------------------------------ C04649
        void testDisplay()
        {
            const uint32_t env = kData_Buf_DisplayEnv_t194;
            constexpr uint32_t kChannel1 = 0x00640000u, kChannel2 = 0x00640100u;
            struct Case
            {
                uint32_t index, flags, chain;
                uint64_t display;
            };
            const Case cases[]{{0u, 0u, 0u, 0x0000000000000000ull},
                               {1u, 0xffffffefu, 0x00700000u, 0xffffffffffffffffull},
                               {5u, 0x10u, 0x00123450u, 0x89abcdef007ff801ull},
                               {0u, 0xffffffffu, 0u, 0x0123456789abcdefull}};
            for (const Case &k : cases)
            {
                for (const uint32_t mode : {0u, 4u})
                {
                    World world;
                    std::memset(mem(env), 0, 0x200u);
                    std::memset(mem(kChannel1), 0, 0x200u);
                    // the state block: selected entry 1 holds the index; bit 2 of its first word is C04607's
                    put32(kData_StateBlock_7f8d20, mode | 0xa0u);
                    put32(kData_StateBlock_7f8d20 + 0x34u, 1u);
                    put32(kData_StateBlock_7f8d20 + 0x28u, k.index);
                    put32(env + 0x50u, k.flags);
                    put32(env + 0x98u, 0x00222220u);
                    put32(env + 0x9cu, 0x33u);
                    put32(env + 0xa0u, k.chain);
                    put32(kData_SceTable10 + 4u, kChannel1);
                    put32(kData_SceTable10 + 8u, kChannel2);
                    const uint32_t record = env + 40u * k.index;
                    const uint64_t pmode = 0x1111222233334444ull, smode = 0x5555666677778888ull,
                                   dispfb = 0x9999aaaabbbbccccull;
                    put64(record, pmode);
                    put64(record + 8u, smode);
                    put64(record + 0x10u, dispfb);
                    put64(record + 0x18u, k.display);
                    const uint64_t field = (((k.display >> 12u) & 0x7ffu) + 1u) & 0x7ffu;
                    const uint64_t shifted = (k.display & ~(0x7ffull << 12u)) | (field << 12u);
                    uint64_t result = 0u;
                    ::ga2::g_env.ctx = &world.ctx;
                    const auto effects = world.record([&] { result = Game_FlipDisplay_C04649(); });
                    GA2T_CHECK(result == dispfb);
                    GA2T_CHECK(get32(env + 0x84u) == k.index);
                    std::vector<Effect> gs, want;
                    for (const Effect &e : effects)
                        if (e.kind == Effect::Store && e.addr >= 0x12000000u && e.addr < 0x12002000u)
                            gs.push_back(e);
                    const std::pair<uint32_t, uint64_t> writes[]{{0x12000020u, smode},  {0x12000000u, pmode},
                                                                 {0x12000090u, dispfb}, {0x120000a0u, k.display},
                                                                 {0x12000070u, dispfb}, {0x12000080u, shifted}};
                    GA2T_CHECK(gs.size() == 6u);
                    for (size_t i = 0; i < 6u && i < gs.size(); ++i)
                        GA2T_CHECK(gs[i].addr == writes[i].first && gs[i].lo == writes[i].second && gs[i].bytes == 8u);
                    const bool send = (k.flags & 0x10u) != 0u;
                    if (send && k.chain != 0u)
                    {
                        // sceDmaSend on channel 1: TADR, QWC 0, chain mode start
                        GA2T_CHECK(get32(kChannel1 + 0x30u) == k.chain && get32(kChannel1) == 0x105u);
                        GA2T_CHECK(get32(kChannel2) == 0u);
                    }
                    else if (send)
                    {
                        // sceDmaSendN on channel 2: MADR, QWC, normal mode start
                        GA2T_CHECK(get32(kChannel2 + 0x10u) == 0x00222220u && get32(kChannel2 + 0x20u) == 0x33u);
                        GA2T_CHECK(get32(kChannel2) == 0x101u);
                        GA2T_CHECK(get32(kChannel1) == 0u);
                    }
                    else
                        GA2T_CHECK(get32(kChannel1) == 0u && get32(kChannel2) == 0u);
                    GA2T_CHECK(get32(kData_StateBlock_7f8d20) == (mode | 0xa0u));
                }
            }
        }

        // ------------------------------------------------------------------------------------------ C05030
        void testIpuReset()
        {
            constexpr uint32_t kDecoder = 0x00651000u;
            constexpr uint32_t done = GA2_DISC == 3 ? 0x70u : 0x6cu, other = GA2_DISC == 3 ? 0x6cu : 0x70u;
            World world;
            const uint32_t object = kData_Obj_MpegDecoder_t194;
            std::memset(mem(object), 0x55, 0x1b0u);
            std::memset(mem(kDecoder), 0x5a, 0x1000u);
            put32(object + 0x40u, kDecoder);
            int32_t result = 0;
            std::vector<Effect> effects;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                effects = world.record([&] {
                    result = static_cast<int32_t>(
                        enter<&Game_ResetIpuInput_C05030>(kAddr_Game_ResetIpuInput_C05030, c, rt, {}));
                });
            });
            GA2T_CHECK(result == 0x1000b420);
            // sceMpegReset ran
            GA2T_CHECK(get32(object + 8u) == 0u && get32(kDecoder + 0x98u) == 0xffffffffu);
            GA2T_CHECK(get32(object + done) == 0u && get32(object + other) == 0x55555555u);
            GA2T_CHECK(get32(object + 0x1a0u) == 1u && get32(object + 0x1a8u) == 1u);
            GA2T_CHECK(get32(object + 0x1a4u) == 0x55555555u && get32(object + 0x1acu) == 0x55555555u);
            std::vector<Effect> dma;
            for (const Effect &e : effects)
                if (e.kind == Effect::Store && e.addr >= 0x1000b400u && e.addr < 0x1000b500u)
                    dma.push_back(e);
            const std::pair<uint32_t, uint32_t> writes[]{
                {0x1000b400u, 5u}, {0x1000b420u, 0u}, {0x1000b410u, 0u}, {0x1000b430u, 0u}};
            // sceMpegReset's own stores come first; the routine's four are the last
            GA2T_CHECK(dma.size() >= 4u);
            if (dma.size() > 4u)
                dma.erase(dma.begin(), dma.end() - 4);
            for (size_t i = 0; i < 4u && i < dma.size(); ++i)
                GA2T_CHECK(dma[i].addr == writes[i].first && dma[i].lo == writes[i].second && dma[i].bytes == 4u);
        }
    }

    int runW194Objects()
    {
        test3540();
        test3560();
        test4212();
        testModel();
        testDisplay();
        testIpuReset();
        return 0;
    }
    GA2T_REGISTER(runW194Objects);
}
GA2_END_DISC_NS
