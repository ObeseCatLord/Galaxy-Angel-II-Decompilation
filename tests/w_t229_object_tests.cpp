// t229: CUnitCrestPC's destructor, the screen capture, the two sprite draws, the filled rectangle, the queued state quad
// and the script VM allocation. Most are compared over all of memory below the stack with the listing's callee sequence
// written out here.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t229.h"
#include "w_t172_support.h"
#include "w_t181_support.h"
#include "w_t183_support.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2test::counters;

    namespace w229o
    {
        using ::ga2::gptr;
        using namespace t197test;

        constexpr uint32_t kObj = 0x00600000u, kTexture = 0x00630000u;

        inline void words(uint32_t at, std::initializer_list<uint32_t> list)
        {
            for (const uint32_t w : list)
            {
                put32(at, w);
                at += 4u;
            }
        }
        inline void vf0(Env &env) { env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); }

        // ------------------------------------------------------------------------------------------ CUnitCrestPC
        // handle tables with free slots, the default heap and the scene's draw list (as C01965 needs them)
        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            constexpr uint32_t kHolder = 0x00603000u, kOwner = 0x00604000u, kSentinel = 0x00605000u;
            words(kPool + 4u, {kSlots, kSlots + 0x10u});
            words(kPool + 0x14u, {kTags, kTags + 0x10u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            words(kSentinel, {kSentinel, kSentinel});
        }

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kAnimA = 0xb14u, kAnimB = 0xaf0u, kBlock0 = 0x938u;
        constexpr uint32_t kTextures[]{0x10u}; // none released
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kAnimA = 0xde4u, kAnimB = 0xdc0u, kBlock0 = 0xb24u;
        constexpr uint32_t kTextures[]{0xba8u, 0xbacu, 0xbb0u, 0xbb4u, 0xbb8u, 0xc68u, 0xc70u};
#else
        constexpr uint32_t kAnimA = 0xce4u, kAnimB = 0xcc0u, kBlock0 = 0xa1cu;
        constexpr uint32_t kTextures[]{0xaa8u, 0xaacu, 0xab0u, 0xab4u, 0xab8u, 0xb68u, 0xb70u};
#endif
#endif

        void destructor()
        {
            for (const bool guest : {false, true})
                for (const uint32_t flags : {0u, 1u, 2u, 3u})
                    for (const uint32_t skip : {0u, 0x25u}) // bit i: texture word i is null
                    {
                        uint32_t self = 0u, used[2]{};
                        std::vector<uint8_t> got;
                        const auto seed = [&](Env &env) {
                            clearState();
                            stubs().reset();
                            seedScene();
                            self = t181test::heapTake(0x1000u);
                            std::memset(mem(self), 0, 0x1000u);
                            fresh(env);
                            (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                            put32(self + kBlock0, t181test::heapTake(0x400u));
                            put32(self + kBlock0 + 4u, t181test::heapTake(0x400u));
                            for (const uint32_t anim : {kAnimA, kAnimB})
                            {
                                const uint32_t block = t181test::heapTake(0x80u);
                                words(self + anim + 4u, {block, block});
                            }
#if !GA2_FAMILY_IS(A)
                            for (uint32_t i = 0; i < 7u; ++i)
                            {
                                put32(kTexture + 0x80u * i + 0x18u, 3u + i); // references: one is dropped
                                put32(self + kTextures[i], (skip >> i) & 1u ? 0u : kTexture + 0x80u * i);
                            }
#endif
                            fresh(env);
                            vf0(env);
                        };
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            seed(env);
                            (void)invoke<&CUnitCrestPC_vfn_1>(env, guest, kAddr_CUnitCrestPC_vfn_1, gptr<void>(self), flags);
                            GA2T_CHECK(env.preserved());
                            used[0] = t181test::heapUsed();
                            got.assign(mem(0), mem(0) + kSnap);
                        }
#if !GA2_FAMILY_IS(A)
                        for (uint32_t i = 0; i < 7u; ++i)
                        {
                            uint32_t count;
                            std::memcpy(&count, got.data() + kTexture + 0x80u * i + 0x18u, 4);
                            GA2T_CHECK(count == ((skip >> i) & 1u ? 3u + i : 2u + i));
                        }
#endif
                        Env env;
                        GA2T_CHECK(env.ok);
                        seed(env);
#if !GA2_FAMILY_IS(A)
                        for (uint32_t i = 0; i < 7u; ++i)
                            if (((skip >> i) & 1u) == 0u)
                                put32(kTexture + 0x80u * i + 0x18u, 2u + i);
#endif
                        (void)CHGObjAnime_vfn_1(gptr<void>(self + kAnimA), 2u);
                        (void)CHGObjAnime_vfn_1(gptr<void>(self + kAnimB), 2u);
                        CUnitCrest_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                        used[1] = t181test::heapUsed();
                        GA2T_CHECK(used[0] == used[1]);
                        GA2T_CHECK(std::memcmp(got.data(), mem(0), kSnap) == 0);
                    }
        }

        // ------------------------------------------------------------------------------------------ screen capture
        constexpr uint32_t kDraw = 0x00a80000u, kShown = 0x00a70000u, kManager = 0x00a70100u, kImage = 0x00a90000u;

        void seedCapture()
        {
            t172test::openPacketState(kDraw);
            openPacket();
            const uint32_t block = Axl_AddrOf_7f8e10().addr;
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(block + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            words(kData_NodeList_7fb700, {kData_NodeList_7fb700, kData_NodeList_7fb700});
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), t183test::kTexEntries, 0x60, 0x60);
            put32(kObj + 0x48u, 7u);
            put32(kObj + 0x4cu, kManager);
            put32(kObj + 0x50u, kShown);
            put32(kObj + 0x54u, kImage);
        }

        void capture()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kStored = 0x00297078u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kStored = 0x002b3530u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kStored = 0x00298b88u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kStored = 0x002c15a0u;
