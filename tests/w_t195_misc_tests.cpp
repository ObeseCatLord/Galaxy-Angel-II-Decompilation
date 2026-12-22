// t195 tests: the drawn number, the sound stream slot and request, and the frame buffer copy texture. Where a native
// only calls others, its memory effect is compared with those calls made by the test in the listing's order.
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kSnap = 0x01f00000u, kScratch = 0x01f80000u;
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        void string(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        // Runs `native` and `model` from the same seeded state; returns what the native printed.
        template <class Seed, class Native, class Model>
        std::string compared(Seed seed, Native native, Model model, int line)
        {
            std::vector<uint8_t> got;
            std::string out;
            {
                installArena();
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                World w;
                seed();
                native(w);
                GA2T_CHECK(w.env.preserved());
                out = w.out();
                got.assign(mem(0), mem(0) + kSnap);
            }
            installArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            World w;
            seed();
            model(w);
            size_t i = 0;
            while (i < kSnap && got[i] == mem(0)[i])
                ++i;
            if (i != kSnap)
                std::fprintf(stderr, "t195 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], mem(0)[i]);
            GA2T_CHECK(i == kSnap);
            return out;
        }

        // ------------------------------------------------------------------------------------------ C01315
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kObj = 0x00670000u, kTextures = 0x00680000u, kState = 0x00c00000u, kSprites = 0x00c40000u;

        // the texture at object + offset (offset -0x1c too, for a negative digit)
        uint32_t textureAt(int32_t offset) { return kTextures + 0x100u * static_cast<uint32_t>((offset + 0x20) / 4); }
        uint32_t widthOf(int32_t offset) { return 16u + static_cast<uint32_t>(offset + 0x20); }
        uint32_t heightOf(int32_t offset) { return 200u - static_cast<uint32_t>(offset + 0x20); }

        void seedNumber()
        {
            put32(kData_StateBlock_7f8d20 + 0x10u, kState);
            put32(kData_StateBlock_7f8d20 + 0x64u, kState);
            openPacket(kSprites);
            put16(kData_AxlBss - 0x2cc0u, 0x123u);
            put16(kData_AxlBss - 0x2cc0u + 4u, 0x457u);
            for (int32_t offset = -0x1c; offset <= 0x2c; offset += 4)
            {
                const uint32_t texture = textureAt(offset);
                put32(kObj + static_cast<uint32_t>(offset), texture);
                put32(texture, 0x76543210u);
                put32(texture + 4u, 0x0edcba98u);
                put32(texture + 8u, 0x21u);
                put32(texture + 0xcu, 1u);
                put32(texture + 0x10u, 0xau);
                put32(texture + 0x14u, 5u);
                put16(texture + 0x54u, static_cast<uint16_t>(widthOf(offset)));
                put16(texture + 0x56u, static_cast<uint16_t>(heightOf(offset)));
                *mem(texture + 0x5au) = 0x10u;
            }
        }
        struct Glyph
        {
            int32_t texture, size; // offsets in the object
        };

        void numberCases()
        {
            struct Case
            {
                int64_t digits, number, separatorAt, suffix;
                std::vector<Glyph> glyphs;
            };
            const Glyph d0{0, 0}, sep{0x28, 0x28}, suffix{0x2c, 0x28};
            const auto d = [](int32_t n) { return Glyph{4 * n, 0}; };
            const Case cases[] = {
                {1, 0, -1, 0, {d0}},
                {0, 0, -1, 0, {d0}},
                {4, 57, 2, 1, {d(7), d(5), sep, d0, d0, suffix}},
                {2, 12345, -1, 2, {d(5), d(4), d(3), d(2), d(1)}},
                {2, 3, 0, 0, {sep, d(3), d0}},
                {2, 8, 2, 0, {d(8), d0}},
                {1, 38, 2, 0, {d(8), d(3)}},
                {2, -7, -1, 0x100000001ll, {d(-7), d0}},
                {1, 0x100000000ll, -1, 0, {d0}},
            };
            for (const Case &k : cases)
                for (const float scale : {1.0f, 0.25f})
                {
                    const float x = 400.5f, y = 17.25f, advance = 24.5f, alpha = 0.5f;
                    (void)compared(
                        [] { seedNumber(); },
                        [&](World &) {
                            Game_DrawNumber_C01315(gptr<void>(kObj), k.digits, k.number, k.separatorAt, k.suffix, x, y,
                                                   advance, scale, alpha);
                        },
                        [&](World &) {
                            float right = x;
                            for (const Glyph &g : k.glyphs)
                            {
                                (void)Axl_SetRasterTextureState_C04711(sx(textureAt(g.texture)), 0);
                                const float width = static_cast<float>(widthOf(g.size));
                                const float height = static_cast<float>(heightOf(g.size));
                                const float left = right - width;
                                Common_DrawTexturedSprite_C00198(1u, left, y + ((1.0f - scale) * height) * 0.5f, right,
                                                                 y + ((scale + 1.0f) * height) * 0.5f, 0.0f, 0.0f, width,
                                                                 height, alpha);
                                if (g.texture == 0x28)
                                    right = left;
                                else if (g.texture != 0x2c)
                                    right = right - advance;
                            }
                        },
                        __LINE__);
                    GA2T_CHECK(packetBase() != 0u);
                }
        }
#endif

        // ------------------------------------------------------------------------------------------ C04417
        constexpr uint32_t kOut = 0x00600000u;

        // the sound commands run under a lock: free, and no command open
        void seedSoundLock()
        {
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndChannelLimit_t194, 0x30u);
            // every slot has a loaded sound with room, so the size command goes through without a message
            put32(kData_Word_SndLimit_t193, 0x30u);
            for (uint32_t i = 0; i < 0x30u; ++i)
            {
                put32(kData_Arr_SndState_t193 + 4u * i, 1u);
                put32(kData_Arr_SndCapacity_t193 + 4u * i, 0x10000u);
            }
        }

        void seedSlots(uint64_t streams, int32_t streamCount, uint64_t channels, int32_t channelCount, uint32_t next)
        {
            const uint32_t state = kData_State_Ms_t195;
            std::memset(mem(state), 0, 0x200u);
            seedSoundLock();
            put64(state, streams);
            put32(state + 0x10u, static_cast<uint32_t>(streamCount));
            put64(state + 8u, channels);
            put32(state + 0x14u, static_cast<uint32_t>(channelCount));
            put32(state + 0x18u, 0x5000u);
            put32(state + 0x1cu, 0x1000u);
            put32(state + 0x20u, next);
            std::memset(mem(kOut), 0xc3, 0x20u);
            string(kData_Str_MsError_t195, "E|");
            string(kData_Str_MsNoSpu_t195, "spu|");
            string(kData_Str_MsNoSpuChannel_t195, "channel|");
            string(kData_Str_MsErrorFn_t195, "F:%s|");
            string(kData_Str_MsOpenName_t195, "open");
            string(kData_Str_MsNoStream_t195, "stream|");
        }

        void slotCases()
        {
            struct Case
            {
                uint64_t streams;
                int32_t streamCount;
                uint64_t channels;
                int32_t channelCount;
                uint32_t next;
                uint64_t size;
                int32_t slot, channel; // the ones taken; -1: none
                const char *printed;
            };
            const Case cases[] = {
                {0u, 2, 0u, 2, 0x5100u, 0x800u, 0, 0, ""},
                {5u, 4, 3u, 4, 0x5100u, 0x800u, 1, 2, ""},
                {1u, 2, 0u, 2, 0x5100u, 0u, 1, -1, ""},
                {0u, 2, 0u, 2, 0x5800u, 0x7c0u, 0, 0, ""},                // ends exactly at the ring's end
                {0u, 2, 0u, 2, 0x5800u, 0x7c1u, -1, -1, "E|spu|"},        // one past
                {0u, 2, 7u, 3, 0x5100u, 0x100u, -1, -1, "E|channel|"},    // the stream bit is given back
                {0u, 2, 0u, 0, 0x5100u, 0x100u, -1, -1, "E|channel|"},
                {3u, 2, 0u, 2, 0x5100u, 0x100u, -1, 0, "F:open|stream|"}, // the channel is released
                {0u, 0, 0u, 2, 0x5100u, 0u, -1, -1, "F:open|stream|"},
                {0u, -1, 0u, 2, 0x5100u, 0x100000000ull, -1, 0, "F:open|stream|"},
                {0x1ffffffffull, 40, 0u, 2, 0x5100u, 0x400u, 33, 0, ""},
            };
            for (const Case &k : cases)
            {
                const bool ok = std::strlen(k.printed) == 0u;
                const uint32_t bytes = static_cast<uint32_t>(k.size);
                const uint32_t stale = 0x1234abcdu;
                int32_t result = 9;
                const std::string out = compared(
                    [&] { seedSlots(k.streams, k.streamCount, k.channels, k.channelCount, k.next); },
                    [&](World &) {
                        put32(kStack - 0x40u + 4u, stale);
                        result = Game_OpenStreamSlot_C04417(gptr<void>(kOut), 0x89abcdefu, k.size);
                    },
                    [&](World &) {
                        const uint32_t state = kData_State_Ms_t195;
                        for (const char *s = k.printed; *s != '\0';)
                        {
                            const std::string rest(s);
                            const uint32_t at = rest.rfind("E|", 0) == 0         ? kData_Str_MsError_t195
                                                : rest.rfind("spu|", 0) == 0     ? kData_Str_MsNoSpu_t195
                                                : rest.rfind("channel|", 0) == 0 ? kData_Str_MsNoSpuChannel_t195
                                                : rest.rfind("F:", 0) == 0       ? kData_Str_MsErrorFn_t195
                                                                                 : kData_Str_MsNoStream_t195;
                            (void)Libc_printf(gptr<const char>(at),
                                              at == kData_Str_MsErrorFn_t195 ? sx(kData_Str_MsOpenName_t195) : 0u, 0u, 0u,
                                              0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                            s += rest.find('|') + 1u;
                        }
                        // a channel is taken whenever one was free and the ring had room, even with no stream slot
                        if (k.channel >= 0)
                        {
                            put32(state + 0x24u + 4u * static_cast<uint32_t>(k.channel), k.next);
                            put32(state + 0xe4u + 4u * static_cast<uint32_t>(k.channel), bytes);
                            put64(state + 8u, k.channels | (1ull << k.channel));
                            put32(state + 0x20u, k.next + bytes + 0x40u);
                        }
                        if (ok)
                        {
                            put64(state, k.streams | (1ull << k.slot));
                            put32(kOut, static_cast<uint32_t>(k.slot));
                            put32(kOut + 4u, 0x89abcdefu);
                            put32(kOut + 8u, static_cast<uint32_t>(k.channel));
                            put32(kOut + 0xcu, k.channel >= 0 ? k.next : stale);
                            put32(kOut + 0x10u, bytes);
                            put32(kOut + 0x14u, 0u);
                            if (k.channel < 0)
                                (void)Game_SoundCommandD_C04236(k.slot, 1, 0x89abcdefu);
                            else
                            {
                                (void)Game_SoundCommandD_C04236(k.slot, static_cast<int32_t>(k.next), 0x89abcdefu);
                                (void)C04238(k.slot, sx(bytes));
                            }
                        }
                        else
                        {
                            if (k.channel >= 0)
                                Axl_ReleaseMsSlot_C04414(k.channel);
                            put32(kOut + 8u, 0xffffffffu);
                            put32(kOut, 0xffffffffu);
                        }
                    },
                    __LINE__);
                GA2T_CHECK(result == (ok ? 1 : 0));
                GA2T_CHECK(out == k.printed);
            }
        }

        // ------------------------------------------------------------------------------------------ C04418
        constexpr uint32_t kRequest = 0x00601000u, kEntries = 0x00610000u, kCount = 0x00602000u, kMode = 0x00602010u;

        void requestCases()
        {
            struct Case
            {
                uint32_t data, known;
                int32_t timer;
                uint32_t mode;
            };
            for (const Case &k : {Case{0u, 0u, 0, 1u}, Case{0x00603000u, 0u, -1, 1u}, Case{0x00603000u, 0x55u, 0, 2u},
                                  Case{0x00603000u, 0u, 0, 3u}})
            {
                const uint32_t state = kData_State_Ms_t195, entry = kEntries + 2u * 0xb8u;
                const auto seed = [&] {
                    seedSoundLock();
                    put32(state + 0x1a8u, kEntries);
                    put32(state + 0x1ccu, 2u);
                    put64(state + 0x1e0u, 0x100u);
                    string(entry, "dir/name.bin");
                    put16(entry + 0x84u, 0x9abcu);
                    put32(entry + 0xa4u, k.known);
                    for (uint32_t i = 0; i < 6u; ++i)
                        put32(kRequest + 4u * i, 0x01010000u + i);
                    put32(kRequest + 4u, k.data);
                    put32(kData_StateBlock_7f8d20 + 0x94u, static_cast<uint32_t>(k.timer));
                    put32(kData_StateBlock_7f8d20 + 0x98u, kMode);
                    put32(kData_StateBlock_7f8d20 + 0x98u + 4u, kCount);
                    put32(kData_StateBlock_7f8d20 + 0x98u + 0x18u, 0xffffffffu);
                    put32(kMode, 0xfffffff0u | k.mode);
                    put32(kCount, 0x00765432u);
                };
                int32_t result = 9;
                (void)compared(
                    seed,
                    [&](World &) { result = Game_StartStreamRequest_C04418(gptr<const void>(kRequest)); },
                    [&](World &) {
                        // +0x88 .. +0x9f takes the request; +0xa4 of the entry is inside it
                        std::memcpy(mem(entry + 0x88u), mem(kRequest), 24u);
                        if (k.data == 0u)
                        {
                            put32(entry + 0x80u, 1u);
                            return;
                        }
                        const uint32_t id = 0x10009abcu;
                        (void)Game_SoundCommand1E_C04247(id, get32(kRequest), k.data, get32(kRequest + 8u), 0u);
                        if (get32(entry + 0xa4u) == 0u)
                        {
                            (void)Axl_BuildHostPath_C04820(gptr<void>(kScratch), gptr<const char>(entry), 0x100u);
                            (void)C04249(id, gptr<const char>(kScratch));
                        }
                        put32(entry + 0x80u, 3u);
                        if (k.timer >= 0)
                        {
                            const float seconds = Timer_ConvertTicksFolded(0x00765432u - 0x100u, k.mode);
                            put32(entry + 0xb0u, floatBitsOf(seconds));
                        }
                    },
                    __LINE__);
                GA2T_CHECK(result == (k.data != 0u ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------ C04690
        constexpr uint32_t kDrawBuffer = 0x00a80000u, kName = 0x00604000u, kPsmNames = 0x00605000u;

        struct Target
        {
            uint32_t width, height;
            uint64_t format;
            int32_t kind;
            uint32_t pages, entries;
            int room;
        };

        void seedCopy(const Target &t)
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            const uint32_t member = Axl_GetStateMember().addr;
            for (const uint32_t at : {4u, 0x14u})
            {
                put32(member + at, 0x1000u * at);
                put32(member + at + 4u, at == 4u ? 320u : 250u);  // width
                put32(member + at + 8u, at == 4u ? 224u : 120u);  // height
            }
            put32(member + 0x20u, 0x31u);
            put32(member + 0x24u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, static_cast<uint16_t>(2 + t.room));
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60u * 2u, 0x60);
            if (t.entries == 0u)
                put32(kData_TexPool + 0xcu, 0u);
            string(kName, "copy");
            string(kData_Str_TexError_t195, "E:%s|");
            string(kData_Str_TexFn_t195, "fn");
            string(kData_Str_TexNoVram_t195, "vram %u|");
            string(kData_Str_TexPoolEmpty_t195, "pool|");
            string(kData_Str_TexNoTemp_t195, "temp|");
            string(kData_Str_TexBadPsm_t195, "psm %u %s|");
            for (uint32_t i = 0; i < 40u; ++i)
            {
                const uint32_t at = kPsmNames + 8u * i;
                put32(kData_Table_TexPsmNames_t195 + 4u * i, at);
                *mem(at) = 'n';
                *mem(at + 1u) = static_cast<uint8_t>('0' + i / 10u);
                *mem(at + 2u) = static_cast<uint8_t>('0' + i % 10u);
            }
        }

        void print(uint32_t format, uint64_t a = 0u)
        {
            (void)Libc_printf(gptr<const char>(format), a, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f);
        }

        void copyCases()
        {
            const Target cases[] = {
                {256u, 128u, 0u, 1, 16u, 2u, 16},  {100u, 33u, 1u, 2, 4u, 2u, 0x80}, {100u, 33u, 2u, 1, 2u, 2u, 2},
                {65u, 65u, 10u, 2, 4u, 2u, 0x80},  {256u, 128u, 0u, 1, 16u, 2u, 15}, // one page short
                {256u, 128u, 0u, 1, 16u, 0u, 0x80},                                   // no texture entry
                {256u, 128u, 0u, 3, 16u, 2u, 0x80},                                   // no temporary texture
            };
            for (const Target &t : cases)
            {
                uint32_t got = 9u;
                const bool vram = static_cast<int>(t.pages) <= t.room, entry = vram && t.entries != 0u,
                           temporary = entry && t.kind != 3;
                const std::string out = compared(
                    [&] { seedCopy(t); },
                    [&](World &) {
                        got = AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kName), t.kind, t.format, t.width, t.height)
                                  .addr;
                    },
                    [&](World &) {
                        const int32_t base = Axl_ReserveBlockRange(static_cast<int32_t>(t.pages));
                        GA2T_CHECK((base >= 0) == vram);
                        if (!vram)
                        {
                            print(kData_Str_TexError_t195, sx(kData_Str_TexFn_t195));
                            print(kData_Str_TexNoVram_t195, t.pages);
                            return;
                        }
                        const uint32_t texture =
                            Axl_CreateTextureEntry(gptr<const char>(kName), static_cast<uint32_t>(t.format), t.width, t.height,
                                                   static_cast<uint32_t>(base), (t.width + 63u) / 64u, 0u)
                                .addr;
                        if (!entry)
                        {
                            print(kData_Str_TexError_t195, sx(kData_Str_TexFn_t195));
                            print(kData_Str_TexPoolEmpty_t195);
                            Axl_ReleaseBlockEntries(base);
                            return;
                        }
                        *mem(texture + 0x5au) |= 0x20u;
                        (void)Axl_SetTextureRegisters_C04689(gptr<void>(texture), 0u);
                        const uint32_t source = Axl_AllocTextureEntry(gptr<const char>(0u), t.kind).addr;
                        if (!temporary)
                        {
                            GA2T_CHECK(source == 0u);
                            print(kData_Str_TexError_t195, sx(kData_Str_TexFn_t195));
                            print(kData_Str_TexNoTemp_t195);
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                            return;
                        }
                        const uint32_t w = get16(source + 0x54u), h = get16(source + 0x56u);
                        GA2T_CHECK(w == (t.kind == 1 ? 320u : 250u) && h == (t.kind == 1 ? 224u : 120u));
                        (void)Axl_SetRasterTextureStateModified_C04712(
                            sx(source), 0, 0xbu, 1u, 1u, 0u,
                            (static_cast<uint64_t>(w - 1u) << 14u) | (static_cast<uint64_t>(h - 1u) << 34u) | 0xau);
                        const uint64_t list[10] = {0x116u, 0u, 0x80008u, 3u, 0u, 5u,
                                                   (w * 16u + 8u) | (static_cast<uint64_t>(h * 16u + 8u) << 16u), 3u,
                                                   (t.width * 16u) | (static_cast<uint64_t>(t.height * 16u) << 16u), 5u};
                        for (uint32_t i = 0; i < 10u; ++i)
                            put64(kScratch + 8u * i, list[i]);
                        Gs_WriteRegisterList(gptr<void>(kScratch), 5);
                        Axl_SubmitGsStatePacket_C04663();
                        (void)Axl_ReleaseTexture_C04692(gptr<void>(source));
                    },
                    __LINE__);
                GA2T_CHECK(temporary ? got >= kTexEntries && got < kTexEntries + 0xc0u : got == 0u);
                const std::string header = "E:fn|";
                const std::string want = !vram        ? header + "vram " + std::to_string(t.pages) + "|"
                                         : !entry     ? header + "pool|"
                                         : !temporary ? header + "temp|"
                                                      : std::string();
                GA2T_CHECK(out.size() >= want.size() && out.find(want) != std::string::npos);
                GA2T_CHECK(!temporary || out.empty());
            }
            struct Bad
            {
                uint64_t format;
                const char *name;
            };
            for (const Bad &b : {Bad{3u, "n24"}, Bad{0x13u, "n26"}, Bad{4u, "n32"}, Bad{0x3cu, "n39"}, Bad{5u, "(null)"},
                                 Bad{9u, "n09"}, Bad{0x40u, "(null)"}, Bad{0x100000000ull, "(null)"}})
            {
                installArena();
                World w;
                seedCopy(Target{64u, 64u, 0u, 1, 1u, 2u, 0x80});
                const uint32_t got =
                    AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kName), 1, b.format, 64u, 64u).addr;
                GA2T_CHECK(got == 0u && w.env.preserved());
                const std::string want = "E:fn|psm " + std::to_string(static_cast<uint32_t>(b.format)) + " " + b.name + "|";
                GA2T_CHECK(w.out() == want);
                if (w.out() != want)
                    std::fprintf(stderr, "got '%s' want '%s'\n", w.out().c_str(), want.c_str());
            }
        }
    }

    int runW195Misc()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        numberCases();
#endif
        slotCases();
        requestCases();
        copyCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW195Misc);
}
GA2_END_DISC_NS
