// t218: the map line draw C03891, through the real vertex stream. The renderer's functions are stubs except +0x20, which
// reports room; the vertices the draw appends are read back from the stream's buffer.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t189.h"
#include "w_t172_support.h"
#include "w_t181_support.h"
#include "w_t197_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t181test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kMap218 = 0x00a10000u, kPoints218 = 0x00a40000u, kRenderer218 = 0x00a50000u,
                           kChunk218 = 0x00a60000u, kDraw218 = 0x00a80000u;

        void putF218(uint32_t at, float f) { put32(at, floatBitsOf(f)); }

        void seedStream218()
        {
            t172test::openPacketState(kDraw218);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kRenderer218);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            // AxlPlgSetPlugInID(1) makes the plug-in object the current renderer
            put32(kData_AxlBss - 0x370u, kRenderer218);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer218 + o, stubAddress(1));
            put32(kRenderer218, 1u);
            put32(kRenderer218 + 0x20u, t197test::kRoom);
            std::memset(mem(kChunk218), 0, 0x2000u);
            put32(kData_Obj_Chunks_C04762, kChunk218 + 0x1000u); // vertex buffer
            put32(kData_Obj_Chunks_C04762 + 4u, kChunk218);      // chunk records
            put32(kData_Obj_Chunks_C04762 + 8u, 100u);
            put32(kData_Obj_Chunks_C04762 + 0x10u, 0u);
            put32(kData_Obj_Chunks_C04762 + 0x14u, 0u);
            // the flush limit is the stream state's +0xc, which C04761 copies from its block's +0x1d1c
            put32(kData_Obj_PrimBlock_t187 + 0x1d1cu, 0x7fffffffu);
            put32(kData_Obj_AxlFlush_t182 + 0x14u, 0u);
            put32(kData_Ptr_RenderParam_t189, 0x00a70000u);
        }

        void mapLines218()
        {
            for (const int32_t path : {3, 1})
            {
                Fixture f;
                GA2T_CHECK(f.env.ok);
                if (!f.env.ok)
                    return;
                GA2T_CHECK(f.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
                seedStream218();
                std::memset(mem(kMap218), 0, 0x1800u);
                std::memset(mem(kPoints218), 0, 0x200u);
                const auto point = [](uint32_t i) { return kPoints218 + 0x60u * i; };
                const float y[4] = {-20.0f, -20.0f, 0.0f, -20.0f};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    putF218(point(i) + 0x10u, 10.0f * i + 1.0f);
                    putF218(point(i) + 0x14u, y[i]);
                    putF218(point(i) + 0x18u, 100.0f + i);
                    put32(point(i) + 0x20u, i);
                }
                // links are followed from the lower number to the higher one only, and only from points at -20 * layer
                put32(point(0) + 0x2cu, 2u);
                put32(point(0) + 0x30u, point(1));
                put32(point(0) + 0x34u, point(2));
                for (const uint32_t i : {1u, 2u})
                {
                    put32(point(i) + 0x2cu, 1u);
                    put32(point(i) + 0x30u, point(0));
                }
                put32(point(3) + 0x2cu, 1u);
                put32(point(3) + 0x30u, point(1));
                put32(kMap218 + 0x1614u, point(0));
                put32(kMap218 + 0x1618u, point(4));
                put32(kMap218 + 0x1744u, static_cast<uint32_t>(path));
                put32(kMap218 + 0x1644u, 3u);
                put32(kMap218 + 0x1648u, 2u); // 3 -> 2 is drawn, 2 -> 0 starts at another height
                put32(kMap218 + 0x164cu, 0u);
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                GA2T_CHECK(invoke<&Game_DrawMapLines_C03891>(f.env, true, kAddr_Game_DrawMapLines_C03891,
                                                             gptr<void>(kMap218), 1) == 1u);

                std::vector<uint32_t> want{0u, 1u, 0u, 2u};
                if (path == 3)
                    want.insert(want.end(), {3u, 2u});
                GA2T_CHECK(get32(kData_Obj_Chunks_C04762 + 0x10u) == want.size());
                GA2T_CHECK(get32(kChunk218 + 0xcu) == want.size());
                GA2T_CHECK(get32(kChunk218) == 2u); // the primitive: lines
                for (uint32_t n = 0; n < want.size(); ++n)
                {
                    const uint32_t vertex = kChunk218 + 0x1000u + 0x70u * n;
                    GA2T_CHECK(get32(vertex) == get32(point(want[n]) + 0x10u));
                    GA2T_CHECK(get32(vertex + 4u) == get32(point(want[n]) + 0x14u));
                    GA2T_CHECK(get32(vertex + 8u) == get32(point(want[n]) + 0x18u));
                    GA2T_CHECK(get32(vertex + 0xcu) == floatBitsOf(1.0f));
                }
                // the colour last set: red for the path, else the blue of the links
                const uint32_t colour = kData_AxlBss + 0x1d30u;
                GA2T_CHECK(get32(colour) == floatBitsOf(path == 3 ? 255.0f : 0.0f));
                GA2T_CHECK(get32(colour + 4u) == 0u);
                GA2T_CHECK(get32(colour + 8u) == floatBitsOf(path == 3 ? 0.0f : 255.0f));
                GA2T_CHECK(get32(colour + 0xcu) == floatBitsOf(128.0f));
                GA2T_CHECK(get32(kData_Obj_AxlFlush_t182 + 0x14u) == 1u);
            }
        }
    }

    int runW218MapLines()
    {
        const int before = counters().failures;
        mapLines218();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218MapLines);
}
GA2_END_DISC_NS
