// Art-free tests of what the natives converted from fast paths do on the rare paths: failed assertions (printf arguments,
// break addresses, the code going on), the divide trap, and the wait for a busy packet buffer. Their ordinary paths are
// tested in n6_f_tests.cpp and n6_p_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "test_support.h"
#include "w_fp_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kState = kData_StateBlock_7f8d20;
        constexpr uint32_t kPacket = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kRowBuffer0 = 0x00c00000u, kRowBuffer1 = 0x00c20000u;
        constexpr uint32_t kPoolObj = 0x00d00000u, kPoolMemory = 0x00d01000u, kSource = 0x00d02000u;
        constexpr uint32_t kStackFp = 0x01f00000u;

        uint64_t rd64(uint32_t a)
        {
            uint64_t v;
            std::memcpy(&v, mem(a), 8);
            return v;
        }
        bool quad(uint32_t a, uint64_t lo, uint64_t hi) { return rd64(a) == lo && rd64(a + 8) == hi; }

        void start()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStackFp));
        }
        // row 0 is the previous row's opposite: switching on, its DMA still busy
        void busyPacketState()
        {
            std::memset(mem(kState), 0, 0x70u);
            fp::wr32(kState + 0x30u, 0xffffffffu);
            fp::wr32(kState + 0xcu, 1u);
            fp::wr32(kState + 0x10u, kRowBuffer0);
            fp::wr32(kState + 0x20u, kRowBuffer1);
            fp::wr32(kState + 0x44u, 0x1234u);
            fp::wr32(kPacket + 4u, kRowBuffer0);
            fp::wr32(kData_AccumCounter_2cf958, 0u);
        }

        void testPoolTraps()
        {
            start();
            const uint32_t init = kAddr_AxlFixedMemPool_Init;
            struct Case
            {
                uint32_t memory;
                int32_t total, size;
                const char *text;
                std::vector<uint32_t> breaks;
                std::vector<bool> slots;
                int32_t count;
                uint32_t head;
            };
            // Each printf shows the break before it; the last break is read after the call. A zero size ends in the divide trap
            // (in the delay slot of the branch at +0x130): LO is then 1 for a negative total (one block pushed), else -1.
            const Case cases[] = {
                {kPoolMemory + 1u, 1, 2, "A|pool|72|init|e48;A|pool|73|init|e49;A|pool|74|init|e4a;A|pool|75|init|e4b;",
                 {init + 0x7cu, init + 0xb4u, init + 0xe8u, init + 0x120u}, {false, false, false, false}, 0, 0u},
                {kPoolMemory, 0x100, 0, "A|pool|72|init|e48;", {init + 0x130u}, {true}, -1, 0u},
                {kPoolMemory, -1, 0, "A|pool|72|init|e48;A|pool|75|init|e4b;", {init + 0x7cu, init + 0x130u}, {false, true}, 1,
                 kPoolMemory},
            };
            for (const Case &c : cases)
            {
                std::memset(mem(kPoolObj), 0x5a, 0x20u);
                fp::wr32(kPoolMemory, 0x77u);
                fp::Machine m;
                AxlFixedMemPool_Init(gptr<void>(kPoolObj), c.memory, c.total, c.size);
                m.finish();
                GA2T_CHECK(m.out == c.text);
                GA2T_CHECK(m.breaks == c.breaks);
                GA2T_CHECK(m.slots == c.slots);
                GA2T_CHECK(fp::rd32(kPoolObj) == c.memory && fp::rd32(kPoolObj + 4u) == static_cast<uint32_t>(c.size));
                GA2T_CHECK(fp::rd32(kPoolObj + 8u) == static_cast<uint32_t>(c.count) &&
                           fp::rd32(kPoolObj + 0xcu) == static_cast<uint32_t>(c.count));
                GA2T_CHECK(fp::rd32(kPoolObj + 0x10u) == c.head && fp::rd32(kPoolObj + 0x14u) == 0u);
                GA2T_CHECK(fp::rd32(kPoolMemory) == (c.count == 1 ? 0u : 0x77u));
            }
        }

        void testPacketAsserts()
        {
            start();
            busyPacketState();
            fp::wr32(kState + 0x30u, 0u); // no switching
            {
                // no buffer: the assertion, then the word is stored
                fp::wr32(kPacket + 4u, 0u);
                fp::Machine m;
                Axl_SetPacketBase(0x00c00040u);
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(fp::rd32(kPacket + 4u) == 0x00c00040u);
                m.clear();
                Axl_SetPacketBase(0u); // there is a buffer: no assertion, even for a new word of 0
                m.finish();
                GA2T_CHECK(m.out.empty() && m.breaks.empty() && fp::rd32(kPacket + 4u) == 0u);
            }
            {
                // an open packet of two quadwords after the tag, no buffer: tag, assertion, buffer = cursor, packet closed
                fp::wr32(kPacket + 8u, kRowBuffer0);
                fp::wr32(kPacket + 0xcu, kRowBuffer0 + 0x30u);
                std::memset(mem(kRowBuffer0), 0, 0x40u);
                fp::Machine m;
                Axl_ClosePacket();
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_ClosePacket + 0x94u}));
                GA2T_CHECK(quad(kRowBuffer0, 0x10000002u, (0x50000002ull << 32) | 0x11000000u));
                GA2T_CHECK(fp::rd32(kPacket + 4u) == kRowBuffer0 + 0x30u && fp::rd32(kPacket + 8u) == 0u &&
                           fp::rd32(kPacket + 0xcu) == 0u);
            }
            {
                // an empty packet and no packet at all never test the buffer
                fp::wr32(kPacket + 4u, 0u);
                fp::wr32(kPacket + 8u, kRowBuffer0);
                fp::wr32(kPacket + 0xcu, kRowBuffer0 + 0x10u);
                fp::Machine m;
                Axl_ClosePacket();
                Axl_ClosePacket();
                m.finish();
                GA2T_CHECK(m.out.empty() && m.breaks.empty());
                GA2T_CHECK(fp::rd32(kPacket + 4u) == 0u && fp::rd32(kPacket + 8u) == 0u && fp::rd32(kPacket + 0xcu) == 0u);
            }
        }

        // One wait through each caller shape: the flip itself, the allocation (with the close before the wait), the register
        // list and the copy.
        void testBufferWaits()
        {
            start();
            busyPacketState();
            std::memset(mem(kRowBuffer0), 0, 0x100u);
            fp::waitsForDma([] { GA2T_CHECK(Axl_FlipPacketBuffer().addr == kRowBuffer0); });
            GA2T_CHECK(fp::rd32(kPacket) == kRowBuffer0 && fp::rd32(kState + 0x18u) == 0x1234u);

            busyPacketState();
            std::memset(mem(kRowBuffer0), 0, 0x100u);
            fp::waitsForDma([] { GA2T_CHECK(Axl_AllocPacketQwords(3).addr == kRowBuffer0 + 0x10u); });
            GA2T_CHECK(fp::rd32(kPacket + 8u) == kRowBuffer0 && fp::rd32(kPacket + 0xcu) == kRowBuffer0 + 0x40u);

            for (uint32_t i = 0; i < 0x40u; ++i)
                *mem(kSource + i) = static_cast<uint8_t>(i + 1u);
            busyPacketState();
            std::memset(mem(kRowBuffer0), 0, 0x100u);
            fp::waitsForDma([] { Gs_WriteRegisterList(gptr<void>(kSource), 2); });
            GA2T_CHECK(quad(kRowBuffer0 + 0x10u, (1ull << 60) | 0x8002u, 0xeu));
            GA2T_CHECK(std::memcmp(mem(kRowBuffer0 + 0x20u), mem(kSource), 0x20u) == 0);

            busyPacketState();
            std::memset(mem(kRowBuffer0), 0, 0x100u);
            fp::waitsForDma([] { GA2T_CHECK(Axl_CopyToPacket(gptr<void>(kSource), 4).addr == kRowBuffer0 + 0x10u); });
            GA2T_CHECK(std::memcmp(mem(kRowBuffer0 + 0x10u), mem(kSource), 0x40u) == 0);

            // the packet is full: it is closed (tag, buffer word) before the wait, the new packet is opened after it
            busyPacketState();
            std::memset(mem(kRowBuffer1), 0, 0x20u);
            const uint32_t cursor = kRowBuffer1 + 0x10u + 0x10u * 0xfffeu;
            fp::wr32(kPacket + 8u, kRowBuffer1);
            fp::wr32(kPacket + 0xcu, cursor);
            fp::Machine m;
            uint32_t closedBeforeWait = 0;
            m.atWait = [&] {
                closedBeforeWait += quad(kRowBuffer1, 0x1000fffeu, (0x5000fffeull << 32) | 0x11000000u) &&
                                    fp::rd32(kPacket + 4u) == cursor && fp::rd32(kPacket + 0xcu) == 0u &&
                                    fp::rd32(kState + 0x2cu) == 0u && fp::rd32(kState + 0x40u) == 0u;
            };
            GA2T_CHECK(Axl_AllocPacketQwords(2).addr == kRowBuffer0 + 0x10u);
            m.finish();
            GA2T_CHECK(m.waits == 3u && closedBeforeWait == 3u && m.breaks.empty());
            GA2T_CHECK(fp::rd32(kPacket + 4u) == kRowBuffer0 && fp::rd32(kPacket + 8u) == kRowBuffer0 &&
                       fp::rd32(kPacket + 0xcu) == kRowBuffer0 + 0x30u);
        }
        // Rows from 14 on read behind the table: what the caller left on its stack. The test chooses those words.
        void testInputPairRows()
        {
            const uint32_t frame = kStackFp - 0x110u;
            const uint32_t payload = kData_QueueHeader_7fbac0 + 0x10u;
            struct Case { uint32_t row, column, word; int32_t value; };
            const Case cases[] = {{14u, 0u, frame + 0xf0u, 321},        // the words GetPair later writes, still stale
                                  {15u, 0u, frame + 0x100u, 0x00401234}, // the saved ra
                                  {16u, 2u, kStackFp + 8u, -7},          // the caller's frame
                                  {0x10000000u, 1u, 0u, -1},             // the offset wraps to row 0: -1
                                  {0xffffffffu, 3u, frame + 0xcu, 99}};  // a negative row: below the table
            for (const Case &c : cases)
            {
                start();
                R5900Context &ctx = *::ga2::g_env.ctx;
                ::ga2::abi::setScalarReg(ctx.r[31], 0x00401234u);
                std::memset(mem(kState), 0, 0x70u);
                fp::wr32(kPacket + 4u, kRowBuffer0);
                fp::wr16(kData_QueueHeader_7fbac0, 1); // the queued packet: two quadwords
                fp::wr32(kData_InputWord_2cf7c8, c.row);
                fp::wr32(kData_InputWord_2cf7d0, c.column);
                if (c.word != 0u && c.row != 15u)
                    fp::wr32(c.word, static_cast<uint32_t>(c.value));
                fp::Machine m;
                fp::seedReportStrings();
                const int32_t result = Axl_QueueInputPair();
                m.finish();
                GA2T_CHECK(m.breaks.empty() && static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == kStackFp);
                if (c.value == -1)
                {
                    GA2T_CHECK(result == -1 && m.out == "ERROR: No mode;" && fp::rd32(kPacket + 4u) == kRowBuffer0);
                    continue;
                }
                const uint32_t flags = ((c.column == 1u || c.column == 3u) ? 0x21u : 1u) | ((c.column == 2u || c.column == 3u) ? 4u : 0u);
                GA2T_CHECK(result == 1 && m.out.empty());
                GA2T_CHECK(fp::rd32(payload) == static_cast<uint32_t>(c.value) && fp::rd32(payload + 4u) == flags);
                GA2T_CHECK(fp::rd32(kPacket + 4u) == kRowBuffer0 + 0x20u);
            }
        }

        // The mipmap packet keeps its two arrays of six halfwords in its frame and writes one entry per texture.
        void testMipmapOverrun()
        {
            constexpr uint32_t kArray = 0x00d10000u, kTextures = 0x00d11000u, kLevels = 0x00d14000u;
            for (const int32_t count : {0, 2, 6, 7, 9, 36, 45})
            {
                start();
                R5900Context &ctx = *::ga2::g_env.ctx;
                const unsigned saved[] = {16u, 17u, 18u, 19u, 20u, 21u, 31u};
                const uint32_t slots[] = {0x20u, 0x28u, 0x30u, 0x38u, 0x40u, 0x48u, 0x50u};
                // the frame image from its base up to the caller's frame
                uint8_t image[0x80];
                for (uint32_t i = 0; i < sizeof image; ++i)
                    image[i] = static_cast<uint8_t>(0x40u + i);
                const uint32_t frame = kStackFp - 0x60u;
                std::memcpy(mem(frame), image, sizeof image);
                for (unsigned r = 0; r < 7u; ++r)
                {
                    const uint64_t value = 0x1111222233330000ull + saved[r];
                    ::ga2::abi::setScalarReg(ctx.r[saved[r]], value);
                    std::memcpy(image + slots[r], &value, 8);
                }
                auto put = [&](uint32_t offset, uint32_t value) {
                    const uint16_t half = static_cast<uint16_t>(value);
                    std::memcpy(image + offset, &half, 2);
                };
                for (int32_t i = 0; i < 45; ++i)
                {
                    const uint32_t texture = kTextures + 0x40u * i, level = kLevels + 0x20u * i;
                    fp::wr32(kArray + 4u * i, texture);
                    fp::wr32(texture + 0x24u, level);
                    fp::wr16(texture + 0x2cu, static_cast<uint16_t>(0x100u + i));
                    fp::wr16(level + 0x10u, static_cast<uint16_t>(0xfff0u + i)); // the sum is cut to 16 bits
                    *mem(level + 0x15u) = static_cast<uint8_t>(0x80u + i);
                    if (i < count)
                    {
                        put(2u * i, 0xfff0u + 0x100u + 2u * i);
                        put(0x10u + 2u * i, 0x80u + i);
                    }
                }
                for (int32_t i = count; i < 6; ++i)
                {
                    put(2u * i, 0);
                    put(0x10u + 2u * i, 0);
                }
                auto half = [&](uint32_t offset) {
                    uint16_t v;
                    std::memcpy(&v, image + offset, 2);
                    return static_cast<uint64_t>(v);
                };
                const uint64_t miptbp1 = half(0) | (half(0x10) << 14) | (half(2) << 20) | (half(0x12) << 34) | (half(4) << 40) | (half(0x14) << 54);
                const uint64_t miptbp2 = half(6) | (half(0x16) << 14) | (half(8) << 20) | (half(0x18) << 34) | (half(0xa) << 40) | (half(0x1a) << 54);
                std::memset(mem(kState), 0, 0x70u);
                fp::wr32(kPacket + 4u, kRowBuffer0);
                fp::wr32(kPacket + 8u, kRowBuffer0);
                fp::wr32(kPacket + 0xcu, kRowBuffer0 + 0x10u);
                GA2T_CHECK(AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>>(kArray), count, 1, 0x11u, 0x22u, 0x33u) == 7);
                const uint32_t p = kRowBuffer0 + 0x10u;
                GA2T_CHECK(quad(p, 0x1000000000008006ull, 0xeu) && quad(p + 0x10u, 0, 0x3fu) && quad(p + 0x20u, 0x22u, 0x15u));
                GA2T_CHECK(quad(p + 0x30u, 0x11u, 7u) && quad(p + 0x40u, miptbp1, 0x35u) && quad(p + 0x50u, miptbp2, 0x37u));
                GA2T_CHECK(quad(p + 0x60u, 0x33u, 9u) && fp::rd32(kPacket + 0xcu) == p + 0x70u);
                GA2T_CHECK(std::memcmp(mem(frame), image, sizeof image) == 0);
                for (unsigned r = 0; r < 7u; ++r)
                {
                    uint64_t expect;
                    std::memcpy(&expect, image + slots[r], 8);
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[saved[r]])) == expect);
                }
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == kStackFp);
            }
        }
    } // namespace

    int runWfpFrames()
    {
        const int before = counters().failures;
        testInputPairRows();
        testMipmapOverrun();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWfpFrames);

    int runWfpTraps()
    {
        const int before = counters().failures;
        testPoolTraps();
        testPacketAsserts();
        testBufferWaits();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWfpTraps);
} // namespace tests
GA2_END_DISC_NS
