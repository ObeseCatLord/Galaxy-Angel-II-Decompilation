// t180 tests: C04669, making a pair of textures usable.
#include "w_t180_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t180test;

    namespace
    {
        constexpr uint32_t kA = 0x00680000u, kB = 0x00680100u, kFrames = 0x00680800u, kFrameList = 0x00681000u,
                           kRasters = 0x00690000u, kCluts = 0x006a0000u, kSlots = 0x006b0000u, kOwners = 0x006c0000u,
                           kPageBase = 0x40u;
    // the table C04654 / C04655 read: flags word +0x50, selector +0x88, the two numbers +0x70 / +0x74
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kNumbers = 0x007f9640u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kNumbers = 0x00517180u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kNumbers = 0x007fb2c0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kNumbers = 0x00525a00u;
#else
        constexpr uint32_t kNumbers = 0x00518600u;
#endif

        uint32_t raster(uint32_t i) { return kRasters + 0x40u * i; }
        uint32_t clut(uint32_t i) { return kCluts + 0x40u * i; }
        uint32_t node(uint32_t i) { return kSlots + 0x10u * i; }

        // a raster or clut the loader takes: one slot, a 0x20 byte image
        void image(uint32_t at, uint32_t flags = 0u, uint16_t slots = 1u)
        {
            std::memset(mem(at), 0, 0x40u);
            put32(at, flags);
            put32(at + 8u, 0x20u);
            put16(at + 0x10u, 0x1111u);
            put16(at + 0x12u, slots);
            put32(at + 0x18u, kOther);
        }
        void makeTexture(uint32_t t, uint8_t flags, uint32_t r, uint32_t c, int16_t x = 0, int16_t y = 0)
        {
            std::memset(mem(t), 0, 0x80u);
            put64(t, 0xffffffffffffffffull);
            put32(t + 0x24u, r);
            put32(t + 0x28u, c);
            put16(t + 0x2cu, static_cast<uint16_t>(x));
            put16(t + 0x2eu, static_cast<uint16_t>(y));
            mem(t + 0x5au)[0] = flags;
        }
        std::vector<uint32_t> ring()
        {
            std::vector<uint32_t> out;
            for (uint32_t at = get32(kData_Obj_ClutMgr_t180), i = 0; at != kData_Obj_ClutMgr_t180 && i < 8u; at = get32(at), ++i)
            {
                out.push_back((at - kSlots) / 0x10u);
                GA2T_CHECK(get32(get32(at) + 4u) == at);
            }
            return out;
        }

        struct Scene
        {
            World w;
            Scene()
            {
                openPacket();
                const uint32_t table = kData_SlotTable_t171;
                std::memset(mem(table), 0, 0x2010u);
                put16(table + 0x2008u, 0u);
                put16(table + 0x200au, 16u);
                put16(table + 0x200cu, 2u);
                const uint32_t head = kData_Obj_ClutMgr_t180;
                put32(head, node(0));
                put32(head + 4u, node(3));
                put32(head + 8u, kSlots);
                put32(head + 0xcu, kPageBase);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(node(i), i == 3u ? head : node(i + 1u));
                    put32(node(i) + 4u, i == 0u ? head : node(i - 1u));
                    put32(node(i) + 8u, 0x100u * (i + 1u));
                    put32(node(i) + 0xcu, 0u);
                }
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    image(raster(i));
                    image(clut(i));
                }
                const uint32_t matrix = kNumbers;
                put32(matrix + 0x50u, 0u);
                put32(matrix + 0x88u, 0u);
                put32(matrix + 0x70u, 3u);
                put32(matrix + 0x74u, 5u);
                text(kData_Str_LoadFail1_t180, "fail one|");
                text(kData_Str_LoadFail2_t180, "fail two|");
                text(kData_Str_AssertFormat_t180, "%s %d %s %s|");
                text(kData_Str_ClutFile_t180, "clut.c");
                text(kData_Str_ClutFunc_t180, "used");
                text(kData_Str_ClutExpr_t180, "expr");
            }
            uint64_t run(bool guest, uint64_t a, uint64_t b)
            {
                w.env.prepare();
                return invoke<&Axl_UseTexturePair_C04669>(w.env, guest, kAddr_Axl_UseTexturePair_C04669, a, b);
            }
        };
        // the n-th raster the loader allocated (from slot 2 up)
        uint16_t blockOf(uint32_t n) { return static_cast<uint16_t>((2u + n) << 5); }
        bool loadedAs(uint32_t at, uint32_t n) { return get16(at + 0x10u) == blockOf(n) && (get32(at) & 4u) != 0u; }
        uint64_t blocks(uint64_t old, int32_t low, int32_t high)
        {
            return (old & 0xfff8001fffffc000ull) | static_cast<uint64_t>(static_cast<int64_t>(low)) |
                   (static_cast<uint64_t>(static_cast<int64_t>(high)) << 37);
        }

        void listCases()
        {
            for (bool guest : {false, true})
            {
                { // nothing
                    Scene s;
                    GA2T_CHECK(s.run(guest, 0u, 0u) == 1u && packetBase() == kPacket && s.w.env.preserved());
                }
                // a: a clut to load (kind 1), a managed clut (2), none (0); b likewise
                for (int ka = -1; ka < 3; ++ka)
                    for (int kb = -1; kb < 3; ++kb)
                    {
                        Scene s;
                        uint32_t next = 0u, managed = 0u;
                        uint32_t list[4] = {};
                        const auto clutFor = [&](int kind, uint32_t i) {
                            if (kind == 2)
                                put32(clut(i), 0x20u);
                            return kind == 0 ? 0u : clut(i);
                        };
                        if (ka >= 0)
                            makeTexture(kA, 1u, raster(0), clutFor(ka, 0), 3, 5);
                        if (kb >= 0)
                            makeTexture(kB, 0u, raster(1), clutFor(kb, 1), -3000, 7);
                        const int kinds[2] = {ka, kb};
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            if (kinds[i] < 0)
                                continue;
                            list[2u * i] = next++;
                            if (kinds[i] == 1)
                                list[2u * i + 1u] = next++;
                        }
                        const uint64_t r = s.run(guest, ka >= 0 ? 0xffffffff00000000ull | kA : 0u, kb >= 0 ? kB : 0u);
                        GA2T_CHECK(r == 1u);
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            const uint32_t t = i ? kB : kA;
                            if (kinds[i] < 0)
                                continue;
                            GA2T_CHECK(loadedAs(raster(i), list[2u * i]));
                            const int32_t x = i ? -3000 : 3, y = i ? 7 : 5;
                            const int32_t low = blockOf(list[2u * i]) + x;
                            if (kinds[i] == 0)
                            {
                                GA2T_CHECK(get64(t) == ((0xffffffffffffffffull & ~uint64_t{0x3fffu}) |
                                                        static_cast<uint64_t>(static_cast<int64_t>(low))));
                                continue;
                            }
                            uint32_t number;
                            if (kinds[i] == 1)
                            {
                                GA2T_CHECK(loadedAs(clut(i), list[2u * i + 1u]));
                                number = blockOf(list[2u * i + 1u]);
                            }
                            else
                            {
                                number = (kPageBase << 5) + 4u * managed;
                                GA2T_CHECK(get16(clut(i) + 0x10u) == number && get32(clut(i)) == 0x30u);
                                GA2T_CHECK(get32(node(managed) + 0xcu) == clut(i) && get32(node(managed) + 8u) == (0x100u * (managed + 1u) | 1u));
                                ++managed;
                            }
                            GA2T_CHECK(get64(t) == blocks(0xffffffffffffffffull, low, static_cast<int32_t>(number) + y));
                        }
                        const std::vector<uint32_t> order = managed == 0u ? std::vector<uint32_t>{0, 1, 2, 3}
                                                            : managed == 1u ? std::vector<uint32_t>{1, 2, 3, 0}
                                                                            : std::vector<uint32_t>{2, 3, 0, 1};
                        GA2T_CHECK(ring() == order);
                        GA2T_CHECK(s.w.lastBreak() == 0u && s.w.env.preserved());
                    }
            }
        }

        void managerCases()
        {
            for (bool guest : {false, true})
            {
                { // the former owner of the taken slot loses bit 4
                    Scene s;
                    put32(kOwners, 0xffffffffu);
                    put32(node(0) + 0xcu, kOwners);
                    put32(clut(0), 0x20u);
                    makeTexture(kA, 0u, raster(0), clut(0));
                    GA2T_CHECK(s.run(guest, kA, 0u) == 1u);
                    GA2T_CHECK(get32(kOwners) == 0xffffffefu && get32(node(0) + 0xcu) == clut(0));
                }
                // resident cluts: blocks base*32 + d; d / 4 truncates toward zero
                for (int32_t d : {0, -3, 8, 11, 12})
                {
                    Scene s;
                    const uint32_t slot = d < 0 ? 0u : static_cast<uint32_t>(d / 4);
                    put32(clut(0), 0x30u);
                    put16(clut(0) + 0x10u, static_cast<uint16_t>((kPageBase << 5) + d));
                    put32(node(slot) + 0xcu, clut(0));
                    makeTexture(kA, 0u, raster(0), clut(0), 0, 1);
                    const uint32_t before = static_cast<uint32_t>((kPageBase << 5) + d);
                    GA2T_CHECK(s.run(guest, kA, 0u) == 1u && s.w.lastBreak() == 0u);
                    std::vector<uint32_t> order;
                    for (uint32_t i = 0; i < 4u; ++i)
                        if (i != slot)
                            order.push_back(i);
                    order.push_back(slot);
                    GA2T_CHECK(ring() == order && get16(clut(0) + 0x10u) == before && get32(node(slot) + 8u) == 0x100u * (slot + 1u));
                    GA2T_CHECK(get64(kA) == blocks(~uint64_t{0}, blockOf(0), static_cast<int32_t>(before) + 1));
                }
                { // the slot does not hold the clut: assertion, then the next clut is still placed
                    Scene s;
                    put32(clut(0), 0x30u);
                    put16(clut(0) + 0x10u, static_cast<uint16_t>((kPageBase << 5) + 4));
                    put32(clut(1), 0x20u);
                    makeTexture(kA, 0u, raster(0), clut(0));
                    makeTexture(kB, 0u, raster(1), clut(1));
                    GA2T_CHECK(s.run(guest, kA, kB) == 1u);
                    GA2T_CHECK(s.w.lastBreak() == kAddr_Axl_UseTexturePair_C04669 + 0x4d8u && printed(s.w, "clut.c 192 used expr|"));
                    GA2T_CHECK((ring() == std::vector<uint32_t>{1, 2, 3, 0}) && get32(node(0) + 0xcu) == clut(1));
                    GA2T_CHECK(s.w.env.preserved());
                }
                { // a short load: messages, result 0, the block numbers are stored anyway
                    Scene s;
                    image(raster(1), 0u, 40u);
                    makeTexture(kA, 0u, raster(0), 0u);
                    makeTexture(kB, 0u, raster(1), 0u);
                    GA2T_CHECK(s.run(guest, kA, kB) == 0u && printed(s.w, "fail one|fail two|"));
                    GA2T_CHECK((get64(kB) & 0x3fffu) == 0u && (get64(kA) & 0x3fffu) == blockOf(0));
                    GA2T_CHECK(s.w.env.preserved());
                }
            }
        }

        // flags with bits 1..3 set: the texture loads nothing; with bit 4 it gets a block number
        void numberedCases()
        {
            for (bool guest : {false, true})
                for (uint8_t flags : {0x02, 0x04, 0x08, 0x12, 0x14, 0x16, 0x18, 0x1c}) // bit 4 alone (0x10) is a plain texture
                    for (uint32_t word : {3u, 0x04000001u, 0x08000001u})
                    {
                        Scene s;
                        put32(kNumbers + 0x70u, word);
                        makeTexture(kA, flags, raster(0), 0u);
                        makeTexture(kB, flags, raster(1), 0u);
                        put64(kB, 0x123456789abcdef0ull);
                        GA2T_CHECK(s.run(guest, kA, kB) == 1u && packetBase() == kPacket);
                        const bool first = (flags & 0x14u) == 0x14u;
                        const bool second = !first && (flags & 0x18u) == 0x18u;
                        const uint64_t number = static_cast<uint32_t>((first ? word : 5u) << 5);
                        const uint64_t a = ~uint64_t{0}, b = 0x123456789abcdef0ull;
                        GA2T_CHECK(get64(kA) == (first || second ? (a & ~uint64_t{0x3fffu}) | number : a));
                        GA2T_CHECK(get64(kB) == (first || second ? (b & ~uint64_t{0x3fffu}) | number : b));
                        GA2T_CHECK(s.w.env.preserved());
                    }
        }

        void frameCases()
        {
            for (bool guest : {false, true})
                for (uint64_t mode : {uint64_t{0x80u | 0x14u}, uint64_t{0x80u | 0x08u}, uint64_t{0x1c0u | 0x1cu},
                                      uint64_t{0x40u | 0x14u}, uint64_t{0x80u}, uint64_t{0xffffffffffffff80ull | 0x0cu}})
                    for (uint32_t count : {0u, 3u})
                    {
                        Scene s;
                        // both textures are numbered themselves (no block number: bit 4 clear); frames: plain, numbered, plain
                        const uint32_t depth = static_cast<uint32_t>((mode & 0x1c0u) >> 6);
                        uint32_t limit = static_cast<uint32_t>((mode & 0x1cu) >> 2);
                        limit = limit < count ? limit : count;
                        const uint32_t used = depth >= 2u ? limit : 0u;
                        for (uint32_t side = 0; side < 2u; ++side)
                        {
                            const uint32_t t = side ? kB : kA, list = kFrameList + 0x40u * side;
                            makeTexture(t, 2u, 0u, 0u);
                            put64(t + 8u, mode);
                            put32(t + 0x30u, list);
                            mem(t + 0x5bu)[0] = static_cast<uint8_t>(count);
                            for (uint32_t i = 0; i < 3u; ++i)
                            {
                                const uint32_t frame = kFrames + 0x80u * (3u * side + i);
                                makeTexture(frame, i == 1u ? 0x14u : 0u, raster(3u * side + i), 0u);
                                put32(list + 4u * i, frame);
                            }
                        }
                        GA2T_CHECK(s.run(guest, kA, kB) == 1u);
                        uint32_t n = 0u;
                        for (uint32_t side = 0; side < 2u; ++side)
                            for (uint32_t i = 0; i < 3u; ++i)
                            {
                                const uint32_t r = raster(3u * side + i), frame = kFrames + 0x80u * (3u * side + i);
                                if (i != 1u && i < used)
                                    GA2T_CHECK(loadedAs(r, n++));
                                else
                                    GA2T_CHECK(get16(r + 0x10u) == 0x1111u);
                                GA2T_CHECK(get64(frame) == (i == 1u && i < used ? (~uint64_t{0x3fffu} | (3u << 5)) : ~uint64_t{0}));
                            }
                        GA2T_CHECK(get64(kA) == ~uint64_t{0} && s.w.env.preserved());
                    }
            // a plain texture with frames: the frames follow the pair's own entries
            Scene s;
            makeTexture(kA, 0u, raster(0), 0u);
            makeTexture(kB, 0u, raster(1), 0u);
            put64(kA + 8u, 0x84u);
            put32(kA + 0x30u, kFrameList);
            mem(kA + 0x5bu)[0] = 1u;
            makeTexture(kFrames, 0u, raster(2), 0u);
            put32(kFrameList, kFrames);
            GA2T_CHECK(s.run(false, kA, kB) == 1u);
            GA2T_CHECK(loadedAs(raster(0), 0) && loadedAs(raster(1), 1) && loadedAs(raster(2), 2));
        }
    }

    int runW180Clut()
    {
        const int before = counters().failures;
        listCases();
        managerCases();
        numberedCases();
        frameCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW180Clut);
}
GA2_END_DISC_NS
