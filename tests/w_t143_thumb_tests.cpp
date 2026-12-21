// t143: art-free test of C04168 (thumbnail index image builder). The callees (the colour quantiser C00979 on a seeded default heap,
// the palette mapper C00981 and the palette permutation C00984) are the real natives; the expected memory comes from calling them by
// hand in the listing's order on an identical image with the arguments the listing builds (a0..a3 and t0/t1 routed to the three
// calls). The frame words the listing stores are checked against their expected values.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t136.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSrcImg = 0x00b00000u, kDstImg = 0x00b10000u, kPalOut = 0x00b20000u, kHeapBlock = 0x00c00000u,
                           kRefPal = 0x00b30000u, kRefStructs = 0x00b31000u;
        constexpr uint32_t kHeapBlockSize = 0x40000u;

        void compareHandler(uint8_t *arena, R5900Context *c, PS2Runtime *rt)
        {
            ::ga2::abi::callin<&Common_CompareRecordWords_C00985, 0u>(arena, c, rt);
        }
        struct CompareScope
        {
            PS2Runtime &runtime;
            PS2Runtime::RecompiledFunction old{};
            bool had;
            explicit CompareScope(PS2Runtime &rt) : runtime(rt)
            {
                had = rt.hasFunction(kAddr_Common_CompareRecordWords_C00985);
                if (had)
                    old = rt.lookupFunction(kAddr_Common_CompareRecordWords_C00985);
                GA2T_CHECK(rt.registerFunction(kAddr_Common_CompareRecordWords_C00985, &compareHandler));
            }
            ~CompareScope() { runtime.registerFunction(kAddr_Common_CompareRecordWords_C00985, old); }
        };

        struct Scene
        {
            int64_t mode;
            int64_t width;
            int32_t height;
            std::vector<uint32_t> pixels; // mode 0: words; mode 1: 24 bit values stored as three bytes
        };

        void prime(const Scene &s)
        {
            seedHeap(kData_Heap_C00979, kHeapBlock, kHeapBlockSize);
            std::memset(mem(kSrcImg), 0x00, 0x1000u);
            std::memset(mem(kDstImg), 0x5A, 0x4000u);
            std::memset(mem(kPalOut), 0xA5, 0x400u);
            std::memset(mem(kRefPal), 0x3C, 0x400u);
            std::memset(mem(kStack - 0x470u + 0x10u), 0x3C, 0x400u); // the palette the native builds in its frame
            for (size_t i = 0; i < s.pixels.size(); ++i)
            {
                if (s.mode == 0)
                    put32(kSrcImg + static_cast<uint32_t>(i) * 4u, s.pixels[i]);
                else
                    for (unsigned b = 0; b < 3; ++b)
                        mem(kSrcImg)[i * 3u + b] = static_cast<uint8_t>(s.pixels[i] >> (8u * b));
            }
        }

        std::vector<uint8_t> collect()
        {
            std::vector<uint8_t> v = std::vector<uint8_t>(mem(kSrcImg), mem(kSrcImg) + 0x1000u);
            const auto dst = std::vector<uint8_t>(mem(kDstImg), mem(kDstImg) + 0x4000u);
            const auto pal = std::vector<uint8_t>(mem(kPalOut), mem(kPalOut) + 0x400u);
            v.insert(v.end(), dst.begin(), dst.end());
            v.insert(v.end(), pal.begin(), pal.end());
            return v;
        }

        void thumbRun(bool guest, const Scene &s)
        {
            std::vector<uint8_t> viaNative, viaReference;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                CompareScope compare(env.scope.runtime);
                prime(s);
                invoke<&Game_BuildThumbnailIndexImage_C04168>(env, guest, kAddr_Game_BuildThumbnailIndexImage_C04168, gptr<void>(kDstImg),
                                                              gptr<void>(kPalOut), gptr<void>(kSrcImg), s.mode, s.width, s.height);
                viaNative = collect();
                const uint32_t frame = kStack - 0x470u;
                const uint32_t w = static_cast<uint32_t>(s.width), h = static_cast<uint32_t>(s.height);
                GA2T_CHECK(get32(frame + 0x410u) == kSrcImg && get32(frame + 0x414u) == static_cast<uint32_t>(s.mode));
                GA2T_CHECK(get32(frame + 0x418u) == w && get32(frame + 0x41Cu) == h);
                GA2T_CHECK(get32(frame + 0x420u) == kDstImg && get32(frame + 0x424u) == 0x13u);
                GA2T_CHECK(get32(frame + 0x428u) == w && get32(frame + 0x42Cu) == h);
                GA2T_CHECK(get32(frame + 0x0u) == h);
                for (unsigned r = 0; r < 6; ++r)
                    GA2T_CHECK(get64(frame + 0x430u + r * 8u) == pattern(16u + r));
                GA2T_CHECK(get64(frame + 0x460u) == kReturn);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || env.ctx.pc == kReturn);
            }
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                CompareScope compare(env.scope.runtime);
                prime(s);
                const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(s.width) * static_cast<uint32_t>(s.height));
                (void)Common_QuantizeColours_C00979(gptr<void>(kRefPal), gptr<const void>(kSrcImg), s.mode, count, 0x100, 0u);
                put32(kRefStructs + 0x00u, kSrcImg);
                put32(kRefStructs + 0x04u, static_cast<uint32_t>(s.mode));
                put32(kRefStructs + 0x08u, static_cast<uint32_t>(s.width));
                put32(kRefStructs + 0x0Cu, static_cast<uint32_t>(s.height));
                put32(kRefStructs + 0x10u, kDstImg);
                put32(kRefStructs + 0x14u, 0x13u);
                put32(kRefStructs + 0x18u, static_cast<uint32_t>(s.width));
                put32(kRefStructs + 0x1Cu, static_cast<uint32_t>(s.height));
                Common_QuantizeImageToPalette_C00981(gptr<void>(kRefStructs + 0x10u), gptr<void>(kRefStructs), gptr<const void>(kRefPal), 0, 0, 0, 0,
                                                     s.width, s.height);
                Common_C00984(gptr<void>(kPalOut), gptr<const uint32_t>(kRefPal));
                viaReference = collect();
            }
            GA2T_CHECK(viaNative == viaReference);
            const std::vector<uint8_t> blank(0x400u, 0xA5);
            GA2T_CHECK(!std::equal(blank.begin(), blank.end(), viaNative.begin() + 0x1000 + 0x4000));
        }
    }

    int runW143ThumbnailIndexImage()
    {
        const int before = counters().failures;
        const std::vector<Scene> scenes = {
            {0, 4, 2, {0xFF102030u, 0xFF405060u, 0xFF102030u, 0xFF708090u, 0xFF405060u, 0xFF405060u, 0xFFA0B0C0u, 0xFF102030u}},
            {1, 3, 3, {0x102030u, 0x405060u, 0x102030u, 0xFFFFFFu, 0x000000u, 0x405060u, 0x778899u, 0x102030u, 0xFFFFFFu}},
            {0, 1, 1, {0x80402010u}},
            {2, 4, 2, {}},              // another mode: the quantiser returns 0 and leaves the seeded palette; the source format is not below 2
            {2, -3, 2, {}},             // a negative width register (the product's low word is the count)
            {static_cast<int64_t>(0x100000000ll), 2, 2, {1, 2, 3, 4}}, // a mode whose low word is 0 but the register is not
        };
        for (bool guest : {true, false})
            for (const Scene &s : scenes)
                thumbRun(guest, s);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143ThumbnailIndexImage);
}
GA2_END_DISC_NS
