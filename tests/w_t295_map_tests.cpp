// t295: synthetic spatial grid construction using the original rejected-path header.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t295_data_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace ::t115test;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t heap295 = 0x2b6420u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t heap295 = 0x2d2920u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t heap295 = 0x2b7f20u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t heap295 = 0x2e09a0u;
#else
    constexpr uint32_t heap295 = 0x2d39a0u;
#endif
    constexpr uint32_t out295 = 0x950000u, path295 = 0x951000u, columns295 = 0x952000u;
    constexpr uint32_t column295 = 0x953000u, payload295 = 0x954000u, sentinel295 = 0x955000u;
    void mapCase295(bool guest, unsigned mode)
    {
        Env env;
        if (!env.ok) return;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare();
        seedHeap(heap295, 0xb00000u);
        if (mode == 3u) t295test::namedFile();
        else std::memcpy(mem(path295), "dir/", 5u);
        // The original reads the header at address zero when the path is rejected.
        put32(4u, 0x100u);
        put32(8u, mode == 0u ? 0u : 1u);
        put32(0x104u, 0x40u);
        put32(0x108u, 2u);
        put32(out295 + 4u, 16u);
        put32(out295 + 8u, 16u);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t grid = 0x14u, count = 0xcu, data = 0x10u;
#else
        constexpr uint32_t grid = 0x1cu, count = 0x14u, data = 0x18u;
        put32(out295 + 0xcu, 3u);
        put32(out295 + 0x10u, 3u);
#endif
        put32(out295 + grid, columns295);
        for (uint32_t x = 0; x < 3u; ++x)
        {
            put32(columns295 + 4u * x, column295 + x * 0x100u);
            for (uint32_t y = 0; y < 3u; ++y)
            {
                const uint32_t p = payload295 + (x * 3u + y) * 0x20u;
                const uint32_t sentinel = sentinel295 + (x * 3u + y) * 0x20u;
                put32(column295 + x * 0x100u + 8u * y + 4u, p);
                put32(p + 4u, sentinel);
            }
        }
        const uint32_t dataBase = mode == 3u ? t295test::source : 0u;
        for (uint32_t v = 0; v < 3u; ++v)
        {
            const float value = mode >= 2u ? static_cast<float>(static_cast<int32_t>(v) * 8 - 8) : 0.f;
            put32(dataBase + 0x10u + 0x10u * v, floatBitsOf(value));
            put32(dataBase + 0x18u + 0x10u * v, floatBitsOf(value));
        }
        (void)invoke<&Game_LoadMapDataSet_C01765>(env, guest, kAddr_Game_LoadMapDataSet_C01765,
            gptr<void>(out295), gptr<const char>(mode == 3u ? t295test::path : path295));
        const uint32_t buffer = get32(out295);
        GA2T_CHECK(mode == 3u ? buffer != 0u : buffer == 0u);
        GA2T_CHECK(get32(out295 + count) == (mode == 0u ? 0u : 1u));
        GA2T_CHECK(get32(out295 + data) == buffer + 0x10u);
        for (uint32_t x = 0; x < 3u; ++x)
            for (uint32_t y = 0; y < 3u; ++y)
            {
                const uint32_t p = payload295 + (x * 3u + y) * 0x20u;
                const uint32_t sentinel = sentinel295 + (x * 3u + y) * 0x20u;
                const uint32_t node = get32(p + 4u);
                const bool occupied = mode >= 2u || (mode == 1u && x == 1u && y == 1u);
                if (occupied)
                {
                    GA2T_CHECK(node != sentinel);
                    if (node != sentinel)
                        GA2T_CHECK(get32(node) == p && get32(node + 4u) == sentinel &&
                                   get32(node + 8u) == buffer + 0x10u && get32(sentinel) == node);
                }
                else
                    GA2T_CHECK(node == sentinel && get32(sentinel) == 0u);
            }
    }
    int runW295Map()
    {
        for (unsigned mode = 0; mode < 4u; ++mode)
        {
            mapCase295(false, mode);
            mapCase295(true, mode);
        }
        return 0;
    }
    GA2T_REGISTER(runW295Map);
}
}
GA2_END_DISC_NS
