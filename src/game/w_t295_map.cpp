// t295: construct the spatial lists for the two map data blocks.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t heap295 = 0x2b6420u, name295 = 0x2e0118u, file295 = 0x2e0120u;
    constexpr uint32_t nodeName295 = 0x2ccb00u, nodeFile295 = 0x2e0140u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t heap295 = 0x2d2920u, name295 = 0x2fd408u, file295 = 0x2fd410u;
    constexpr uint32_t nodeName295 = 0x2e9050u, nodeFile295 = 0x2fd430u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t heap295 = 0x2b7f20u, name295 = 0x2e1db8u, file295 = 0x2e1dc0u;
    constexpr uint32_t nodeName295 = 0x2ce620u, nodeFile295 = 0x2e1de0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t heap295 = 0x2e09a0u, name295 = 0x30ba38u, file295 = 0x30ba40u;
    constexpr uint32_t nodeName295 = 0x2f7100u, nodeFile295 = 0x30ba60u;
#else
    constexpr uint32_t heap295 = 0x2d39a0u, name295 = 0x2fe838u, file295 = 0x2fe840u;
    constexpr uint32_t nodeName295 = 0x2ea100u, nodeFile295 = 0x2fe860u;
#endif

    uint32_t mapData295(gptr<const char> path)
    {
        const int32_t size = C00153(path);
        uint32_t buffer = 0u;
        if (size > 0)
        {
            const uint32_t n = static_cast<uint32_t>(size);
            uint32_t rounded = n + 0x3fu;
            if (static_cast<int32_t>(rounded) < 0) rounded = n + 0x7eu;
            rounded = static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 6) << 6;
            buffer = C00022(gptr<void>(heap295), rounded, 0x40u, gptr<const char>(name295),
                            gptr<const char>(file295), 0x4au).addr;
            (void)Common_StartFileLoad_C00157(path, buffer, size, 0u, 0u);
            Common_StepFileRequest_C00155();
            Common_WaitFileRequests_C00163();
        }
        return buffer;
    }

    int32_t cell295(int32_t coord, int32_t extent)
    {
        const int32_t half = extent / 2;
        const uint32_t shifted = static_cast<uint32_t>(coord) + static_cast<uint32_t>(half);
        const int32_t value = static_cast<int32_t>(shifted);
        return value / 8;
    }
}

// orig zettai 0x1666a0, mugen-1 0x170fa0, mugen-2 0x168140, eigou-1 0x174c70, eigou-2 0x171ac0; cluster C01765
// Load the map blocks and insert each first-block record into the grid cells it covers.
void Game_LoadMapDataSet_C01765(gptr<void> out, gptr<const char> path)
{
    ::ga2::GuestFrame f(0xd0u);
    for (unsigned i = 0; i < 8u; ++i) w114::save(f, 0x80u + 8u * i, 16u + i);
    w114::save(f, 0xc0u, 30u);
    w114::save(f, 0xc8u, 31u);
    const uint32_t buffer = mapData295(path);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t count1 = 0xcu, data1 = 0x10u, grid = 0x14u;
    constexpr uint32_t data2 = 0x18u, count2 = 0x1cu, end = 0x20u;
#else
    constexpr uint32_t count1 = 0x14u, data1 = 0x18u, grid = 0x1cu;
    constexpr uint32_t data2 = 0x20u, count2 = 0x24u, end = 0x28u;
#endif
    const uint32_t n = load<uint32_t>(buffer + 8u);
    store<uint32_t>(out.addr + data1, buffer + 0x10u);
    store<uint32_t>(out.addr + count1, n);
    store<uint32_t>(out.addr, buffer);
    const uint32_t second = buffer + load<uint32_t>(buffer + 4u);
    const uint32_t n2 = load<uint32_t>(second + 8u);
    store<uint32_t>(out.addr + data2, second + 0x10u);
    store<uint32_t>(out.addr + count2, n2);
    store<uint32_t>(out.addr + end, second + load<uint32_t>(second + 4u) + 0x10u);

    for (int32_t index = 0; index < static_cast<int32_t>(n); ++index)
    {
        const uint32_t item = load<uint32_t>(out.addr + data1) + static_cast<uint32_t>(index) * 0x40u;
        const int32_t width = load<int32_t>(out.addr + 4u);
        const int32_t height = load<int32_t>(out.addr + 8u);
        float minX = static_cast<float>(width), maxX = -minX;
        float minY = static_cast<float>(height), maxY = -minY;
        for (unsigned v = 0; v < 3u; ++v)
        {
            const float x = load<float>(item + v * 0x10u);
            const float y = load<float>(item + v * 0x10u + 8u);
            if (x < minX) minX = x;
            if (maxX < x) maxX = x;
            if (y < minY) minY = y;
            if (maxY < y) maxY = y;
        }
        int32_t x0 = cell295(::ga2::cvtWS(minX), width);
        int32_t x1 = cell295(::ga2::cvtWS(maxX), width);
        int32_t y0 = cell295(::ga2::cvtWS(minY), height);
        int32_t y1 = cell295(::ga2::cvtWS(maxY), height);
#if !GA2_FAMILY_IS(A)
        const int32_t nx = load<int32_t>(out.addr + 0xcu);
        const int32_t ny = load<int32_t>(out.addr + 0x10u);
        if (x1 > nx - 1) x1 = nx - 1;
        if (y1 > ny - 1) y1 = ny - 1;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
#endif
        for (int32_t x = x0; x <= x1; ++x)
        {
            for (int32_t y = y0; y <= y1; ++y)
            {
                const uint32_t column = load<uint32_t>(load<uint32_t>(out.addr + grid) + static_cast<uint32_t>(x) * 4u);
                const uint32_t payload = load<uint32_t>(column + static_cast<uint32_t>(y) * 8u + 4u);
                store<uint32_t>(f.addr() + 0x10u, payload);
                store<uint32_t>(f.addr() + 0x20u, item);
                const uint32_t node = C00022(gptr<void>(heap295), 0xcu, 0x10u,
                    gptr<const char>(load<uint32_t>(nodeName295)), gptr<const char>(nodeFile295), 0x7bu).addr;
                if (node + 8u != 0u)
                {
                    store<uint32_t>(node + 8u, load<uint32_t>(f.addr() + 0x20u));
                    const uint32_t p = load<uint32_t>(f.addr() + 0x10u);
                    store<uint32_t>(f.addr(), node);
                    store<uint32_t>(node, p);
                    const uint32_t previous = load<uint32_t>(p + 4u);
                    store<uint32_t>(node + 4u, previous);
                    const uint32_t link = load<uint32_t>(p + 4u);
                    store<uint32_t>(link, node);
                    store<uint32_t>(p + 4u, node);
                }
            }
        }
    }
}
GA2_END_DISC_NS
