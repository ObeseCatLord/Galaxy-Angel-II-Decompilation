// t182: the node releases, the render setters and flush, the model pools and clone, and AxlTexAttachClutImage.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t182.h"
#include "w_t162_support.h"

#include <cfloat>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t162test;

    namespace
    {
        // ---------------------------------------------------------------------------------- CG nodes
        constexpr uint32_t kCg182 = 0x00a00000u, kCells182 = 0x00a10000u, kSelf182 = 0x00a20000u;

        uint32_t node182(uint32_t n) { return kCg182 + 0x40u * n; }
        // the pool the released nodes go back to, empty at first; a released node is pushed on its free list
        void seedCg182()
        {
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_CgNodes_t173), kCg182, 0x1000, 0x40);
            put32(kData_Pool_CgNodes_t173 + 0xcu, 0u);
            put32(kData_Pool_CgNodes_t173 + 0x10u, 0u);
            for (uint32_t n = 0; n < 16u; ++n)
            {
                put32(node182(n), kCells182 + 0x40u * n);
                put32(node182(n) + 4u, kCells182 + 0x40u * n + 0x20u);
                put32(node182(n) + 8u, 3u); // a type that holds nothing
            }
        }
        std::vector<uint32_t> released182()
        {
            std::vector<uint32_t> list;
            uint32_t block = get32(kData_Pool_CgNodes_t173 + 0x10u);
            for (uint32_t i = 0; i < get32(kData_Pool_CgNodes_t173 + 0xcu) && i < 64u; ++i)
            {
                list.push_back(block);
                block = get32(block);
            }
            return list;
        }
        bool was182(std::initializer_list<uint32_t> newestFirst) { return released182() == std::vector<uint32_t>(newestFirst); }

        void releaseSingle182(bool guest)
        {
            // C01408
            {
                Env env;
                seedCg182();
                const uint32_t node = node182(1);
                put32(kSelf182, 0x1234u);
                put32(kSelf182 + 4u, node);
                put32(kSelf182 + 8u, 0u);
                put32(kSelf182 + 0xcu, 0u);
                put32(kSelf182 + 0x10u, 0x99u);
                put32(kSelf182 + 0x14u, 7u);
                put32(kSelf182 + 0x18u, 0x77u);
                put32(kSelf182 + 0x1cu, 0x88u);
                put32(kSelf182 + 0x20u, 0x55u);
                env.prepare();
                invoke<&Game_ReleaseNodeAndReader_C01408>(env, guest, kAddr_Game_ReleaseNodeAndReader_C01408, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node}) && get32(kSelf182 + 4u) == 0u && get32(kSelf182) == 0x1234u);
                GA2T_CHECK(get32(kSelf182 + 0x14u) == 0xffffffffu && get32(kSelf182 + 0x18u) == 0u &&
                           get32(kSelf182 + 0x1cu) == 0u && get32(kSelf182 + 0x10u) == 0u && get32(kSelf182 + 0x20u) == 0x55u);
                GA2T_CHECK(env.preserved());
                // no node: only the words
                put32(kSelf182, 0x1234u);
                put32(kSelf182 + 0x14u, 7u);
                env.prepare();
                invoke<&Game_ReleaseNodeAndReader_C01408>(env, guest, kAddr_Game_ReleaseNodeAndReader_C01408, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node}) && get32(kSelf182 + 0x14u) == 0xffffffffu && get32(kSelf182) == 0x1234u);
            }
            // C03396
            {
                Env env;
                seedCg182();
                put32(kSelf182 + 0x4cu, 0x1234u);
                put32(kSelf182 + 0x90u, node182(2));
                put32(kSelf182 + 0xa8u, 7u);
                env.prepare();
                invoke<&Game_ReleaseEffectNode_C03396>(env, guest, kAddr_Game_ReleaseEffectNode_C03396, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(2)}) && get32(kSelf182 + 0x90u) == 0u && get32(kSelf182 + 0xa8u) == 0xffffffffu &&
                           get32(kSelf182 + 0x4cu) == 0x1234u && env.preserved());
                put32(kSelf182 + 0xa8u, 7u);
                env.prepare();
                invoke<&Game_ReleaseEffectNode_C03396>(env, guest, kAddr_Game_ReleaseEffectNode_C03396, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(2)}) && get32(kSelf182 + 0xa8u) == 7u);
            }
            // C04073
            {
                Env env;
                seedCg182();
                put32(kSelf182 + 0x48u, 0x1234u);
                put32(kSelf182 + 0x4cu, node182(3));
                put32(kSelf182 + 0x50u, 9u);
                env.prepare();
                invoke<&Game_ReleaseNode4C_C04073>(env, guest, kAddr_Game_ReleaseNode4C_C04073, gptr<void>(kSelf182));
                env.prepare();
                invoke<&Game_ReleaseNode4C_C04073>(env, guest, kAddr_Game_ReleaseNode4C_C04073, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(3)}) && get32(kSelf182 + 0x4cu) == 0u && get32(kSelf182 + 0x50u) == 9u &&
                           get32(kSelf182 + 0x48u) == 0x1234u && env.preserved());
            }
