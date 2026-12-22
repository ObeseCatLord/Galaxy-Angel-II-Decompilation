// t180 tests: font tail call, Cg ring release, scream pool teardown, store image packet.
#include "w_t180_support.h"

#include "ga2/data_addr_wave_t173.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        void fontCases()
        {
            for (bool guest : {false, true})
                for (uint32_t refs : {5u, 0xffffffffu})
                {
                    World w;
                    put32(kData_Word_FontRefs_t173, refs);
                    const uint64_t r = invoke<&Common_RefFontTextureTail_C00285>(w.env, guest,
                                                                                 kAddr_Common_RefFontTextureTail_C00285);
                    GA2T_CHECK(r == kData_Word_FontRefs_t173 && get32(kData_Word_FontRefs_t173) == refs + 1u);
                    GA2T_CHECK(w.env.preserved());
                }
        }

        // A ring of `marks.size()` nodes headed by the list: '1' nodes carry bit 28 of +0x10 and stay.
        void ringCases()
        {
            const char *shapes[] = {"", "0", "1", "000", "100", "010", "001", "101", "111", "01101"};
            for (bool guest : {false, true})
                for (const char *shape : shapes)
                {
                    World w;
                    initCgPool();
                    const uint32_t list = kObj, n = static_cast<uint32_t>(std::strlen(shape));
                    for (uint32_t i = 0; i <= n; ++i)
                    {
                        const uint32_t self = i == 0u ? list : cgNode(i - 1u);
                        put32(self, i == n ? list : cgNode(i));
                        put32(self + 4u, i == 0u ? (n ? cgNode(n - 1u) : list) : (i == 1u ? list : cgNode(i - 2u)));
                        if (i != 0u)
                            put32(self + 0x10u, shape[i - 1u] == '1' ? 0x1fffffffu : 0xefffffffu);
                    }
                    invoke<&Common_ReleaseUnflaggedCgNodes_C00550>(w.env, guest, kAddr_Common_ReleaseUnflaggedCgNodes_C00550,
                                                                   gptr<void>(list));
                    std::vector<uint32_t> freed, kept;
                    for (uint32_t i = 0; i < n; ++i)
                        (shape[i] == '1' ? kept : freed).push_back(cgNode(i));
                    GA2T_CHECK(releasedCg() == freed);
                    uint32_t at = get32(list), before = list;
                    for (uint32_t node : kept)
                    {
                        GA2T_CHECK(at == node && get32(at + 4u) == before);
                        before = at;
                        at = get32(at);
                    }
                    GA2T_CHECK(at == list && get32(list + 4u) == before && w.env.preserved());
                }
            // a null next word ends the walk
            World w;
            initCgPool();
            put32(kObj, 0u);
            Common_ReleaseUnflaggedCgNodes_C00550(gptr<void>(kObj));
            GA2T_CHECK(releasedCg().empty());
        }

        void screamCases()
        {
            for (bool guest : {false, true})
                for (bool held : {false, true})
                {
                    World w;
                    initHeap();
                    const uint32_t pool = kData_Pool_Scream_t180, allocator = kObj, memory = kOther;
                    const uint32_t word = held ? block() : 0u;
                    put32(kData_Word_ScreamPoolBlock_t180, word);
                    put32(allocator, 0x80001234u);
                    put32(allocator + 8u, stubAddress(2));
                    for (uint32_t o = 0; o < 0x18u; o += 4u)
                        put32(pool + o, 0x11u * (o + 1u));
                    put32(pool, memory);
                    put32(pool + 0x14u, allocator);
                    const auto start = heapImage();
                    if (held)
                        (void)C00062(gptr<void>(word));
                    const auto expected = heapImage();
                    restoreHeap(start);
                    w.env.prepare();
                    invoke<&Common_DestroyScreamPool_C00918>(w.env, guest, kAddr_Common_DestroyScreamPool_C00918);
                    GA2T_CHECK(heapImage() == expected && (!held || expected != start));
                    GA2T_CHECK(get32(kData_Word_ScreamPoolBlock_t180) == 0u && get32(pool) == 0u);
                    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 2u && stubs().seen[0].a0 == sx(0x80001234u) &&
                               stubs().seen[0].a1 == memory && stubs().seen[0].a3 == 0x70u);
                    GA2T_CHECK(w.env.preserved());
                }
        }

        void storeImageCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCode = 0x00133fd8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCode = 0x00134698u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCode = 0x00134b90u;
#else
            constexpr uint32_t kCode = 0x00134a30u;
#endif
            for (bool guest : {false, true})
            {
                World w;
                const uint32_t scratch = kOther;
                const int16_t a[7] = {0x1234, -2, 0x13, -100, 77, 320, -5};
                const uint32_t words[3] = {0x89abcdefu, 0x01234567u, 0xfedcba98u};
                // the reference: the same image built in a scratch block over the same background
                std::memset(mem(scratch), 0xcd, 0x80u);
                (void)sceGsSetDefStoreImage(gptr<void>(scratch), a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
                for (uint32_t i = 0; i < 3u; ++i)
                    put32(scratch + 0x70u + 4u * i, words[i]);
                openPacket();
                std::memset(mem(kStack - 0x200u), 0xcd, 0x200u);
                w.env.prepare();
                if (guest)
                {
                    for (unsigned i = 0; i < 7u; ++i)
                        set(w.env.ctx, 4u + i, static_cast<uint64_t>(static_cast<int64_t>(a[i])));
                    set(w.env.ctx, 11u, sx(words[0]));
                    put32(kStack, words[1]);
                    put32(kStack + 8u, words[2]);
                    w.env.ctx.pc = kAddr_Common_AddStoreImage_C00943;
                    ::ga2::abi::callin<&Common_AddStoreImage_C00943, 0u>(::ga2::g_arena, &w.env.ctx, &w.env.scope.runtime);
                }
                else
                    Common_AddStoreImage_C00943(a[0], a[1], a[2], a[3], a[4], a[5], a[6], words[0], words[1], words[2]);
                GA2T_CHECK(std::memcmp(mem(kPacket + 0x10u), mem(scratch), 0x80u) == 0);
                GA2T_CHECK(get32(kPacket + 0x90u) == 0x80u && get32(kPacket + 0x94u) == kCode && get32(kPacket + 0x98u) == 0u);
                GA2T_CHECK(packetBase() == kPacket + 0xa0u && w.env.preserved());
            }
        }
    }

    int runW180Common()
    {
        const int before = counters().failures;
        fontCases();
        ringCases();
        screamCases();
        storeImageCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW180Common);
}
GA2_END_DISC_NS
