// t181: the vertex writer C04762. State, chunk records, vertex arrays and the stream buffer are separate synthetic blocks;
// the flush (C04735) runs for real and calls a stub as its renderer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t181.h"
#include "w_t171_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t171test;

    namespace
    {
        constexpr uint32_t kChunks181 = kMem, kVerts181 = kMem + 0x1000u, kBuffer181 = kMem + 0x2000u,
                           kRenderer181 = kObj + 0x100u;
        constexpr uint32_t kState181 = kData_Obj_Chunks_C04762;
        uint32_t g_newFlags181, g_index181;
        void flushStub181(unsigned, R5900Context *)
        {
            g_index181 = get32(kState181 + 0x14u);
            if (g_newFlags181 != 0u)
                put32(kState181 + 0x24u, g_newFlags181);
        }
        std::vector<uint8_t> vertex181(uint32_t at) { return std::vector<uint8_t>(mem(at), mem(at) + 0x70u); }
    }

    int runW181Chunks()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t index, count, total, limit, flags, newFlags;
        };
        const Case cases[] = {
            {1, 0, 3, 100, 0x13, 0},          // first vertex of a chunk: the tag
            {1, 3, 5, 0x80000000u, 0x13, 0},  // the limit is unsigned
            {1, 3, 9, 10, 0x13, 0},           // full: the last two
            {0, 3, 11, 10, 0x13, 0},          // already past, chunk 0
            {1, 3, 9, 10, 0x12, 0},           // the last one
            {1, 3, 9, 10, 0x23, 0},           // the first and the last
            {1, 3, 9, 10, 0x10, 0},           // saved, nothing written back
            {1, 3, 9, 10, 0x20, 0},
            {1, 3, 9, 10, 0x00, 0},
            {1, 3, 9, 10, 0x13, 0x12},        // the flags are read again after the flush
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                std::memset(mem(kChunks181), 0, 0x3000u);
                std::memset(mem(kState181), 0, 0xa0u);
                openPacket();
                put32(kData_Obj_7fb780_t171, kRenderer181);
                put32(kRenderer181 + 0x24u, stubAddress(0));
                g_newFlags181 = c.newFlags;
                g_index181 = 0xffu;
                stubs().effect = &flushStub181;

                const uint32_t chunk = kChunks181 + 0x14u * c.index;
                put32(kState181, kBuffer181);
                put32(kState181 + 4u, kChunks181);
                put32(kState181 + 8u, c.limit);
                put32(kState181 + 0x10u, c.total);
                put32(kState181 + 0x14u, c.index);
                put32(kState181 + 0x24u, c.flags);
                put32(kState181 + 0x28u, 0x1234567du);
                for (uint32_t i = 0; i < 0x60u; ++i)
                    mem(kState181 + 0x30u + i)[0] = static_cast<uint8_t>(0x80u + i);
                put32(kState181 + 0x90u, 0xabcdef0au);
                put32(chunk, 0x11110000u);
                put32(chunk + 4u, 0x22220000u);
                put32(chunk + 8u, kVerts181);
                put32(chunk + 0xcu, c.count);
                put32(chunk + 0x10u, 0x44440000u);
                for (uint32_t i = 0; i < 0x380u; ++i)
                    mem(kVerts181 + i)[0] = static_cast<uint8_t>(i * 7u + (i >> 8) + 1u);

                // the vertex the call builds, from the listing: six quadwords of the state, then x, y, z and w
                const uint32_t slot = kVerts181 + 0x70u * c.count;
                std::vector<uint8_t> made = vertex181(slot);
                const uint32_t to[6] = {0x20u, 0x10u, 0x30u, 0x40u, 0x50u, 0x60u};
                for (uint32_t q = 0; q < 6u; ++q)
                    std::memcpy(made.data() + to[q], mem(kState181 + 0x30u + 0x10u * q), 16u);
                const float position[4] = {1.5f, -2.0f, 3.25f, 4.0f};
                std::memcpy(made.data(), position, 16u);
                const std::vector<uint8_t> first = c.count == 0u ? made : vertex181(kVerts181);
                const std::vector<uint8_t> previous = c.count < 1u ? made : vertex181(slot - 0x70u);

                const uint64_t result = invoke<&Axl_AddChunkVertex_C04762>(
                    w.env, guest, kAddr_Axl_AddChunkVertex_C04762, position[0], position[1], position[2], position[3]);
                const uint32_t total = c.total + 1u, count = c.count + 1u;
                const uint32_t tag = c.count == 0u ? (0xabcdef08u | 5u) : 0x22220000u;
                GA2T_CHECK(vertex181(slot) == made);
                if (total < c.limit)
                {
                    GA2T_CHECK(result == total && get32(kState181 + 0x10u) == total && get32(kState181 + 0x14u) == c.index);
                    GA2T_CHECK(get32(chunk + 4u) == tag && get32(chunk + 0xcu) == count && stubs().seen.empty());
                    GA2T_CHECK(!guest || w.env.preserved());
                    continue;
                }
                GA2T_CHECK(stubs().seen.size() == 1u && g_index181 == c.index + 1u);
                GA2T_CHECK(stubs().seen.empty() || stubs().seen[0].a0 == kState181);
                GA2T_CHECK(get32(kState181 + 0x14u) == 0u);
                // record 0 is the chunk's record over the stream buffer
                GA2T_CHECK(get32(kChunks181) == 0x11110000u && get32(kChunks181 + 4u) == tag &&
                           get32(kChunks181 + 8u) == kBuffer181 && get32(kChunks181 + 0x10u) == 0x44440000u);
                const uint32_t flags = c.newFlags != 0u ? c.newFlags : c.flags;
                std::vector<uint8_t> out0(0x70u, 0u), out1(0x70u, 0u);
                uint32_t written = 0u;
                if (flags == 0x13u || flags == 0x23u)
                {
                    out0 = flags == 0x13u ? previous : first;
                    out1 = made;
                    written = 2u;
                }
                else if (flags == 0x12u)
                {
                    out0 = made;
                    written = 1u;
                }
                GA2T_CHECK(vertex181(kBuffer181) == out0 && vertex181(kBuffer181 + 0x70u) == out1);
                GA2T_CHECK(get32(kChunks181 + 0xcu) == written && get32(kState181 + 0x10u) == written);
                GA2T_CHECK(result == (written != 0u ? written : 0x23u));
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW181Chunks);
}
GA2_END_DISC_NS
