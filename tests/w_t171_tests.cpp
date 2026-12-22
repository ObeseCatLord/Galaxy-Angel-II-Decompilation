// t171 tests: the fixed pool pair, the packet builders, the scissor register, the clump update and the parameter packets.
#include "w_t171_support.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t171test;

    namespace
    {
        uint64_t g_t0, g_t1;
        void readT(unsigned, R5900Context *ctx)
        {
            g_t0 = get(*ctx, 8u);
            g_t1 = get(*ctx, 9u);
        }

        // --- C04823, C04824 ---------------------------------------------------------------------------------------------
        void poolCases()
        {
            for (bool guest : {false, true})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                const uint32_t pool = kObj, record = kObj + 0x100u;
                put32(record, 0x12345678u);
                put32(record + 4u, stubAddress(0));
                put32(record + 8u, stubAddress(1));
                stubs().effect = &readT;
                stubs().results[0] = {kMem};
                invoke<&Axl_FixedMemPoolCreate>(w.env, guest, kAddr_Axl_FixedMemPoolCreate, gptr<void>(pool), gptr<void>(record),
                                                0x20, 3);
                GA2T_CHECK(stubs().seen.size() == 1u);
                const Seen s = stubs().seen[0];
                GA2T_CHECK(s.a0 == 0x12345678u && s.a1 == 0x60u && s.a2 == 0x10u && s.a3 == kData_Str_PoolName_t171);
                GA2T_CHECK(g_t0 == kData_Str_PoolFile_t171 && g_t1 == 0x61u);
                GA2T_CHECK(get32(pool) == kMem && get32(pool + 4u) == 0x20u && get32(pool + 8u) == 3u && get32(pool + 0xcu) == 3u);
                GA2T_CHECK(get32(pool + 0x10u) == kMem + 0x40u && get32(pool + 0x14u) == record);
                GA2T_CHECK(w.env.preserved());

                w.env.prepare();
                stubs().seen.clear();
                put32(pool + 0x10u, 0x55u);
                invoke<&Axl_FixedMemPoolDestroy>(w.env, guest, kAddr_Axl_FixedMemPoolDestroy, gptr<void>(pool));
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 1u);
                const Seen d = stubs().seen[0];
                GA2T_CHECK(d.a0 == 0x12345678u && d.a1 == kMem && d.a2 == kData_Str_PoolFile_t171 && d.a3 == 0x70u);
                GA2T_CHECK(get32(pool) == 0u && get32(pool + 4u) == 0u && get32(pool + 8u) == 0u && get32(pool + 0xcu) == 0u &&
                           get32(pool + 0x14u) == 0u && get32(pool + 0x10u) == 0x55u);
                GA2T_CHECK(w.env.preserved());

                // no memory, then no allocator: only the clearing
                for (unsigned which = 0; which < 2u; ++which)
                {
                    stubs().seen.clear();
                    put32(pool, which == 0u ? 0u : kMem);
                    put32(pool + 0x14u, which == 0u ? record : 0u);
                    put32(pool + 8u, 9u);
                    invoke<&Axl_FixedMemPoolDestroy>(w.env, guest, kAddr_Axl_FixedMemPoolDestroy, gptr<void>(pool));
                    GA2T_CHECK(stubs().seen.empty() && get32(pool) == 0u && get32(pool + 8u) == 0u && get32(pool + 0x14u) == 0u);
                }
            }
        }

        // --- C04599 -----------------------------------------------------------------------------------------------------
        void dataPacketCases()
        {
            for (bool guest : {false, true})
            {
                World w;
                openPacket();
                for (uint32_t i = 0; i < 32u; ++i)
                    mem(kMem + i)[0] = static_cast<uint8_t>(i + 1u);
                invoke<&Axl_AddDataPacket_C04599>(w.env, guest, kAddr_Axl_AddDataPacket_C04599, 0x11u,
                                                  gptr<const void>(kMem), uint64_t{20u}, 0x22u);
                GA2T_CHECK(quad(kPacket, 0u, (uint64_t{kPacket + 0x40u} << 32) | 0xa0000000u));
                GA2T_CHECK(std::memcmp(mem(kPacket + 0x10u), mem(kMem), 20u) == 0 && mem(kPacket + 0x10u)[20] == 0u);
                GA2T_CHECK(get32(kPacket + 0x30u) == 32u && get32(kPacket + 0x34u) == 0x11u && get32(kPacket + 0x38u) == 0x22u &&
                           get32(kPacket + 0x3cu) == 0u);
                GA2T_CHECK(packetBase() == kPacket + 0x40u && w.lastBreak() == 0u && w.env.preserved());

                // size 0: no copy
                openPacket(kOther);
                invoke<&Axl_AddDataPacket_C04599>(w.env, guest, kAddr_Axl_AddDataPacket_C04599, 0x33u,
                                                  gptr<const void>(kMem), uint64_t{0u}, 0x44u);
                GA2T_CHECK(get32(kOther + 0x10u) == 0u && get32(kOther + 0x14u) == 0x33u && get32(kOther + 0x18u) == 0x44u);
                GA2T_CHECK(quad(kOther, 0u, (uint64_t{kOther + 0x20u} << 32) | 0xa0000000u) && packetBase() == kOther + 0x20u);

                // no buffer: the inlined setter's assertion, then the store all the same
                text(kData_Str_PacketAssertFormat_fp, "A%s:%d");
                openPacket(0u);
                invoke<&Axl_AddDataPacket_C04599>(w.env, guest, kAddr_Axl_AddDataPacket_C04599, 0u, gptr<const void>(kMem),
                                                  uint64_t{0u}, 0u);
                GA2T_CHECK(w.lastBreak() == kAddr_Axl_AddDataPacket_C04599 + 0xc8u && packetBase() == 0x20u);
            }
        }

        // --- C04735 -----------------------------------------------------------------------------------------------------
        void flushObjectCases()
        {
            for (bool guest : {false, true})
            {
                World w;
                const uint32_t object = kObj, current = kObj + 0x100u, given = kObj + 0x200u;
                put32(kData_Obj_7fb780_t171, current);
                put32(current + 0x24u, stubAddress(0));
                put32(given + 0x24u, stubAddress(1));
                put32(0x24u, stubAddress(2));
                openPacket();
                // +0x14 == 0: nothing
                uint64_t r = invoke<&Axl_FlushObjectPacket_C04735>(w.env, guest, kAddr_Axl_FlushObjectPacket_C04735,
                                                                   gptr<void>(object), uint64_t{0u});
                GA2T_CHECK(r == 0u && stubs().seen.empty() && packetBase() == kPacket);

                const uint64_t renderers[3] = {0u, given, 0x100000000ull};
                for (unsigned i = 0; i < 3u; ++i)
                {
                    stubs().reset();
                    stubs().results[i] = {0x100000005ull};
                    openPacket();
                    put32(kData_Obj_7fb780_t171 + 0x48u, 7u);
                    put32(object + 0x10u, 3u);
                    put32(object + 0x14u, 4u);
                    r = invoke<&Axl_FlushObjectPacket_C04735>(w.env, guest, kAddr_Axl_FlushObjectPacket_C04735,
                                                              gptr<void>(object), renderers[i]);
                    GA2T_CHECK(r == 0x100000005ull);
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == i);
                    GA2T_CHECK(stubs().seen[0].a0 == object && stubs().seen[0].a1 == kPacket && stubs().seen[0].a2 == 7u);
                    GA2T_CHECK(packetBase() == kPacket + 20u && get32(kData_Obj_7fb780_t171 + 0x48u) == 1u);
                    GA2T_CHECK(get32(object + 0x10u) == 0u && get32(object + 0x14u) == 0u && w.env.preserved());
                }
            }
        }

        // --- C04842 -----------------------------------------------------------------------------------------------------
        void deferredCases()
        {
            for (bool guest : {false, true})
            {
                for (uint32_t record : {kPacket - 0x100u, kPacket + 0x100u})
                {
                    World w;
                    const uint32_t object = kObj;
                    openPacket();
                    invoke<&Axl_FinishDeferredPacket_C04842>(w.env, guest, kAddr_Axl_FinishDeferredPacket_C04842);
                    GA2T_CHECK(packetBase() == kPacket && get64(kPacket) == 0u && stubs().seen.empty());

                    put32(kData_DeferredPacket_t171, record);
                    put32(kData_DeferredPacket_t171 + 4u, 0x1234u);
                    put32(kData_DeferredPacket_t171 + 8u, 0x5678u);
                    put32(Axl_GetObjectPtr().addr, 0u);
                    put32(kData_Obj_7fb780_t171, object);
                    GA2T_CHECK(Axl_GetObjectPtr().addr == object);
                    put32(object + 4u, 0xabcd0123u);
                    put32(object + 0x74u, stubAddress(2));
                    stubs().results[2] = {6u};
                    invoke<&Axl_FinishDeferredPacket_C04842>(w.env, guest, kAddr_Axl_FinishDeferredPacket_C04842);
                    GA2T_CHECK(quad(kPacket, 0u, 0x60000000u));
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == kPacket + 0x10u && stubs().seen[0].a1 == 0x1234u &&
                               stubs().seen[0].a2 == 0u);
                    GA2T_CHECK(packetBase() == kPacket + 0x10u + 24u);
                    const int32_t distance = record < kPacket ? static_cast<int32_t>(0x100u + 0x10u - 0x20u) / 4 : -(0x100 + 0x10) / 4;
                    GA2T_CHECK(get32(record + 8u) == 0xabcd0123u && get32(record + 0xcu) == static_cast<uint32_t>(distance) &&
                               get32(record + 0x10u) == 6u);
                    GA2T_CHECK(get32(kData_DeferredPacket_t171) == 0u && get32(kData_DeferredPacket_t171 + 4u) == 0u &&
                               get32(kData_DeferredPacket_t171 + 8u) == 0u && w.env.preserved());
                }
            }
        }

        // --- C04953 -----------------------------------------------------------------------------------------------------
        void tex2Cases()
        {
            for (bool guest : {false, true})
            {
                for (uint64_t flag : {uint64_t{0u}, uint64_t{1u}, uint64_t{0x100000000ull}})
                {
                    World w;
                    openPacket();
                    const uint32_t p = kData_Tex2Packet_t171;
                    put16(p, 4u); // five quadwords
                    put32(p + 0x40u, 0xdddddddd);
                    put32(p + 0x44u, 0xeeeeeeee);
                    const uint64_t r = invoke<&Axl_SubmitTex2Regs_C04953>(w.env, guest, kAddr_Axl_SubmitTex2Regs_C04953,
                                                                          uint64_t{0x1111222233334444ull},
                                                                          uint64_t{0x5555666677778888ull}, flag, 2.5f);
                    GA2T_CHECK(r == 1u);
                    GA2T_CHECK(quad(p + 0x20u, 0x16u, 0x1111222233334444ull) && quad(p + 0x30u, 0x17u, 0x5555666677778888ull));
                    GA2T_CHECK(get32(p + 0x40u) == (flag != 0u ? floatBitsOf(2.5f) : 0u));
                    GA2T_CHECK(get32(p + 0x44u) == (flag != 0u ? 0u : 0x8000u));
                    GA2T_CHECK(std::memcmp(mem(kPacket), mem(p), 0x50u) == 0 && packetBase() == kPacket + 0x50u && w.env.preserved());
                }
            }
        }

        // --- C04660 -----------------------------------------------------------------------------------------------------
        void rectCases()
        {
            for (bool guest : {false, true})
            {
                for (unsigned flags = 0; flags < 4u; ++flags)
                {
                    World w;
                    openPacket();
                    const uint32_t shadow = Axl_AddrOf_7f8e10().addr;
                    const uint64_t v[6] = {0x9999999980001111ull, 0xffffffff22223333ull, 0x1010101010101010ull,
                                           0x2020202020202020ull, 0x3030303030303030ull, 0xa0a0a0a0a0a0a0a0ull};
                    const uint32_t off[6] = {0u, 0x10u, 0x40u, 0x20u, 0x30u, 0xa0u};
                    for (unsigned i = 0; i < 6u; ++i)
                        put64(shadow + off[i], v[i]);
                    const uint32_t flagA = flags & 1u, flagB = flags >> 1;
                    if (guest)
                    {
                        const uint64_t regs[8] = {5u, 6u, 100u, 40u, 0x111u, 0x222u, 0x333u, 0x444u};
                        for (unsigned i = 0; i < 8u; ++i)
                            set(w.env.ctx, 4u + i, regs[i]);
                        put64(kStack, 7u);
                        put64(kStack + 8u, flagA);
                        put64(kStack + 16u, flagB);
                        w.env.ctx.pc = kAddr_Axl_DrawRectSprite_C04660;
                        ::ga2::abi::callin<&Axl_DrawRectSprite_C04660, 0u>(::ga2::g_arena, &w.env.ctx, &w.env.scope.runtime);
                    }
                    else
                        Axl_DrawRectSprite_C04660(5, 6, 100, 40, 0x111u, 0x222u, 0x333u, 0x444u, 7u, flagA, flagB);
                    if (flags == 0u)
                    {
                        GA2T_CHECK(packetBase() == kPacket && get64(kPacket + 0x10u) == 0u);
                        continue;
                    }
                    const int32_t n = Axl_BuildRectSpritePacket(kOther, 5, 6, 100, 40, 0x11u, 0x22u, 0x33u, 0x44u, 7u, flagA, flagB);
                    const uint32_t bytes = static_cast<uint32_t>(n) << 4;
                    GA2T_CHECK(n > 0 && std::memcmp(mem(kPacket + 0x40u), mem(kOther), bytes) == 0);
                    GA2T_CHECK(quad(kPacket + 0x10u, 0xeu, 0x1000000000008002ull));
                    GA2T_CHECK(quad(kPacket + 0x20u, 0x4cu, 0x80001111u));
                    GA2T_CHECK(quad(kPacket + 0x30u, 0x4eu, 0xfffffffe22223333ull));
                    const uint32_t tail = kPacket + 0x40u + bytes;
                    const uint64_t reg[6] = {0x4cu, 0x4eu, 0x47u, 0x18u, 0x40u, 0x45u};
                    GA2T_CHECK(quad(tail, 0xeu, 0x1000000000008006ull));
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(quad(tail + 0x10u * (i + 1u), reg[i], v[i]));
                    const uint32_t end = tail + 0x70u;
                    const uint32_t qwc = ((end - kPacket) >> 4) - 1u;
                    GA2T_CHECK(quad(kPacket, (uint64_t{qwc | 0x50000000u} << 32) | 0x11000000u, qwc | 0x10000000u));
                    GA2T_CHECK(packetBase() == end && w.env.preserved());
                }
            }
        }

        // --- C04635 -----------------------------------------------------------------------------------------------------
        void scissorCases()
        {
            for (bool guest : {false, true})
            {
                for (uint64_t ctx : {uint64_t{0u}, uint64_t{1u}, uint64_t{2u}, uint64_t{0x100000000ull}})
                {
                    World w;
                    openPacket();
                    const uint64_t r = invoke<&Gs_SetScissor>(w.env, guest, kAddr_Gs_SetScissor, ctx, 0x00000012u, 0x00000345u,
                                                              0x00000067u, 0x00012389u);
                    if (ctx < 2u)
                    {
                        const uint64_t value = 0x2389006703450012ull;
                        const uint32_t n = static_cast<uint32_t>(ctx);
                        GA2T_CHECK(r == 1u && get64(kData_RegShadow_t171 + 0x50u * n) == value);
                        GA2T_CHECK(get64(kPacket + 0x20u) == value && get64(kPacket + 0x28u) == 0x40u + n);
                    }
                    else
                        GA2T_CHECK(r == 0u && get64(kData_RegShadow_t171) == 0u && get64(kPacket + 0x20u) == 0u);
                    GA2T_CHECK(w.env.preserved());
                }
            }
        }

        // --- C04856 -----------------------------------------------------------------------------------------------------
        using Matrix = float[4][4]; // rows as stored
        void putMatrix(uint32_t at, const Matrix &m)
        {
            for (unsigned r = 0; r < 4u; ++r)
                for (unsigned c = 0; c < 4u; ++c)
                    putFloat(at + 0x10u * r + 4u * c, m[r][c]);
        }
        // out row r = sum over k of local[r][k] * parent row k
        void times(const Matrix &parent, const Matrix &local, Matrix &out)
        {
            for (unsigned r = 0; r < 4u; ++r)
                for (unsigned c = 0; c < 4u; ++c)
                {
                    float s = 0.0f;
                    for (unsigned k = 0; k < 4u; ++k)
                        s += local[r][k] * parent[k][c];
                    out[r][c] = s;
                }
        }
        bool isMatrix(uint32_t at, const Matrix &m)
        {
            bool good = true;
            for (unsigned r = 0; r < 4u; ++r)
                for (unsigned c = 0; c < 4u; ++c)
                    good = good && isFloat(at + 0x10u * r + 4u * c, m[r][c]);
            return good;
        }
        void fill(Matrix &m, int seed)
        {
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c)
                    m[r][c] = static_cast<float>((seed + 3 * r + 5 * c) % 7 - 3);
        }

        void clumpCases()
        {
            for (bool guest : {false, true})
            {
                for (bool null : {false, true})
                {
                    World w;
                    const uint32_t clump = null ? 0u : kObj, matrix = kMem;
                    const uint32_t first = kOther, second = kOther + 0x100u, child = kOther + 0x200u;
                    const uint32_t plugin0 = kMem + 0x100u, plugin1 = kMem + 0x200u;
                    text(kData_Str_ClumpFmt_t171, "assert %s %d");
                    text(kData_Str_ClumpFile_t171, "clump.c");
                    put32(clump + 0xcu, first);
                    put32(first + 0x18u, second);
                    put32(first + 0x20u, child);
                    Matrix world, a, b, c, ab, bb, abc;
                    fill(world, 1);
                    fill(a, 2);
                    fill(b, 4);
                    fill(c, 6);
                    putMatrix(matrix, world);
                    putMatrix(first + 0x30u, a);
                    putMatrix(second + 0x30u, b);
                    putMatrix(child + 0x30u, c);
                    put32(kData_PlugInTable_7fb788 - 4u, 2u);
                    put32(kData_PlugInTable_7fb788, plugin0);
                    put32(kData_PlugInTable_7fb788 + 4u, plugin1);
                    put32(plugin0 + 0x60u, stubAddress(0));
                    put32(plugin1 + 0x60u, 0u);
                    const uint64_t r = invoke<&AxlClumpUpdateFrame>(w.env, guest, kAddr_AxlClumpUpdateFrame, gptr<void>(clump),
                                                                    gptr<float>(matrix));
                    times(world, a, ab);
                    times(world, b, bb);
                    times(ab, c, abc);
                    GA2T_CHECK(r == 1u && isMatrix(first + 0x70u, ab) && isMatrix(second + 0x70u, bb) && isMatrix(child + 0x70u, abc));
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == clump && stubs().seen[0].a1 == matrix);
                    if (null)
                    {
                        GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpUpdateFrame + 0x48u);
                        GA2T_CHECK(printed(w, GA2_FAMILY_IS(A) ? "assert clump.c 1349" : "assert clump.c 1352"));
                    }
                    else
                        GA2T_CHECK(w.lastBreak() == 0u);
                    GA2T_CHECK(w.env.preserved());
                }
            }
        }

        // --- C04723 -----------------------------------------------------------------------------------------------------
        void paramCases()
        {
            const uint32_t data = kMem;
            for (bool guest : {false, true})
            {
                // the copy cases: packet, bytes copied to +0x10
                const struct
                {
                    uint64_t id;
                    uint32_t packet, bytes;
                } copies[] = {{1u, kData_Param_7fb7d0_t171, 0x40u}, {2u, kData_Param_7fb9d0_t171, 0x10u},
                              {3u, kData_Param_7fb910_t171, 0x40u}, {4u, kData_Param_7fb970_t171, 0x40u},
                              {6u, kData_Param_7fba00_t171, 0x10u}, {7u, kData_Param_7fba60_t171, 0x40u}};
                for (const auto &c : copies)
                {
                    World w;
                    openPacket();
                    for (uint32_t i = 0; i < 0x50u; ++i)
                        mem(data + i)[0] = static_cast<uint8_t>(i + 3u);
                    const uint32_t total = c.bytes + 0x10u;
                    put16(c.packet, static_cast<uint16_t>((total >> 4) - 1u));
                    put32(kData_Obj_7fb780_t171 + 0x48u, 5u);
                    const uint64_t r = invoke<&Axl_SetRenderParam_C04723>(w.env, guest, kAddr_Axl_SetRenderParam_C04723, c.id,
                                                                          uint64_t{data});
                    GA2T_CHECK(r == 1u && get32(kData_Obj_7fb780_t171 + 0x48u) == 0u);
                    GA2T_CHECK(std::memcmp(mem(c.packet + 0x10u), mem(data), c.bytes) == 0);
                    GA2T_CHECK(std::memcmp(mem(kPacket), mem(c.packet), total) == 0 && packetBase() == kPacket + total);
                    GA2T_CHECK(w.env.preserved());
                }
                { // id 8: the point through the inverse of a translation
                    World w;
                    openPacket();
                    Matrix t = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {10, 20, 30, 1}};
                    putMatrix(kData_InverseSource_t171, t);
                    putFloat(data, 1.0f);
                    putFloat(data + 4u, 2.0f);
                    putFloat(data + 8u, 3.0f);
                    putFloat(data + 12u, 99.0f);
                    put16(kData_Param_7fba30_t171, 1u);
                    const uint64_t r = invoke<&Axl_SetRenderParam_C04723>(w.env, guest, kAddr_Axl_SetRenderParam_C04723,
                                                                          uint64_t{8u}, uint64_t{data});
                    const uint32_t out = kData_Param_7fba30_t171 + 0x10u;
                    GA2T_CHECK(r == 1u && isFloat(out, -9.0f) && isFloat(out + 4u, -18.0f) && isFloat(out + 8u, -27.0f) &&
                               isFloat(out + 12u, 1.0f));
                    GA2T_CHECK(packetBase() == kPacket + 0x20u && w.env.preserved());
                }
                { // id 0
                    World w;
                    openPacket();
                    const uint32_t view = kData_ViewMatrices_t171, packet = kData_Param_7fb830_t171;
                    Matrix first, second, d, out1, out2;
                    fill(first, 2);
                    fill(second, 5);
                    fill(d, 3);
                    putMatrix(view, first);
                    putMatrix(view + 0x40u, second);
                    putMatrix(data, d);
                    for (uint32_t i = 0; i < 0x40u; ++i)
                        mem(view + 0x80u + i)[0] = static_cast<uint8_t>(i + 7u);
                    for (uint32_t i = 0; i < 0x10u; ++i)
                        mem(view + 0x190u + i)[0] = static_cast<uint8_t>(i + 9u);
                    put16(packet, 0xcu); // 0xd0 bytes
                    put16(kData_Param_7fba00_t171, 1u);
                    const uint64_t r = invoke<&Axl_SetRenderParam_C04723>(w.env, guest, kAddr_Axl_SetRenderParam_C04723,
                                                                          uint64_t{0u}, uint64_t{data});
                    times(first, d, out1);
                    times(second, d, out2);
                    GA2T_CHECK(r == 1u && isMatrix(packet + 0x10u, out1) && isMatrix(packet + 0x50u, out2));
                    GA2T_CHECK(std::memcmp(mem(packet + 0x90u), mem(view + 0x80u), 0x40u) == 0);
                    GA2T_CHECK(std::memcmp(mem(kData_Param_7fba00_t171 + 0x10u), mem(view + 0x190u), 0x10u) == 0);
                    GA2T_CHECK(std::memcmp(mem(kPacket), mem(packet), 0xd0u) == 0);
                    GA2T_CHECK(std::memcmp(mem(kPacket + 0xd0u), mem(kData_Param_7fba00_t171), 0x20u) == 0);
                    GA2T_CHECK(packetBase() == kPacket + 0xf0u && w.env.preserved());
                }
                for (uint64_t id : {uint64_t{5u}, uint64_t{9u}, uint64_t{0x100000001ull}, ~uint64_t{0u}})
                {
                    World w;
                    openPacket();
                    put32(kData_Obj_7fb780_t171, kObj);
                    put32(kObj + 0x28u, stubAddress(3));
                    put32(kData_Obj_7fb780_t171 + 0x48u, 5u);
                    stubs().results[3] = {0x1234567890ull};
                    const uint64_t r = invoke<&Axl_SetRenderParam_C04723>(w.env, guest, kAddr_Axl_SetRenderParam_C04723, id,
                                                                          uint64_t{0x200000040ull});
                    const uint64_t upper = (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x800000u : 0x520000u;
                    GA2T_CHECK(r == 0x1234567890ull && stubs().seen.size() == 1u);
                    GA2T_CHECK(stubs().seen[0].a0 == id && stubs().seen[0].a1 == 0x200000040ull &&
                               stubs().seen[0].a2 == 0x200000040ull && stubs().seen[0].a3 == upper);
                    GA2T_CHECK(get32(kData_Obj_7fb780_t171 + 0x48u) == 0u && packetBase() == kPacket && w.env.preserved());
                }
            }
        }
    } // namespace

    int runW171Packets()
    {
        const int before = counters().failures;
        poolCases();
        dataPacketCases();
        flushObjectCases();
        deferredCases();
        tex2Cases();
        rectCases();
        scissorCases();
        clumpCases();
        paramCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW171Packets);
}
GA2_END_DISC_NS
