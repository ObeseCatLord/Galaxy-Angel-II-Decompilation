// t220 test support: a comparison of a native with a model that calls the same callees with values worked out by hand,
// and the draw state those callees need (packet, video memory tables, texture pool, textures, ASCII glyphs).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t220.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t213_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t220test
{
    using namespace t183test;

    constexpr uint32_t kDrawBuffer = 0x00a80000u, kTexA = 0x00700000u, kTexB = 0x00701000u;
    constexpr uint32_t kCompared = 0x01f00000u; // the stack lies above

    inline void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
    inline float getF(uint32_t at) { return floatOf(get32(at)); }
    inline uint64_t wide(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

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
        // the descriptor word of kTexA: 2^7 by 2^6 texels
        put64(kTexA, (uint64_t{7u} << 26) | (uint64_t{6u} << 30) | 0x123u);
        put16(kData_AxlBss - 0x2cc0u, 0x6c00u);
        put16(kData_AxlBss - 0x2cc0u + 4u, 0x7200u);
        // libvu0's sine polynomial (read by sceVu0RotMatrix*; an ordinary run does not load the program's data)
        constexpr uint32_t coefficients[4] = {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u};
        for (uint32_t i = 0; i < 4u; ++i)
            put32(kData_Vu0SinCoefs + 4u * i, coefficients[i]);
        for (uint32_t code = 0x20u; code < 0x7fu; ++code)
        {
            const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
            put32(slot, code - 0x30u);
            put32(slot + 4u, code);
            put32(slot + 8u, code - 0x2fu);
        }
        put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
        put32(kData_Word_GlyphTexture_t196, kTexA);
        put32(kData_Word_AsciiTexture_t196, kTexB);
        put32(kData_Word_AsciiTextureSeen_t196, 0u);
    }

    struct Ran
    {
        std::vector<uint8_t> bytes;
    };
    inline uint32_t wordOf(const Ran &ran, uint32_t at)
    {
        uint32_t v;
        std::memcpy(&v, ran.bytes.data() + at, 4u);
        return v;
    }
    // The stack is left as the run made it, so a test can read the native's frame after `run`.
    inline Ran run(const std::function<void(World &)> &seed, const std::function<void(World &)> &body)
    {
        World w;
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        seedDraw();
        seed(w);
        w.env.prepare();
        w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        ::ga2::g_env.ctx = &w.env.ctx;
        std::memset(mem(kStack - 0x1000u), 0, 0x1100u);
        body(w);
        return Ran{std::vector<uint8_t>(mem(0u), mem(0u) + kCompared)};
    }
    // `run` for the beams: their primitives go through the renderer's function table, which t213's world provides (an open
    // chunk, stubs for the renderer's functions and a handler that reports room).
    inline Ran runBeam(const std::function<void()> &seed, const std::function<void(Env &)> &body)
    {
        t181test::Fixture f;
        GA2T_CHECK(f.env.ok);
        if (!f.env.ok)
            return Ran{std::vector<uint8_t>(kCompared)};
        GA2T_CHECK(f.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        t213test::seedDraw();
        texture(kTexA, 64u, 32u);
        texture(kTexB, 16u, 8u);
        seed();
        f.env.prepare();
        f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        ::ga2::g_env.ctx = &f.env.ctx;
        std::memset(mem(kStack - 0x1000u), 0, 0x1100u);
        body(f.env);
        return Ran{std::vector<uint8_t>(mem(0u), mem(0u) + kCompared)};
    }
    inline void expectSame(const Ran &got, const Ran &want, int line, int which)
    {
        size_t i = 0;
        while (i < kCompared && got.bytes[i] == want.bytes[i])
            ++i;
        if (i != kCompared)
            std::fprintf(stderr, "t220 line %d case %d: first difference at %zx: got %02x want %02x\n", line, which, i,
                         got.bytes[i], want.bytes[i]);
        GA2T_CHECK(i == kCompared);
    }
}
GA2_END_DISC_NS