#if !GA2_FAMILY_IS(A)
            // C03582: both words cleared, with or without a node
            {
                Env env;
                seedCg182();
                put32(kSelf182 + 0x4cu, node182(4));
                put32(kSelf182 + 0x50u, 9u);
                put32(kSelf182 + 0x54u, 11u);
                env.prepare();
                invoke<&Game_ReleaseNodePair_C03582>(env, guest, kAddr_Game_ReleaseNodePair_C03582, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(4)}) && get32(kSelf182 + 0x4cu) == 0u && get32(kSelf182 + 0x50u) == 0u &&
                           get32(kSelf182 + 0x54u) == 11u && env.preserved());
                put32(kSelf182 + 0x50u, 9u);
                env.prepare();
                invoke<&Game_ReleaseNodePair_C03582>(env, guest, kAddr_Game_ReleaseNodePair_C03582, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(4)}) && get32(kSelf182 + 0x50u) == 0u);
            }
#else
            // C06732
            {
                Env env;
                seedCg182();
                put32(kSelf182 + 0x20u, 0x1234u);
                put32(kSelf182 + 0x24u, node182(5));
                put32(kSelf182 + 0x28u, 9u);
                env.prepare();
                invoke<&Game_ReleaseNode24_C06732>(env, guest, kAddr_Game_ReleaseNode24_C06732, gptr<void>(kSelf182));
                env.prepare();
                invoke<&Game_ReleaseNode24_C06732>(env, guest, kAddr_Game_ReleaseNode24_C06732, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(5)}) && get32(kSelf182 + 0x24u) == 0u && get32(kSelf182 + 0x28u) == 9u &&
                           get32(kSelf182 + 0x20u) == 0x1234u && env.preserved());
            }
#endif
        }

        void releaseTables182(bool guest)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTable = 0x124u, kMark = 0x1ecu, kCount = 48u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTable = 0x158u, kMark = 0x250u, kCount = 60u;
#else
            constexpr uint32_t kTable = 0x128u, kMark = 0x1f0u, kCount = 48u;
#endif
            // C01535
            {
                Env env;
                seedCg182();
                put32(kSelf182 + 0x48u, 0x1234u);
                put32(kSelf182 + kTable + 0u, node182(1));
                put32(kSelf182 + kTable + 4u * 5u, node182(2));
                put32(kSelf182 + kTable + 4u * (kCount - 1u), node182(3));
                put32(kSelf182 + kTable + 4u * kCount, 0x5555u); // past the table
                put32(kSelf182 + kMark, 5u);
                env.prepare();
                invoke<&Game_ReleaseNodeTable_C01535>(env, guest, kAddr_Game_ReleaseNodeTable_C01535, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(3), node182(2), node182(1)}));
                bool clear = true;
                for (uint32_t i = 0; i < kCount; ++i)
                    clear = clear && get32(kSelf182 + kTable + 4u * i) == 0u;
                GA2T_CHECK(clear && get32(kSelf182 + kTable + 4u * kCount) == 0x5555u &&
                           get32(kSelf182 + kMark) == 0xffffffffu && env.preserved());
            }
            // C04142
            {
                Env env;
                seedCg182();
                struct Slot
                {
                    uint32_t key, flags;
                    bool goes;
                };
                const Slot slots[9] = {{5u, 4u, true},           {0xffffffffu, 4u, false}, {0u, 3u, false},
                                       {0u, 0xffffffffu, true},  {0x80000000u, 4u, false}, {1u, 0xcu, true},
                                       {1u, 0u, false},          {2u, 4u, true},           {1u, 4u, false}};
                put32(kSelf182 + 0x48u, 0x1234u);
                for (uint32_t i = 0; i < 9u; ++i)
                {
                    put32(kSelf182 + 0x4cu + 0x10u * i, slots[i].flags);
                    put32(kSelf182 + 0x50u + 0x10u * i, slots[i].key);
                    put32(kSelf182 + 0x58u + 0x10u * i, node182(i));
                }
                env.prepare();
                invoke<&Game_ReleaseFlaggedSlots_C04142>(env, guest, kAddr_Game_ReleaseFlaggedSlots_C04142, gptr<void>(kSelf182));
                GA2T_CHECK(was182({node182(7), node182(5), node182(3), node182(0)}));
                for (uint32_t i = 0; i < 9u; ++i)
                {
                    const Slot &s = slots[i];
                    GA2T_CHECK(get32(kSelf182 + 0x4cu + 0x10u * i) == (s.goes ? 0u : s.flags));
                    GA2T_CHECK(get32(kSelf182 + 0x50u + 0x10u * i) == (s.goes ? 0xffffffffu : s.key));
                    GA2T_CHECK(get32(kSelf182 + 0x58u + 0x10u * i) == (s.goes ? 0u : node182(i)));
                }
                GA2T_CHECK(get32(kSelf182 + 0x48u) == 0x1234u && env.preserved());
            }
        }

        void replaceSorted182(bool guest)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kTag = 0x2937d0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTag = 0x2afc80u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTag = 0x2952e0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTag = 0x2bdcc8u;
