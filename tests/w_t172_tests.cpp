// t172: art-free tests of the copy, GS register, packet, texture, object and animation natives. Expected values are
// worked out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"

#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t172test;

    int runW172Copy()
    {
        const int before = counters().failures;
        struct Case
        {
            gptr<void> (*fn)();
            uint32_t record, qwords, entry;
        };
        const Case cases[] = {{&Axl_CopyRecordToPacket_C04783, kData_Pkt_2cf5f0_t172, 4u, kAddr_Axl_CopyRecordToPacket_C04783},
                              {&Axl_CopyRecordToPacket_C04786, kData_Pkt_2cf630_t172, 6u, kAddr_Axl_CopyRecordToPacket_C04786},
                              {&Axl_CopyRecordToPacket_C04799, kData_Pkt_2cf4a0_t172, 4u, kAddr_Axl_CopyRecordToPacket_C04799}};
        for (const Case &c : cases)
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            openPacketState();
            fill(c.record, c.qwords * 16u, c.qwords);
            const uint32_t result = c.fn().addr;
            // a new packet: the tag quadword is left for the close, the copy starts behind it
            GA2T_CHECK(result == kPacket + 0x10u);
            GA2T_CHECK(same(result, c.record, c.qwords * 16u));
            GA2T_CHECK(*mem(result + c.qwords * 16u) == 0u);
            GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x6cu) == kPacket + 0x10u + c.qwords * 16u);
        }
        return counters().failures - before;
    }

    int runW172GsRegisters()
    {
        const int before = counters().failures;
        const uint64_t value = 0x8123456789abcdefull;
        for (const uint64_t ctx : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{1} << 32, ~uint64_t{0}})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            openPacketState();
            const int32_t result = Gs_SetScissorValue(ctx, value);
            GA2T_CHECK(result == (ctx < 2u ? 1 : 0));
            const uint32_t shadow = kData_StateBlock_7f8d20 + 0x120u + static_cast<uint32_t>(ctx & 1u) * 0x50u;
            if (ctx < 2u)
            {
                GA2T_CHECK(get64(shadow) == value);
                GA2T_CHECK(get64(kPacket + 0x20u) == value);
                GA2T_CHECK(get64(kPacket + 0x28u) == 0x40u + ctx);
            }
            else
            {
                GA2T_CHECK(get64(shadow) == 0u);
                GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x6cu) == 0u);
            }
        }
        // the register number is the 32-bit sum, sign-extended
        const std::pair<uint32_t, uint64_t> clamp[] = {
            {0u, 8u}, {1u, 9u}, {0xffffffffu, 7u}, {0x7ffffff8u, 0xffffffff80000000ull}};
        for (const auto &c : clamp)
        {
            World w;
            if (!w.env.ok)
                break;
            openPacketState();
            GA2T_CHECK(Gs_SetClamp(c.first, value) == 1);
            GA2T_CHECK(get64(kPacket + 0x20u) == value);
            GA2T_CHECK(get64(kPacket + 0x28u) == c.second);
        }
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (w.env.ok)
            {
                openPacketState();
                fill(kData_Obj_7f8e10, 0xc0u, 3u);
                Axl_SubmitGsStatePacket_C04663();
                GA2T_CHECK(get64(kPacket) == 0x1000000dull && get64(kPacket + 8u) == 0x5000000d11000000ull);
                GA2T_CHECK(get64(kPacket + 0x10u) == 0x100000000000800cull && get64(kPacket + 0x18u) == 0xeull);
                GA2T_CHECK(same(kPacket + 0x20u, kData_Obj_7f8e10, 0xc0u));
                GA2T_CHECK(*mem(kPacket + 0xe0u) == 0u);
                GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x64u) == kPacket + 0xe0u);
            }
        }
        return counters().failures - before;
    }

    int runW172Texture()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00a20000u;
        for (const uint32_t mode : {0u, 2u, 3u})
            for (const uint32_t kind : {0u, 1u, 2u, 3u, 9u, 10u, 11u, 0x82u})
                for (const uint32_t ctx : {0u, 1u, 0xffffffb4u})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        break;
                    openPacketState();
                    put64(kSelf, 0xfedcba9800000000ull | (10u << 14) | 0x1234u);
                    put16(kSelf + 0x54u, 128u);
                    put16(kSelf + 0x56u, 64u);
                    *mem(kSelf + 0x58u) = static_cast<uint8_t>(kind);
                    *mem(kSelf + 0x5au) = static_cast<uint8_t>(mode);
                    const int32_t result = Axl_SetTextureRegisters_C04689(gptr<void>(kSelf), ctx);
                    const bool writes = (mode & 2u) != 0u && (kind < 3u || kind == 10u);
                    GA2T_CHECK(result == (writes ? 1 : 0));
                    if (!writes)
                    {
                        GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x6cu) == 0u);
                        continue;
                    }
                    const bool wide = kind == 2u || kind == 10u;
                    const uint64_t pairs[7][2] = {
                        {0x91u | (10ull << 16) | (static_cast<uint64_t>(kind) << 24), sx(ctx + 0x4cu)},
                        {kind == 2u ? (0x9900ull << 17) : (0x9880ull << 17), sx(ctx + 0x4eu)},
                        {0x30000u, sx(ctx + 0x47u)},
                        {0u, sx(ctx + 0x18u)},
                        {(127ull << 16) | (63ull << 48), sx(ctx + 0x40u)},
                        {wide ? 1u : 0u, 0x45u},
                        {wide ? 0x6071243571603524ull : 0u, wide ? 0x44u : 0x45u}};
                    for (unsigned i = 0; i < 7u; ++i)
                    {
                        GA2T_CHECK(get64(kPacket + 0x20u + 16u * i) == pairs[i][0]);
                        GA2T_CHECK(get64(kPacket + 0x28u + 16u * i) == pairs[i][1]);
                    }
                }
        return counters().failures - before;
    }

    int runW172Packet()
    {
        const int before = counters().failures;
        constexpr uint32_t kBlk = kData_StateBlock_7f8d20;
        for (const uint32_t state : {0u, 1u, 3u, 7u})
            for (const uint64_t writeTag : {uint64_t{0}, uint64_t{1}, uint64_t{1} << 32})
                for (const uint64_t mode : {uint64_t{0x70000000u}, uint64_t{0x60000000u}, uint64_t{0x50000000u},
                                            uint64_t{0x160000000ull}})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        break;
                    openPacketState();
                    put32(kBlk, state);
                    const uint32_t saved[4] = {0x11u, 0x22u, 0x33u, 0x44u};
                    std::memcpy(mem(kBlk + 0x70u), saved, 16);
                    const uint32_t result = Axl_EndPacketRecord_C04605(writeTag, mode).addr;
                    if ((state & 2u) == 0u)
                    {
                        GA2T_CHECK(result == 0u && get32(kBlk) == state && get32(kBlk + 0x64u) == kPacket);
                        continue;
                    }
                    const bool tagged = writeTag != 0u && (mode == 0x70000000u || mode == 0x60000000u);
                    GA2T_CHECK(result == (tagged ? kPacket + 0x10u : kPacket));
                    GA2T_CHECK(get64(kPacket) == (tagged ? mode : 0u) && get64(kPacket + 8u) == 0u);
                    GA2T_CHECK(same(kBlk + 0x60u, kBlk + 0x70u, 16u));
                    GA2T_CHECK(get32(kBlk) == (state & ~3u));
                    GA2T_CHECK(w.lastBreak() == 0u);
                }
        {
            World w; // no buffer before the base is set: asserts and goes on
            if (w.env.ok)
            {
                openPacketState(0u);
                put32(kBlk, 3u);
                text(kData_Str_PacketAssertFormat_fp, "A;");
                (void)Axl_EndPacketRecord_C04605(1u, 0x70000000u);
                GA2T_CHECK(w.lastBreak() == kAddr_Axl_EndPacketRecord_C04605 + 0xa8u);
                GA2T_CHECK(w.out() == "A;");
            }
        }
        for (const uint64_t count : {uint64_t{0}, uint64_t{1}, uint64_t{0x40}, uint64_t{0x41}, uint64_t{1} << 32})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            openPacketState();
            text(kData_Str_SkinAssertFormat_t172, "S %x;");
            fill(kPacket, 32u, 9u);
            const uint32_t result = AxlPlgSkinBoneMatrixBegin(count);
            const uint32_t n = static_cast<uint32_t>(count);
            GA2T_CHECK(result == kPacket + 0x10u && get32(kData_Word_2cf93c_t172) == result);
            GA2T_CHECK(get32(kPacket) == (0x10000000u | (n << 2)) && get32(kPacket + 4u) == 0u);
            GA2T_CHECK(get32(kPacket + 8u) == 0x10000000u && get32(kPacket + 12u) == (0x6c000020u | (n << 18)));
            GA2T_CHECK(w.lastBreak() == (count > 0x40u ? kAddr_AxlPlgSkinBoneMatrixBegin + 0x44u : 0u));
            GA2T_CHECK((w.out() != "") == (count > 0x40u));
        }
        return counters().failures - before;
    }

    int runW172AllocTexture()
    {
        const int before = counters().failures;
        constexpr uint32_t kTable = kData_BlockTable_7f96e8, kName = 0x00a20100u, kEntry = 0x00a21000u;
        const auto seed = [&](int16_t current, int16_t upper) {
            put16(kTable + 0x2004u, 0u);
            put16(kTable + 0x2008u, static_cast<uint16_t>(current));
            put16(kTable + 0x200au, static_cast<uint16_t>(upper));
            put16(kTable + 0x200cu, static_cast<uint16_t>(current));
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            text(kName, "tex");
            text(kData_Str_TexErrorFormat_t172, "E;");
            text(kData_Str_TexNoBlockMessage_t172, "B=%x;");
            text(kData_Str_TexNoEntryMessage_t172, "N;");
        };
        // No room at all: the message names the block count of the format (none needed fails too).
        const auto blocksOf = [](uint64_t kind) -> uint32_t {
            for (const uint64_t k : {0x00u, 0x01u, 0x1bu, 0x24u, 0x2cu, 0x30u, 0x31u})
                if (kind == k)
                    return 9u; // 129x65: 3 pages of 64 by 3 of 32
            for (const uint64_t k : {0x02u, 0x0au, 0x32u, 0x3au})
                if (kind == k)
                    return 6u;
            return kind == 0x13u ? 4u : kind == 0x14u ? 2u : 0u;
        };
        std::vector<uint64_t> kinds;
        for (uint64_t k = 0; k <= 0x3cu; ++k)
            kinds.push_back(k);
        kinds.push_back(uint64_t{1} << 32);
        kinds.push_back(0x100000002ull);
        for (const uint64_t kind : kinds)
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seed(0, 0);
            GA2T_CHECK(Axl_AllocTexture_C04708(gptr<const char>(kName), kind, 129u, 65u).addr == 0u);
            GA2T_CHECK(w.out() == format("E;B=%x;", blocksOf(kind)));
        }
        for (const bool pooled : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seed(2, 0x100);
            if (pooled)
            {
                put32(kData_TexPool + 0xcu, 1u);
                put32(kData_TexPool + 0x10u, kEntry);
            }
            const uint32_t result = Axl_AllocTexture_C04708(gptr<const char>(kName), 0u, 129u, 65u).addr;
            if (pooled)
            {
                GA2T_CHECK(result == kEntry);
                GA2T_CHECK(*mem(kEntry + 0x5au) == 0x23u);
                GA2T_CHECK(*mem(kEntry + 0x58u) == 0u && get32(kEntry + 0x54u) == (129u | (65u << 16)));
                GA2T_CHECK((get64(kEntry) & 0x3fffu) == 0x40u); // the first block times 32
                GA2T_CHECK(((get64(kEntry) >> 14) & 0x3fu) == 3u);
                GA2T_CHECK(get16(kTable + 0x2008u) == 11u);
                GA2T_CHECK(w.out().empty());
            }
            else
            {
                GA2T_CHECK(result == 0u);
                const std::string out = w.out(); // the pool reports first, then this function
                GA2T_CHECK(out.size() >= 4u && out.compare(out.size() - 4u, 4u, "E;N;") == 0);
                for (uint32_t b = 2u; b < 11u; ++b) // the reserved range was released
                    GA2T_CHECK(get32(kTable + (b << 4) + 4u) == 0u && get16(kTable + (b << 4) + 0xau) == 0u);
            }
        }
        return counters().failures - before;
    }

    int runW172ObjectCallbacks()
    {
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00a22000u, kPipeline = 0x00a22100u, kParameter = 0x00a22200u, kId = 0x00a22300u;
        constexpr uint32_t kBlk = kData_StateBlock_7f8d20;
        for (const uint32_t pipeline : {0u, kPipeline})
            for (const uint32_t count : {0u, 2u})
                for (const bool useOverride : {false, true})
                    for (const uint32_t flag : {0u, 1u})
                        for (const bool optional : {false, true})
                            for (const uint32_t selected : {0u, 1u, 2u, 3u})
                            {
                                World w;
                                GA2T_CHECK(w.env.ok);
                                if (!w.env.ok)
                                    break;
                                openPacketState();
                                put32(kObject + 4u, pipeline);
                                put32(kObject + 8u, 0x80000111u);
                                put32(kObject + 0xcu, count);
                                put32(kObject + 0x10u, flag);
                                put32(kParameter, 0x222u);
                                put32(kId, 7u);
                                put32(kPipeline, kId);
                                put32(kPipeline + 0x18u, stubAddress(0));
                                put32(kPipeline + 0x34u, stubAddress(1));
                                put32(kPipeline + 0x2cu, optional ? stubAddress(0) : 0u);
                                put32(kPipeline + 0x1cu, stubAddress(2));
                                put32(kPipeline + 0x30u, stubAddress(2));
                                put32(kPipeline + 0x78u, stubAddress(3));
                                put32(kData_Obj_C04725 + 0x4cu, 1u);
                                put32(kData_SlotWords_7f8df0 + 0x114u, selected & 1u);        // word 5
                                put32(kData_SlotWords_7f8df0 + 0x118u, (selected >> 1) & 1u); // word 4
                                stubs().results[3] = {8u};
                                Axl_RunObjectCallbacks_C04840(kObject, useOverride ? kParameter : 0u);
                                const auto &seen = stubs().seen;
                                uint32_t base = kPacket;
                                if (pipeline != 0u)
                                {
                                    const size_t calls = 4u + (optional ? 1u : 0u) + (flag ? 1u : 0u);
                                    GA2T_CHECK(seen.size() == calls);
                                    if (seen.size() != calls)
                                        continue;
                                    size_t i = 0;
                                    GA2T_CHECK(seen[i++].stub == 0u); // the current object's callback
                                    GA2T_CHECK(seen[i].stub == 1u && seen[i].a0 == (useOverride ? 0x222u : sx(0x80000111u)));
                                    ++i;
                                    if (optional)
                                        GA2T_CHECK(seen[i++].stub == 0u);
                                    GA2T_CHECK(seen[i++].stub == 2u);
                                    GA2T_CHECK(seen[i++].stub == 2u);
                                    if (flag)
                                    {
                                        GA2T_CHECK(seen[i].stub == 3u && seen[i].a0 == kPacket);
                                        GA2T_CHECK(seen[i].a1 == kObject + 0x20u + count * 4u);
                                        base = kPacket + 0x20u;
                                    }
                                    // the state word lies at +0x10 of the current object; for these inputs it equals `selected`
                                    GA2T_CHECK(get32(kPipeline + 0x10u) == selected);
                                    GA2T_CHECK(get32(kData_Obj_C04725) == kPipeline);
                                }
                                else
                                    GA2T_CHECK(seen.empty());
                                if (count != 0u)
                                {
                                    GA2T_CHECK(get32(base) == 0x50000000u && get32(base + 4u) == kObject + 0x20u);
                                    base += 0x10u;
                                }
                                GA2T_CHECK(get32(kBlk + 0x64u) == base);
                            }
        {
            World w;
            if (w.env.ok)
            {
                openPacketState();
                Axl_RunObjectCallbacks_C04840(0u, kParameter);
                GA2T_CHECK(stubs().seen.empty() && get32(kBlk + 0x64u) == kPacket);
            }
        }
        return counters().failures - before;
    }

    namespace
    {
        constexpr uint32_t kAnimBlock = 0x00a30000u, kAnimClump = 0x00a31000u, kAnimTextures = 0x00a32000u,
                           kAnimAllocator = 0x00a33000u;
        uint32_t animT0, animT1;
    }

    int runW172AnimCreate()
    {
        const int before = counters().failures;
        const auto seed = [] {
            put32(kAnimAllocator, 0x80000042u);
            put32(kAnimAllocator + 4u, stubAddress(0));
            put32(kAnimClump + 8u, 2u);
            put32(kAnimClump + 0x10u, kAnimTextures);
            put32(kAnimClump + 0x14u, 2u);
            put32(kAnimTextures + 0x58u, 2u);
            for (uint32_t i = 0; i < 16u; i += 4u)
                put32(kAnimTextures + 0x10u + i, 0x1000u + i);
            stubs().effect = [](unsigned, R5900Context *ctx) {
                animT0 = static_cast<uint32_t>(get(*ctx, 8u));
                animT1 = static_cast<uint32_t>(get(*ctx, 9u));
            };
        };
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (w.env.ok)
            {
                seed();
                stubs().results[0] = {kAnimBlock};
                const uint32_t result = AxlAnimCreate(gptr<void>(kAnimClump), kAnimAllocator).addr;
                GA2T_CHECK(result == kAnimBlock && stubs().seen.size() == 1u);
                // ((2 * 5) + (2 * 2) + (2 * 8)) * 16 + 0x20
                GA2T_CHECK(stubs().seen[0].a0 == sx(0x80000042u) && stubs().seen[0].a1 == 0x200u);
                GA2T_CHECK(stubs().seen[0].a2 == 0x10u && stubs().seen[0].a3 == kData_Str_AnimAllocName_t172);
                GA2T_CHECK(animT0 == kData_Str_AnimAllocFile_t172 && animT1 == 0x65u);
                GA2T_CHECK(get32(result + 0xcu) == kAnimClump && get32(result + 0x10u) == kAnimAllocator);
                GA2T_CHECK(get16(result + 8u) == 2u && get16(result + 0xau) == 2u);
                const uint32_t frames = result + 0x20u, textures = frames + 2u * 0x50u, elements = textures + 2u * 0x20u;
                GA2T_CHECK(get32(result + 0x14u) == frames && get32(result + 0x18u) == textures);
                GA2T_CHECK(same(textures, kAnimTextures + 0x10u, 16u));
                GA2T_CHECK(get32(textures + 0x10u) == 2u && get32(textures + 0x14u) == elements);
                GA2T_CHECK(get32(textures + 0x20u + 0x10u) == 0u && get32(textures + 0x20u + 0x14u) == 0u);
                GA2T_CHECK(get32(frames + 4u) == 0x3f800000u && get32(frames + 0x54u) == 0x3f800000u);
                GA2T_CHECK(w.lastBreak() == 0u);
            }
        }
        {
            World w; // the allocation fails
            if (w.env.ok)
            {
                seed();
                GA2T_CHECK(AxlAnimCreate(gptr<void>(kAnimClump), kAnimAllocator).addr == 0u);
                GA2T_CHECK(w.lastBreak() == 0u && get32(kAnimBlock + 0xcu) == 0u);
            }
        }
        {
            World w; // no frames, no textures
            if (w.env.ok)
            {
                seed();
                put32(kAnimClump + 8u, 0u);
                put32(kAnimClump + 0x14u, 0u);
                stubs().results[0] = {kAnimBlock};
                GA2T_CHECK(AxlAnimCreate(gptr<void>(kAnimClump), kAnimAllocator).addr == kAnimBlock);
                GA2T_CHECK(stubs().seen[0].a1 == 0x20u);
                GA2T_CHECK(get16(kAnimBlock + 8u) == 0u && get16(kAnimBlock + 0xau) == 0u);
                GA2T_CHECK(get32(kAnimBlock + 0x14u) == kAnimBlock + 0x20u && get32(kAnimBlock + 0x18u) == kAnimBlock + 0x20u);
            }
        }
        {
            World w; // a null allocator asserts and the code reads it at address 0
            if (w.env.ok)
            {
                seed();
                put32(4u, stubAddress(0));
                text(kData_Str_ClumpAssertFormat_fp, "A %x %x;");
                GA2T_CHECK(AxlAnimCreate(gptr<void>(kAnimClump), 0u).addr == 0u);
                GA2T_CHECK(w.lastBreak() == kAddr_AxlAnimCreate + 0x60u);
                GA2T_CHECK(w.out() == format("A %x %x;", kData_Str_AnimAllocFile_t172, 0x61u));
            }
        }
        {
            World w; // no texture array: the accessor asserts and reads at address 0
            if (w.env.ok)
            {
                seed();
                put32(kAnimClump + 0x14u, 1u);
                put32(kAnimClump + 0x10u, 0u);
                put32(0x58u, 0u);
                stubs().results[0] = {kAnimBlock};
                (void)AxlAnimCreate(gptr<void>(kAnimClump), kAnimAllocator);
                GA2T_CHECK(w.lastBreak() == kAddr_AxlAnimCreate + 0x1d4u);
            }
        }
        {
            // the clump lies inside the header of the block, so the first texture record overwrites its counts and the
            // second pass finds the index out of range
            World w;
            if (w.env.ok)
            {
                constexpr uint32_t clump = kAnimBlock + 0x10u;
                seed();
                put32(clump + 8u, 0u);
                put32(clump + 0x10u, kAnimTextures);
                put32(clump + 0x14u, 2u);
                for (uint32_t i = 0; i < 16u; i += 4u)
                    put32(kAnimTextures + 0x10u + i, 0u);
                put32(kAnimTextures + 0x10u, kAnimTextures);
                put32(kAnimTextures + 0x58u, 0u);
                stubs().results[0] = {kAnimBlock};
                (void)AxlAnimCreate(gptr<void>(clump), kAnimAllocator);
                GA2T_CHECK(w.lastBreak() == kAddr_AxlAnimCreate + 0x228u);
            }
        }
        return counters().failures - before;
    }

    GA2T_REGISTER(runW172Copy);
    GA2T_REGISTER(runW172GsRegisters);
    GA2T_REGISTER(runW172Texture);
    GA2T_REGISTER(runW172Packet);
    GA2T_REGISTER(runW172AllocTexture);
    GA2T_REGISTER(runW172ObjectCallbacks);
    GA2T_REGISTER(runW172AnimCreate);
}
GA2_END_DISC_NS
