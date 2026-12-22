// t180 tests: the deferred state restore, texture release, AxlAddMatrix and the renderer tail calls.
#include "w_t180_support.h"

#include "ga2/data_addr_wave_t172.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kTexPool = 0x00680000u, kSlotPool = 0x00690000u, kLinks = 0x006a0000u;

        void stateCases()
        {
            for (bool guest : {false, true})
                for (uint32_t flags : {0u, 2u, 3u, 1u, 0xfffffff5u})
                {
                    World w;
                    openPacket();
                    const uint32_t state = kData_Obj_PktState_t180;
                    put32(state, flags);
                    put64(state + 0x70u, 0x1111111122222222ull);
                    put64(state + 0x78u, 0x3333333344444444ull);
                    put32(state + 0x64u, kPacket);
                    put32(kData_DeferredPacket_t171, 0u);
                    const uint64_t r = invoke<&Axl_EndDeferredState_C04603>(w.env, guest, kAddr_Axl_EndDeferredState_C04603);
                    const bool act = (flags & 1u) != 0u && (flags & 2u) == 0u;
                    if (act)
                    {
                        GA2T_CHECK(r == kPacket && get32(state) == (flags & ~1u));
                        GA2T_CHECK(get64(state + 0x60u) == 0x1111111122222222ull && get64(state + 0x68u) == 0x3333333344444444ull);
                    }
                    else
                        GA2T_CHECK(r == 0u && get32(state) == flags && get32(state + 0x64u) == kPacket && get32(state + 0x60u) == 0u);
                    GA2T_CHECK(w.env.preserved());
                }
            // with a deferred record the finish runs first: the returned word is the packet cursor after it
            for (bool guest : {false, true})
            {
                World w;
                openPacket();
                const uint32_t state = kData_Obj_PktState_t180, record = kPacket - 0x100u;
                put32(state, 1u);
                put32(kData_DeferredPacket_t171, record);
                put32(Axl_GetObjectPtr().addr, 0u);
                put32(kData_Obj_7fb780_t171, kObj);
                put32(kObj + 0x74u, stubAddress(2));
                stubs().results[2] = {6u};
                put64(state + 0x70u, 0xaaaaaaaabbbbbbbbull);
                const uint64_t r = invoke<&Axl_EndDeferredState_C04603>(w.env, guest, kAddr_Axl_EndDeferredState_C04603);
                GA2T_CHECK(r == kPacket + 0x10u + 24u && get32(kData_DeferredPacket_t171) == 0u);
                GA2T_CHECK(get64(state + 0x60u) == 0xaaaaaaaabbbbbbbbull && get32(state) == 0u && w.env.preserved());
            }
        }

        // --- textures -------------------------------------------------------------------------------------------------------
        void initPools()
        {
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_Textures_t180), kTexPool, 0x80 * 8, 0x80);
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_TexSlots_t180), kSlotPool, 0x40 * 8, 0x40);
        }
        // a linked texture from the pool, with its own two neighbour cells
        uint32_t texture(uint32_t i, uint8_t flags, int32_t references)
        {
            const uint32_t t = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_Textures_t180)).addr;
            std::memset(mem(t), 0, 0x80u);
            put32(t + 0x1cu, kLinks + 0x20u * i);
            put32(t + 0x20u, kLinks + 0x20u * i + 0x10u);
            put32(t + 0x18u, static_cast<uint32_t>(references));
            mem(t + 0x5au)[0] = flags;
            return t;
        }
        bool unlinked(uint32_t i)
        {
            return get32(kLinks + 0x20u * i + 0x10u) == kLinks + 0x20u * i && get32(kLinks + 0x20u * i + 4u) == kLinks + 0x20u * i + 0x10u;
        }
        uint32_t poolFree(uint32_t pool) { return get32(pool + 0xcu); }

        void textureCases()
        {
            for (bool guest : {false, true})
            {
                const auto release = [guest](World &w, uint32_t t) {
                    return invoke<&Axl_ReleaseTexture_C04692>(w.env, guest, kAddr_Axl_ReleaseTexture_C04692, gptr<void>(t));
                };
                { // references remain
                    World w;
                    initPools();
                    const uint32_t t = texture(0, 1u, 3);
                    const uint32_t free = poolFree(kData_Pool_Textures_t180);
                    GA2T_CHECK(release(w, t) == 2u && get32(t + 0x18u) == 2u && !unlinked(0));
                    GA2T_CHECK(poolFree(kData_Pool_Textures_t180) == free && w.env.preserved());
                }
                for (uint8_t flags : {0x00, 0x01, 0x20, 0x21})
                    for (bool rasters : {false, true})
                    { // the last reference
                        World w;
                        initPools();
                        const uint32_t t = texture(0, flags, 1);
                        const uint32_t table = kData_BlockTable_7f96e8;
                        put16(table + 0x2004u, 0u);
                        put16(table + 0x2008u, 16u);
                        put32(table + 0x34u, 4u);
                        put16(table + 0x3au, 1u);
                        put32(table + 0x3cu, 0x7777u);
                        put64(t, 0xffffffffffffc060ull); // low 14 bits: 0x60, block 3
                        if (rasters)
                        {
                            put32(kObj + 4u, 2u);
                            put32(kObj + 0x104u, 5u);
                            put32(t + 0x24u, kObj);
                            put32(t + 0x28u, kObj + 0x100u);
                        }
                        const uint32_t free = poolFree(kData_Pool_Textures_t180);
                        GA2T_CHECK(release(w, t) == 0u && get32(t + 0x18u) == 0u);
                        GA2T_CHECK(unlinked(0));
                        GA2T_CHECK(get32(table + 0x3cu) == ((flags & 0x20u) ? 0u : 0x7777u));
                        GA2T_CHECK(!rasters || (get32(kObj + 4u) == 1u && get32(kObj + 0x104u) == 4u));
                        GA2T_CHECK(poolFree(kData_Pool_Textures_t180) == free + ((flags & 1u) ? 1u : 0u));
                        GA2T_CHECK(w.lastBreak() == 0u && w.env.preserved());
                    }
                for (int32_t references : {0, -3, static_cast<int32_t>(0x80000000u)})
                { // not referenced: message, break, the count comes back
                    World w;
                    initPools();
                    const uint32_t t = texture(0, 1u, references);
                    text(kData_Str_AssertFormat_t180, "%s %d %s %s|");
                    text(kData_Str_TexBanner_t180, "in %s|");
                    text(kData_Str_TexDestroyName_t180, "destroy");
                    text(kData_Str_TexRefFmt_t180, "name=%s ref=%d|");
                    text(kData_Str_TexFile_t180, "tex.c");
                    text(kData_Str_TexExpr_t180, "expr");
                    text(t + 0x34u, "abcdefghijklmnopqrstuvwxyz0123456789"); // cut at 0x20
                    const uint64_t r = release(w, t);
                    GA2T_CHECK(r == sx(static_cast<uint32_t>(references)) && get32(t + 0x18u) == static_cast<uint32_t>(references));
                    GA2T_CHECK(w.lastBreak() == kAddr_Axl_ReleaseTexture_C04692 + 0x90u && !unlinked(0));
                    GA2T_CHECK(printed(w, "in destroy|name=abcdefghijklmnopqrstuvwxyz012345 ref="));
                    GA2T_CHECK(printed(w, "tex.c 3412 destroy expr|") && w.env.preserved());
                }
            }
        }

        void frameCases()
        {
            for (bool guest : {false, true})
                for (uint32_t count : {0u, 1u, 3u})
                {
                    World w;
                    initPools();
                    const uint32_t t = texture(0, 0u, 1);
                    const uint32_t array = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_TexSlots_t180)).addr;
                    uint32_t frames[3];
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        frames[i] = texture(1u + i, 1u, 1);
                        put32(array + 4u * i, frames[i]);
                    }
                    put32(t + 0x30u, array);
                    mem(t + 0x5bu)[0] = static_cast<uint8_t>(count);
                    const uint32_t free = poolFree(kData_Pool_Textures_t180), slots = poolFree(kData_Pool_TexSlots_t180);
                    const uint64_t r = invoke<&Axl_ReleaseTextureFrames_C04710>(w.env, guest, kAddr_Axl_ReleaseTextureFrames_C04710,
                                                                                gptr<void>(t));
                    GA2T_CHECK(r == (count ? 1u : 0u));
                    GA2T_CHECK(get32(t + 0x30u) == (count ? 0u : array) && mem(t + 0x5bu)[0] == 0u);
                    GA2T_CHECK(poolFree(kData_Pool_TexSlots_t180) == slots + (count ? 1u : 0u));
                    GA2T_CHECK(poolFree(kData_Pool_Textures_t180) == free + count);
                    for (uint32_t i = 0; i < 3u; ++i)
                        GA2T_CHECK(unlinked(1u + i) == (i < count));
                    GA2T_CHECK(w.env.preserved());
                }
        }

        // --- AxlAddMatrix ------------------------------------------------------------------------------------------------
        void matrixCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kFormat = 0x002eb410u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kFormat = 0x00308bb0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kFormat = 0x002ed0b0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFormat = 0x00317420u;
