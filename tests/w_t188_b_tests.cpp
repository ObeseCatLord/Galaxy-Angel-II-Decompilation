// t188, part B: the release and set-up routines (C04136, C01421, C03841, C03485, C03605) and the display settings (C04647).
// Callees run for real on synthetic memory; where a callee has its own tests, the expected memory is what a direct call of it
// on the same seeded state leaves.
#include "w_t180_support.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t6.h"

#include <array>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        using Image = std::vector<uint8_t>;
        Image bytes188(uint32_t from, uint32_t size) { return Image(mem(from), mem(from) + size); }
        void restore188(uint32_t from, const Image &image) { std::memcpy(mem(from), image.data(), image.size()); }
        uint32_t at188(uint32_t zettai, uint32_t mugen1, uint32_t mugen2, uint32_t eigou1, uint32_t eigou2)
        {
            const uint32_t table[]{zettai, mugen1, mugen2, eigou1, eigou2};
            return table[GA2_DISC];
        }

        // ------------------------------------------------------------------------------------------ C04136
        void testThumbnails()
        {
            for (const bool guest : {false, true})
            {
                World w;
                initCgPool();
                constexpr uint32_t self = kObj, memory = 0x00700100u, allocator = kObj + 0x400u;
                std::memset(mem(self), 0, 0x200u);
                put32(self + 0x48u, kOther);
                const int32_t index[8]{0, -1, 7, -1000, 1, -1, -1, 3};
                std::vector<uint32_t> expected;
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    put32(self + 0x4cu + 0x10u * i, 0x1111u);
                    put32(self + 0x50u + 0x10u * i, static_cast<uint32_t>(index[i]));
                    put32(self + 0x58u + 0x10u * i, cgNode(i));
                    if (index[i] >= 0)
                        expected.push_back(cgNode(i));
                }
                put32(self + 0xd4u, memory);
                for (uint32_t o = 4u; o <= 0x10u; o += 4u)
                    put32(self + 0xd4u + o, 0x55u);
                put32(self + 0xd4u + 0x14u, allocator);
                put32(allocator, 0x1234u);
                put32(allocator + 8u, stubAddress(0));
                invoke<&Game_ReleaseThumbnailsAndPool_C04136>(w.env, guest, kAddr_Game_ReleaseThumbnailsAndPool_C04136,
                                                              gptr<void>(self));
                GA2T_CHECK(releasedCg() == expected);
                GA2T_CHECK(stubs().seen.size() == 1u && static_cast<uint32_t>(stubs().seen[0].a0) == 0x1234u &&
                           static_cast<uint32_t>(stubs().seen[0].a1) == memory);
                for (const uint32_t o : {0u, 4u, 8u, 0xcu, 0x14u})
                    GA2T_CHECK(get32(self + 0xd4u + o) == 0u);
                GA2T_CHECK(w.env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C01421
        void testLoadingScene()
        {
            const uint32_t vtable = at188(0x2d4b70u, 0x2f11c0u, 0x2d6670u, 0x2ff350u, 0x2f2280u);
            for (const bool guest : {false, true})
            {
                World w;
                initHeap();
                constexpr uint32_t self = kObj;
                std::memset(mem(self), 0xee, 0x40u);
                put32(kData_Word_FontRefs_t173, 4u);
                const uint64_t r = invoke<&Game_InitSlgNowLoading_C01421>(w.env, guest, kAddr_Game_InitSlgNowLoading_C01421,
                                                                          gptr<void>(self));
                GA2T_CHECK(static_cast<uint32_t>(r) == kData_Word_FontRefs_t173 && get32(kData_Word_FontRefs_t173) == 5u);
                const uint32_t node = get32(self + 8u);
                GA2T_CHECK(node > kHeap && node < kHeap + kHeapSize);
                GA2T_CHECK(get32(node) == node && get32(node + 4u) == node);
                GA2T_CHECK(get32(self) == 0xeeeeeeeeu && get32(self + 4u) == vtable && get32(self + 0x24u) == 1u);
                for (const uint32_t o : {0xcu, 0x10u, 0x14u, 0x18u, 0x1cu, 0x20u})
                    GA2T_CHECK(get32(self + o) == 0u);
                GA2T_CHECK(get32(self + 0x28u) == 0xeeeeeeeeu);
                GA2T_CHECK(w.env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C03841
        void testAdvNodeNotLatched()
        {
            const uint32_t global = at188(0x2b64c0u, 0x2d29c0u, 0x2b7fc0u, 0x2e0a40u, 0x2d3a40u);
            constexpr uint32_t self = kObj, tables = kObj + 0x200u, slots = kObj + 0x300u, generations = kObj + 0x340u,
                               node = kObj + 0x400u;
            struct Case
            {
                uint32_t handle, flags;
                int32_t expected;
                uint32_t flagsAfter;
            };
            const Case cases[]{{0x00050001u, 0x11u, 0, 0x12u}, {0x00050001u, 0x10u, 1, 0x10u},
                               {0x00060001u, 0x11u, 1, 0x11u}, {0x00050002u, 0x11u, 1, 0x11u}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World w;
                    put32(global, tables);
                    put32(tables + 4u, slots);
                    put32(tables + 8u, slots + 8u);
                    put32(tables + 0x14u, generations);
                    put32(generations + 4u, 5u);
                    put32(slots + 4u, node);
                    put32(node + 0x48u, k.flags);
                    put32(node + 0x60u, 0u);
                    put32(self + 0x2cu, k.handle);
                    const uint64_t r = invoke<&Game_AdvNodeNotLatched_C03841>(w.env, guest, kAddr_Game_AdvNodeNotLatched_C03841,
                                                                              gptr<void>(self));
                    GA2T_CHECK(static_cast<int32_t>(r) == k.expected && get32(node + 0x48u) == k.flagsAfter);
                    GA2T_CHECK(get32(global) == tables && w.env.preserved());
                }
            // no tables yet: 0x144c bytes from the default heap, built by C00077, stored in the global
            World w;
            constexpr uint32_t arena = 0x00a00000u, size = 0x40000u;
            const auto seed = [&] {
                std::memset(mem(arena), 0, size + 0x40u);
                std::memset(mem(kData_Heap_Default - 0x100u), 0, 0x100u);
                seedHeap(kData_Heap_Default, arena, size);
                put32(kData_Words_RaNames_C00077, 0x000d74a8u);
                put32(kData_Words_RaNames_C00077 + 4u, 0x000d74b8u);
                put32(kData_Words_RaNames_C00077 + 8u, 0x000d74c8u);
                put32(global, 0u);
                put32(self + 0x2cu, 0x00050001u);
            };
            seed();
            const uint32_t model = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(model));
            const Image expected = bytes188(arena, size + 0x40u);
            seed();
            w.env.prepare();
            const uint64_t r = invoke<&Game_AdvNodeNotLatched_C03841>(w.env, false, kAddr_Game_AdvNodeNotLatched_C03841,
                                                                      gptr<void>(self));
            GA2T_CHECK(static_cast<int32_t>(r) == 1 && get32(global) == model);
            GA2T_CHECK(bytes188(arena, size + 0x40u) == expected);
        }

        // ------------------------------------------------------------------------------------------ C03485
        void testClearEffects()
        {
            const uint32_t global = at188(0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u);
            constexpr uint32_t self = kObj, vector = kObj + 0x400u, records = 0x00661000u, root = kObj + 0x500u,
                               holder = kObj + 0x600u, previous = kObj + 0x700u, table = kObj + 0x800u;
            for (const bool guest : {false, true})
                for (const uint32_t effects : {0u, 2u})
                    for (const uint32_t count : {0u, 3u})
                        for (const uint32_t held : {0u, previous})
                        {
                            World w;
                            initHeap();
                            initCgPool();
                            initNodePool();
                            std::memset(mem(self), 0, 0x200u);
                            put32(self + 0x48u, kOther);
                            uint32_t block188[2]{};
                            for (uint32_t i = 0; i < effects; ++i)
                            {
                                block188[i] = block();
                                put32(vector + 4u * i, block188[i]);
                                put32(block188[i] + 8u, 1u);
                                put32(block188[i] + 0x14u, cgNode(i));
                            }
                            put32(self + 0x190u, vector);
                            put32(self + 0x194u, vector + 4u * effects);
                            put32(self + 0x1a0u, records);
                            put32(self + 0x1a4u, records + 0x100u * count);
                            std::memset(mem(records), 0, 0x300u);
                            put32(records + 0xacu, 0x00301000u);
                            put32(records + 0x2acu, 0x00303000u);
                            put32(global, root);
                            put32(root + 0xcu, holder);
                            put32(holder, 0x77u);
                            put32(holder + 4u, held);
                            put32(holder + 0x18u, 0x66u);
                            put32(previous + 0xc8u, table);
                            put16(table + 8u, 0x40u);
                            put32(table + 0xcu, stubAddress(1));

                            // the model of the heap: each effect given back in order
                            const uint32_t from = kData_Heap_Default - 0x100u;
                            const Image start = bytes188(from, 0x100u), pool = bytes188(kHeap, kHeapSize + 0x40u);
                            const Image heapStart = bytes188(kData_Heap_Default, 0x60u);
                            for (uint32_t i = 0; i < effects; ++i)
                                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block188[i]), kData_Str_File_C03501, 0x31u);
                            const Image expectedPool = bytes188(kHeap, kHeapSize + 0x40u),
                                        expectedHeap = bytes188(kData_Heap_Default, 0x60u);
                            restore188(from, start);
                            restore188(kHeap, pool);
                            restore188(kData_Heap_Default, heapStart);
                            initCgPool();

                            invoke<&Game_ClearAdvEffects_C03485>(w.env, guest, kAddr_Game_ClearAdvEffects_C03485,
                                                                 gptr<void>(self));
                            std::vector<uint32_t> cg;
                            for (uint32_t i = 0; i < effects; ++i)
                                cg.push_back(cgNode(i));
                            GA2T_CHECK(releasedCg() == cg);
                            // effect blocks are freed (the released payload words differ only where C00549 cleared them)
                            GA2T_CHECK(bytes188(kData_Heap_Default, 0x60u) == expectedHeap);
                            GA2T_CHECK(bytes188(kHeap, kHeapSize + 0x40u) == expectedPool);
                            const std::vector<uint32_t> nodes =
                                count != 0u ? std::vector<uint32_t>{0x00301000u, 0x00303000u} : std::vector<uint32_t>{};
                            GA2T_CHECK(releasedNodes() == nodes);
                            GA2T_CHECK(get32(records + 0xacu) == (count != 0u ? 0u : 0x00301000u));
                            GA2T_CHECK(get32(self + 0x190u) == vector && get32(self + 0x194u) == vector);
                            GA2T_CHECK(get32(self + 0x1a0u) == records && get32(self + 0x1a4u) == records);
                            GA2T_CHECK(get32(holder + 4u) == 0u && get32(holder) == 0x77u && get32(holder + 0x18u) == 0xffffffffu);
                            GA2T_CHECK(stubs().seen.size() == (held != 0u ? 1u : 0u));
                            if (held != 0u && !stubs().seen.empty())
                                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == previous + 0x40u &&
                                           stubs().seen[0].a1 == 3u);
                            GA2T_CHECK(get32(kStack - 0x40u) == vector && get32(kStack - 0x3cu) == records);
                            GA2T_CHECK(w.env.preserved());
                        }
        }

        // ------------------------------------------------------------------------------------------ C03605
        void testSceneObjects()
        {
            const uint32_t offset = at188(0x67cu, 0x680u, 0x67cu, 0x6a8u, 0x680u);
            constexpr uint32_t self = kObj, texture = kObj + 0x800u;
            for (const bool guest : {false, true})
                for (const bool held : {false, true})
                {
                    World w;
                    initHeap();
                    initCgPool();
                    std::memset(mem(self), 0, 0x700u);
                    for (const uint32_t other : {0x67cu, 0x680u, 0x6a8u})
                        put32(self + other, 0x12345678u);
                    const uint32_t cache = held ? block() : 0u;
                    put32(self + offset, cache);
                    put32(self + 0x54u, kOther);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(self + 0x58u + 4u * i, cgNode(i));
                    put32(self + 0x68u, held ? texture : 0u);
                    put32(texture + 0x18u, 2u);
                    const Image image = heapImage();
                    if (held)
                        (void)C00060(gptr<void>(cache));
                    const Image expected = heapImage();
                    restore188(kData_Heap_Default - 0x100u, Image(image.begin(), image.begin() + 0x100u));
                    restore188(kData_Heap_Default, Image(image.begin() + 0x100u, image.begin() + 0x160u));
                    restore188(kHeap, Image(image.begin() + 0x300u, image.end()));

                    invoke<&Game_ReleaseSceneObjects_C03605>(w.env, guest, kAddr_Game_ReleaseSceneObjects_C03605,
                                                             gptr<void>(self));
                    GA2T_CHECK(releasedCg() == (std::vector<uint32_t>{cgNode(0), cgNode(1), cgNode(2), cgNode(3)}));
                    GA2T_CHECK(heapImage() == expected);
                    GA2T_CHECK(get32(self + offset) == 0u && get32(self + 0x68u) == 0u);
                    GA2T_CHECK(get32(texture + 0x18u) == (held ? 1u : 2u));
                    for (const uint32_t other : {0x67cu, 0x680u, 0x6a8u})
                        if (other != offset)
                            GA2T_CHECK(get32(self + other) == 0x12345678u);
                    GA2T_CHECK(get32(self + 0x64u) == cgNode(3) && w.env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C04647
        uint32_t kData_Str_DisplayBanner188() { return at188(0x2e9bd0u, 0x307370u, 0x2eb870u, 0x315be0u, 0x308800u); }
        uint32_t kData_Str_DisplayName188() { return at188(0x2e9be0u, 0x307380u, 0x2eb880u, 0x315bf0u, 0x308810u); }
        uint32_t kData_Str_DisplayDepth188() { return at188(0x2e9bf0u, 0x307390u, 0x2eb890u, 0x315c00u, 0x308820u); }
        uint32_t kData_Str_DisplayFilter188() { return at188(0x2e9c20u, 0x3073c0u, 0x2eb8c0u, 0x315c30u, 0x308850u); }
        struct Display
        {
            uint32_t flags, type, width, height, mode, depth, drawWidth, drawHeight, index;
        };

        uint32_t round64(uint32_t v) { return (v + 63u) / 64u * 64u; }
        uint32_t pages32(uint32_t w, uint32_t h) { return (((w + 63u) >> 6) * ((h + 31u) >> 5)) & 0x1fffffu; } // 32 lines
        uint32_t pages64(uint32_t w, uint32_t h) { return (((w + 63u) >> 6) * ((h + 63u) >> 6)) & 0xfffffu; }  // 64 lines

        // The settings after the call, computed from the listing's description; `warnings` gets the printed lines.
        std::array<uint32_t, 13> expectedSettings(const Display &d, std::string &warnings)
        {
            std::array<uint32_t, 13> s{};
            for (uint32_t i = 0; i < 13u; ++i)
                s[i] = 0x01010101u * (i + 1u);
            s[0] = d.flags, s[1] = d.type, s[2] = d.width, s[3] = d.height, s[4] = d.mode, s[5] = d.depth,
            s[6] = d.drawWidth, s[7] = d.drawHeight;
            if ((d.flags & 0x10u) == 0u)
                s[5] = d.type, s[6] = d.width, s[7] = d.height;
            s[2] = round64(d.width);
            s[6] = round64(s[6]);
            if (s[1] == 2u && (s[4] == 0x30u || s[4] == 0x31u))
            {
                warnings += "B:name\nD\n";
                s[1] = 10u;
            }
            if (s[1] < 2u && s[4] == 0x32u)
            {
                warnings += "B:name\nF\n";
                s[4] = 0x3au;
            }
            s[8] = 0u;
            if (s[5] < 2u)
                s[9] = pages32(s[6], s[7]);
            else if (s[5] == 2u || s[5] == 10u)
                s[9] = pages64(s[6], s[7]);
            s[10] = s[9];
            if (s[1] < 2u)
                s[10] += pages32(s[2], s[3]);
            else if (s[1] == 2u || s[1] == 10u)
                s[10] += pages64(s[2], s[3]);
            s[11] = s[10];
            if (s[4] == 0x30u || s[4] == 0x31u)
                s[11] += pages32(s[2], s[3]);
            if (s[4] == 0x32u || s[4] == 0x3au)
                s[11] += pages64(s[2], s[3]);
            const uint32_t quotient = s[6] != 0u ? (s[6] + 0x9ffu) / s[6] : 0xffffffffu;
            float f = static_cast<float>(static_cast<int32_t>(quotient)) * 0.235f;
            if ((s[0] & 6u) != 4u)
                f *= 0.5f;
            s[12] = floatBitsOf(f);
            return s;
        }

        void testDisplay()
        {
            constexpr uint32_t source = 0x00600004u, packet = 0x00650000u;
            const uint32_t block = kData_GsEnvBlock_7f9640, settings = block + 0x50u, records = kData_Obj_7f8e10 - 0x40u;
            const Display cases[]{
                // flags, type, width, height, mode, depth, drawWidth, drawHeight, index
                {0u, 0u, 640u, 448u, 0x3au, 9u, 9u, 9u, 1u},
                {1u, 1u, 641u, 449u, 0u, 9u, 9u, 9u, 2u},
                {4u, 2u, 512u, 480u, 0x30u, 9u, 9u, 9u, 0u},
                {2u, 2u, 576u, 416u, 0x31u, 9u, 9u, 9u, 1u},
                {6u, 2u, 640u, 448u, 0x32u, 9u, 9u, 9u, 1u},
                {0u, 1u, 640u, 448u, 0x32u, 9u, 9u, 9u, 1u},
                {0u, 0u, 320u, 224u, 0x32u, 9u, 9u, 9u, 2u},
                {0u, 10u, 640u, 448u, 0x30u, 9u, 9u, 9u, 1u},
                {0u, 3u, 640u, 448u, 0x31u, 9u, 9u, 9u, 1u},
                {0x10u, 2u, 640u, 448u, 0x30u, 2u, 700u, 500u, 1u},
                {0x14u, 0u, 640u, 448u, 0x3au, 10u, 333u, 111u, 2u},
                {0x10u, 3u, 640u, 448u, 0u, 3u, 1u, 1u, 0u},
                {0u, 1u, 0x3fffc0u, 0x10000u, 0x30u, 9u, 9u, 9u, 0u}, // page counts past the 21 and 20 bit masks
                {0u, 2u, 0x100040u, 0x100000u, 0x3au, 9u, 9u, 9u, 1u},
                {0u, 0u, 0u, 32u, 0u, 9u, 9u, 9u, 0u}}; // a zero width: the break, then LO all ones
            for (const Display &d : cases)
            {
                World w;
                text(kData_Str_DisplayBanner188(), "B:%s\n");
                text(kData_Str_DisplayName188(), "name");
                text(kData_Str_DisplayDepth188(), "D\n");
                text(kData_Str_DisplayFilter188(), "F\n");
                std::string warnings;
                const std::array<uint32_t, 13> want = expectedSettings(d, warnings);
                const auto seed = [&] {
                    std::memset(mem(records), 0x21, 0x240u);
                    std::memset(mem(block), 0, 0x100u);
                    std::memset(mem(packet), 0x43, 0x100u);
                    for (uint32_t i = 0; i < 13u; ++i)
                        put32(source + 4u * i, 0x01010101u * (i + 1u));
                    const uint32_t first[]{d.flags, d.type, d.width, d.height, d.mode, d.depth, d.drawWidth, d.drawHeight};
                    for (uint32_t i = 0; i < 8u; ++i)
                        put32(source + 4u * i, first[i]);
                    put32(block + 0x88u, d.index);
                    put32(block + 0x90u, 3u);
                    put32(block + 0x94u, 5u);
                    put32(block + 0x98u, packet);
                    std::memset(mem(kStack - 0x400u), 0x5c, 0x400u);
                    w.env.prepare();
                    w.env.ctx.cop0_epc = 0u;
                };

                // the model: the settings in place, then the three callees as the listing calls them, 0x20 below
                seed();
                for (uint32_t i = 0; i < 13u; ++i)
                    put32(settings + 4u * i, want[i]);
                set(w.env.ctx, 29u, kStack - 0x20u);
                Axl_BuildGsEnvBlock_C04643();
                const uint32_t page = (d.flags & 0x10u) != 0u ? want[9] : want[8u + d.index];
                Axl_InitRecordPair_7f8e10(page, want[2], want[3], sx(want[1]), want[10], want[4]);
                int32_t result = 0;
                if ((d.flags & 0x10u) != 0u)
                    result = AxlFBufCreateCopyFlipPacket();
                const Image env = bytes188(block, 0xa0u), pair = bytes188(records, 0x240u), flip = bytes188(packet, 0x100u);

                for (const bool guest : {false, true})
                {
                    seed();
                    put32(kOut, kBuffer);
                    put32(kOut + 8u, 0x4000u);
                    const uint64_t r = invoke<&Axl_ApplyDisplaySettings_C04647>(
                        w.env, guest, kAddr_Axl_ApplyDisplaySettings_C04647, gptr<const void>(source));
                    GA2T_CHECK(static_cast<int32_t>(r) == result);
                    GA2T_CHECK(w.out() == warnings);
                    for (uint32_t i = 0; i < 13u; ++i)
                        GA2T_CHECK(get32(settings + 4u * i) == want[i]);
                    // after a warning the stale stack bytes C04643 keeps are printf's, so only the rest is compared
                    const uint32_t from = warnings.empty() ? 0u : 0x50u;
                    GA2T_CHECK(std::memcmp(mem(block + from), env.data() + from, 0xa0u - from) == 0);
                    GA2T_CHECK(bytes188(records, 0x240u) == pair);
                    GA2T_CHECK(bytes188(packet, 0x100u) == flip);
                    if ((d.flags & 0x10u) != 0u)
                        GA2T_CHECK(get32(packet + 0x18u) == 0x4cu);
                    GA2T_CHECK(w.env.preserved());
                }
            }
        }
    }

    int runW188B()
    {
        const int before = counters().failures;
        testThumbnails();
        testLoadingScene();
        testAdvNodeNotLatched();
        testClearEffects();
        testSceneObjects();
        testDisplay();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW188B);
}
GA2_END_DISC_NS
