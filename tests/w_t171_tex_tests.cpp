// t171 tests: the texture manager (init, raster loading and destroying, creation from an AGI image).
#include "w_t171_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t171test;

    namespace
    {
        uint64_t g_t0, g_t1;
        void readTex(unsigned, R5900Context *ctx)
        {
            g_t0 = get(*ctx, 8u);
            g_t1 = get(*ctx, 9u);
        }

        // --- C04668 -----------------------------------------------------------------------------------------------------
        void loadCases()
        {
            for (bool guest : {false, true})
            {
                World w;
                openPacket();
                const uint32_t table = kData_SlotTable_t171, list = kMem;
                const uint32_t a = kObj, b = kObj + 0x40u, c = kObj + 0x80u;
                put16(table + 0x2008u, 0u);
                put16(table + 0x200au, 16u);
                put16(table + 0x200cu, 2u);
                put32(list, a);
                put32(list + 4u, b);
                put32(list + 8u, c);
                put32(a, 0x100u);
                put16(a + 0x12u, 3u);
                put32(a + 8u, 0x20u);
                put32(a + 0x18u, kOther);
                put32(b, 0x8u);
                put16(b + 0x10u, 0x1234u);
                put32(c, 0x1u);
                put16(c + 0x10u, 0x5678u);
                put16(c + 0x12u, 40u);
                const uint64_t r = invoke<&Axl_LoadRasters_C04668>(w.env, guest, kAddr_Axl_LoadRasters_C04668,
                                                                   gptr<uint32_t>(list), int64_t{3});
                GA2T_CHECK(r == 2u);
                GA2T_CHECK(get32(a) == 0x104u && get16(a + 0x10u) == 2u * 32u);
                GA2T_CHECK(get32(b) == 0x8u && get16(b + 0x10u) == 0x1234u);
                GA2T_CHECK(get32(c) == 0x1u && get16(c + 0x10u) == 0u);
                for (uint32_t slot = 2u; slot < 5u; ++slot)
                    GA2T_CHECK(get32(table + 0x10u * slot + 0xcu) == a && get16(table + 0x10u * slot + 8u) == 2u);
                GA2T_CHECK(get32(table + 0x10u * 5u + 0xcu) == 0u && get16(table + 0x200cu) == 5u);
                GA2T_CHECK(packetBase() > kPacket && w.env.preserved());

                // no rasters, also for counts that are only negative in 64 bits
                for (int64_t count : {int64_t{0}, int64_t{-1}, static_cast<int64_t>(0x8000000000000001ull)})
                {
                    put32(a, 0u);
                    GA2T_CHECK(invoke<&Axl_LoadRasters_C04668>(w.env, guest, kAddr_Axl_LoadRasters_C04668, gptr<uint32_t>(list),
                                                               count) == 0u);
                    GA2T_CHECK(get32(a) == 0u);
                }
            }
        }

        // --- C04672 -----------------------------------------------------------------------------------------------------
        void destroyCases()
        {
            for (bool guest : {false, true})
            {
                const auto destroy = [&](World &w, uint32_t raster) {
                    return invoke<&AxlRasterDestroy>(w.env, guest, kAddr_AxlRasterDestroy, gptr<void>(raster));
                };
                { // references
                    World w;
                    text(kData_Str_RasterFmt_t171, "assert %s %d");
                    text(kData_Str_TexFile_t171, "tex.c");
                    put32(kObj + 4u, 0u);
                    GA2T_CHECK(destroy(w, kObj) == 0u && w.lastBreak() == kAddr_AxlRasterDestroy + 0x54u &&
                               printed(w, "assert tex.c 1615"));
                    GA2T_CHECK(get32(kObj + 4u) == 0u);
                    put32(kObj + 4u, 0xffffffffu);
                    GA2T_CHECK(destroy(w, kObj) == ~uint64_t{0u} && get32(kObj + 4u) == 0xffffffffu);
                    put32(kObj, 0x17u);
                    put32(kObj + 4u, 2u);
                    GA2T_CHECK(destroy(w, kObj) == 1u && get32(kObj + 4u) == 1u && get32(kObj) == 0x17u && w.env.preserved());
                }
                // the clut cache: a hit, a miss, and a block before the cache's base
                for (unsigned variant = 0; variant < 3u; ++variant)
                {
                    World w;
                    text(kData_Str_RasterFmt_t171, "assert %s %d");
                    text(kData_Str_ClutFile_t171, "clut.c");
                    const uint32_t cache = kData_ClutCache_t171, entries = kOther + 0x100u;
                    put32(cache + 8u, entries);
                    put32(cache + 0xcu, 2u); // first block 0x40
                    const uint32_t block = variant == 2u ? 0x3bu : 0x49u; // (block - 0x40): -5 -> index -1, 9 -> 2
                    const uint32_t entry = variant == 2u ? entries - 0x10u : entries + 0x20u;
                    put32(kObj, 0x10u);
                    put32(kObj + 4u, 1u);
                    put16(kObj + 0x10u, static_cast<uint16_t>(block));
                    put32(entry + 0xcu, variant == 1u ? kObj + 0x40u : kObj);
                    put32(entry + 8u, 0xfu);
                    GA2T_CHECK(destroy(w, kObj) == 0u && get32(kObj + 4u) == 0u);
                    if (variant == 1u)
                    {
                        GA2T_CHECK(w.lastBreak() == kAddr_AxlRasterDestroy + 0xfcu && printed(w, "assert clut.c 254"));
                        GA2T_CHECK(get32(kObj) == 0x10u && get32(entry + 8u) == 0xfu);
                    }
                    else
                        GA2T_CHECK(w.lastBreak() == 0u && get32(entry + 0xcu) == 0u && get32(kObj) == 0u && get32(entry + 8u) == 0xeu);
                    GA2T_CHECK(w.env.preserved());
                }
                { // resident in the slot table, with allocator memory, from the raster pool
                    World w;
                    const uint32_t table = kData_SlotTable_t171, owner = kData_RasterOwner_t171;
                    AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171), kMem, 0x40, 0x20);
                    const uint32_t raster = AxlFixedMemPool_Alloc(gptr<void>(kData_RasterPool_t171)).addr;
                    put16(table + 0x2008u, 0u);
                    put16(table + 0x200au, 16u);
                    put32(table + 0x30u + 4u, 1u);
                    put16(table + 0x30u + 8u, 3u);
                    put16(table + 0x30u + 0xau, 1u);
                    put32(table + 0x30u + 0xcu, raster);
                    put32(owner, 0x77u);
                    put32(owner + 8u, stubAddress(1));
                    put32(owner + 0xcu, 5u);
                    put32(raster, 0x7u);
                    put32(raster + 4u, 1u);
                    put16(raster + 0x10u, 3u << 5);
                    put32(raster + 0x18u, kOther);
                    put32(raster + 0x1cu, owner);
                    stubs().effect = &readTex;
                    GA2T_CHECK(destroy(w, raster) == 0u);
                    GA2T_CHECK(get32(table + 0x34u) == 0u && get32(table + 0x3cu) == 0u);
                    GA2T_CHECK(get32(owner + 0xcu) == 4u && stubs().seen.size() == 1u);
                    GA2T_CHECK(stubs().seen[0].a0 == 0x77u && stubs().seen[0].a1 == kOther &&
                               stubs().seen[0].a2 == kData_Str_TexFile_t171 && stubs().seen[0].a3 == 0x15cu);
                    GA2T_CHECK(get32(kData_RasterPool_t171 + 0xcu) == 2u && get32(kData_RasterPool_t171 + 0x10u) == raster);
                    GA2T_CHECK(w.env.preserved());
                }
                { // another allocator: no count; no flag 1: not freed
                    World w;
                    const uint32_t record = kOther + 0x40u;
                    put32(record, 0x78u);
                    put32(record + 8u, stubAddress(2));
                    put32(record + 0xcu, 5u);
                    put32(kObj, 0x2u);
                    put32(kObj + 4u, 1u);
                    put32(kObj + 0x18u, kMem);
                    put32(kObj + 0x1cu, record);
                    GA2T_CHECK(destroy(w, kObj) == 0u && get32(record + 0xcu) == 5u && get32(kData_RasterPool_t171 + 0xcu) == 0u);
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 2u && stubs().seen[0].a1 == kMem);
                }
            }
        }

        // --- C04676 -----------------------------------------------------------------------------------------------------
        void initCases()
        {
            const auto seed = []() {
                text(kData_Str_MgrError_t171, "ERR ");
                text(kData_Str_MgrRange_t171, "range %d %d;");
                text(kData_Str_MgrClutSize_t171, "clut %d/%d;");
                text(kData_Str_MgrNoWork_t171, "nowork;");
                text(kData_Str_MgrPrefix_t171, "[%s] ");
                text(kData_Str_MgrInitName_t171, "init");
                text(kData_Str_MgrInitDone_t171, "(%d-%d, %d, %d, %u)");
            };
            for (bool guest : {false, true})
            {
                const auto init = [&](World &w, int32_t textures, int64_t begin, int64_t end, int64_t clut, uint64_t work,
                                      uint64_t allocator) {
                    return invoke<&AxlTexMgrInit>(w.env, guest, kAddr_AxlTexMgrInit, textures, begin, end, clut, work, allocator);
                };
                const struct
                {
                    int64_t begin, end, clut;
                    const char *out;
                } bad[] = {{-1, 8, 2, "ERR range -1 8;"},
                           {8, 8, 2, "ERR range 8 8;"},
                           {0, 0x201, 2, "ERR range 0 513;"},
                           {0x100000000ll, 8, 2, "ERR range 0 8;"},
                           {2, 10, 0, "ERR clut 0/8;"},
                           {2, 10, 8, "ERR clut 8/8;"},
                           {2, 10, -1, "ERR clut -1/8;"},
                           {2, 10, 4, "ERR nowork;"}};
                for (const auto &c : bad)
                {
                    World w;
                    seed();
                    GA2T_CHECK(init(w, 4, c.begin, c.end, c.clut, 0u, 0u) == 0u);
                    GA2T_CHECK(printed(w, c.out) && get16(kData_SlotTable_t171 + 0x2006u) == 0u && w.env.preserved());
                }
                for (bool allocated : {false, true})
                {
                    World w;
                    seed();
                    const uint32_t record = kOther, work = kMem, table = kData_SlotTable_t171;
                    put32(record, 0x99u);
                    put32(record + 4u, stubAddress(0));
                    put32(record + 8u, stubAddress(1));
                    stubs().results[0] = {work};
                    stubs().effect = &readTex;
                    put32(table, 0x55u);
                    put32(table + 0x10u * 511u + 0x10u, 0x55u);
                    const uint32_t textures = 4u, clut = 3u;
                    const uint64_t r = allocated ? init(w, 4, 2, 10, 3, 0u, record) : init(w, 4, 2, 10, 3, work, 0u);
                    GA2T_CHECK(r == 1u);
                    const uint32_t bytes = 184u * textures + 128u * clut;
                    if (allocated)
                    {
                        GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x99u && stubs().seen[0].a1 == bytes &&
                                   stubs().seen[0].a2 == 0x10u && stubs().seen[0].a3 == kData_Str_MgrWorkName_t171);
                        GA2T_CHECK(g_t0 == kData_Str_TexFile_t171 && g_t1 == 0x779u);
                    }
                    else
                        GA2T_CHECK(stubs().seen.empty());
                    const uint32_t rasters = work + 96u * textures, cluts = rasters + 64u * textures, ringStart = cluts + 24u * textures;
                    GA2T_CHECK(get32(kData_TexPool_t171) == work && get32(kData_TexPool_t171 + 4u) == 0x60u &&
                               get32(kData_TexPool_t171 + 8u) == textures);
                    GA2T_CHECK(get32(kData_RasterPool_t171) == rasters && get32(kData_RasterPool_t171 + 8u) == 2u * textures);
                    GA2T_CHECK(get32(kData_ClutPool_t171) == cluts && get32(kData_ClutPool_t171 + 8u) == textures);
                    for (uint32_t i : {1u, 100u, 510u}) // entry 511 ends where the header begins
                    {
                        const uint32_t e = table + 0x10u * i;
                        GA2T_CHECK(get32(e + 4u) == 0u && get16(e + 8u) == 0xffffu && get16(e + 0xau) == 0u &&
                                   get32(e + 0xcu) == 0u && get32(e + 0x10u) == 0u);
                    }
                    GA2T_CHECK(get32(table) == (allocated ? 1u : 0u));
                    GA2T_CHECK(get16(table + 0x2004u) == 2u && get16(table + 0x2006u) == 10u && get16(table + 0x2008u) == 2u &&
                               get16(table + 0x200au) == 7u && get16(table + 0x200cu) == 2u && get16(table + 0x200eu) == 7u &&
                               get16(table + 0x2010u) == 3u && get32(table + 0x2014u) == work);
                    GA2T_CHECK(get32(table + 0x2018u) == table + 0x2018u && get32(table + 0x201cu) == table + 0x2018u);
                    GA2T_CHECK(get32(table + 0x2020u) == (allocated ? 0x99u : 0u) &&
                               get32(table + 0x2024u) == (allocated ? stubAddress(0) : 0u) &&
                               get32(table + 0x2028u) == (allocated ? stubAddress(1) : 0u) && get32(table + 0x202cu) == 0u);
                    const uint32_t ring = table + 0x2030u;
                    GA2T_CHECK(get32(ring + 8u) == ringStart && get32(ring + 0xcu) == 7u && get32(ring + 0x10u) == 10u);
                    uint32_t previous = ring;
                    for (uint32_t i = 0; i < 8u * clut; ++i)
                    {
                        const uint32_t e = ringStart + 0x10u * i;
                        GA2T_CHECK(get32(previous) == e && get32(e + 4u) == previous && get32(e + 8u) == 0u && get32(e + 0xcu) == 0u);
                        previous = e;
                    }
                    GA2T_CHECK(get32(previous) == ring && get32(ring + 4u) == previous);
                    GA2T_CHECK(printed(w, format("[init] (2-10, 8, 4, %u)", bytes).c_str()) && w.env.preserved());
                }
            }
        }

        // --- C04687 -----------------------------------------------------------------------------------------------------
        constexpr uint32_t kImage = kOther, kName = kOther + 0x1000u, kRecord = kOther + 0x1100u, kTarget = kMem + 0x8000u;

        struct Agi
        {
            World w;
            Agi()
            {
                text(kData_Str_AgiError_t171, "E:%s ");
                text(kData_Str_AgiName_t171, "agi");
                text(kData_Str_AgiNoName_t171, "noname");
                text(kData_Str_AgiWidth_t171, "width %s %s %d;");
                text(kData_Str_AgiSize_t171, "size %s %d;");
                text(kData_Str_AgiClutWidth_t171, "cwidth %s %s %d;");
                text(kData_Str_AgiClutSize_t171, "csize %s %d;");
                text(kData_Str_AgiNoTexture_t171, "notex;");
                text(kData_Str_AgiNoRaster_t171, "noras;");
                text(kData_Str_ImagePrefix_t171, "I:");
                text(kData_Str_ClutPrefix_t171, "C:");
                text(kName, "a_texture_name_longer_than_31_characters");
                for (uint32_t i = 0; i < 40u; ++i)
                {
                    text(kMem + 0x9000u + 8u * i, format("f%u", i).c_str());
                    put32(kData_Tbl_PsmNames_t171 + 4u * i, kMem + 0x9000u + 8u * i);
                }
                AxlFixedMemPool_Init(gptr<void>(kData_TexPool_t171), kMem, 0x60, 0x60);
                AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171), kMem + 0x100u, 0x40, 0x20);
                put32(kData_TexList_t171, kData_TexList_t171);
                put32(kData_TexList_t171 + 4u, kData_TexList_t171);
            }
            // one record of 20 bytes before nothing: the raster header at +8, the clut header at +28
            static void header(uint32_t at, uint32_t offset, uint8_t fmt, uint16_t width, uint16_t height)
            {
                put32(at, offset);
                mem(at + 6u)[0] = fmt;
                put16(at + 0x10u, width);
                put16(at + 0x12u, height);
            }
            static void image(bool clut)
            {
                put16(kImage + 4u, 1u);
                put16(kImage + 6u, clut ? 1u : 0u);
            }
            uint32_t create(bool guest, uint64_t name, uint64_t copy, uint64_t allocator)
            {
                return static_cast<uint32_t>(invoke<&AxlTexCreateFromAGI>(w.env, guest, kAddr_AxlTexCreateFromAGI,
                                                                          gptr<void>(kImage), name, copy, allocator));
            }
            static bool poolsFull()
            {
                return get32(kData_TexPool_t171 + 0xcu) == 1u && get32(kData_RasterPool_t171 + 0xcu) == 2u;
            }
        };

        void agiCases()
        {
            for (bool guest : {false, true})
            {
                { // 8 bit image with a 32 bit clut of 16 x 16, data kept in the image
                    Agi t;
                    Agi::image(true);
                    Agi::header(kImage + 8u, 0x400u, 0x13u, 128u, 64u);
                    Agi::header(kImage + 28u, 0x2400u, 0x00u, 16u, 16u);
                    const uint32_t e = t.create(guest, kName, 0u, 0u);
                    GA2T_CHECK(e == kMem);
                    const uint32_t raster = get32(e + 0x24u), clut = get32(e + 0x28u);
                    GA2T_CHECK(raster != 0u && clut != 0u && raster != clut);
                    GA2T_CHECK(get32(raster) == 1u && get32(raster + 4u) == 1u && get32(raster + 8u) == 128u * 64u &&
                               get16(raster + 0xcu) == 128u && get16(raster + 0xeu) == 64u && get16(raster + 0x10u) == 0u &&
                               get16(raster + 0x12u) == 1u && mem(raster + 0x14u)[0] == 0x13u && mem(raster + 0x15u)[0] == 2u);
                    GA2T_CHECK(get32(raster + 0x18u) == kImage + 0x400u && get32(raster + 0x1cu) == 0u);
                    GA2T_CHECK(get32(clut) == 0x21u && get32(clut + 8u) == 16u * 16u * 4u && get16(clut + 0x12u) == 1u &&
                               mem(clut + 0x15u)[0] == 1u && get32(clut + 0x18u) == kImage + 0x2400u);
                    // TBW 2, PSMT8, TW 7, TH 6, TCC, CPSM 0, CLD 1
                    const uint64_t tex0 = (0x13ull << 20) | (2ull << 14) | (7ull << 26) | (6ull << 30) | (1ull << 34) | (1ull << 61);
                    GA2T_CHECK(get64(e) == tex0 && get64(e + 8u) == 0x60u &&
                               get64(e + 0x10u) == ((127ull << 14) | (63ull << 34) | 0xaull));
                    GA2T_CHECK(get32(e + 0x18u) == 1u && get16(e + 0x54u) == 128u && get16(e + 0x56u) == 64u &&
                               mem(e + 0x58u)[0] == 0x13u && mem(e + 0x59u)[0] == 1u && mem(e + 0x5au)[0] == 1u);
                    GA2T_CHECK(std::memcmp(mem(e + 0x34u), mem(kName), 31u) == 0 && mem(e + 0x53u)[0] == 0u);
                    GA2T_CHECK(get32(e + 0x1cu) == kData_TexList_t171 && get32(e + 0x20u) == kData_TexList_t171 &&
                               get32(kData_TexList_t171) == e + 0x1cu && get32(kData_TexList_t171 + 4u) == e + 0x1cu);
                    GA2T_CHECK(t.w.out().empty() && t.w.env.preserved());
                }
                // copied data: through the given allocator and through the default one
                for (bool given : {false, true})
                {
                    Agi t;
                    const uint32_t record = given ? kRecord : kData_RasterOwner_t171;
                    put32(record, 0x31u);
                    put32(record + 4u, stubAddress(0));
                    put32(record + 0xcu, 5u);
                    stubs().results[0] = {kTarget};
                    stubs().effect = &readTex;
                    for (uint32_t i = 0; i < 0x100u; ++i)
                        mem(kImage + 0x400u + i)[0] = static_cast<uint8_t>(i ^ 0x5au);
                    Agi::image(false);
                    Agi::header(kImage + 8u, 0x400u, 0x00u, 8u, 8u);
                    const uint32_t e = t.create(guest, kName, 1u, given ? kRecord : 0u);
                    GA2T_CHECK(e != 0u && get32(e + 0x28u) == 0u);
                    const uint32_t raster = get32(e + 0x24u);
                    GA2T_CHECK(get32(raster) == 3u && get32(raster + 0x18u) == kTarget && get32(raster + 0x1cu) == record);
                    GA2T_CHECK(get32(record + 0xcu) == (given ? 5u : 6u));
                    GA2T_CHECK(std::memcmp(mem(kTarget), mem(kImage + 0x400u), 0x100u) == 0);
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x31u && stubs().seen[0].a1 == 0x100u &&
                               stubs().seen[0].a2 == 0x10u && g_t0 == kData_Str_TexFile_t171 && g_t1 == 0x14bu);
                    const uint32_t tag = static_cast<uint32_t>(stubs().seen[0].a3);
                    GA2T_CHECK(std::memcmp(mem(tag), "I:a_texture_name_longer_than_31", 32u) == 0);
                    // TBW 1, PSMCT32, TW 3, TH 3, CPSM 0
                    GA2T_CHECK(get64(e) == ((1ull << 14) | (3ull << 26) | (3ull << 30) | (1ull << 34) | (1ull << 61)));
                    GA2T_CHECK(t.w.env.preserved());
                }
                { // no name, a copy without any allocator
                    Agi t;
                    Agi::image(false);
                    Agi::header(kImage + 8u, 0x400u, 0x00u, 8u, 8u);
                    GA2T_CHECK(t.create(guest, 0u, 1u, 0u) == 0u && Agi::poolsFull() && t.w.out().empty());
                    const uint32_t e = t.create(guest, 0u, 0u, 0u);
                    GA2T_CHECK(e != 0u && std::memcmp(mem(e + 0x34u), "noname", 7u) == 0);
                }
                { // bad widths and sizes, image and clut
                    const struct
                    {
                        uint8_t fmt, clutFmt;
                        uint16_t width, height, clutWidth, clutHeight;
                        const char *out;
                    } bad[] = {{0x00, 0, 3, 8, 16, 16, "E:agi width noname f0 3;"},
                               {0x02, 0, 6, 8, 16, 16, "E:agi width noname f16 6;"},
                               {0x13, 0, 12, 8, 16, 16, "E:agi width noname f26 12;"},
                               {0x00, 0, 2, 1, 16, 16, "E:agi size noname 8;"},
                               {0x13, 0x02, 16, 8, 6, 4, "E:agi cwidth noname f16 6;"},
                               {0x13, 0x00, 16, 8, 2, 1, "E:agi csize noname 8;"}};
                    for (const auto &c : bad)
                    {
                        Agi t;
                        Agi::image(true);
                        Agi::header(kImage + 8u, 0x400u, c.fmt, c.width, c.height);
                        Agi::header(kImage + 28u, 0x500u, c.clutFmt, c.clutWidth, c.clutHeight);
                        GA2T_CHECK(t.create(guest, 0u, 0u, 0u) == 0u);
                        GA2T_CHECK(printed(t.w, c.out) && Agi::poolsFull() && t.w.env.preserved());
                    }
                    // a format byte with its top bits set names nothing
                    Agi t;
                    Agi::image(false);
                    Agi::header(kImage + 8u, 0x400u, 0x40u, 3u, 8u);
                    GA2T_CHECK(t.create(guest, 0u, 0u, 0u) == 0u && printed(t.w, "width noname (null) 3;"));
                }
                // empty pools: no entry, no raster, no clut raster (what was taken goes back)
                for (unsigned variant = 0; variant < 3u; ++variant)
                {
                    Agi t;
                    Agi::image(true);
                    Agi::header(kImage + 8u, 0x400u, 0x13u, 16u, 16u);
                    Agi::header(kImage + 28u, 0x500u, 0x00u, 16u, 16u);
                    if (variant == 0u)
                        put32(kData_TexPool_t171 + 0xcu, 0u);
                    else
                        put32(kData_RasterPool_t171 + 0xcu, variant - 1u);
                    GA2T_CHECK(t.create(guest, 0u, 0u, 0u) == 0u);
                    GA2T_CHECK(printed(t.w, variant == 0u ? "E:agi notex;" : "E:agi noras;"));
                    GA2T_CHECK(get32(kData_TexPool_t171 + 0xcu) == (variant == 0u ? 0u : 1u));
                    GA2T_CHECK(get32(kData_RasterPool_t171 + 0xcu) == (variant == 0u ? 2u : variant - 1u));
                    GA2T_CHECK(get32(kData_TexList_t171) == kData_TexList_t171 && t.w.env.preserved());
                }
            }
        }
    } // namespace

    int runW171Textures()
    {
        const int before = counters().failures;
        loadCases();
        destroyCases();
        initCases();
        agiCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW171Textures);
}
GA2_END_DISC_NS
