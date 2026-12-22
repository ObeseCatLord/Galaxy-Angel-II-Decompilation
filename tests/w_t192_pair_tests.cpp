// t192 tests: C04713, the texture states of a pair of textures (the truth table of what is set).
#include "ga2/data_addr_n4_a.h"
#include "w_t180_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kA192 = 0x00680000u, kB192 = 0x00680100u, kRasters192 = 0x00690000u, kCluts192 = 0x006a0000u,
                           kSlots192 = 0x006b0000u;

        // 0: a frame buffer texture; 1: resident raster, no CLUT; 2: resident raster and CLUT; 3: resident raster, a CLUT
        // that cannot be loaded; 4: a raster that cannot be loaded
        void image192(uint32_t at, bool resident)
        {
            std::memset(mem(at), 0, 0x40u);
            put32(at, resident ? 4u : 0u);
            put32(at + 8u, 0x20u);
            put16(at + 0x10u, 0x111u);
            put16(at + 0x12u, resident ? 1u : 40u);
            put32(at + 0x18u, kOther);
        }
        void texture192(uint32_t t, uint32_t i, int kind)
        {
            const uint32_t raster = kRasters192 + 0x40u * i, clut = kCluts192 + 0x40u * i;
            image192(raster, kind != 4);
            image192(clut, kind != 3);
            std::memset(mem(t), 0, 0x80u);
            put64(t, 0x0000000012345000ull + i * 0x100u);
            put64(t + 0x10u, 0x7000u + i);
            put32(t + 0x24u, raster);
            put32(t + 0x28u, kind == 2 || kind == 3 ? clut : 0u);
            mem(t + 0x5au)[0] = kind == 0 ? 2u : 0u;
        }
        void scene192()
        {
            openPacket();
            // a packet is open with the cursor at its start
            put32(kData_StateBlock_7f8d20 + 0x60u + 8u, kPacket);
            put32(kData_StateBlock_7f8d20 + 0x60u + 0xcu, kPacket);
            const uint32_t table = kData_SlotTable_t171;
            std::memset(mem(table), 0, 0x2010u);
            put16(table + 0x2008u, 0u);
            put16(table + 0x200au, 16u);
            put16(table + 0x200cu, 2u);
            const uint32_t head = kData_Obj_ClutMgr_t180;
            put32(head, kSlots192);
            put32(head + 4u, kSlots192);
            put32(head + 8u, kSlots192);
            put32(head + 0xcu, 0x40u);
            put32(kSlots192, head);
            put32(kSlots192 + 4u, head);
            std::memset(mem(kPacket), 0xee, 0x100u);
        }

        // one plain texture state packet at `p` of the texture at t in context ctx
        bool state192(uint32_t p, uint32_t ctx, uint32_t t)
        {
            uint64_t tex0 = get64(t), tex1 = 0u, clamp = 0u;
            if (ctx == 0u) // flags 0xf, filter 1, function 2, cc 1
            {
                tex0 = (tex0 & ~(0x18ull << 32)) | (2ull << 35) | (1ull << 34);
                tex1 = 0x60u;
                clamp = 0x1111u;
            }
            else // flags 0xb, filter 5, function 3, cc not applied
            {
                tex0 = (tex0 & ~(0x18ull << 32)) | (3ull << 35);
                tex1 = 0x160u;
                clamp = 0x2222u;
            }
            return quad(p, 0xeu, 0x1000000000008004ull) && quad(p + 0x10u, 0x3fu, 0u) && quad(p + 0x20u, ctx + 0x14u, tex1) &&
                   quad(p + 0x30u, ctx + 6u, tex0) && quad(p + 0x40u, ctx + 8u, clamp);
        }

        uint64_t run192(World &w, bool guest, uint64_t texture0, uint64_t texture1)
        {
            w.env.prepare();
            R5900Context &c = w.env.ctx;
            if (!guest)
            {
                c.pc = 0x00400100u;
                return static_cast<uint64_t>(static_cast<int64_t>(Axl_SetTexturePairState_C04713(
                    texture0, 0xfu, 1u, 2u, 1u, 0x1111u, texture1, 0xbu, 5u, 3u, 0u, 0x2222u)));
            }
            const uint64_t registers[8] = {texture0, 0xfu, 1u, 2u, 1u, 0x1111u, texture1, 0xbu};
            for (unsigned i = 0; i < 8u; ++i)
                set(c, 4u + i, registers[i]);
            const uint64_t stacked[4] = {5u, 3u, 0u, 0x2222u};
            for (unsigned i = 0; i < 4u; ++i)
                put64(kStack + 8u * i, stacked[i]);
            c.pc = kAddr_Axl_SetTexturePairState_C04713;
            ::ga2::abi::callin<&Axl_SetTexturePairState_C04713, 0u>(::ga2::g_arena, &c, &w.env.scope.runtime);
            return get(c, 2u);
        }
    }

    int runW192Pair()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {false, true})
        {
            { // neither
                World w;
                scene192();
                GA2T_CHECK(run192(w, guest, 0u, 0u) == 0u && get32(kPacket) == 0xeeeeeeeeu && w.env.preserved());
            }
            for (const uint32_t which : {0u, 1u}) // one texture
                for (int kind = 0; kind < 5; ++kind)
                {
                    World w;
                    scene192();
                    const uint32_t t = which ? kB192 : kA192;
                    texture192(t, which, kind);
                    const uint64_t whole = 0xffffffff00000000ull | t;
                    const uint64_t got = run192(w, guest, which ? 0u : whole, which ? whole : 0u);
                    // making it current fails when the raster or the CLUT cannot be loaded
                    const bool usable = kind < 3;
                    GA2T_CHECK(got == (usable ? 1u : 0u));
                    if (usable)
                        GA2T_CHECK(state192(kPacket, which, t) && get32(kPacket + 0x50u) == 0xeeeeeeeeu);
                    else
                        GA2T_CHECK(get32(kPacket) == 0xeeeeeeeeu);
                    GA2T_CHECK(w.env.preserved());
                }
            for (int a = 0; a < 5; ++a) // both
                for (int b = 0; b < 5; ++b)
                {
                    World w;
                    scene192();
                    texture192(kA192, 0u, a);
                    texture192(kB192, 1u, b);
                    const uint64_t got = run192(w, guest, kA192, kB192);
                    const bool setA = a < 3, setB = b < 3;
                    GA2T_CHECK(got == (setA && setB ? 1u : 0u));
                    uint32_t p = kPacket;
                    if (setA)
                    {
                        GA2T_CHECK(state192(p, 0u, kA192));
                        p += 0x50u;
                    }
                    if (setB)
                    {
                        GA2T_CHECK(state192(p, 1u, kB192));
                        p += 0x50u;
                    }
                    GA2T_CHECK(get32(p) == 0xeeeeeeeeu);
                    GA2T_CHECK(w.env.preserved());
                }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW192Pair);
}
GA2_END_DISC_NS