#else
            constexpr uint32_t kStored = 0x002b45b0u;
#endif
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                uint64_t a = 0, b = 1;
                same(env, seedCapture,
                     [&] {
                         a = invoke<&Game_CaptureScreenImage_C04166>(env, guest, kAddr_Game_CaptureScreenImage_C04166,
                                                                     gptr<void>(kObj));
                         GA2T_CHECK(env.preserved());
                         GA2T_CHECK(get32(kObj + 0x48u) == 2u);
                     },
                     [&] {
                         const gptr<const char> name(kData_Str_C04166_TextureName_t229);
                         const uint32_t texture = Axl_AllocTexture_C04708(name, 1u, 0xa0u, 0x78u).addr;
                         const uint32_t copy = AxlTexCreateFrameBufferCopyTexture(name, 1, 1u, 0x140u, 0xf0u).addr;
                         Common_DrawFrameRect_C00193(gptr<void>(texture), wide(copy), 0.0f, 0.0f, 160.0f, 120.0f, 0.0f, 0.0f,
                                                     320.0f, 240.0f);
                         const uint32_t base = Axl_GetLow14(gptr<uint64_t>(texture));
                         Common_AddStoreImage_C00943(static_cast<int16_t>(base), 3, 1, 0, 0, 0xa0, 0x78, kImage, kStored,
                                                     kObj);
                         (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
                         (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                         put32(kObj + 0x48u, 2u);
                         b = Cg_SetVisible(gptr<void>(kManager), gptr<void>(kShown), 0);
                     },
                     __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(a) == static_cast<uint32_t>(b));
            }
        }

        // ------------------------------------------------------------------------------------------ sprites
        constexpr uint32_t kSprite = 0x00610000u;
        void seedSprite()
        {
            openPacket();
            seedTexture(kSprite, 64u, 32u);
        }

        void scaledSprite()
        {
            for (const bool guest : {false, true})
                for (const float alpha : {1.0f, 0.5f, 0.0f})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    uint64_t a = 0;
                    uint32_t b = 1;
                    same(env, seedSprite,
                         [&] {
                             a = invoke<&Game_DrawScaledSprite_C03300>(env, guest, kAddr_Game_DrawScaledSprite_C03300,
                                                                       uint64_t{kSprite}, 40, 24, 3u, 0x00c0a080u, 10.0f,
                                                                       20.0f, 2.0f, 0.5f, alpha);
                             GA2T_CHECK(env.preserved() && packetUsed());
                         },
                         [&] {
                             (void)Axl_SetRasterTextureState_C04711(uint64_t{kSprite}, 0);
                             Axl_SetRecordBytes_2cf4a0(0x80u, 0xa0u, 0xc0u, static_cast<uint32_t>(128.0f * alpha));
                             Axl_SetRect(0, 0, 40, 24);
                             Axl_SetRecordCorners4_2cf4a0(3u, 10.0f, 20.0f, 90.0f, 32.0f);
                             b = Axl_CopyRecordTail_C04798().addr;
                         },
                         __LINE__);
                    GA2T_CHECK(static_cast<uint32_t>(a) == b);
                }
        }

        void textureSprite()
        {
            for (const bool guest : {false, true})
                for (const float alpha : {1.0f, 0.25f, 0.0f, -1.0f, 0.001f})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    uint64_t a = 0;
                    uint32_t b = 1;
                    const bool drawn = alpha >= 0.25f;
                    same(env, seedSprite,
                         [&] {
                             a = invoke<&Game_DrawTextureSprite_C03661>(env, guest, kAddr_Game_DrawTextureSprite_C03661,
                                                                        uint64_t{kSprite}, 3u, 10.0f, 20.0f, 90.0f, 32.0f,
                                                                        alpha);
                             GA2T_CHECK(env.preserved() && packetUsed() == drawn);
                         },
                         [&] {
                             if (!drawn)
                             {
                                 b = 32u; // the height stays in v0
                                 return;
                             }
                             (void)Axl_SetRasterTextureState_C04711(uint64_t{kSprite}, 0);
                             Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(128.0f * alpha));
                             Axl_SetRect(0, 0, 64, 32);
                             Axl_SetRecordCorners4_2cf4a0(3u, 10.0f, 20.0f, 90.0f, 32.0f);
                             b = Axl_CopyRecordTail_C04798().addr;
                         },
                         __LINE__);
                    GA2T_CHECK(static_cast<uint32_t>(a) == b);
                }
        }

        // ------------------------------------------------------------------------------------------ filled rectangle
        void seedRect()
        {
            openPacket();
            words(kData_AxlBss - 0x2d00u, {1u, 2u, 3u});
        }

        void fillRect()
        {
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                same(env, seedRect,
                     [&] {
                         (void)invoke<&Common_FillRect_C00196>(env, guest, kAddr_Common_FillRect_C00196, 5u, 6u, 100u, 50u,
                                                               0x44332211u);
                         GA2T_CHECK(env.preserved() && packetUsed());
                     },
                     [&] {
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         (void)Axl_GetEntry12(0u, gptr<uint32_t>(kScratch), gptr<uint32_t>(kScratch + 8u),
                                              gptr<uint32_t>(kScratch + 4u));
                         (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                         Axl_SetRecordBytes_2cf4e0(0x11u, 0x22u, 0x33u, 0x44u);
                         Axl_SetRecordCentered4_2cf4e0(5u, 6u, 105u, 56u, 0u);
                         (void)Axl_CopyFloatBlock3ToPacket();
                         (void)Gs_SetZStateContext(0u, get32(kScratch), get32(kScratch + 8u), get32(kScratch + 4u));
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------ state quad
        void stateQuad()
        {
            const uint32_t header = kData_QueueHeader_7fbac0, payload = header + 0x10u;
            const uint32_t flagsOf[5]{1u, 0x21u, 5u, 0x25u, 1u};
            struct Case
            {
                uint32_t row, column, value; // value 0: nothing is queued, -1 returned
                uint32_t behind;             // the word behind the table (row 3, column 0)
            };
            const Case cases[]{{0u, 0u, 0u, 0u},      {1u, 0u, 10u, 0u},    {1u, 1u, 260u, 0u},    {1u, 2u, 800u, 0u},
                               {1u, 3u, 800u, 0u},    {1u, 4u, 10u, 0u},    {2u, 0u, 10u, 0u},     {2u, 3u, 800u, 0u},
                               {1u, 5u, 0u, 0u},      {1u, 0xffffffffu, 0u, 0u}, {3u, 0u, 0x1234u, 0x1234u},
                               {3u, 0u, 0u, 0xffffffffu}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                    for (const bool repeated : {false, true})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        clearState();
                        fresh(env);
                        openPacket();
                        put32(kData_Obj_C04950_t229 + 8u, k.row);
                        put32(kData_Obj_C04950_t229 + 0x10u, k.column);
                        put32(kData_QueueFlag_7fb7c8, 5u);
                        std::memset(mem(payload), 0, 16u);
                        put32(kStack - 0x60u + 0x40u, k.behind);
                        const uint32_t flags = k.column < 5u ? flagsOf[k.column] : 0u;
                        put32(kData_AxlBss - 0x20u, repeated ? k.value : k.value + 1u);
                        put32(kData_AxlBss - 0x1cu, flags);
                        const int32_t got = static_cast<int32_t>(
                            invoke<&Axl_QueueStateQuad_C04950>(env, guest, kAddr_Axl_QueueStateQuad_C04950));
                        GA2T_CHECK(env.preserved());
                        GA2T_CHECK(got == (k.value == 0u ? -1 : 1));
                        const bool queued = k.value != 0u && !repeated;
                        GA2T_CHECK(get32(kData_QueueFlag_7fb7c8) == (queued ? 0u : 5u));
                        // the pair C04733 gives is the queue's payload itself
                        GA2T_CHECK(get32(payload) == (queued || repeated ? k.value : k.value + 1u));
                        GA2T_CHECK(get32(payload + 4u) == flags);
                        GA2T_CHECK(get32(payload + 8u) == 0u && get32(payload + 12u) == 0u);
                    }
        }

#if !GA2_FAMILY_IS(A)
        // ------------------------------------------------------------------------------------------ Asn_NewVm
        constexpr uint32_t kBlock = 0x00750000u;
        void seedVmHeap(uint32_t size)
        {
            const uint32_t heap = std::array<uint32_t, 5>{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u}[GA2_DISC];
            std::memset(mem(kBlock), 0, size + 0x40u);
            ::t36test::seedHeap(heap, kBlock, size);
            std::memset(mem(kObj), 0x5a, 0xa0u);
        }

        // the largest block the empty heap gives: nothing is left behind it
        uint32_t largestBlock(uint32_t heapSize)
        {
            for (uint32_t size = heapSize; size != 0u; size -= 0x10u)
            {
                seedVmHeap(heapSize);
                if (C04484(size).addr != 0u)
                    return size;
            }
            return 0u;
        }

        void newVm()
        {
            struct Case
            {
                uint32_t heap, code, words;
                int32_t bits;
                uint32_t size; // the bytes asked for
            };
            const Case cases[]{{0x2000u, 0x100u, 2u, 1, 0x10cu},   {0x2000u, 0x100u, 2u, 33, 0x110u},
                               {0x2000u, 0x100u, 2u, -1, 0x108u},  {0x2000u, 0x100u, 2u, -0x40, 0x104u},
                               {0x1000u, 0x100000u, 2u, 1, 0x10000cu}, {0x1000u, 0u, 0u, 0, 0u}}; // (the last: the largest block)
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    Case k = c;
                    const bool full = c.size == 0u;
                    if (full)
                    {
                        k.code = k.size = largestBlock(k.heap);
                        GA2T_CHECK(k.size != 0u && C04484(0x10u).addr == 0u);
                    }
                    uint64_t got = 9;
                    uint32_t want = 8;
                    uint32_t block = 0;
                    same(env, [&] { seedVmHeap(k.heap); },
                         [&] {
                             got = invoke<&Asn_NewVm_C04499>(env, guest, kAddr_Asn_NewVm_C04499, gptr<void>(kObj), k.code,
                                                             k.words, k.bits, 0x1234u);
                             GA2T_CHECK(env.preserved());
                             if (got == 1u)
                             {
                                 block = get32(kObj + 0x18u);
                                 GA2T_CHECK(get32(kObj) == 1u && get32(kObj + 8u) == k.code && get32(kObj + 0x6cu) == k.words);
                                 GA2T_CHECK(get32(kObj + 0x70u) == static_cast<uint32_t>(k.bits));
                                 GA2T_CHECK(get32(kObj + 0x74u) == block + k.code);
                                 GA2T_CHECK(get32(kObj + 0x78u) == block + k.code + 4u * k.words);
                                 GA2T_CHECK(get32(kObj + 0x28u) == 0x1234u);
                             }
                         },
                         [&] {
                             put32(kObj + 4u, 0u);
                             put32(kObj + 0x68u, 0u);
                             const uint32_t p = C04484(wide(k.size)).addr;
                             want = 0u;
                             if (p == 0u)
                                 return;
                             if (Asn_InitVm_C04500(gptr<void>(kObj), k.code, k.words, static_cast<uint32_t>(k.bits), p,
                                                   p + k.code, p + k.code + 4u * k.words, 0x1234u) != 0u)
                             {
                                 put32(kObj, 1u);
                                 want = 1u;
                                 return;
                             }
                             (void)Asn_FreeBlock_C04487(gptr<void>(p));
                         },
                         __LINE__);
                    GA2T_CHECK(got == want);
                    // the last two: no block, and a block that leaves no room for the VM's table
                    GA2T_CHECK(want == (k.heap == 0x2000u ? 1u : 0u));
                    if (full) // the block was there and C04500 cleared +0 before it gave up
                        GA2T_CHECK(get32(kObj) == 0u);
                }
        }
#endif
    }

    int runW229CrestDestructor()
    {
        const int before = counters().failures;
        w229o::destructor();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229CrestDestructor);

    int runW229Draw2D()
    {
        const int before = counters().failures;
        w229o::capture();
        w229o::scaledSprite();
        w229o::textureSprite();
        w229o::fillRect();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229Draw2D);

    int runW229StateQuadAndVm()
    {
        const int before = counters().failures;
        w229o::stateQuad();
#if !GA2_FAMILY_IS(A)
        w229o::newVm();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229StateQuadAndVm);
}
GA2_END_DISC_NS
