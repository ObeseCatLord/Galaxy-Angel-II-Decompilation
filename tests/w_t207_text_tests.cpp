// t207: the printf form of the aligned text drawer (C00280): the text reaches C00277 formatted and ended at 0x3FF bytes.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t185_support.h"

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
        constexpr uint32_t kDrawBuffer207 = 0x00a80000u, kTexA207 = 0x00600000u, kTexB207 = 0x00601000u,
                           kTarget207 = 0x00604000u, kText207 = 0x00605000u, kFormat207 = 0x00606000u;

        void texture207(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw207()
        {
            t172test::openPacketState(kDrawBuffer207);
            openPacket(kDrawBuffer207);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60 * 4, 0x60);
            texture207(kTexA207, 64u, 32u);
            texture207(kTexB207, 16u, 8u);
            for (const uint32_t code : {static_cast<uint32_t>('A'), static_cast<uint32_t>('1'), static_cast<uint32_t>('2'),
                                        static_cast<uint32_t>('-'), static_cast<uint32_t>('7')})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                put32(slot, code);
                put32(slot + 4u, code * 2u);
                put32(slot + 8u, code & 15u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA207);
            put32(kData_Word_AsciiTexture_t196, kTexB207);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        std::vector<uint8_t> memory207()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x3000u, 0, 0x3100u); // the dead stack
            std::memset(out.data() + kText207, 0, 0x500u);          // the model's text
            std::memset(out.data() + t185test::kOutStream, 0, 0x60u);
            return out;
        }

        void textCases207()
        {
            struct Case
            {
                const char *format;
                uint64_t a6, a7;
                std::string text;
            };
            const Case cases[] = {
                {"A%d-%d", 12u, 7u, "A12-7"},
                {"", 1u, 2u, ""},
                {"%1100d", 7u, 0u, std::string(0x3feu, ' ')}, // the padding alone passes the limit (0x3FF with the end)
                {"%1022dA%d", 1u, 27u, std::string(1021u, ' ') + "1"},
            };
            for (const Case &k : cases)
                for (const uint32_t flags : {0u, 1u, 0xau})
                {
                    float results[2]{};
                    std::vector<uint8_t> images[2];
                    for (int side = 0; side < 2; ++side)
                    {
                        World w;
#ifdef runNative
                        ::origcheck::readOnlyData();
#endif
                        t185test::seedStdout();
                        seedDraw207();
                        std::memcpy(mem(kFormat207), k.format, std::strlen(k.format) + 1u);
                        if (side == 1)
                            std::memcpy(mem(kText207), k.text.c_str(), k.text.size() + 1u);
                        w.env.prepare();
                        if (side == 0)
                            results[0] = Common_DrawAlignedSjisTextFormatted_C00280(
                                kTarget207, 36, 0x80402010u, 0x01020304u, flags, gptr<const char>(kFormat207), k.a6, k.a7,
                                300.0f, 200.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f);
                        else
                            results[1] = Common_DrawAlignedSjisText_C00277(kTarget207, 36, 0x80402010u, 0x01020304u, flags,
                                                                           gptr<const uint8_t>(kText207), 300.0f, 200.0f);
                        images[side] = memory207();
                    }
                    GA2T_CHECK(floatBitsOf(results[0]) == floatBitsOf(results[1]));
                    GA2T_CHECK(images[0] == images[1]);
                }
        }
    }

    int runW207Text()
    {
        const int before = counters().failures;
        textCases207();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW207Text);
}
GA2_END_DISC_NS