#else
            constexpr uint32_t kFormat = 0x0030a040u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBreak = 0x1a4u;
            const char *const line = "line 423";
#else
            constexpr uint32_t kBreak = 0x1acu;
            const char *const line = "line 424";
#endif
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kKeep = 0xfffffffcu;
#else
            constexpr uint32_t kKeep = 0xffffffecu;
#endif
            const uint32_t state = kData_Obj_MatrixState_t180, matrix = kOther;
            // a rotation by 90 degrees about z with a translation
            const float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 3, -5, 7, 1};
            const float inverseRow[4] = {5, 3, -7, 1};
            for (bool guest : {false, true})
                for (uint64_t id : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{3}, uint64_t{4}, uint64_t{0x100000000ull},
                                    uint64_t{0x100000001ull}, ~uint64_t{0}})
                {
                    World w;
                    openPacket();
                    for (uint32_t i = 0; i < 16u; ++i)
                        putFloat(matrix + 4u * i, m[i]);
                    for (uint32_t o = 0; o < 0x240u; o += 4u)
                        put32(state + o, 0xffffffffu);
                    text(kFormat, "file %s line %d %s %s");
                    invoke<&AxlAddMatrix>(w.env, guest, kAddr_AxlAddMatrix, id, gptr<float>(matrix));
                    const uint32_t slot = id == 1u ? 0x10u : id == 0u ? 0x50u : id == 2u ? 0x150u : id == 3u ? 0x190u : 0u;
                    for (uint32_t at : {0x10u, 0x50u, 0x150u, 0x190u})
                        GA2T_CHECK((std::memcmp(mem(state + at), mem(matrix), 0x40u) == 0) == (at == slot));
                    GA2T_CHECK(get32(state) == (id == 1u ? kKeep : 0xffffffffu));
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(id == 0u ? isFloat(state + 0x230u + 4u * i, inverseRow[i]) : get32(state + 0x230u + 4u * i) == 0xffffffffu);
                    if (id > 3u)
                        GA2T_CHECK(w.lastBreak() == kAddr_AxlAddMatrix + kBreak && printed(w, line) && packetBase() == kPacket);
                    else
                        GA2T_CHECK(w.lastBreak() == 0u && packetBase() > kPacket);
                    GA2T_CHECK(w.env.preserved());
                }
        }

        // --- tail calls ----------------------------------------------------------------------------------------------------
        void tailCases()
        {
            for (bool guest : {false, true})
            {
                { // parameter 7: eight doublewords
                    World w;
                    openPacket();
                    for (uint32_t i = 0; i < 8u; ++i)
                        put64(kOther + 8u * i, 0x0102030405060708ull * (i + 1u));
                    const uint64_t r = invoke<&Axl_SetRenderParam7_C04746>(w.env, guest, kAddr_Axl_SetRenderParam7_C04746,
                                                                           uint64_t{0xffffffff00000000ull | kOther});
                    GA2T_CHECK(r == 1u && std::memcmp(mem(kData_Param_7fba60_t171 + 0x10u), mem(kOther), 0x40u) == 0);
                    GA2T_CHECK(packetBase() > kPacket && w.env.preserved());
                }
                { // parameter 8: the same effect as the callee with id 8
                    World w;
                    openPacket();
                    putFloat(kOther, 1.0f);
                    putFloat(kOther + 4u, 2.0f);
                    putFloat(kOther + 8u, 3.0f);
                    for (uint32_t i = 0; i < 4u; ++i)
                        putFloat(kData_InverseSource_t171 + 20u * i, 2.0f);
                    const uint32_t block = kData_Param_7fba30_t171;
                    const std::vector<uint8_t> start(mem(block), mem(block) + 0x30u);
                    (void)Axl_SetRenderParam_C04723(8u, kOther);
                    const std::vector<uint8_t> expected(mem(block), mem(block) + 0x30u);
                    const uint32_t end = packetBase();
                    std::memcpy(mem(block), start.data(), start.size());
                    openPacket();
                    w.env.prepare();
                    const uint64_t r = invoke<&Axl_SetRenderParam8_C04748>(w.env, guest, kAddr_Axl_SetRenderParam8_C04748,
                                                                           uint64_t{kOther});
                    GA2T_CHECK(r == 1u && std::vector<uint8_t>(mem(block), mem(block) + 0x30u) == expected && expected != start);
                    GA2T_CHECK(packetBase() == end && w.env.preserved());
                }
                { // record copy
                    World w;
                    openPacket();
                    for (uint32_t i = 0; i < 0x40u; ++i)
                        mem(kData_Pkt_2cf4a0_t172 + i)[0] = static_cast<uint8_t>(i + 1u);
                    const uint64_t r = invoke<&Axl_CopyRecordTail_C04798>(w.env, guest, kAddr_Axl_CopyRecordTail_C04798);
                    GA2T_CHECK(r != 0u && std::memcmp(mem(static_cast<uint32_t>(r)), mem(kData_Pkt_2cf4a0_t172), 0x40u) == 0);
                    GA2T_CHECK(w.env.preserved());
                }
            }
        }
    }

    int runW180Axl()
    {
        const int before = counters().failures;
        stateCases();
        textureCases();
        frameCases();
        matrixCases();
        tailCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW180Axl);
}
GA2_END_DISC_NS
