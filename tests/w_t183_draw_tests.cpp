// t183: C01272 / C03309 (texture made and drawn into) and C03379 (the animated bar). The expected packet and registers
// are built by the same callees in the listing's order with arguments worked out here.
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kDrawBuffer = 0x00a80000u, kDrawBytes = 0x1000u;

        std::vector<uint8_t> snapshot(uint32_t address, uint32_t bytes)
        {
            return std::vector<uint8_t>(mem(address), mem(address) + bytes);
        }
        struct Image
        {
            std::vector<uint8_t> packet, registers, records, entry;
            uint32_t base = 0;
            static Image take()
            {
                Image i;
                i.packet = snapshot(kDrawBuffer, kDrawBytes);
                i.registers = snapshot(Axl_AddrOf_7f8e10().addr, 0xc0u);
                i.records = snapshot(kData_Pkt_2cf5f0_t172, 0x40u);
                const std::vector<uint8_t> more = snapshot(kData_Pkt_2cf630_t172, 0x60u);
                i.records.insert(i.records.end(), more.begin(), more.end());
                i.entry = snapshot(kTexEntries, 0x60u);
                i.base = packetBase();
                return i;
            }
            bool operator==(const Image &o) const
            {
                return packet == o.packet && registers == o.registers && records == o.records && entry == o.entry &&
                       base == o.base;
            }
        };

        void seedDraw()
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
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
        }
    }

    int runW183ClearedTarget()
    {
        const int before = counters().failures;
        const uint32_t sizes[][2] = {{256u, 128u}, {100u, 60u}};
        for (const bool guest : {false, true})
            for (const auto &size : sizes)
            {
                const uint32_t width = size[0], height = size[1];
                Image want;
                {
                    World w;
                    seedDraw();
                    const uint32_t texture = Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, width, height).addr;
                    GA2T_CHECK(texture == kTexEntries);
                    const uint32_t base = static_cast<uint32_t>(get64(texture)) & 0x3fffu;
                    constexpr uint32_t table = 0x00a70000u;
                    std::memcpy(mem(table), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                    Axl_SetupGsContextRegisters(gptr<void>(table), 0u, base >> 5, width, height, 0u, 0x8cu, 0x31u,
                                                width * 0.5f, height * 0.5f);
                    Gs_LoadRegisterBlock(gptr<void>(table));
                    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height), 0u, 0u, 0u, 0u,
                                              0u, 1u, 1u);
                    want = Image::take();
                }
                World w;
                seedDraw();
                const uint64_t texture = invoke<&Game_CreateClearedTarget_C01272>(
                    w.env, guest, kAddr_Game_CreateClearedTarget_C01272, uint64_t{width}, uint64_t{height});
                GA2T_CHECK(static_cast<uint32_t>(texture) == kTexEntries);
                GA2T_CHECK(Image::take() == want);
                GA2T_CHECK(want.base != kDrawBuffer && w.env.preserved() && w.out().empty());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183ClearedTarget);

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    int runW183ClearedDepthTarget()
    {
        const int before = counters().failures;
        const uint32_t sizes[][2] = {{256u, 128u}, {100u, 60u}};
        for (const bool guest : {false, true})
            for (const auto &size : sizes)
            {
                const uint32_t width = size[0], height = size[1];
                Image want;
                {
                    World w;
                    seedDraw();
                    const uint32_t texture = Axl_CreateTextureEntry(gptr<const char>(0u), 0u, width, height, 0x8cu << 5,
                                                                    (width + 63u) / 64u, 0u)
                                                 .addr;
                    GA2T_CHECK(texture == kTexEntries);
                    constexpr uint32_t table = 0x00a70000u;
                    std::memcpy(mem(table), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                    Axl_SetupGsContextRegisters(gptr<void>(table), 0u, 0x8cu, width, height, 0u, 0x8cu, 0x31u, width * 0.5f,
                                                height * 0.5f);
                    Gs_LoadRegisterBlock(gptr<void>(table));
                    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height), 0u, 0u, 0u, 0u,
                                              0u, 1u, 0u);
                    want = Image::take();
                }
                World w;
                seedDraw();
                const uint64_t texture = invoke<&Game_CreateClearedDepthTarget_C03309>(
                    w.env, guest, kAddr_Game_CreateClearedDepthTarget_C03309, uint64_t{0x1234u}, uint64_t{width},
                    uint64_t{height});
                GA2T_CHECK(static_cast<uint32_t>(texture) == kTexEntries);
                GA2T_CHECK(Image::take() == want);
                GA2T_CHECK(want.base != kDrawBuffer && w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183ClearedDepthTarget);
#endif

    int runW183Bar()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = kObj;
        struct Case
        {
            float from, to;
            int curveValue; // t = curveValue / 4096
            float angle;
        };
        // all three quads; no tail quad; no far quad (t = 1); no middle quad (t = 0)
        const Case cases[] = {{10.0f, 500.0f, 2048, 0.75f}, {10.0f, 500.0f, 512, -0.5f}, {20.0f, 300.0f, 4096, 2.0f},
                              {30.0f, 400.0f, 0, 0.25f}};
        const auto seed = [&](const Case &c) {
            seedDraw();
            for (uint32_t i = 0; i < 200u; ++i)
                put16(kData_CurveTable + 2u * i, static_cast<uint16_t>(i < 100u ? 0x123 : c.curveValue));
            putFloat(kSelf + 0xc4u, 1.0f);
            putFloat(kSelf + 0xc0u, 3.0f);
            put32(kSelf + 0xacu, 1u);
            putFloat(kSelf + 0xb0u, c.angle);
            putFloat(kSelf + 0xb4u, c.from);
            putFloat(kSelf + 0xb8u, c.to);
            putFloat(kSelf + 0xbcu, 12.0f);
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Image want;
                {
                    World w;
                    seed(c);
                    const float t = Cg_SampleCurve(1.0f / 3.0f, 1);
                    const float lead = c.from + (c.to - c.from) * t;
                    float tail = lead - 128.0f;
                    if (!(c.from < tail))
                        tail = c.from;
                    const float cs = Axl_Cos(c.angle), sn = Axl_Sin(c.angle);
                    const float ends[4] = {c.from, tail, lead, c.to};
                    float q[16];
                    for (uint32_t i = 0; i < 8u; ++i)
                    {
                        const float x = ends[i / 2u], y = i % 2u == 0u ? -12.0f : 12.0f;
                        q[2u * i] = (x * cs - y * sn) + 320.0f;
                        q[2u * i + 1u] = (x * sn + y * cs) + 240.0f;
                    }
                    constexpr uint32_t white = 0xffffffu;
                    Gs_SetFrameMask(0u, white);
                    if (c.from < tail)
                    {
                        Axl_SetRecordBytes_2cf5f0(0u, 0u, 0u, 0u);
                        Axl_SetRecordCorners8_2cf5f0(white, white, white, white, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7]);
                        Axl_CopyRecordToPacket_C04783();
                    }
                    if (tail < lead)
                    {
                        Axl_SetByteTable(0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0x80u, 0u, 0u, 0u, 0x80u);
                        Axl_SetRecordCorners8_2cf630(white, white, white, white, q[4], q[5], q[6], q[7], q[8], q[9], q[10], q[11]);
                        Axl_CopyRecordToPacket_C04786();
                    }
                    if (lead < c.to)
                    {
                        Axl_SetRecordBytes_2cf5f0(0u, 0u, 0u, 0x80u);
                        Axl_SetRecordCorners8_2cf5f0(white, white, white, white, q[8], q[9], q[10], q[11], q[12], q[13], q[14],
                                                     q[15]);
                        Axl_CopyRecordToPacket_C04783();
                    }
                    Gs_SetFrameMask(0u, 0u);
                    want = Image::take();
                }
                World w;
                seed(c);
                (void)invoke<&Game_DrawAnimatedBar_C03379>(w.env, guest, kAddr_Game_DrawAnimatedBar_C03379, gptr<void>(kSelf));
                GA2T_CHECK(Image::take() == want);
                GA2T_CHECK(w.env.preserved() && w.out().empty());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183Bar);
}
GA2_END_DISC_NS
