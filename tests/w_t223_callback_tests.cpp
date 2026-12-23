// t223 tests of the draw functions C07020, C02677, C02673, C01326 and C03354. Each native is compared with a model that
// makes the listing's stores and callee calls from the same state; the numbers here are read off each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t223.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t211_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t211test;

    namespace
    {
        constexpr uint32_t kGlowA223 = 0x00604000u, kGlowB223 = 0x00605000u;

        void seedGlow223()
        {
            seedSprite();
            seedTexture(kGlowA223, 64u, 32u);
            seedTexture(kGlowB223, 32u, 16u);
        }

        // ------------------------------------------------------------------------------------------------ C07020
#if GA2_FAMILY_IS(A)
        void glowCases223(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kFlags = 0x2cd4b8u;
#else
            constexpr uint32_t kFlags = 0x2cefd8u;
#endif
            constexpr uint32_t kBlock = kObject + 0x60u, kRecord = kPart;
            struct Case
            {
                int64_t mode;
                uint32_t total, done, flag;
                int what; // 0 nothing, 1 swap and draw, 2 restore and draw, 3 draw only
            };
            // progress = 99 * done / total + 1
            const Case cases[] = {
                {0x10, 99u, 29u, 0u, 1},  {0x10, 99u, 30u, 0u, 3},  {0x10, 99u, 30u, 1u, 2},  {0x10, 990u, 0u, 7u, 1},
                {0x11, 99u, 29u, 0u, 1},  {0x11, 99u, 30u, 0u, 3},  {0x11, 99u, 99u, 1u, 2},  {0x12, 99u, 9u, 1u, 3},
                {0x12, 99u, 10u, 1u, 0},  {0x13, 99u, 9u, 1u, 3},   {0x13, 99u, 10u, 1u, 0},  {0x14, 99u, 0u, 1u, 0},
                {0xf, 99u, 0u, 1u, 0},    {-1, 99u, 0u, 1u, 0},     {0x100000010ll, 99u, 0u, 1u, 0},
            };
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const bool second = c.mode == 0x11 || c.mode == 0x13;
                const uint32_t which = c.mode == 0x11 ? 4u : 0u;
                const auto seed = [&] {
                    seedGlow223();
                    put32(kBlock + 0xdcu, kRecord);
                    // the other animation is at the opposite end, so that reading it changes the outcome
                    const bool low = c.what == 1 || (c.what == 3 && c.mode >= 0x12);
                    put32(kRecord + (second ? 0x1d8u : 0x1ccu), c.total);
                    put32(kRecord + (second ? 0x1dcu : 0x1d0u), c.done);
                    put32(kRecord + (second ? 0x1ccu : 0x1d8u), 99u);
                    put32(kRecord + (second ? 0x1d0u : 0x1dcu), low ? 90u : 0u);
                    put32(kBlock + 0xe8u, kGlowA223);
                    put32(kBlock + 0xecu, kGlowB223);
                    put32(kFlags + which, c.flag);
                    put32(kFlags + 8u + which, kGlowB223);
                };
                same(env, seed,
                     [&] {
                         invoke<&Game_DrawGlowSprite_C07020>(env, guest, kAddr_Game_DrawGlowSprite_C07020, uint64_t{1},
                                                             uint64_t{2}, c.mode, sprite(), object());
                     },
                     [&] {
                         if (c.what == 1)
                         {
                             put32(kFlags + which, 1u);
                             put32(kFlags + 8u + which, kTexture);
                             put32(kSprite + 0xcu, c.mode == 0x11 ? kGlowB223 : kGlowA223);
                         }
                         else if (c.what == 2)
                             put32(kSprite + 0xcu, kGlowB223);
                         if (c.what != 0)
                             paint();
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed() == (c.what != 0));
                GA2T_CHECK(env.preserved());
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C02677
#if !GA2_FAMILY_IS(A)
        void unitGlowCases223(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kDoneA = 0x208u, kTotalB = 0x218u, kDoneB = 0x21cu, kWord = 0xc60u;
#else
            constexpr uint32_t kDoneA = 0x204u, kTotalB = 0x20cu, kDoneB = 0x210u, kWord = 0xb60u;
#endif
            constexpr uint32_t kBlock = kObject + 0x60u;
            struct Case
            {
                int64_t mode;
                uint32_t totalA, doneA, totalB, doneB, flags;
                int what; // 0 nothing, 1 swap, 2 restore, 3 draw only
            };
            const Case cases[] = {
                {0x10, 99u, 29u, 99u, 90u, 0x100u, 1}, {0x10, 99u, 30u, 99u, 0u, 0u, 3},
                {0x10, 99u, 30u, 99u, 0u, 0x20u, 2},   {0x10, 99u, 30u, 99u, 0u, 0x40u, 3},
                {0x11, 99u, 90u, 99u, 29u, 0x100u, 1}, {0x11, 99u, 0u, 99u, 30u, 0u, 3},
                {0x11, 99u, 0u, 99u, 30u, 0x40u, 2},   {0x11, 99u, 0u, 99u, 30u, 0x20u, 3},
                {0x11, 99u, 90u, 0u, 90u, 0u, 1}, // a zero second total is not checked: progress 0
                {0x12, 99u, 9u, 99u, 90u, 0u, 3},      {0x12, 99u, 10u, 99u, 0u, 0u, 0},
                {0x13, 99u, 90u, 99u, 9u, 0u, 3},      {0x13, 99u, 0u, 99u, 10u, 0u, 0},
                {0x14, 99u, 0u, 99u, 0u, 0u, 0},       {0xf, 99u, 0u, 99u, 0u, 0u, 0},
                {0x100000010ll, 99u, 0u, 99u, 0u, 0u, 0},
            };
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const uint32_t pair = c.mode == 0x11 ? 8u : 0u;
                const auto seed = [&] {
                    seedGlow223();
                    put32(kBlock + 0xacu, kUnit);
                    put32(kUnit + 0x200u, c.totalA);
                    put32(kUnit + kDoneA, c.doneA);
                    put32(kUnit + kTotalB, c.totalB);
                    put32(kUnit + kDoneB, c.doneB);
                    put32(kUnit + kWord, c.flags);
                    put32(kUnit + kWord + 4u + pair, kGlowB223);
                    put32(kUnit + kWord + 8u + pair, kGlowA223);
                };
                same(env, seed,
                     [&] {
                         invoke<&Game_DrawUnitGlowSprite_C02677>(env, guest, kAddr_Game_DrawUnitGlowSprite_C02677,
                                                                 uint64_t{1}, uint64_t{2}, c.mode, sprite(), object());
                     },
                     [&] {
                         if (c.what == 1)
                         {
                             put32(kUnit + kWord, c.flags | (c.mode == 0x11 ? 0x40u : 0x20u));
                             put32(kUnit + kWord + 4u + pair, kTexture);
                             put32(kSprite + 0xcu, kGlowA223);
                         }
                         else if (c.what == 2)
                             put32(kSprite + 0xcu, kGlowB223);
                         if (c.what != 0)
                             paint();
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed() == (c.what != 0));
                GA2T_CHECK(env.preserved());
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C02673
        void entryPanelCases223(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kHidden = 0x2cd4d4u, kSuppress = 0x2cd4e8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kHidden = 0x2ceff4u, kSuppress = 0x2cf008u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kHidden = 0x2e99acu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHidden = 0x2f7a5cu;
#else
            constexpr uint32_t kHidden = 0x2eaa5cu;
#endif
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kUnitWord = 0xc60u;
#elif !GA2_FAMILY_IS(A)
            constexpr uint32_t kUnitWord = 0xb60u;
#endif
            constexpr uint32_t kEntry = kSpare, kBlock = kObject + 0x60u;
            struct Case
            {
                uint32_t hidden;    // the float's bits
                uint32_t suppress;  // the word (A) or the unit's flags (the others)
                uint32_t texture;
                bool drawn;
            };
#if GA2_FAMILY_IS(A)
            const Case cases[] = {{0u, 0u, kTexture, true}, {0u, 0u, 0u, true},          {0x80000000u, 0u, kTexture, true},
                                  {0x3f800000u, 0u, kTexture, false}, {0u, 5u, kTexture, false}, {0u, 1u, 0u, false}};
#else
            const Case cases[] = {{0u, 0u, kTexture, true},  {0u, 0u, 0u, true},           {0x80000000u, 0xfbu, kTexture, true},
                                  {0x3f800000u, 0u, kTexture, false}, {0u, 4u, kTexture, false}, {0u, 0xffu, 0u, false}};
#endif
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const auto seed = [&] {
                    seedSprite();
                    put32(kHidden, c.hidden);
                    put32(kEntry + 0xcu, c.texture);
                    putByte(kEntry + 0x10u, 0xffu);
                    putByte(kEntry + 0x11u, 0x00u);
                    putByte(kEntry + 0x12u, 0x55u);
                    putByte(kEntry + 0x13u, 0x98u);
                    putQ(kEntry + 0x14u, 10.0f, 20.0f, 110.0f, 220.0f);
                    putF(kEntry + 0x38u, 2.0f);
                    putF(kEntry + 0x3cu, 0.5f);
#if GA2_FAMILY_IS(A)
                    put32(kSuppress, c.suppress);
                    putF(kBlock + 0xe0u, 33.0f);
                    putF(kBlock + 0xe4u, 44.0f);
#else
                    put32(kBlock + 0xacu, kUnit);
                    put32(kUnit + kUnitWord, c.suppress);
                    putF(kBlock + 0xb0u, 33.0f);
                    putF(kBlock + 0xb4u, 44.0f);
#endif
                };
                same(env, seed,
                     [&] {
                         invoke<&Game_DrawEntryPanel_C02673>(env, guest, kAddr_Game_DrawEntryPanel_C02673, uint64_t{1},
                                                             uint64_t{2}, uint64_t{3}, gptr<void>(kEntry), object());
                     },
                     [&] {
                         if (!c.drawn)
                             return;
                         // halves rounded up of 0xff, 0x00, 0x55, 0x98; 100 x 2 by 200 x 0.5 at (33, 44)
                         if (c.texture == 0u)
                         {
                             Axl_SetRecordBytes_2cf4e0(0x80u, 0u, 0x2bu, 0x4cu);
                             Axl_SetRecordCorners4_2cf4e0(0u, 33.0f, 44.0f, 233.0f, 144.0f);
                             (void)Axl_CopyFloatBlock3ToPacket();
                             return;
                         }
                         (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                         Axl_SetRecordBytes_2cf4a0(0x80u, 0u, 0x2bu, 0x4cu);
                         Axl_SetRect(0, 0, 200, 100);
                         Axl_SetRecordCorners4_2cf4a0(0u, 33.0f, 44.0f, 233.0f, 144.0f);
                         (void)Axl_CopyRecordTail_C04798();
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed() == c.drawn);
                GA2T_CHECK(env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------------ C01326
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1) // no such function on mugen-1 and eigou-2
        constexpr uint32_t kDigits223 = 0x00670000u, kTextures223 = 0x00680000u;

        void sprite223(float x0, float y0, float x1, float y1, float u1, float v1, float alpha)
        {
            Common_DrawTexturedSprite_C00198(1u, x0, y0, x1, y1, 0.0f, 0.0f, u1, v1, alpha);
        }

        void digitCases223(Env &env)
        {
#if GA2_FAMILY_IS(A)
            struct Case
            {
                int32_t count, value;
                int drawn;
                int32_t digits[8];
            };
            const Case cases[] = {
                {6, 1234, 6, {4, 3, 2, 1, 0, 0}},  {2, 90125, 5, {5, 2, 1, 0, 9}}, {0, 0, 1, {0}},
                {-3, 7, 1, {7}},                   {3, 10, 3, {0, 1, 0}},          {1, -123, 1, {-3}},
                {2, -5, 2, {-5, 0}},
            };
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const auto textureOf = [](int32_t digit) { return kTextures223 + 0x100u * static_cast<uint32_t>(digit + 9); };
                const auto seed = [&] {
                    openPacket();
                    for (int32_t d = -9; d <= 9; ++d)
                    {
                        seedTexture(textureOf(d), d == 0 ? 200u : 40u, d == 0 ? 100u : 20u);
                        put32(kDigits223 + static_cast<uint32_t>(d * 4), textureOf(d));
                    }
                };
                same(env, seed,
                     [&] {
                         invoke<&Game_DrawNumberSprites_C01326>(env, guest, kAddr_Game_DrawNumberSprites_C01326,
                                                                gptr<uint32_t>(kDigits223), c.count, c.value, 600.0f, 50.0f,
                                                                30.0f, 0.5f, 0.75f);
                     },
                     [&] {
                         // every digit has the first texture's size; ratio 0.5 of 100 centred below y 50
                         float right = 600.0f;
                         for (int i = 0; i < c.drawn; ++i)
                         {
                             (void)Axl_SetRasterTextureState_C04711(textureOf(c.digits[i]), 0);
                             sprite223(right - 200.0f, 75.0f, right, 125.0f, 200.0f, 100.0f, 0.75f);
                             right -= 30.0f;
                         }
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed());
                GA2T_CHECK(env.preserved());
            }
#else
            for (const bool guest : {true, false})
            {
                same(env,
                     [&] {
                         openPacket();
                         seedTexture(kTexture, 200u, 100u);
                     },
                     [&] {
                         invoke<&Game_DrawNumberSprites_C01326>(env, guest, kAddr_Game_DrawNumberSprites_C01326,
                                                                gptr<uint32_t>(kTexture), 99, 98, 600.0f, 50.0f, 0.5f, 0.75f,
                                                                123.0f);
                     },
                     [&] {
                         (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                         sprite223(400.0f, 75.0f, 600.0f, 125.0f, 200.0f, 100.0f, 0.75f);
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed());
                GA2T_CHECK(env.preserved());
            }
#endif
        }

#endif

        // ------------------------------------------------------------------------------------------------ C03354
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kCameras223 = 0x2cd9c4u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kCameras223 = 0x2e9ff4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCameras223 = 0x2cf4e4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCameras223 = 0x2f80e4u;
#else
        constexpr uint32_t kCameras223 = 0x2eb0a4u;
#endif
        constexpr uint32_t kRoot223 = 0x00690000u, kViews223 = 0x00690100u, kView223 = 0x00691000u,
                           kViewTable223 = 0x00691400u, kCameraList223 = 0x00692000u, kPoseList223 = 0x00693000u,
                           kHolder223 = 0x00694000u, kClumpOf223 = 0x00694100u, kClumpAt223 = 0x00694200u,
                           kAtomic223 = 0x00694400u, kList223 = 0x00695000u, kNode223 = 0x00695100u,
                           kOld223 = 0x00695200u, kTexEntries223 = 0x00a90000u;

        struct View223
        {
            int32_t camera, pose;
            bool copied;
        };

        void seedView223(const View223 &c)
        {
            openPacket();
            t172test::openPacketState(kPacket);
            put32(kMapPtr, kRoot223);
            put32(kRoot223 + 0xcu, kViews223);
            put32(kViews223 + 8u, kView223);
            putF(kView223 + 0xa4u, 2.0f);
            putF(kView223 + 0xa8u, 3.0f);
            put32(kView223 + 0xc8u, kViewTable223);
            putHalf(kViewTable223 + 0x18u, 0x30u);
            put32(kViewTable223 + 0x1cu, stubAddress(0));
            put32(kCameras223, 2u);
            put32(kCameras223 + 4u, kCameraList223);
            put32(kCameras223 + 8u, 2u);
            put32(kCameras223 + 0xcu, kPoseList223);
            put32(kCameraList223 + 0xa0u + 0x94u, static_cast<uint32_t>(c.pose));
            put32(kCameraList223 + 0xa0u + 0x9cu, 1u);
            put32(0x94u, static_cast<uint32_t>(c.pose)); // the record a bad camera number reads
            put32(0x9cu, 2u);
            for (uint32_t o = 0; o < 0x20u; o += 4u)
            {
                putF(o, 0.5f + static_cast<float>(o)); // the pose a bad pose number reads
                putF(kPoseList223 + 0x30u + o, 100.0f + static_cast<float>(o));
            }
            putF(0x20u, 0.75f);
            putF(kPoseList223 + 0x30u + 0x20u, 1.25f);
            put32(kHolder223 + 0x54u, static_cast<uint32_t>(c.camera));
            put32(kHolder223 + 0x58u, kClumpOf223);
            put32(kClumpOf223 + 4u, kClumpAt223);
            put32(kClumpAt223 + 0x1cu, 1u);
            put32(kClumpAt223 + 0x18u, kAtomic223);
            put32(kData_Word_AtomicStride_t159, 0x20u);
            put32(kAtomic223 + 4u, stubAddress(1));
            put32(kHolder223 + 0x6cu, c.copied ? kList223 : 0u);
            put32(kHolder223 + 0x70u, 0u);
            put32(kList223 + 0x50u, kNode223);
            put32(kList223 + 0x58u, 1u);
            put32(kNode223, kList223 + 0x50u);
            put32(kNode223 - 0x10u, kOld223);
            put32(kOld223 + 0x18u, 1u);

            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            const uint32_t member = Axl_GetStateMember().addr;
            for (const uint32_t at : {4u, 0x14u})
            {
                put32(member + at, 0x1000u * at);
                put32(member + at + 4u, at == 4u ? 320u : 250u);
                put32(member + at + 8u, at == 4u ? 224u : 120u);
            }
            put32(member + 0x1cu, 480u);
            put32(member + 0x20u, 0x31u);
            put32(member + 0x24u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            putHalf(table + 0x2004u, 0u);
            putHalf(table + 0x2008u, 2u);
            putHalf(table + 0x200au, 2u + 0x80u);
            putHalf(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries223, 0x60u * 2u, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
        }

        void viewDrawCases223(Env &env)
        {
            const View223 cases[] = {{1, 1, false}, {1, 2, false}, {1, -1, false}, {2, 1, false},
                                     {-1, 1, false}, {1, 1, true}};
            for (const View223 &c : cases)
            {
                const bool goodCamera = c.camera >= 0 && c.camera < 2;
                const bool goodPose = c.pose >= 0 && c.pose < 2;
                const uint32_t pose = goodPose ? kPoseList223 + 0x30u * static_cast<uint32_t>(c.pose) : 0u;
                same(env, [&] { seedView223(c); },
                     [&] {
                         stubs().peekAddress = kNode223 - 0x10u;
                         Game_DrawModelInView_C03354(gptr<void>(kHolder223));
                     },
                     [&] {
                         stubs().peekAddress = kNode223 - 0x10u;
                         Common_SetAngleA0AndScaleBC(gptr<void>(kView223), floatOf(get32(pose + 0x20u)));
                         std::memcpy(mem(kView223), mem(pose), 0x20u);
                         put32(kViews223 + 0x18u, 0xffffffffu);
                         Common_SelectViewObject_C00463(gptr<void>(kViews223), 2);
                         (void)Gs_SetZState(6u, 0u);
                         (void)Gs_SetZState(5u, 1u);
                         (void)Gs_SetZState(4u, 1u);
                         (void)Gs_SetAlphaPreset(0u, goodCamera ? 1u : 2u);
                         (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                         uint32_t copy = 0u;
                         if (c.copied)
                         {
                             copy = AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kData_Str_FrameCopyName_t223), 1, 2u,
                                                                       320u, 224u)
                                        .addr;
                             Axl_AddRef(gptr<void>(kOld223));
                             (void)Axl_SetListTexture_C04872(gptr<void>(kList223), 0u, gptr<void>(copy));
                         }
                         AxlClumpRender(kClumpAt223);
                         if (c.copied)
                         {
                             (void)Axl_SetListTexture_C04872(gptr<void>(kList223), 0u, gptr<void>(kOld223));
                             (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
                             (void)Axl_ReleaseTexture_C04692(gptr<void>(kOld223));
                         }
                     },
                     __LINE__);
                // the view was applied, then the clump drawn (with the copy in the list while it was)
                GA2T_CHECK(stubs().seen.size() == 2u);
                if (stubs().seen.size() == 2u)
                {
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kView223 + 0x30u);
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[1].a0) == kAtomic223);
                }
            }
        }
    }

    int runW223CallbackTests()
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
#if GA2_FAMILY_IS(A)
        glowCases223(env);
#else
        unitGlowCases223(env);
#endif
        entryPanelCases223(env);
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
        digitCases223(env);
#endif
        viewDrawCases223(env);
        return 0;
    }
    GA2T_REGISTER(runW223CallbackTests);
}
GA2_END_DISC_NS
