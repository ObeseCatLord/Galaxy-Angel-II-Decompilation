// t216: the packet, texture and display list fixture of the drawing tests (as in w_t205_draw_tests.cpp) with glyphs for
// every ASCII character. The functions are inline: several test files include it.
#pragma once
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t30.h"
#include "w_t185_support.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/fpu.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t197_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace draw216
    {
        using namespace t183test;

        constexpr uint32_t kDrawBuffer = 0x00a80000u, kTexA = 0x00600000u, kTexB = 0x00601000u, kText = 0x00605000u,
                           kSelf = 0x00606000u, kObject = 0x00609000u, kRing = 0x0060c000u, kNodes = 0x0060d000u,
                           kPoints = 0x0060e000u, kValues = 0x0060f000u;
        constexpr uint32_t kEntries = 0x00c00000u, kBlock = 0x00c10000u, kAllocator = 0x00c20000u,
                           kRenderer = 0x00c40000u, kChunk = 0x00c50000u;
        // the model's copies of the original's frame locals: outside the compared memory
        constexpr uint32_t kScratch = 0x01fd0000u, kCompared = 0x01f00000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u, kSemaphoreWord = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u, kSemaphoreWord = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u, kSemaphoreWord = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u, kSemaphoreWord = 0x002f9e7cu;
#else
        constexpr uint32_t kModes = 0x2f7cd8u, kSemaphoreWord = 0x002ece3cu;
#endif

        inline void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }

        inline void texture(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        // an open packet, the register block, the video memory tables and a texture pool of eight entries
        inline void seedDraw()
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x1cu, 640u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60 * 8, 0x60);
            texture(kTexA, 64u, 32u);
            texture(kTexB, 16u, 8u);
        }

        // the display list pool and what a creation asks of its callees
        inline void seedLists()
        {
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, t197test::kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries, 0x400u, 0x80u);
            std::memset(mem(kEntries), 0, 0x40u);
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator);
            put32(kAllocator, 0x1234abcdu);
            put32(kAllocator + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kBlock, kBlock + 0x2000u};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
            put32(kRing, kRing);
            put32(kRing + 4u, kRing);
        }

        // every byte below the compared end (the stack lies above it)
        inline std::vector<uint8_t> memory()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + kCompared);
            return out;
        }

        struct Ran
        {
            std::vector<uint8_t> bytes;
            size_t calls;
        };
        inline Ran run(const std::function<void(World &)> &seed, const std::function<void(World &)> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            GA2T_CHECK(w.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
            seedDraw();
            seed(w);
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ::ga2::g_env.ctx = &w.env.ctx;
            stubs().seen.clear();
            body(w);
            return Ran{memory(), stubs().seen.size()};
        }
        inline Ran compare(const std::function<void(World &)> &seed, const std::function<void(World &)> &native,
                    const std::function<void(World &)> &model, int line)
        {
            const Ran got = run(seed, native);
            const Ran want = run(seed, model);
            size_t i = 0;
            while (i < kCompared && got.bytes[i] == want.bytes[i])
                ++i;
            if (i != kCompared)
                std::fprintf(stderr, "t216 draw line %d: first difference at %zx: got %02x want %02x\n", line, i,
                             got.bytes[i], want.bytes[i]);
            GA2T_CHECK(i == kCompared);
            if (got.calls != want.calls)
                std::fprintf(stderr, "t216 draw line %d: calls got %zu want %zu\n", line, got.calls, want.calls);
            GA2T_CHECK(got.calls == want.calls);
            return got;
        }
        inline uint32_t wordOf(const Ran &ran, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, ran.bytes.data() + at, 4u);
            return v;
        }

        // glyphs for every printable ASCII character
        inline void seedGlyphs()
        {
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA);
            put32(kData_Word_AsciiTexture_t196, kTexB);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
            t185test::seedStdout();
        }
        inline void str(uint32_t at, const char *s) { std::strcpy(reinterpret_cast<char *>(mem(at)), s); }
    }
}
GA2_END_DISC_NS
