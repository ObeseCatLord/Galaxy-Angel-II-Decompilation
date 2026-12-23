// t211 tests of the portrait callbacks C03302, C03432, C03433, the screen copy C03405, the four texts C03567 and the
// event character panels C03417.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t211_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t211test;

    namespace
    {
        constexpr uint32_t kTextures211 = 0x00650000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShift211 = 0x18u, kBase211 = 0x68u;
#else
        constexpr uint32_t kShift211 = 0u, kBase211 = 0x60u;
#endif

        // ------------------------------------------------------------------------------------------------ C03302
        void seedWindow211()
        {
            openPacket();
            std::memset(mem(kSelf), 0, 0x300u);
            const auto texture = [](uint32_t n) { return kTextures211 + 0x100u * n; };
            for (uint32_t n = 0; n < 40u; ++n)
                seedTexture(texture(n), 10u + n, 40u + n);
            for (uint32_t n = 0; n < 26u; ++n)
                put32(kSelf + kBase211 + 4u * n, texture(n));
            for (uint32_t i = 0; i < 3u; ++i)
                put32(kSelf + kShift211 + 0xb8u + 4u * i, texture(30u + i));
            const uint32_t at = kSelf + kShift211;
            put32(at + 0xc8u, 8u);
            put32(at + 0xccu, 64u);
            put32(at + 0xd0u, 12u);
            put32(at + 0xd4u, 6u);
            put32(at + 0xd8u, 32u);
            put32(at + 0xdcu, 10u);
            put32(at + 0xe0u, 0xffffffffu);
            putQ(at + 0xe4u, 300.0f, 80.0f, 424.0f, 104.0f);
            putF(at + 0xf4u, 100.0f);
            putF(at + 0xf8u, 200.0f);
            putF(at + 0xfcu, 0.5f);
            putF(at + 0x100u, 0.75f);
            put32(at + 0x1acu, 2u);
            put32(at + 0x1b0u, 1u);
            for (uint32_t k = 0; k < 8u; ++k)
                putF(kData_PortraitPlate_t200 + 4u * k, 527.0f);
        }

        void windowCallback211(Env &env)
        {
            for (const bool guest : {true, false})
            {
                same(env, [] { seedWindow211(); }, [&] {
                    invoke<&Game_DrawPortraitWindowCallback_C03302>(env, guest,
                                                                    kAddr_Game_DrawPortraitWindowCallback_C03302, 1u,
                                                                    2u, 3u, 4u, gptr<void>(kSelf));
                }, [] { Game_DrawPortraitWindow_C03290(gptr<void>(kSelf)); }, __LINE__);
                GA2T_CHECK(packetUsed());
            }
        }

        // ------------------------------------------------------------------------------------------------ C03432 / C03433
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void seedCrossfade211()
        {
            constexpr uint32_t kBuffer = 0x00a80000u, kPortrait = kSelf + 0x400u;
            t172test::openPacketState(kBuffer);
            t183test::openPacket(kBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            put16(kData_BlockTable_7f96e8 + 0x2004u, 0u);
            put16(kData_BlockTable_7f96e8 + 0x2008u, 2u);
            put16(kData_BlockTable_7f96e8 + 0x200au, 0x100u);
            put16(kData_BlockTable_7f96e8 + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), t183test::kTexEntries, 0x60 * 4, 0x60);
            std::memset(mem(kTexture), 0, 0x60u);
            put32(kTexture, 0x76543210u);
            put32(kTexture + 4u, 2u);
            put32(kTexture + 8u, 0x21u);
            *mem(kTexture + 0x5au) = 0x10u;
            put16(kTexture + 0x54u, 64u);
            put16(kTexture + 0x56u, 32u);

            std::memset(mem(kPortrait), 0, 0x100u);
            put32(kPortrait + 8u, kTexture);
            put32(kPortrait + 0xcu, 7u);
            put32(kPortrait + 0x10u, 3u);
            put32(kPortrait + 0x14u, 0xffffffffu);
            put32(kPortrait + 0x18u, 0xffffffffu);
            std::memset(mem(kSelf), 0, 0x80u);
            put32(kSelf + 0x10u, kPortrait);
            putQ(kSelf + 0x1cu, 100.0f, 200.0f, 5.0f, 6.0f);
            putF(kSelf + 0x34u, 1.0f);
            *mem(kSprite + 0x13u) = 51u;
            putQ(kSprite + 0x14u, 10.0f, 20.0f, 110.0f, 270.0f);
        }

        void crossfadeCallbacks211(Env &env)
        {
            for (const bool guest : {true, false})
            {
                same(env, [] { seedCrossfade211(); }, [&] {
                    invoke<&Game_DrawCrossfadeCallback_C03432>(env, guest, kAddr_Game_DrawCrossfadeCallback_C03432, 1u,
                                                               2u, 3u, kSprite, gptr<void>(kSelf));
                }, [] { Game_DrawCrossfadePortrait_C03408(gptr<void>(kSelf), gptr<void>(0u)); }, __LINE__);
                same(env, [] { seedCrossfade211(); }, [&] {
                    invoke<&Game_DrawCrossfadeWindowCallback_C03433>(env, guest,
                                                                     kAddr_Game_DrawCrossfadeWindowCallback_C03433, 1u,
                                                                     2u, 3u, sprite(), gptr<void>(kSelf));
                }, [] { Game_DrawCrossfadePortrait_C03408(gptr<void>(kSelf), gptr<void>(kSprite)); }, __LINE__);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C03405
        void copyTextureCases211(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kName = 0x2e4d08u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kName = 0x3023d8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kName = 0x2e69a8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kName = 0x310b50u;
#else
            constexpr uint32_t kName = 0x303808u;
#endif
            int index = 0;
            for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu})
            {
                const bool guest = (index++ & 1) == 0;
                const auto seed = [&] {
                    openPacket();
                    AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
                    put32(kData_TexList, kData_TexList);
                    put32(kData_TexList + 4u, kData_TexList);
                    const uint32_t state = Axl_GetStateMember().addr;
                    put32(state + 0x14u, 2u);
                    put32(state + 0x18u, 640u);
                    put32(state + 0x1cu, 448u);
                    put32(state + 0x20u, 0x8cu);
                    put32(state + 0x28u, 0x118u);
                    put32(kSelf + 0x48u, flags);
                    put32(kSelf + 0xc8u, 0x12345678u);
                };
                same(env, seed, [&] {
                    invoke<&Game_CreateScreenCopyTexture_C03405>(env, guest, kAddr_Game_CreateScreenCopyTexture_C03405,
                                                                 gptr<void>(kSelf));
                }, [&] {
                    if ((flags & 1u) == 0u)
                        return;
                    const uint32_t made =
                        AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kName), 1, 2u, 640u, 480u).addr;
                    put32(kSelf + 0xc8u, made);
                    Axl_SetOrClearBit34(gptr<void>(made), 0);
                }, __LINE__);
                GA2T_CHECK((get32(kSelf + 0xc8u) != 0x12345678u) == ((flags & 1u) != 0u));
            }
        }

        // ------------------------------------------------------------------------------------------------ C03567
        void textCases211(Env &env)
        {
            const auto seed = [] {
                openPacket();
                seedTexture(kTexture, 256u, 256u);
                put32(kData_Word_AsciiTexture_t196, kTexture);
                put32(kData_Word_AsciiTextureSeen_t196, 0u);
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (0x41u - 0x20u) * 12u;
                put32(slot, 10u);
                put32(slot + 4u, 20u);
                put32(slot + 8u, 7u);
                std::memset(mem(kSelf), 0, 0x400u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t text = kSpare + 0x2000u * i;
                    std::memset(mem(text), 0, 0x1c10u);
                    putByte(text + 1u, 18u);
                    putByte(text + 2u, 0x41u);
                    put32(text + 4u, 0x80808080u + i);
                    put32(text + 0x1c08u, 1u);
                    put32(text + 0x1c0cu, 1u);
                    put32(kSelf + 0x50u + 0xa0u * i, text);
                    putF(kSelf + 0x54u + 0xa0u * i, 40.0f + 30.0f * static_cast<float>(i));
                    putF(kSelf + 0x58u + 0xa0u * i, 60.0f + 20.0f * static_cast<float>(i));
                }
            };
            for (const bool guest : {true, false})
            {
                same(env, seed, [&] {
                    invoke<&Game_DrawFourTexts_C03567>(env, guest, kAddr_Game_DrawFourTexts_C03567, gptr<void>(kSelf));
                }, [] {
                    for (uint32_t i = 0; i < 4u; ++i)
                        Game_DrawObjectText_C03282(gptr<const uint8_t>(kSpare + 0x2000u * i), 0u,
                                                   40.0f + 30.0f * static_cast<float>(i),
                                                   60.0f + 20.0f * static_cast<float>(i));
                }, __LINE__);
                GA2T_CHECK(packetUsed());
            }
        }

        // ------------------------------------------------------------------------------------------------ C03417
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPool211 = 0x2cda08u, kRow = 24u, kCount = 3u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPool211 = 0x2ea038u, kRow = 32u, kCount = 4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPool211 = 0x2cf528u, kRow = 24u, kCount = 3u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPool211 = 0x2f8138u, kRow = 48u, kCount = 6u;
#else
        constexpr uint32_t kPool211 = 0x2eb0e8u, kRow = 32u, kCount = 4u;