#else
            constexpr uint32_t kTag = 0x2b0d00u;
#endif
            constexpr uint32_t kHead = 0x00a30000u, kBlock = 0x00a31000u;
            for (const uint32_t old : {0u, 1u})
                for (const uint32_t free : {1u, 0u})
                {
                    Env env;
                    seedCg182();
                    put32(kHead, kHead);
                    put32(kHead + 4u, kHead);
                    put32(kData_FixedPool_2b6690 + 0xcu, free);
                    put32(kData_FixedPool_2b6690 + 0x10u, kBlock);
                    put32(kSelf182 + 0x64u, 0x1234u);
                    put32(kSelf182 + 0x68u, old != 0u ? node182(6) : 0u);
                    env.prepare();
                    const uint64_t got = invoke<&Game_ReplaceSortedNode_C03360>(
                        env, guest, kAddr_Game_ReplaceSortedNode_C03360, gptr<void>(kSelf182), gptr<void>(kHead), 0x80000005u);
                    // the released node goes to the pool the new node comes from (one pool, 0x2b6690), and the release is
                    // first: the allocation takes the released node back, else the free block, else nothing
                    const uint32_t node = old != 0u ? node182(6) : (free != 0u ? kBlock : 0u);
                    GA2T_CHECK(static_cast<uint32_t>(got) == node && get32(kSelf182 + 0x68u) == node);
                    GA2T_CHECK(get32(kSelf182 + 0x64u) == kHead && env.preserved());
                    if (old != 0u && free != 0u)
                        GA2T_CHECK(was182({kBlock}));
                    else
                        GA2T_CHECK(released182().empty());
                    if (old != 0u) // unlinked from where it was
                    {
                        const uint32_t next = kCells182 + 0x40u * 6u, previous = next + 0x20u;
                        GA2T_CHECK(get32(previous) == next && get32(next + 4u) == previous);
                    }
                    if (node != 0u)
                        GA2T_CHECK(get32(node + 0x78u) == kTag && get32(node + 0x7cu) == kSelf182 &&
                                   get32(node + 0xcu) == 0x80000005u && get32(node + 0x10u) == 0x60000000u &&
                                   get32(kHead) == node);
                    else
                        GA2T_CHECK(get32(kHead) == kHead);
                }
        }

        // ---------------------------------------------------------------------------------- render parameters
        constexpr uint32_t kPacket182 = 0x00600000u, kData182 = 0x00620000u;
        void openPacket182() { put32(kData_PacketState_t171 + 4u, kPacket182); }
        uint32_t cursor182() { return get32(kData_PacketState_t171 + 4u); }

        void scaledParam182(bool guest)
        {
            const struct
            {
                float value, scale;
            } cases[] = {{3.0f, -0.5f}, {1.1f, 3.3f}};
            for (const auto &c : cases)
            {
                Env env;
                openPacket182();
                for (uint32_t i = 0; i < 0x40u; i += 4u)
                    put32(kData182 + i, 0x1000u + i);
                put32(kData182 + 0xcu, floatBitsOf(c.value));
                put32(kData182 + 0x40u, 0xabababab);
                put16(kData_Param_7fba60_t171, 4u); // five quadwords
                env.prepare();
                const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
                const uint64_t got = invoke<&Axl_SetScaledParam7_C04747>(env, guest, kAddr_Axl_SetScaledParam7_C04747,
                                                                         gptr<void>(kData182), c.scale);
                const float product = c.value * c.scale;
                const uint32_t out = kData_Param_7fba60_t171 + 0x10u;
                GA2T_CHECK(got == 1u && get32(out + 0xcu) == floatBitsOf(product) && get32(out + 8u) == 0x1008u &&
                           get32(out + 0x3cu) == 0x103cu);
                GA2T_CHECK(get32(kData182 + 0xcu) == floatBitsOf(c.value));
                GA2T_CHECK(cursor182() == kPacket182 + 0x50u && floatBitsOf(env.ctx.f[20]) == f20 && env.preserved());
            }
        }

        void depthParams182(bool guest)
        {
            const struct
            {
                float a, b, c, d;
            } cases[] = {{10.0f, 200.0f, 0.5f, 1000.0f}, {-3.0f, 7.5f, 2.0f, 3.25f}, {10.0f, 200.0f, 4.0f, 4.0f}};
            for (const auto &c : cases)
            {
                Env env;
                openPacket182();
                const uint32_t object = kData_Obj_ProjectionParams_t182;
                for (uint32_t i = 0x1d0u; i < 0x200u; i += 4u)
                    put32(object + i, 0x77777777u);
                put16(kData_Param_7fb9d0_t171, 1u);
                env.prepare();
                const uint64_t got = invoke<&Axl_SetDepthParams_C04745>(env, guest, kAddr_Axl_SetDepthParams_C04745, c.a, c.b,
                                                                        c.c, c.d);
                const float sum = c.d + c.c, difference = c.d - c.c;
                const float numerator = (c.a - c.b) * sum;
                const float second = (c.d * c.c) * (c.b - c.a);
                float quotient, slope;
                if (difference == 0.0f)
                {
                    quotient = -FLT_MAX; // numerator < 0 and the divisor is +0
                    slope = FLT_MAX;     // second > 0
                }
                else
                {
                    quotient = numerator / difference;
                    slope = second / difference;
                }
                const float offset = (quotient + (c.a + c.b)) * 0.5f;
                GA2T_CHECK(got == 1u);
                GA2T_CHECK(get32(object + 0x1d0u) == floatBitsOf(offset) && get32(object + 0x1d4u) == 0u &&
                           get32(object + 0x1d8u) == 0u && get32(object + 0x1dcu) == floatBitsOf(slope));
                GA2T_CHECK(get32(object + 0x1e0u) == 0x77777777u && get32(object + 0x1e4u) == floatBitsOf(c.a) &&
                           get32(object + 0x1e8u) == floatBitsOf(c.b) && get32(object + 0x1ecu) == floatBitsOf(c.c) &&
                           get32(object + 0x1f0u) == floatBitsOf(c.d) && get32(object + 0x1f4u) == 0x77777777u);
                GA2T_CHECK(std::memcmp(mem(kData_Param_7fb9d0_t171 + 0x10u), mem(object + 0x1d0u), 0x10u) == 0);
                GA2T_CHECK(cursor182() == kPacket182 + 0x20u && env.preserved());
            }
        }

        void countedFlush182(bool guest)
        {
            constexpr uint32_t kRenderer = 0x00630000u;
            const struct
            {
                uint32_t count, limit;
                bool flushes;
            } cases[] = {{0u, 3u, false}, {1u, 3u, false}, {2u, 3u, true},          {5u, 3u, true},
                         {4u, 0x80000000u, false}, {0x80000000u, 2u, true},      {0xffffffffu, 0u, true}};
            for (const auto &c : cases)
            {
                Env env;
                openPacket182();
                const uint32_t object = kData_Obj_AxlFlush_t182;
                put32(object + 0xcu, c.limit);
                put32(object + 0x10u, 9u);
                put32(object + 0x14u, c.count);
                put32(kData_AxlBss - 0x370u, kRenderer);
                put32(kRenderer + 0x24u, stubAddress(0));
                put32(kData_Obj_7fb780_t171 + 0x48u, 6u);
                stubs().results[0] = {0x100000005ull};
                env.prepare();
                const uint64_t got =
                    invoke<&Axl_CountAndFlush_C04764>(env, guest, kAddr_Axl_CountAndFlush_C04764);
                const uint32_t next = c.count + 1u;
                if (!c.flushes)
                    GA2T_CHECK(got == 1u && get32(object + 0x14u) == next && get32(object + 0x10u) == 9u && stubs().seen.empty() &&
                               cursor182() == kPacket182);
                else if (next == 0u) // the wrapped count reads as an empty object
                    GA2T_CHECK(got == 0u && get32(object + 0x10u) == 9u && stubs().seen.empty());
                else
                {
                    GA2T_CHECK(got == 0x100000005ull && stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                        GA2T_CHECK(stubs().seen[0].a0 == object && stubs().seen[0].a1 == kPacket182 && stubs().seen[0].a2 == 6u);
                    GA2T_CHECK(get32(object + 0x14u) == 0u && get32(object + 0x10u) == 0u && cursor182() == kPacket182 + 0x14u);
                }
                GA2T_CHECK(env.preserved());
            }
        }

        // ---------------------------------------------------------------------------------- the model pools
        constexpr uint32_t kPools182 = 0x00700000u, kAllocator182 = 0x00701000u, kMemory182 = 0x00710000u,
                           kMemory2 = 0x00720000u;

        uint32_t rounded182(int32_t value) { return static_cast<uint32_t>((value / 16) * 16); }

        void createPools182(bool guest)
        {
            struct Case
            {
                int32_t word, animWord, bytes, animBytes;
                uint32_t size, animSize;
                int32_t count, animCount;
            };
            const Case cases[] = {
                {0x21, 0x31, 0xd0 * 3 + 5, 0x290 * 2, 0xd0u, 0x290u, 3, 2},
                {-0x20, 0, -0x1a0, 0x250 * 5 - 1, 0x90u, 0x250u, -2, 4},
            };
            for (const Case &c : cases)
            {
                Env env;
                put32(kData_Word_2cf7a4, static_cast<uint32_t>(c.word));
                put32(kData_Word_2cf78c, static_cast<uint32_t>(c.animWord));
                put32(kAllocator182, 0x12345678u);
                put32(kAllocator182 + 4u, stubAddress(0));
                stubs().results[0] = {0u, 0u};
                env.prepare();
                invoke<&Common_CreateModelPools_C00644>(env, guest, kAddr_Common_CreateModelPools_C00644, gptr<void>(kPools182),
                                                        gptr<void>(kAllocator182), c.bytes, c.animBytes);
                GA2T_CHECK(stubs().seen.size() == 2u && env.preserved());
                if (stubs().seen.size() != 2u)
                    continue;
                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a1) ==
                           c.size * static_cast<uint32_t>(c.count));
                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[1].a1) ==
                           c.animSize * static_cast<uint32_t>(c.animCount));
                GA2T_CHECK(stubs().seen[0].sp == kStack - 0x30u - 0x30u - kCalloutGap);
                GA2T_CHECK(stubs().seen[1].sp == kStack - 0x30u - kCalloutGap);
                GA2T_CHECK(get32(kPools182 + 0x14u) == kAllocator182 && get32(kPools182 + 0x18u + 0x14u) == kAllocator182);
            }
            // real memory: both pools are set up with their own block size and count
            {
                Env env;
                put32(kData_Word_2cf7a4, 0x21u);
                put32(kData_Word_2cf78c, 0x31u);
                put32(kAllocator182 + 4u, stubAddress(0));
                stubs().results[0] = {kMemory182, kMemory2};
                env.prepare();
                invoke<&Common_CreateModelPools_C00644>(env, guest, kAddr_Common_CreateModelPools_C00644, gptr<void>(kPools182),
                                                        gptr<void>(kAllocator182), 0xd0 * 3, 0x290 * 2);
                GA2T_CHECK(get32(kPools182) == kMemory182 && get32(kPools182 + 4u) == 0xd0u && get32(kPools182 + 8u) == 3u);
                GA2T_CHECK(get32(kPools182 + 0x18u) == kMemory2 && get32(kPools182 + 0x1cu) == 0x290u &&
                           get32(kPools182 + 0x20u) == 2u);
            }
            // the divide traps: a rounded size of 0 breaks (in a beql delay slot: EPC is the branch), then the pool is made
            for (const bool second : {false, true})
            {
                World w;
                put32(kData_Word_2cf7a4, second ? 0x20u : static_cast<uint32_t>(-180));
                put32(kData_Word_2cf78c, second ? static_cast<uint32_t>(-610) : 0x30u);
                put32(kAllocator182 + 4u, stubAddress(0));
                stubs().results[0] = {0u, 0u};
                invoke<&Common_CreateModelPools_C00644>(w.env, guest, kAddr_Common_CreateModelPools_C00644, gptr<void>(kPools182),
                                                        gptr<void>(kAllocator182), 0x1000, 0x1000);
                GA2T_CHECK(rounded182(-180 + 15) == static_cast<uint32_t>(-0xa0) && stubs().seen.size() == 2u);
                GA2T_CHECK(w.lastBreak() == kAddr_Common_CreateModelPools_C00644 + (second ? 0x9cu : 0x58u));
                if (stubs().seen.size() == 2u)
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[second ? 1 : 0].a1) == 0u);
            }
        }

        // ---------------------------------------------------------------------------------- the model clone
        constexpr uint32_t kDesc182 = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u, kMaterials = 0x00803000u,
                           kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u, kState = 0x00807000u,
                           kMotion = 0x00808000u, kObjects = 0x00810000u, kAtoms = 0x00820000u;
        constexpr uint32_t kObjectSize = 0x400u, kAtomSize = 0x800u;

        void seedModel182(uint32_t atomics, uint32_t frames, uint32_t materials, uint32_t freeAtoms)
        {
            put32(kData_Word_2cf7a4, 0x21u); // rounds to 0x30
            put32(kData_Word_2cf78c, 0x31u); // rounds to 0x40; also the atomic stride
            AxlFixedMemPool_Init(gptr<void>(kPools182), kObjects, 2 * kObjectSize, kObjectSize);
            AxlFixedMemPool_Init(gptr<void>(kPools182 + 0x18u), kAtoms, 4 * kAtomSize, kAtomSize);
            while (get32(kPools182 + 0x18u + 0xcu) > freeAtoms)
                (void)AxlFixedMemPool_Alloc(gptr<void>(kPools182 + 0x18u));
            put32(kDesc182 + 0xcu, kClump);
            put32(kDesc182 + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, frames);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, materials);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, atomics);
            put32(kClump + 0x20u, kState);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t frame = kFrames + 0xc0u * i;
                put32(frame, i + 1u);
                put32(frame + 0xcu, i == 0u ? 0u : 1u);
                put32(frame + 0x1cu, i == 0u ? 2u : 0u);
                const uint32_t material = kMaterials + 0x80u * i, element = kElements + 0x100u * i;
                put32(material, 0xaa01u + i);
                put32(material + 0x50u, element + 0x10u);
                put32(material + 0x54u, element + 0x10u);
                put32(material + 0x58u, 1u);
                put32(element + 0x10u, material + 0x50u);
            }
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                put32(kAtomics + 0x40u * i + 0x10u, kKeys);
                put32(kAtomics + 0x40u * i + 0x14u, kKeys + 4u);
            }
        }

        void cloneModel182(bool guest)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kFrame = 0x50u;
