// t219: the wave post effect C01613 and the card status text C00952, each against a model that calls the listing's
// callees with its arguments.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t219.h"
#include "w_t185_support.h"
#include "w_t197_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        // ---------------------------------------------------------------- C01613
        // the two packet buffers: zettai 15aef8, mugen-1 1618b0, mugen-2 15c998, eigou-1 1638f8, eigou-2 162328
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kBuffers = 0x002bd020u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBuffers = 0x002d9560u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBuffers = 0x002beb40u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBuffers = 0x002e7600u;
#else
        constexpr uint32_t kBuffers = 0x002da610u;
#endif

        void seedWave(uint32_t refused, uint32_t half, uint32_t width, uint32_t height)
        {
            openPacket();
            put32(kData_AxlBss - 0x2dd0u, refused); // Axl_PushStateWord_C04604 refuses while bit 0 is set
            put32(kData_Word_7f8d60, half);
            putHalf(kData_AxlBss - 0x2cc0u, 0x6c00u);
            putHalf(kData_AxlBss - 0x2cc0u + 4u, 0x7900u);
            putF(kData_Word_WavePhaseA_t197, 1.0f);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
            const uint32_t state = Axl_GetStateMember().addr;
            put32(state + 4u, 0u);
            put32(state + 0x14u, 2u);
            put32(state + 0x18u, width);
            put32(state + 0x1cu, height);
            put32(state + 0x20u, 0x8cu);
            put32(state + 0x28u, 0x118u);
        }

        void waveCases(Env &env)
        {
            struct Case
            {
                uint32_t refused, half, width, height;
            };
            for (const Case c : {Case{0u, 0u, 640u, 448u}, Case{0u, 1u, 512u, 224u}, Case{0u, 3u, 640u, 448u},
                                 Case{1u, 0u, 640u, 448u}})
            {
                const uint32_t buffer = kBuffers + (c.half & 1u) * 0x7d00u, other = kBuffers + (~c.half & 1u) * 0x7d00u;
                same(
                    env, [&] { seedWave(c.refused, c.half, c.width, c.height); },
                    [&] {
                        (void)invoke<&Game_DrawWaveEffect_C01613>(env, true, kAddr_Game_DrawWaveEffect_C01613);
                        GA2T_CHECK(env.preserved());
                        if (c.refused == 0u)
                        {
                            bool written = false, clean = true;
                            for (uint32_t o = 0; o < 0x40u; o += 4u)
                            {
                                written = written || get32(buffer + o) != 0u;
                                clean = clean && get32(other + o) == 0u;
                            }
                            GA2T_CHECK(written && clean);
                        }
                    },
                    [&] {
                        if (c.refused != 0u)
                            return;
                        GA2T_CHECK(Axl_PushStateWord_C04604(buffer) == 1);
                        const uint32_t saved = kScratch, local = kScratch + 0x200u;
                        std::memcpy(mem(saved), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                        std::memcpy(mem(local), mem(saved), 0xc0u);
                        const float wide = static_cast<float>(c.width), high = static_cast<float>(c.height);
                        Axl_SetupGsContextRegisters(gptr<void>(local), 0u, 0x8cu, c.width, c.height, 2u, 0x118u, 0x31u,
                                                    wide * 0.5f, high * 0.5f);
                        Gs_LoadRegisterBlock(gptr<void>(local));
                        Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(c.width), static_cast<int32_t>(c.height), 0x80u,
                                                  0u, 0u, 0u, 0u, 1u, 0u);
                        (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                        const gptr<void> texture = Axl_AllocTextureEntry(gptr<const char>(0u), 1);
                        Common_DrawWavyTexture_C01611(texture, 0.0f, 0.0f, wide, high);
                        (void)Axl_ReleaseTexture_C04692(texture);
                        const uint32_t end = Axl_EndPacketRecord_C04605(1u, 0x70000000u).addr;
                        Axl_SetSlotHeader(buffer, (end - buffer) / 16u);
                        Gs_LoadRegisterBlock(gptr<void>(saved));
                    },
                    __LINE__);
            }
        }

        // ---------------------------------------------------------------- C00952
        constexpr uint32_t kCardTexture = 0x00600000u, kOut = 0x00610000u, kEntries = 0x00620000u,
                           kStateName = 0x00621000u;

        // the records of the files: zettai 135230 (0x7EA420), the size at +0x70 and the name at +0x80
        void seedCard(int32_t files, uint32_t entries)
        {
            openPacket();
            t185test::seedStdout();
            seedTexture(kCardTexture, 64u, 64u);
            put32(kData_Ptr_TextTexture_t197, kCardTexture);
            put32(kData_Ptr_TextTexture_t197 + 4u, 0x40302010u);
            const auto text = [](uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); };
            text(kData_FmtFlags_t219, "A%d,%d");
            text(kData_FmtDir_t219, "B%s,%d");
            text(kData_FmtSysRead_t219, "C%d");
            text(kData_FmtType_t219, "D%d,%d,%d");
            text(kData_FmtState_t219, "E%d,%d,%s");
            text(kData_FmtFile_t219, "F%s,%d");
            text(kData_FmtEntry_t219, "G%s,%d,%d");
            text(kData_FmtWord_t219, "H%d:%d");
            put32(kData_Word_McFlags_t219, 11u);
            put32(kData_Word_McRootEntries_t219, 12u);
            text(kData_Str_McDirName_t219, "dir");
            put32(kData_Word_McDirFree_t219, 13u);
            put32(kData_Word_McSysRead_t219, static_cast<uint32_t>(-14));
            put32(kData_Word_McType_t219, 15u);
            put32(kData_Word_McFree_t219, 16u);
            put32(kData_Word_McFormat_t219, 17u);
            put32(kData_Word_McState_t219, 2u);
            put32(kData_Word_McSlot_t219, 1u);
            put32(kData_Table_McStateNames_t219 + 8u, kStateName);
            text(kStateName, "ready");
            put32(kData_Word_McFileCount_t219, static_cast<uint32_t>(files));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                char name[8];
                std::snprintf(name, sizeof name, "f%u", i);
                text(kData_Table_McFiles_t219 + 0x80u + 0x40u * i, name);
                put32(kData_Table_McFiles_t219 + 0x70u + 0x40u * i, 100u + i);
            }
            put32(kData_Ptr_McEntries_t219, kEntries);
            std::memset(mem(kEntries), 0, 0x100u);
            for (uint32_t i = 0; i < entries; ++i)
            {
                char name[8];
                std::snprintf(name, sizeof name, "e%u", i);
                text(kEntries + 0x30u * i, name);
                put32(kEntries + 0x30u * i + 0x24u, 200u + i);
                put32(kEntries + 0x30u * i + 0x28u, 300u + i);
            }
            for (uint32_t i = 0; i < 60u; ++i)
                put32(kData_Table_McWords_t219 + 4u * i, 1000u + i);
        }

        std::vector<uint8_t> drawn()
        {
            std::vector<uint8_t> out(mem(kPacket), mem(kPacket) + 0x40000u);
            out.insert(out.end(), mem(kData_StateBlock_7f8d20), mem(kData_StateBlock_7f8d20) + 0x70u);
            return out;
        }

        void line(int32_t x, int32_t y, const std::string &s)
        {
            std::memcpy(mem(kOut), s.c_str(), s.size() + 1u);
            Common_DrawFixedText_C00393(x, y, gptr<const char>(kOut));
        }

        void cardModel(int32_t files, uint32_t entries)
        {
            // zettai 1350fc .. 13514c: the panel
            Axl_SetRecordBytes_2cf4e0(0u, 0u, 0u, 0x40u);
            Axl_SetRecordCentered4_2cf4e0(0u, 0x50u, 0x280u, 0x1e0u, 0u);
            (void)Axl_CopyFloatBlock3ToPacket();
            const auto n = [](uint32_t v) { return std::to_string(v); };
            line(0x20, 0x50, "A11,12");                     // 13516c
            line(0x20, 0x64, "Bdir,13");                    // 135190
            line(0x20, 0x78, "C-14");                       // 1351ac
            line(0x20, 0x8c, "D15,16,17");                  // 1351d8
            line(0x20, 0xa0, "E1,2,ready");                 // 1351fc
            for (int32_t file = 2; file < files; ++file)    // 135240 .. 135278: from y 0xC0, step 0x10
            {
                const uint32_t i = static_cast<uint32_t>(file - 2);
                line(0x20, 0xc0 + 0x10 * (file - 2), "Ff" + n(i) + "," + n(100u + i));
            }
            for (uint32_t i = 0; i < entries; ++i) // 1352a4 .. 1352e0: x 0x140, from y 0x64
                line(0x140, 0x64 + 0x10 * static_cast<int32_t>(i), "Ge" + n(i) + "," + n(200u + i) + "," + n(300u + i));
            for (uint32_t i = 0; i < 60u; ++i) // 1352f8 .. 135348: ten to a row, 56 apart, rows 16 apart from 0x168
                line(static_cast<int32_t>(i % 10u) * 56 + 0x20, static_cast<int32_t>(i / 10u) * 16 + 0x168,
                     "H" + n(i) + ":" + n(1000u + i));
        }

        void cardCases(Env &env)
        {
            struct Case
            {
                int32_t files;
                uint32_t entries;
            };
            for (const Case c : {Case{0, 0u}, Case{2, 1u}, Case{3, 0u}, Case{4, 3u}})
            {
                const auto start = [&] {
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedCard(c.files, c.entries);
                };
                start();
                (void)invoke<&Common_DrawCardStatus_C00952>(env, true, kAddr_Common_DrawCardStatus_C00952);
                GA2T_CHECK(env.preserved() && packetUsed());
                const std::vector<uint8_t> got = drawn();
                start();
                cardModel(c.files, c.entries);
                GA2T_CHECK(got == drawn());
            }
        }
    }

    int runW219Post()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        waveCases(env);
        cardCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Post);
} // namespace tests
GA2_END_DISC_NS
