// t160: the raster reset, the picture sizing, l_CloneAnim and the revival vector insert.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t160_support.h"

#include <algorithm>
#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t160test;

    int runW160Raster()
    {
        const int before = counters().failures;
        constexpr uint32_t kRaster = 0x00980000u, kEntries = 0x00981000u, kOwner = 0x00982000u;
        struct Case
        {
            uint32_t flags;
            uint16_t vram;
            int32_t base;   // cache base block
            bool cached;    // the cache entry holds this raster
            bool ownCache;  // +0x1c is the cache's own owner object
            uint64_t format, width, height, check;
        };
        // the stored description is format 0x13, 0x40 x 0x20 unless a case changes it
        const Case cases[]{
            {0x10u, 0x100u, 2, true, false, 0x13u, 0x40u, 0x20u, 0u},
            {0x31u, 0x3bu, 2, true, false, 0x13u, 0x40u, 0x20u, 0u},  // negative offset: rounds toward zero
            {0x12u, 0x100u, 2, false, true, 0x13u, 0x40u, 0x20u, 0u}, // not cached: asserts, then releases the memory
            {0x0cu, 0x100u, 0, false, false, 0x13u, 0x40u, 0x20u, 0u},
            {0x02u, 0x100u, 0, false, true, 0x13u, 0x40u, 0x20u, 1u},
            {0x02u, 0x100u, 0, false, false, 0x100000013ull, 0x40u, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x14u, 0x100u, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x13u, 0x100000040ull, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x13u, 0x40u, 0x100000020ull, 0u},
            {0x00u, 0x100u, 0, false, false, 0x02u, 0x7fu, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0xffffff00u, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x13u, 0xffffff00u, 0x20u, 0u},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0x10u, 0x10u, 1u},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0x08u, 0x02u, 0x100000000ull},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0x10u, 0x03u, 1u},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0x10u, 0x12u, 1u},
            {0x00u, 0x100u, 0, false, false, 0x00u, 0x18u, 0x10u, 1u},
            {0x00u, 0x100u, 0, false, false, 0x02u, 0x10u, 0x10u, 1u},
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                seedPrintf();
                putString(kData_Str_AssertFormat_C04671_t160, "%s|%d|%s|%s");
                putString(kData_Str_AssertFile_C04671_t160, "file");
                putString(kData_Str_AssertFunction_C04671_t160, "function");
                putString(kData_Str_AssertExpression_C04671_t160, "expression");
                const int32_t offset = static_cast<int32_t>(c.vram) - c.base * 32;
                const uint32_t entry = kEntries + 0x100u + static_cast<uint32_t>((offset / 4) * 16);
                put32(kData_ClutCache_t160 + 8u, kEntries + 0x100u);
                put32(kData_ClutCache_t160 + 0xCu, static_cast<uint32_t>(c.base));
                put32(entry + 8u, 0x1235u);
                put32(entry + 0xCu, c.cached ? kRaster : kRaster + 4u);
                const uint32_t owner = c.ownCache ? kData_ClutOwner_t160 : kOwner;
                put32(owner, 0x80000010u);
                put32(owner + 8u, stubAddress(0));
                put32(owner + 0xCu, 7u);
                // the block table of C04686: one block at the raster's index
                const uint32_t index = c.vram >> 5;
                const uint32_t blocks = kData_BlockTable_7f96e8 + 4u + 16u * index;
                put16(kData_BlockTable_7f96e8 + 0x2008u, 0u);
                put16(kData_BlockTable_7f96e8 + 0x200Au, 64u);
                put32(blocks, 1u);
                put16(blocks + 4u + 4u, 0u);
                put16(kData_BlockTable_7f96e8 + 16u * index + 8u, static_cast<uint16_t>(index));
                put16(kData_BlockTable_7f96e8 + 16u * index + 0xAu, 1u);
                put32(kRaster, c.flags);
                put32(kRaster + 8u, 0xAAAAAAAAu);
                put16(kRaster + 0xCu, 0x40u);
                put16(kRaster + 0xEu, 0x20u);
                put16(kRaster + 0x10u, c.vram);
                put16(kRaster + 0x12u, 0xBBBBu);
                *mem(kRaster + 0x14u) = 0x13u;
                *mem(kRaster + 0x15u) = 0xCCu;
                put32(kRaster + 0x18u, 0x00ABCDE0u);
                put32(kRaster + 0x1Cu, owner);
                w.env.prepare();
                invoke<&Axl_ResetRaster_C04671>(w.env, guest, kAddr_Axl_ResetRaster_C04671, static_cast<uint64_t>(kRaster),
                                                c.format, c.width, c.height, 0x00765432u, c.check);
                const bool cacheFlag = (c.flags & 0x10u) != 0u;
                const uint32_t afterRelease = cacheFlag && c.cached ? c.flags & ~0x10u : c.flags;
                if (cacheFlag)
                {
                    GA2T_CHECK(get32(entry + 0xCu) == (c.cached ? 0u : kRaster + 4u));
                    GA2T_CHECK(get32(entry + 8u) == (c.cached ? 0x1234u : 0x1235u));
                }
                GA2T_CHECK(get32(blocks) == (!cacheFlag && (c.flags & 0x1cu) != 0u ? 0u : 1u));
                const bool releases = (c.flags & 2u) != 0u;
                GA2T_CHECK(stubs().seen.size() == (releases ? 1u : 0u));
                if (releases && stubs().seen.size() == 1u)
                {
                    const Seen &s = stubs().seen[0];
                    GA2T_CHECK(s.a0 == sx(0x80000010u) && s.a1 == 0x00ABCDE0u);
                    GA2T_CHECK(s.a2 == kData_Str_AxlTexFile_C04671_t160 && s.a3 == 0x15Cu);
                    GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                }
                GA2T_CHECK(get32(owner + 0xCu) == (releases && c.ownCache ? 6u : 7u));
                const bool same = c.format == 0x13u && c.width == 0x40u && c.height == 0x20u;
                const uint16_t across = same ? 0x40u : static_cast<uint16_t>(c.width);
                const uint16_t down = same ? 0x20u : static_cast<uint16_t>(c.height);
                const uint8_t format = same ? 0x13u : 0u;
                const bool small = c.check != 0u && format == 0u && (across == 0x10u || across == 8u) && down % 2u == 0u &&
                                   down <= 0x10u;
                GA2T_CHECK(get32(kRaster) == ((afterRelease & ~0x22u) | (small ? 0x20u : 0u)));
                GA2T_CHECK(get32(kRaster + 0x18u) == 0x00765432u && get32(kRaster + 0x1Cu) == 0u);
                GA2T_CHECK(*mem(kRaster + 0x14u) == format);
                GA2T_CHECK(get16(kRaster + 0xCu) == across && get16(kRaster + 0xEu) == down);
                if (same)
                {
                    GA2T_CHECK(get32(kRaster + 8u) == 0xAAAAAAAAu && get16(kRaster + 0x12u) == 0xBBBBu);
                    GA2T_CHECK(*mem(kRaster + 0x15u) == 0xCCu);
                }
                else
                {
                    const uint32_t wide = static_cast<uint32_t>(c.width);
                    const uint32_t fmt = static_cast<uint32_t>(c.format);
                    const int32_t signedWide = static_cast<int32_t>(wide);
                    // signed division by the page unit, rounding toward zero after the bias of one unit less one
                    const int32_t units = fmt == 0x13u || fmt == 0x14u ? (signedWide + 0x7f) / 128 * 2 : (signedWide + 0x3f) / 64;
                    GA2T_CHECK(*mem(kRaster + 0x15u) == static_cast<uint8_t>(units));
                    GA2T_CHECK(get32(kRaster + 8u) == static_cast<uint32_t>(Axl_ImageBytes(
                                                          fmt, signedWide, static_cast<int32_t>(c.height))));
                    GA2T_CHECK(get16(kRaster + 0x12u) ==
                               static_cast<uint16_t>(Axl_PageCountForFormat_C04699(c.format, wide,
                                                                                   static_cast<uint32_t>(c.height))));
                }
                if (cacheFlag && !c.cached)
                {
                    GA2T_CHECK(printed() == "file|254|function|expression");
                    GA2T_CHECK(brokeAt(w.env.ctx, kAddr_Axl_ResetRaster_C04671 + 0xC0u));
                }
                else
                    GA2T_CHECK(printed().empty() && w.env.ctx.cop0_epc == 0u && (!guest || w.env.preserved()));
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Raster);

    int runW160Picture()
    {
        const int before = counters().failures;
        constexpr uint32_t kPicture = 0x00990000u, kWork = 0x00991000u, kArea = 0x009a0000u;
        struct Case
        {
            uint32_t interlace, progressive, kind, width, height;
            bool unchanged;
        };
        const Case cases[]{
            {0u, 9u, 0u, 320u, 240u, false},  {0u, 0u, 1u, 321u, 241u, false}, {1u, 0u, 2u, 640u, 448u, false},
            {1u, 1u, 0u, 640u, 448u, false},  {1u, 0u, 0u, 1u, 33u, false},    {5u, 0u, 1u, 640u, 480u, false},
            {0u, 0u, 0u, 320u, 240u, true},   {1u, 0u, 1u, 320u, 240u, true},
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                std::memset(mem(kWork), 0x5A, 0x900u);
                put32(kPicture + 0x40u, kWork);
                put32(kWork + 0x858u, c.interlace);
                put32(kWork + 0x14Cu, c.progressive);
                put32(kWork + 0x134u, c.width);
                put32(kWork + 0x138u, c.height);
                put32(kWork + 0x87Cu, c.kind);
                put32(kWork + 0x118u, kArea);
                put32(kWork + 0x11Cu, 0x01000000u);
                put32(kWork + 0x120u, 0u);
                put32(kWork + 0x124u, kArea + 8u);
                const uint32_t mbw = (c.width + 15u) / 16u;
                const bool fields = c.interlace != 0u && c.progressive == 0u;
                const uint32_t mbh = fields ? (c.height + 31u) / 32u * 2u : (c.height + 15u) / 16u;
                const uint32_t width = mbw * 16u, height = mbh * 16u;
                put32(kPicture, c.unchanged ? width : 1u);
                put32(kPicture + 4u, c.unchanged ? height : 1u);
                std::vector<uint8_t> model(mem(kWork), mem(kWork) + 0x900u);
                const auto set32 = [&](uint32_t at, uint32_t v) { std::memcpy(model.data() + at, &v, 4); };
                if (c.interlace == 0u)
                {
                    set32(0x184u, 3u);
                    set32(0x18Cu, 1u);
                    set32(0x154u, 5u);
                    set32(0x14Cu, 1u);
                    set32(0x150u, 1u);
                    set32(0x198u, 1u);
                }
                set32(0x13Cu, mbw);
                set32(0x140u, mbh);
                const uint32_t bytes = width * height * 0x180u >> 8;
                if (!c.unchanged)
                {
                    uint32_t buffer[3];
                    uint32_t cursor = kArea + 8u;
                    for (uint32_t &b : buffer)
                    {
                        b = (cursor + 63u) & ~63u;
                        cursor = b + bytes;
                    }
                    set32(0x120u, cursor);
                    set32(0x10Cu, buffer[0]);
                    set32(0x110u, buffer[1]);
                    set32(0x114u, buffer[2]);
                    const uint32_t half = (width * height / 512u) * 0x180u;
                    if (c.kind < 2u)
                    {
                        if (c.kind == 0u)
                            for (uint32_t &b : buffer)
                                b = (b & 0x0fffffffu) | 0x20000000u;
                        const uint32_t pointers[8]{buffer[0], buffer[1], buffer[2],        buffer[0],
                                                   buffer[1], buffer[2], buffer[0] + half, buffer[1] + half};
                        const uint32_t slots[8]{0x1F8u, 0x260u, 0x2C8u, 0x330u, 0x398u, 0x400u, 0x468u, 0x4D0u};
                        for (unsigned i = 0; i < 8u; ++i)
                            set32(slots[i], pointers[i]);
                        set32(0x538u, buffer[2] + half);
                    }
                    for (const uint32_t at : {0x1F8u, 0x260u, 0x2C8u, 0x330u, 0x398u, 0x400u, 0x468u, 0x4D0u, 0x538u})
                    {
                        const bool full = at < 0x330u;
                        set32(at + 4u, width);
                        set32(at + 8u, full ? height : height / 2u);
                        set32(at + 0xCu, width / 16u);
                        set32(at + 0x10u, full ? height / 16u : height / 32u);
                    }
                }
                w.env.prepare();
                invoke<&Sce_SetPictureSize_C05318>(w.env, guest, kAddr_Sce_SetPictureSize_C05318, gptr<void>(kPicture));
                GA2T_CHECK(std::memcmp(mem(kWork), model.data(), model.size()) == 0);
                GA2T_CHECK(get32(kPicture) == width && get32(kPicture + 4u) == height);
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Picture);

    int runW160Clone()
    {
        const int before = counters().failures;
        constexpr uint32_t kDesc = 0x009b0000u, kMemory = 0x009b1000u, kList = 0x009c0000u, kStep = 0x800u;
        struct Case
        {
            uint32_t header, size; // the words of C04852 and C04851
            uint32_t headerUp, sizeUp;
            int32_t bones, meshes;
            uint32_t atoms, extra; // extra: bit i set when source atom i has a second block
        };
        const Case cases[]{
            {0x21u, 0x20u, 0x30u, 0x20u, 2, 3, 3u, 0x5u},
            {0u, 0u, 0u, 0u, 1, 1, 1u, 0u},
            {0x40u, 0x31u, 0x40u, 0x40u, 0, 2, 2u, 0x3u},
            {static_cast<uint32_t>(-0x20), 0x10u, static_cast<uint32_t>(-0x10), 0x10u, 3, 0, 3u, 0u},
            {0x10u, 0x10u, 0x10u, 0x10u, -0x10000, -0x10000, 0u, 0u},
            {0x10u, 0x10u, 0x10u, 0x10u, 0, 0, 0u, 0u},
        };
        const uint32_t line = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x397u : 0x39Au;
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                put32(kData_Word_2cf7a4, c.header);
                put32(kData_Word_2cf78c, c.size);
                put32(kDesc + 8u, static_cast<uint32_t>(c.bones));
                put32(kDesc + 0x14u, static_cast<uint32_t>(c.meshes));
                put32(kMemory + 8u, kList);
                for (unsigned v = 0; v < 4u; ++v)
                {
                    put32(kData_Vec_BoneScale_C00640_t160 + 4u * v, 0x100u + v);
                    put32(kData_Vec_MeshScale_C00640_t160 + 4u * v, 0x200u + v);
                    put32(kData_Vec_ExtraScale_C00640_t160 + 4u * v, 0x300u + v);
                }
                const auto atom = [&](uint32_t i) { return kList + kStep * i; };
                for (uint32_t i = 0; i < c.atoms; ++i)
                {
                    put32(atom(i) + 0x18u, atom(i + 1u));
                    for (unsigned v = 0; v < 4u; ++v)
                        put32(atom(i) + c.sizeUp + 0xF0u + 4u * v, 0x400u + 16u * i + v);
                    put32(atom(i) + c.sizeUp + 0x138u, (c.extra >> i) & 1u ? 0x900u + i : 0u);
                }
                w.env.prepare();
                const uint32_t record = kMemory + c.headerUp + 0x50u;
                const uint64_t got = invoke<&l_CloneAnim>(w.env, guest, kAddr_l_CloneAnim, gptr<void>(kDesc),
                                                          gptr<void>(kMemory));
                GA2T_CHECK(got == record);
                GA2T_CHECK(get32(record) == 0u && get32(record + 4u) == 0u && get32(record + 0xCu) == kDesc);
                GA2T_CHECK(get16(record + 8u) == static_cast<uint16_t>(c.bones));
                GA2T_CHECK(get16(record + 0xAu) == static_cast<uint16_t>(c.meshes));
                GA2T_CHECK(get32(record + 0x10u) == 0u && get32(record + 0x1Cu) == 0u);
                GA2T_CHECK(get32(record + 0x14u) == kList + 0x20u);
                GA2T_CHECK(get32(record + 0x18u) == kList + 0x20u + static_cast<uint32_t>(c.bones) * 0x50u);
                const auto quad = [](uint32_t at, uint32_t first) {
                    return get32(at) == first && get32(at + 4u) == first + 1u && get32(at + 8u) == first + 2u &&
                           get32(at + 12u) == first + 3u;
                };
                const auto ones = [](uint32_t at) {
                    return get32(at) == 0u && get32(at + 4u) == 0u && get32(at + 8u) == 0u && get32(at + 12u) == 0x3f800000u;
                };
                for (int32_t i = 0; i < c.bones; ++i)
                {
                    const uint32_t part = atom(i) + c.sizeUp;
                    GA2T_CHECK(get32(atom(i) + 0xCu) == part + 0x160u);
                    GA2T_CHECK(get32(part + 0x160u) == 0u && get32(part + 0x164u) == 0x3f800000u);
                    GA2T_CHECK(ones(part + 0x170u) && ones(part + 0x180u) && ones(part + 0x1A0u));
                    GA2T_CHECK(quad(part + 0x190u, 0x100u));
                }
                uint32_t target = 0u;
                for (int32_t i = 0; i < c.meshes; ++i)
                {
                    const uint32_t block = atom(i) + c.sizeUp + 0x1B0u;
                    const bool second = ((c.extra >> i) & 1u) != 0u;
                    GA2T_CHECK(get32(atom(i) + 0x10u) == block);
                    // the frame vector of the source atom replaces the mesh vector
                    GA2T_CHECK(quad(block, 0x400u + 16u * i));
                    GA2T_CHECK(get32(block + 0x10u) == (second ? 0x900u + i : 0u));
                    if (!second)
                    {
                        GA2T_CHECK(get32(block + 0x14u) == 0u);
                        continue;
                    }
                    // second blocks go into the atoms in order, one atom per block made
                    const uint32_t part = atom(target) + c.sizeUp;
                    GA2T_CHECK(get32(block + 0x14u) == part + 0x1D0u);
                    GA2T_CHECK(get32(atom(target) + 0x14u) == part + 0x1D0u);
                    GA2T_CHECK(get32(part + 0x1D0u) == 0u);
                    GA2T_CHECK(ones(part + 0x1E0u) && ones(part + 0x1F0u));
                    GA2T_CHECK(quad(part + 0x200u, 0x300u));
                    for (uint32_t k = 0; k < 16u; ++k)
                        GA2T_CHECK(get32(part + 0x210u + 4u * k) == (k % 5u == 0u ? 0x3f800000u : 0u));
                    ++target;
                }
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        // an empty atom list: the mesh and frame assertions, after which the code goes on
        for (const uint32_t which : {0u, 1u})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedPrintf();
            putString(kData_Str_AssertFormat_C00636_t160, "%s|%d|%s|%s;");
            putString(kData_Str_AssertFile_C00636_t160, "file");
            putString(kData_Str_AssertFunction_C00640_t160, "function");
            putString(kData_Str_AssertExpression_C00640_t160, "expression");
            put32(kData_Word_2cf7a4, 0x20u);
            put32(kData_Word_2cf78c, 0x20u);
            put32(kDesc + 8u, which == 0u ? 1u : 0u);
            put32(kDesc + 0x14u, which == 0u ? 0u : 1u);
            put32(kMemory + 8u, 0u);
            put32(0x18u, 0u);
            w.env.prepare();
            const uint64_t got = invoke<&l_CloneAnim>(w.env, true, kAddr_l_CloneAnim, gptr<void>(kDesc), gptr<void>(kMemory));
            GA2T_CHECK(got == kMemory + 0x70u);
            char text[128];
            if (which == 0u)
            {
                std::snprintf(text, sizeof text, "file|%u|function|expression;", line);
                GA2T_CHECK(brokeAt(w.env.ctx, kAddr_l_CloneAnim + 0xF4u));
                GA2T_CHECK(get32(0xCu) == 0x180u);
            }
            else
            {
                std::snprintf(text, sizeof text, "file|%u|function|expression;file|%u|function|expression;", line + 0x11u,
                              line + 0x23u);
                // the last break (the frame assertion) is the one left in EPC
                GA2T_CHECK(brokeAt(w.env.ctx, kAddr_l_CloneAnim + 0x290u));
                GA2T_CHECK(get32(0x10u) == 0x1d0u - 0x20u + 0x20u);
            }
            GA2T_CHECK(printed() == text);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Clone);

#if GA2_DISC_IS(EIGOU_1)
    namespace
    {
        constexpr uint32_t kHeapBlock = 0x00B00000u, kSelf = 0x009d0000u, kValue = 0x009d0100u, kValueData = 0x009d1000u;
        constexpr uint32_t kSpare = 0x009d0200u;
        using Unit = std::vector<uint32_t>;
        using Point = std::vector<Unit>;

        Point pointOf(uint32_t tag, uint32_t count)
        {
            Point p;
            for (uint32_t r = 0; r < count; ++r)
            {
                Unit u(10);
                for (uint32_t i = 0; i < 10u; ++i)
                    u[i] = tag * 0x10000u + r * 0x100u + i;
                p.push_back(u);
            }
            return p;
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_C06332_t160), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 1u).addr;
        }
        // a released block no longer has the state word of a live one (free, or absorbed by a free neighbour)
        uint32_t state(uint32_t payload) { return get32(payload - 8u) & 0xfu; }
        bool released(uint32_t payload, uint32_t used) { return state(payload) != used; }
        void writeUnits(uint32_t header, uint32_t data, const Point &point)
        {
            for (size_t r = 0; r < point.size(); ++r)
                for (uint32_t i = 0; i < 10u; ++i)
                    put32(data + static_cast<uint32_t>(r) * 0x28u + 4u * i, point[r][i]);
            put32(header + 4u, data);
            put32(header + 8u, data + static_cast<uint32_t>(point.size()) * 0x28u);
            put32(header + 0xCu, data + static_cast<uint32_t>(point.size()) * 0x28u);
        }
        Point readUnits(uint32_t header)
        {
            Point p;
            for (uint32_t at = get32(header + 4u); at < get32(header + 8u) && p.size() < 64u; at += 0x28u)
            {
                Unit u(10);
                for (uint32_t i = 0; i < 10u; ++i)
                    u[i] = get32(at + 4u * i);
                p.push_back(u);
            }
            return p;
        }
    }

    int runW160Revival()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t count, capacity, position, records; // records of the inserted value
        };
        const Case cases[]{{0u, 0u, 0u, 2u}, {1u, 1u, 0u, 1u}, {2u, 2u, 1u, 0u}, {3u, 3u, 3u, 2u},
                           {1u, 4u, 0u, 2u}, {3u, 5u, 0u, 1u}, {3u, 5u, 1u, 2u}, {3u, 4u, 2u, 0u},
                           {3u, 5u, 3u, 2u}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                seedHeap(kData_Heap_C06332_t160, kHeapBlock, 0x20000u);
                put32(kData_Ptr_UnitTag_C06332_t160, 0u);
                put32(kData_Ptr_PointTag_C06332_t160, 0u);
                const uint32_t storage = c.capacity != 0u ? allocate(c.capacity * 0x10u) : 0u;
                std::vector<Point> model;
                std::vector<uint32_t> old;
                for (uint32_t i = 0; i < c.count; ++i)
                {
                    model.push_back(pointOf(i + 1u, i + 1u));
                    old.push_back(allocate((i + 1u) * 0x28u));
                    writeUnits(storage + 0x10u * i, old.back(), model.back());
                }
                put32(kSelf + 4u, storage);
                put32(kSelf + 8u, storage + 0x10u * c.count);
                put32(kSelf + 0xCu, storage + 0x10u * c.capacity);
                const uint32_t used = c.count != 0u ? state(old.front()) : 0u;
                const Point inserted = pointOf(0x77u, c.records);
                writeUnits(kValue, kValueData, inserted);
                const uint32_t position = storage + 0x10u * c.position;
                const bool full = c.count == c.capacity;
                w.env.prepare();
                invoke<&Common_InsertRevivalVector_C06332>(w.env, guest, kAddr_Common_InsertRevivalVector_C06332,
                                                           gptr<void>(kSelf), static_cast<uint64_t>(position),
                                                           gptr<void>(kValue));
                model.insert(model.begin() + c.position, inserted);
                const uint32_t begin = get32(kSelf + 4u);
                const uint32_t capacity = full ? (c.count != 0u ? c.count * 2u : 1u) : c.capacity;
                GA2T_CHECK(full ? begin != storage : begin == storage);
                GA2T_CHECK(get32(kSelf + 8u) == begin + 0x10u * model.size());
                GA2T_CHECK(get32(kSelf + 0xCu) == begin + 0x10u * capacity);
                for (size_t i = 0; i < model.size(); ++i)
                    GA2T_CHECK(readUnits(begin + 0x10u * static_cast<uint32_t>(i)) == model[i]);
                GA2T_CHECK(readUnits(kValue) == inserted);
                if (full)
                {
                    // each old record block is free itself, or the freed vector block before it has grown over it
                    const auto covered = [&](uint32_t data) {
                        return storage != 0u && released(storage, used) && data - storage < get32(storage - 4u);
                    };
                    for (const uint32_t data : old)
                        GA2T_CHECK(released(data, used) || covered(data));
                    GA2T_CHECK(storage == 0u || released(storage, used));
                }
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        // end == 0 with spare capacity: nothing is copied to the end and the value is assigned at position
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (w.env.ok)
            {
                seedHeap(kData_Heap_C06332_t160, kHeapBlock, 0x20000u);
                put32(kData_Ptr_UnitTag_C06332_t160, 0u);
                put32(kSelf + 4u, 0u);
                put32(kSelf + 8u, 0u);
                put32(kSelf + 0xCu, 0x100u);
                std::memset(mem(kSpare), 0, 0x10u);
                const Point inserted = pointOf(0x55u, 2u);
                writeUnits(kValue, kValueData, inserted);
                w.env.prepare();
                invoke<&Common_InsertRevivalVector_C06332>(w.env, true, kAddr_Common_InsertRevivalVector_C06332,
                                                           gptr<void>(kSelf), static_cast<uint64_t>(kSpare),
                                                           gptr<void>(kValue));
                GA2T_CHECK(get32(kSelf + 8u) == 0x10u && get32(kSelf + 4u) == 0u);
                GA2T_CHECK(readUnits(kSpare) == inserted);
                GA2T_CHECK(w.env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Revival);
#endif
} // namespace tests
GA2_END_DISC_NS
