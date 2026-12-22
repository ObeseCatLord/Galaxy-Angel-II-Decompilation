// t185: AxlClutMgrSetRasterUsed (C04670) on synthetic textures, rasters and a CLUT slot list.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t185_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t185test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kMatrix = 0x007f9640u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kMatrix = 0x00517180u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMatrix = 0x007fb2c0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMatrix = 0x00525a00u;
#else
        constexpr uint32_t kMatrix = 0x00518600u;
#endif
        constexpr uint32_t kTex = 0x00600000u, kImage = 0x00600100u, kClut = 0x00600200u, kSlots = 0x00601000u,
                           kOwner = 0x00600300u, kPacket = 0x00c00000u;
        constexpr uint64_t kOld = 0xfedcba9876543210ull;

        // a raster: +0 flags, +0x10 base pointer, +0x12 pages
        void raster(uint32_t at, uint32_t flags, uint32_t base, uint32_t pages)
        {
            std::memset(mem(at), 0, 0x40u);
            put32(at, flags);
            put16x(at + 0x10u, base);
            put16x(at + 0x12u, pages);
        }
        void texture(uint32_t flags, uint32_t clut, int32_t imageOffset, int32_t clutOffset)
        {
            std::memset(mem(kTex), 0, 0x80u);
            put64x(kTex, kOld);
            put8(kTex + 0x5au, flags);
            put32(kTex + 0x24u, kImage);
            put32(kTex + 0x28u, clut);
            put16x(kTex + 0x2cu, static_cast<uint32_t>(imageOffset));
            put16x(kTex + 0x2eu, static_cast<uint32_t>(clutOffset));
            putText(kTex + 0x34u, "tx");
        }
        uint64_t withImage(uint64_t tbp) { return (kOld & 0xffffffffffffc000ull) | tbp; }
        uint64_t withBoth(uint64_t tbp, uint64_t cbp) { return (kOld & 0xfff8001fffffc000ull) | tbp | (cbp << 37u); }

        void seed()
        {
            seedStdout();
            putText(kData_Str_LoadFail1_t180, "WARNING: ");
            putText(kData_Str_ClutUploadImage_t185, "image \"%s\" (%u)\n");
            putText(kData_Str_ClutUploadClut_t185, "clut \"%s\" (%u)\n");
            putText(kData_Str_ClutUploadBug_t185, "bug \"%s\" (%u)\n");
            putText(kData_Str_AssertFormat_t180, "ASSERT: %s:%u: %s: EXPR='%s'\n");
            putText(kData_Str_ClutFile_t180, "f");
            putText(kData_Str_ClutFunc_t180, "g");
            putText(kData_Str_ClutExpr_t180, "h");
            std::memset(mem(kData_StateBlock_7f8d20), 0, 0x70u);
            put32(kData_StateBlock_7f8d20 + 0x10u, kPacket);
            put32(kData_StateBlock_7f8d20 + 0x64u, kPacket);
        }
        // the block table of the reservations: with end - start >= pages there is room
        void reserveRoom(uint32_t start, uint32_t end)
        {
            const uint32_t table = kData_BlockTable_7f96e8;
            std::memset(mem(table), 0, 0x2010u);
            put16x(table + 0x2004u, 0u);
            put16x(table + 0x2008u, start);
            put16x(table + 0x200au, end);
            put16x(table + 0x200cu, start);
        }
        uint32_t slot(uint32_t i) { return kSlots + 0x10u * i; }
        // the manager: a ring of the slots 0..2 behind its head, slot array and base page
        void seedManager(uint32_t basePage)
        {
            const uint32_t head = kData_Obj_ClutMgr_t180;
            put32(head, slot(0));
            put32(head + 4u, slot(2));
            put32(head + 8u, kSlots);
            put32(head + 0xcu, basePage);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                put32(slot(i), i == 2u ? head : slot(i + 1u));
                put32(slot(i) + 4u, i == 0u ? head : slot(i - 1u));
                put32(slot(i) + 8u, 0x10u);
                put32(slot(i) + 0xcu, 0u);
            }
        }
        bool ring(std::initializer_list<uint32_t> order)
        {
            const uint32_t head = kData_Obj_ClutMgr_t180;
            uint32_t previous = head, node = get32(head);
            for (const uint32_t i : order)
            {
                if (node != slot(i) || get32(node + 4u) != previous)
                    return false;
                previous = node;
                node = get32(node);
            }
            return node == head && get32(head + 4u) == previous;
        }
    }

    int runW185RasterUsed()
    {
        const int before = counters().failures;
        EnvGuard guard;
        const auto use = [] { return AxlClutMgrSetRasterUsed(gptr<void>(kTex)); };
        const auto world = [&](const auto &body) {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seed();
            clearBreak(env);
            body(env);
            GA2T_CHECK(env.preserved());
        };

        // the render target and fixed flags
        for (const uint32_t flags : {0x14u, 0x18u, 0x1cu, 0x10u, 0x02u, 0x04u, 0x08u})
            world([&](Env &) {
                texture(flags, 0u, 0, 0);
                const uint32_t matrix = kMatrix;
                put32(matrix + 0x50u, 0x10u);
                put32(matrix + 0x70u, 0x300u);
                put32(matrix + 0x74u, 0x500u);
                GA2T_CHECK(use() == 1);
                const bool first = (flags & 0x14u) == 0x14u, second = !first && (flags & 0x18u) == 0x18u;
                const uint64_t bits = first ? 0x500u << 5u : second ? 0x300u << 5u : 0u;
                GA2T_CHECK(get64x(kTex) == (first || second ? withImage(bits) : kOld));
            });
        // an animated texture goes to C04669, which gives a resident one its block
        world([&](Env &) {
            texture(0u, 0u, 3, 0);
            put8(kTex + 0x5bu, 1u);
            raster(kImage, 0x4u, 0x100u, 1u);
            GA2T_CHECK(use() == 1);
            GA2T_CHECK(get64x(kTex) == withImage(0x103u));
        });
        // image only, resident: its base and the offset (negative offsets sign-extend into the upper bits)
        for (const int32_t offset : {0, 7, -0x200})
            world([&](Env &) {
                texture(0u, 0u, offset, 0);
                raster(kImage, 0x4u, 0x100u, 1u);
                GA2T_CHECK(use() == 1);
                const uint64_t tbp = static_cast<uint64_t>(static_cast<int64_t>(0x100 + offset));
                GA2T_CHECK(get64x(kTex) == ((kOld & 0xffffffffffffc000ull) | tbp));
                GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x64u) == kPacket && printed().empty());
            });
        // image only, not resident: reserved and uploaded, or the warning
        for (const bool room : {true, false})
            world([&](Env &) {
                texture(0u, 0u, 1, 0);
                raster(kImage, 0u, 0x100u, 2u);
                reserveRoom(3u, room ? 0x20u : 4u);
                GA2T_CHECK(use() == (room ? 1 : 0));
                if (room)
                {
                    GA2T_CHECK((get32(kImage) & 4u) != 0u && get16x(kImage + 0x10u) == (3u << 5u));
                    GA2T_CHECK(get64x(kTex) == withImage((3u << 5u) + 1u));
                    GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x64u) != kPacket && printed().empty());
                }
                else
                {
                    GA2T_CHECK(get64x(kTex) == kOld && get32(kImage) == 0u);
                    GA2T_CHECK(printed() == "WARNING: image \"tx\" (2)\n");
                }
            });
        // CLUT in a slot: the slot moves to the tail; a slot holding another raster asserts
        for (const bool mine : {true, false})
            for (const uint32_t index : {0u, 5u}) // (64 + 5 - 64) >> 2 = 1
                world([&](Env &env) {
                    texture(0u, kClut, 0, 2);
                    raster(kImage, 0x4u, 0x100u, 1u);
                    seedManager(2u);
                    raster(kClut, 0x10u, 0x40u + index, 1u);
                    const uint32_t n = index >> 2u;
                    put32(slot(n) + 0xcu, mine ? kClut : kImage);
                    GA2T_CHECK(use() == 1);
                    GA2T_CHECK(get64x(kTex) == withBoth(0x100u, 0x40u + index + 2u));
                    if (mine)
                    {
                        GA2T_CHECK(n == 0u ? ring({1u, 2u, 0u}) : ring({0u, 2u, 1u}));
                        GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
                    }
                    else
                    {
                        GA2T_CHECK(ring({0u, 1u, 2u}));
                        GA2T_CHECK(printed() == "ASSERT: f:192: g: EXPR='h'\n");
                        GA2T_CHECK(brokeAt(env, kAddr_AxlClutMgrSetRasterUsed + 0x180u));
                    }
                });
        // managed CLUT not in a slot: takes the oldest one (only uploaded)
        for (const bool evict : {false, true})
            world([&](Env &) {
                texture(0u, kClut, 0, -1);
                raster(kImage, 0x4u, 0x100u, 1u);
                raster(kClut, 0x20u, 0x7u, 1u);
                raster(kOwner, 0x1fu, 0u, 0u);
                seedManager(3u);
                if (evict)
                    put32(slot(0) + 0xcu, kOwner);
                reserveRoom(3u, 0x20u);
                GA2T_CHECK(use() == 1);
                GA2T_CHECK(ring({1u, 2u, 0u}));
                GA2T_CHECK(get32(slot(0) + 0xcu) == kClut && get32(slot(0) + 8u) == 0x11u);
                GA2T_CHECK(get32(kOwner) == (evict ? 0x0fu : 0x1fu));
                GA2T_CHECK(get32(kClut) == 0x30u && get16x(kClut + 0x10u) == (3u << 5u));
                GA2T_CHECK(get64x(kTex) == withBoth(0x100u, (3u << 5u) - 1u));
                GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x64u) != kPacket);
            });
        // unmanaged CLUT: resident, reserved, or the warning
        for (const uint32_t state : {0u, 1u, 2u})
            world([&](Env &) {
                texture(0u, kClut, 0, 0);
                raster(kImage, 0x4u, 0x100u, 1u);
                raster(kClut, state == 0u ? 0x8u : 0u, 0x200u, 6u);
                reserveRoom(3u, state == 1u ? 0x20u : 4u);
                GA2T_CHECK(use() == (state == 2u ? 0 : 1));
                if (state == 2u)
                    GA2T_CHECK(printed() == "WARNING: clut \"tx\" (6)\n" && get64x(kTex) == kOld);
                else
                    GA2T_CHECK(printed().empty() && get64x(kTex) == withBoth(0x100u, state == 0u ? 0x200u : 3u << 5u));
            });
        // the managed CLUT takes the block the image held: the image is no longer resident afterwards
        world([&](Env &) {
            texture(0u, kClut, 0, 0);
            raster(kImage, 0x10u, 0x100u, 2u);
            raster(kClut, 0x20u, 0x7u, 3u);
            seedManager(3u);
            put32(slot(0) + 0xcu, kImage);
            GA2T_CHECK(use() == 0);
            GA2T_CHECK(printed() == "WARNING: bug \"tx\" (5)\n" && get64x(kTex) == kOld);
        });
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185RasterUsed);
} // namespace tests
GA2_END_DISC_NS