#else
            constexpr uint32_t kFrame = 0x40u;
#endif
            const uint32_t pool0 = kPools182, pool1 = kPools182 + 0x18u;
            // success: two atoms (atomics = frames = materials = 2)
            {
                World w;
                seedModel182(2u, 2u, 2u, 3u);
                w.env.prepare();
                w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint32_t object = get32(pool0 + 0x10u), first = get32(pool1 + 0x10u), second = get32(first);
                const uint64_t got = invoke<&Common_CloneModel_C00641>(w.env, guest, kAddr_Common_CloneModel_C00641,
                                                                       gptr<void>(kPools182), gptr<void>(kDesc182));
                GA2T_CHECK(static_cast<uint32_t>(got) == object);
                GA2T_CHECK(get32(object) == object + 0x50u && get32(object + 4u) == object + 0x80u && get32(object + 8u) == first);
                GA2T_CHECK(get32(first + 0x18u) == second && get32(second + 0x18u) == 0u);
                GA2T_CHECK(get32(object + 0x80u + 0x1cu) == kMotion);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(object + 0x10u + 4u * i) == (i % 5u == 0u ? 0x3f800000u : 0u));
                GA2T_CHECK(get32(pool0 + 0xcu) == 1u && get32(pool1 + 0xcu) == 1u);
                GA2T_CHECK(!guest || w.env.preserved());
            }
            // the atom count: the clump's +0x14 counts only on mugen-1 and the eigou discs
            {
                World w;
                seedModel182(1u, 1u, 2u, 3u);
                w.env.prepare();
                w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint64_t got = invoke<&Common_CloneModel_C00641>(w.env, guest, kAddr_Common_CloneModel_C00641,
                                                                       gptr<void>(kPools182), gptr<void>(kDesc182));
                GA2T_CHECK(got != 0u && get32(pool1 + 0xcu) == (GA2_FAMILY_IS(A) ? 2u : 1u));
            }
            // no object block: nothing else is touched
            {
                World w;
                seedModel182(2u, 2u, 2u, 3u);
                put32(pool0 + 0xcu, 0u);
                w.env.prepare();
                const uint64_t got = invoke<&Common_CloneModel_C00641>(w.env, guest, kAddr_Common_CloneModel_C00641,
                                                                       gptr<void>(kPools182), gptr<void>(kDesc182));
                GA2T_CHECK(got == 0u && get32(pool1 + 0xcu) == 3u && get32(kObjects + 4u) == 0u);
                GA2T_CHECK(!guest || w.env.preserved());
            }
            // the atom pool runs out: every block goes back (atomics is the larger count here)
            for (const uint32_t freeAtoms : {0u, 1u, 3u})
            {
                World w;
                seedModel182(5u, 2u, 2u, freeAtoms);
                const uint32_t head1 = get32(pool1 + 0x10u), object = get32(pool0 + 0x10u);
                w.env.prepare();
                const uint64_t got = invoke<&Common_CloneModel_C00641>(w.env, guest, kAddr_Common_CloneModel_C00641,
                                                                       gptr<void>(kPools182), gptr<void>(kDesc182));
                GA2T_CHECK(got == 0u && get32(pool0 + 0xcu) == 2u && get32(pool0 + 0x10u) == object);
                GA2T_CHECK(get32(pool1 + 0xcu) == freeAtoms);
                if (freeAtoms == 3u) // freed head first, so the last atom is now the free list's head
                {
                    const uint32_t last = get32(pool1 + 0x10u), middle = get32(last), firstAtom = get32(middle);
                    GA2T_CHECK(firstAtom == head1);
                }
                else if (freeAtoms == 1u)
                    GA2T_CHECK(get32(pool1 + 0x10u) == head1);
                GA2T_CHECK(get32(object + 4u) == object + 0x80u);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                (void)kFrame;
            }
        }

        // ---------------------------------------------------------------------------------- AxlTexAttachClutImage
        constexpr uint32_t kTexture = 0x00830000u, kRaster = 0x00831000u, kBlocks = 0x00832000u, kImage = 0x00834000u;

        void seedTexture182(uint32_t format, uint32_t references, uint32_t freeBlocks)
        {
            text(kData_Str_ClutErrorFmt_t182, "ERROR: %s: ");
            text(kData_Str_ClutFunction_t182, "AttachName");
            text(kData_Str_ClutAlign_t182, "align!");
            put32(kTexture + 0x28u, kRaster);
            put16(kTexture + 0x2eu, 0x7777u);
            *mem(kTexture + 0x58u) = static_cast<uint8_t>(format);
            put32(kRaster, 0u);
            put32(kRaster + 4u, references);
            put16(kRaster + 0xcu, 0x40u);
            put16(kRaster + 0xeu, 0x40u);
            std::memset(mem(kBlocks), 0xaa, 0x100u);
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_ClutRaster_t182), kBlocks, 0x80, 0x40);
            if (freeBlocks == 0u)
                put32(kData_Pool_ClutRaster_t182 + 0xcu, 0u);
        }

        void attachClut182(bool guest)
        {
            struct Format
            {
                uint32_t byte, width, height, imageBytes;
            };
            const Format formats[] = {{3u, 16u, 16u, 1024u}, {4u, 8u, 2u, 64u}, {0x0bu, 16u, 16u, 1024u}};
            for (const Format &f : formats)
            {
                // a shared raster: replaced by a new block
                {
                    World w;
                    seedTexture182(f.byte, 2u, 2u);
                    const uint32_t block = get32(kData_Pool_ClutRaster_t182 + 0x10u);
                    w.env.prepare();
                    const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                        gptr<void>(kTexture), gptr<void>(kImage));
                    GA2T_CHECK(got == 0u && get32(kRaster + 4u) == 1u && get32(kTexture + 0x28u) == block);
                    GA2T_CHECK(get32(block) == 0x21u && get32(block + 4u) == 1u && get32(block + 8u) == f.imageBytes);
                    GA2T_CHECK(get16(block + 0xcu) == f.width && get16(block + 0xeu) == f.height && get16(block + 0x10u) == 0u &&
                               get16(block + 0x12u) == 1u && *mem(block + 0x14u) == 0u && *mem(block + 0x15u) == 1u);
                    GA2T_CHECK(get32(block + 0x18u) == kImage && get32(block + 0x1cu) == 0u && get16(kTexture + 0x2eu) == 0x7777u);
                    GA2T_CHECK(get32(kData_Pool_ClutRaster_t182 + 0xcu) == 1u && (!guest || w.env.preserved()));
                }
                // no block left
                {
                    World w;
                    seedTexture182(f.byte, 2u, 0u);
                    w.env.prepare();
                    const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                        gptr<void>(kTexture), gptr<void>(kImage));
                    GA2T_CHECK(got == 1u && get32(kTexture + 0x28u) == 0u && get16(kTexture + 0x2eu) == 0u &&
                               get32(kRaster + 4u) == 1u);
                }
                // unshared (also a negative count): reset in place
                for (const uint32_t references : {1u, 0xffffffffu})
                {
                    World w;
                    seedTexture182(f.byte, references, 2u);
                    w.env.prepare();
                    const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                        gptr<void>(kTexture), gptr<void>(kImage));
                    GA2T_CHECK(got == 1u && get32(kTexture + 0x28u) == kRaster && get16(kTexture + 0x2eu) == 0u);
                    GA2T_CHECK(get32(kRaster) == 0x20u && get32(kRaster + 4u) == references && get32(kRaster + 0x18u) == kImage);
                    GA2T_CHECK(get16(kRaster + 0xcu) == f.width && get16(kRaster + 0xeu) == f.height &&
                               get32(kRaster + 8u) == f.imageBytes);
                    GA2T_CHECK(get32(kData_Pool_ClutRaster_t182 + 0xcu) == 2u && (!guest || w.env.preserved()));
                }
            }
            // other formats and no raster: nothing
            for (const uint32_t format : {0u, 1u, 2u, 5u, 6u, 7u})
            {
                World w;
                seedTexture182(format, 2u, 2u);
                w.env.prepare();
                const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                    gptr<void>(kTexture), gptr<void>(kImage));
                GA2T_CHECK(got == 0u && get32(kTexture + 0x28u) == kRaster && get32(kRaster + 4u) == 2u &&
                           get16(kTexture + 0x2eu) == 0x7777u && w.out().empty());
            }
            {
                World w;
                seedTexture182(3u, 2u, 2u);
                put32(kTexture + 0x28u, 0u);
                w.env.prepare();
                const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                    gptr<void>(kTexture), gptr<void>(kImage + 1u));
                GA2T_CHECK(got == 0u && w.out().empty() && get16(kTexture + 0x2eu) == 0x7777u);
            }
            // misaligned: the two messages
            for (const uint32_t low : {1u, 8u, 15u})
            {
                World w;
                seedTexture182(3u, 2u, 2u);
                w.env.prepare();
                const uint64_t got = invoke<&AxlTexAttachClutImage>(w.env, guest, kAddr_AxlTexAttachClutImage,
                                                                    gptr<void>(kTexture), gptr<void>(kImage + low));
                GA2T_CHECK(got == 0u && w.out() == "ERROR: AttachName: align!" && get32(kRaster + 4u) == 2u);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        }
    } // namespace

    int runW182Releases()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            releaseSingle182(guest);
            releaseTables182(guest);
            replaceSorted182(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Releases);

    int runW182Params()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            scaledParam182(guest);
            depthParams182(guest);
            countedFlush182(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Params);

    int runW182Model()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            createPools182(guest);
            cloneModel182(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Model);

    int runW182Clut()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            attachClut182(guest);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Clut);
} // namespace tests
GA2_END_DISC_NS
