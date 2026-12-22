// t199 tests: the framed rectangle (C00193). The expected packet and registers are built by the same callees in the
// listing's order, with the six register writes of the rectangle worked out here by hand.
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kDraw199 = 0x00a80000u, kSelf199 = 0x00a70000u, kWant199 = 0x00a70100u, kList199 = 0x00a70200u;

        struct Image199
        {
            std::vector<uint8_t> packet, registers;
            uint32_t base = 0;
            static Image199 take()
            {
                Image199 i;
                i.packet.assign(mem(kDraw199), mem(kDraw199) + 0x1000u);
                const uint32_t block = Axl_AddrOf_7f8e10().addr;
                i.registers.assign(mem(block), mem(block) + 0xc0u);
                i.base = packetBase();
                return i;
            }
        };

        void seed199()
        {
            t172test::openPacketState(kDraw199);
            openPacket(kDraw199);
            std::memset(mem(kDraw199 + 0x10u), 0, 0xff0u);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60, 0x60);
            // the drawn texture: base 0x1180 (page 0x8c) in the first doubleword, 640 x 448, format 1
            std::memset(mem(kSelf199), 0, 0x60u);
            put64(kSelf199, 0x1234560000001180ull);
            put16(kSelf199 + 0x54u, 640u);
            put16(kSelf199 + 0x56u, 448u);
            mem(kSelf199 + 0x58u)[0] = 1u;
        }

        struct Case199
        {
            bool textured;
            float x, y, width, height, u, v, uw, vh;
            int64_t x0, y0, x1, y1, u0, v0, u1, v1; // 1/16 units, truncated toward zero
        };

        void quadCases()
        {
            // the block loaded for a 640 x 448 target puts the drawing offset at 2048 - half the size: (1728, 1824)
            const Case199 cases[] = {
                {true, 10.5f, 20.25f, 100.0f, 50.0f, 1.5f, 2.5f, 32.0f, 16.0f, 27816, 29508, 29416, 30308, 24, 40, 536, 296},
                {false, 10.5f, 20.25f, 100.0f, 50.0f, 1.5f, 2.5f, 32.0f, 16.0f, 27816, 29508, 29416, 30308, 24, 40, 536, 296},
                // left = -122.03125 (-1952.5 sixteenths), u = -2.03125 (-32.5): both cut toward zero, x0 sign extended
                {true, -1850.03125f, 0.0f, 8.0f, 1.0f, -2.03125f, 0.0f, 1.0f, 1.0f, -1952, 29184, -1824, 29200, -32, 0, -16, 16},
            };
            for (const bool guest : {false, true})
                for (const Case199 &k : cases)
                {
                    uint64_t texture = 0u;
                    Image199 want;
                    {
                        World w;
                        seed199();
                        if (k.textured)
                        {
                            texture = Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, 64u, 32u).addr;
                            GA2T_CHECK(static_cast<uint32_t>(texture) == kTexEntries);
                        }
                        std::memcpy(mem(kSelf199 + 0x100u), mem(Axl_AddrOf_7f8e10().addr), 0xc0u); // the block to restore
                        std::memcpy(mem(kWant199 + 0x100u), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                        const uint32_t block = kWant199 + 0x100u;
                        Axl_SetupGsContextRegisters(gptr<void>(block), 0u, 0x8cu, 640u, 448u, 1u, 0u, 0x31u, 320.0f, 224.0f);
                        Gs_LoadRegisterBlock(gptr<void>(block));
                        (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                        (void)Axl_SetRasterTextureState_C04711(texture, 0);
                        const uint64_t depth = 0x00ffffff00000000ull;
                        const auto pack = [](int64_t high, int64_t low) {
                            return (static_cast<uint64_t>(high) << 16u) | static_cast<uint64_t>(low);
                        };
                        const uint64_t list[12] = {0x116u,
                                                   0u,
                                                   0x3f80000080808080ull,
                                                   1u,
                                                   pack(k.v0, k.u0),
                                                   3u,
                                                   pack(k.y0, k.x0) | depth,
                                                   5u,
                                                   pack(k.v1, k.u1),
                                                   3u,
                                                   pack(k.y1, k.x1) | depth,
                                                   5u};
                        std::memcpy(mem(kList199), list, sizeof(list));
                        Gs_WriteRegisterList(gptr<void>(kList199), 6);
                        Gs_LoadRegisterBlock(gptr<void>(kSelf199 + 0x100u));
                        want = Image199::take();
                    }
                    World w;
                    seed199();
                    if (k.textured)
                        (void)Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, 64u, 32u);
                    (void)invoke<&Common_DrawFrameRect_C00193>(w.env, guest, kAddr_Common_DrawFrameRect_C00193,
                                                                gptr<void>(kSelf199), texture, k.x, k.y, k.width, k.height,
                                                                k.u, k.v, k.uw, k.vh);
                    const Image199 got = Image199::take();
                    GA2T_CHECK(got.packet == want.packet);
                    GA2T_CHECK(got.registers == want.registers);
                    GA2T_CHECK(got.base == want.base);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        }
    }

    int runW199FrameRect()
    {
        const int before = counters().failures;
        quadCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199FrameRect);
}
GA2_END_DISC_NS