#endif
        constexpr uint32_t kRecords = 0x00710000u, kNodes = 0x00700000u, kSentinel = 0x00602000u,
                           kList = 0x00604000u, kHeap = 0x00800000u;

        void seedPool(uint32_t pool, uint32_t base, uint32_t size, uint32_t count)
        {
            put32(pool, base);
            put32(pool + 4u, size);
            put32(pool + 8u, count);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
        }

        // Slot i has a record unless i % 7 == 3; bit 0 of its first word keeps it (i % 5 == 4), bit 0 of i gives a node,
        // bits 1 and 2 the two child panels.
        void seedPanels211()
        {
            seedHeap(kData_Heap_Default, kHeap, 0x20000u);
            seedPool(kPool211, kRecords, 0x100u, 32u);
            seedPool(kData_Pool_CgNodes_t173, kNodes, 0x40u, 64u);
            uint32_t previous = kSentinel;
            for (uint32_t i = 0; i < 24u; ++i)
            {
                const uint32_t node = kNodes + 0x40u * i;
                put32(node, i + 1u < 24u ? node + 0x40u : kSentinel);
                put32(node + 4u, previous);
                put32(node + 8u, 3u); // a kind with nothing to release
                previous = node;
            }
            put32(kSentinel, kNodes);
            put32(kSentinel + 4u, previous);
            std::memset(mem(kSelf), 0, 0x200u);
            for (uint32_t i = 0; i < 4u * kCount; ++i)
            {
                if (i % 7u == 3u)
                    continue;
                const uint32_t row = i / (2u * kCount), inRow = i % (2u * kCount);
                const uint32_t slot = kSelf + row * kRow + (inRow / 2u) * 8u + 0x50u + 4u * (inRow % 2u);
                const uint32_t record = kRecords + 0x100u * i;
                std::memset(mem(record), 0, 0x100u);
                put32(record, i % 5u == 4u ? 1u : 2u);
                put32(record + 4u, kList);
                putF(record + 0x4cu, 10.0f);
                putF(record + 0x50u, 10.0f);
                if ((i & 1u) != 0u)
                    put32(record + 0x18u, kNodes + 0x40u * i);
                for (uint32_t p = 0; p < 2u; ++p)
                    if ((i & (2u << p)) != 0u)
                    {
                        const uint32_t panel = C00059(0x140u).addr; // the step's timers are past +0x98
                        std::memset(mem(panel), 0, 0x140u);
                        put32(record + 0x10u + 4u * p, panel);
                    }
                put32(slot, record);
            }
        }

        void modelPanels211(float dt)
        {
            for (uint32_t row = 0; row < 2u; ++row)
                for (uint32_t i = 0; i < 2u * kCount; ++i)
                {
                    const uint32_t slot = kSelf + row * kRow + (i / 2u) * 8u + 0x50u + 4u * (i % 2u);
                    if (get32(slot) == 0u)
                        continue;
                    Game_StepSlidingPanel_C03410(gptr<void>(get32(slot)), dt);
                    const uint32_t record = get32(slot);
                    if ((get32(record) & 1u) != 0u)
                        continue;
                    if (get32(record + 0x18u) != 0u)
                        Common_ReleaseCgNode_C00549(gptr<void>(get32(record + 4u)), gptr<void>(get32(record + 0x18u)));
                    if (get32(record + 0x10u) != 0u)
                        Game_DestroyPanel_C03311(gptr<void>(get32(record + 0x10u)), 3u);
                    if (get32(record + 0x14u) != 0u)
                        Game_DestroyPanel_C03311(gptr<void>(get32(record + 0x14u)), 3u);
                    put32(record + 0x18u, 0u);
                    put32(record + 0x10u, 0u);
                    put32(record + 0x14u, 0u);
                    AxlFixedMemPool_Free(gptr<void>(kPool211), gptr<void>(record));
                    put32(slot, 0u);
                }
        }

        void panelCases211(Env &env)
        {
            for (const float dt : {1.0f, 0.5f})
                for (const bool guest : {true, false})
                {
                    same(env, [] { seedPanels211(); }, [&] {
                        invoke<&AdvMode_CEventCharaMgr_vfn_2>(env, guest, kAddr_AdvMode_CEventCharaMgr_vfn_2,
                                                              gptr<void>(kSelf), dt);
                    }, [&] { modelPanels211(dt); }, __LINE__);
                    // slot 0 is released, slot 4 (kept by its flag) stays
                    GA2T_CHECK(get32(kSelf + 0x50u) == 0u);
                    GA2T_CHECK(get32(kSelf + 2u * 8u + 0x50u) == kRecords + 0x400u);
                }
        }
    }

    int runW211Screen()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        windowCallback211(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        crossfadeCallbacks211(env);
#endif
        copyTextureCases211(env);
        textCases211(env);
        panelCases211(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW211Screen);
}
GA2_END_DISC_NS
