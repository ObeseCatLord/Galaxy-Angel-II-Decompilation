// t182: the sprite batch element (C04553) and the screen flash (C02274).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kPacketObject182 = 0x00c00000u, kBuffer182 = 0x00c10000u, kNext182 = 0x00c20000u;

        void sprite182(bool guest)
        {
            struct Case
            {
                uint32_t object, open, count, alpha;
            };
            const Case cases[] = {{0u, 1u, 3u, 0x40u},  {4u, 1u, 3u, 0x40u},  {0u, 2u, 30u, 0x1a5u},
                                  {0u, 0u, 9u, 0x7fu},  {0u, 1u, 31u, 0x80u}};
            for (const Case &c : cases)
            {
                Env env;
                const uint32_t object = kData_Obj_SpriteObject_t173 + c.object;
                put32(kData_AxlBss - 0x370u, object);
                put32(kData_AxlBss - 0x2dd0u, 1u);                  // state bit 0: the flip only closes the packet
                put32(kData_StateBlock_7f8d20 + 0x64u, kNext182);   // the current buffer
                put32(kData_StateBlock_7f8d20 + 0x68u, 0u);
                put32(kData_StateBlock_7f8d20 + 0x6cu, 0u);
                put32(kData_Word_BatchOpen_t173, c.open);
                put32(kData_Word_BatchCount_t173, c.count);
                put32(kData_Word_BatchPacket_t173, kPacketObject182);
                put32(kData_Word_BatchMark_t173, kBuffer182 + 0x10u);
                std::memset(mem(kBuffer182), 0xaa, 0x200u);
                std::memset(mem(kNext182), 0xaa, 0x200u);
                put32(kPacketObject182, kBuffer182 + 0x100u);
                put32(kPacketObject182 + 4u, kBuffer182);
                put32(kPacketObject182 + 8u, 0u);
                const float f[7] = {1.0f, -2.5f, 3.25f, 640.0f, 448.0f, ::ga2::floatFromBits(0x7fc01234u), ::ga2::floatFromBits(0x80000000u)};
                env.prepare();
                invoke<&Axl_AddBatchSprite_C04553>(env, guest, kAddr_Axl_AddBatchSprite_C04553, c.alpha, f[0], f[1], f[2],
                                                   f[3], f[4], f[5], f[6]);
                GA2T_CHECK(!guest || env.preserved());
                if (c.object != 0u)
                {
                    GA2T_CHECK(get32(kPacketObject182) == kBuffer182 + 0x100u && get32(kBuffer182 + 0x100u) == 0xaaaaaaaau &&
                               get32(kData_Word_BatchCount_t173) == c.count);
                    continue;
                }
                const bool opened = c.open == 0u;
                const uint32_t n = opened ? 0u : c.count;
                const uint32_t at = opened ? kNext182 + 0x1cu : kBuffer182 + 0x100u;
                const uint32_t want[12] = {0x68018000u | (n * 4u + 1u),
                                           0x3f800000u,
                                           0xc0200000u,
                                           0x40500000u,
                                           0x64028000u | (n * 4u + 2u),
                                           0x44200000u,
                                           0x43e00000u,
                                           0x7fc01234u,
                                           0x80000000u,
                                           0x6e01c000u | (n * 4u + 4u),
                                           0u,
                                           0u};
                for (uint32_t i = 0; i < 10u; ++i)
                    GA2T_CHECK(get32(at + 4u * i) == want[i]);
                GA2T_CHECK(get32(at + 40u) == ((c.alpha & 0xffu) << 24 | 0x00808080u));
                GA2T_CHECK(get32(kData_Word_BatchCount_t173) == n + 1u);
                if (opened)
                {
                    GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == 1u && get32(kData_Word_BatchMark_t173) == kNext182 + 8u);
                    GA2T_CHECK(get32(kPacketObject182) == at + 44u && get32(kPacketObject182 + 4u) == kNext182 &&
                               get32(kPacketObject182 + 8u) == kNext182);
                    GA2T_CHECK(get32(kNext182) == 0x10000000u && get32(kNext182 + 4u) == 0u && get32(kBuffer182 + 0x100u) == 0xaaaaaaaau);
                }
                else if (n + 1u < 32u)
                {
                    GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == c.open && get32(kPacketObject182) == at + 44u &&
                               get32(at + 44u) == 0xaaaaaaaau && get32(kBuffer182 + 0x14u) == 0xaaaaaaaau);
                }
                else // full: C04551 writes the header at the mark
                {
                    GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == 0u && get32(kBuffer182 + 0x10u) == 0x6c018000u &&
                               get32(kBuffer182 + 0x14u) == 0x8020u && get32(at + 44u) == 0x14000000u);
                }
            }
        }

        // ---------------------------------------------------------------------------------- C02274
        constexpr uint32_t kDrawPacket182 = 0x00b00000u, kGame182 = 0x00c40000u, kFlash182 = 0x00c50000u;
        constexpr uint32_t kTestA = 1u, kTestB = 5u, kTestC = 3u; // entry 0: +4, +0, +8

        void seedFlash182(Env &env, uint32_t active)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kWord = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kWord = 0x4f0u;
#else
            constexpr uint32_t kWord = 0x450u;
#endif
            put32(kData_GamePtr_2cca6c, kGame182);
            for (uint32_t o = 0x440u; o < 0x500u; o += 4u)
                put32(kGame182 + o, o == kWord ? active : (active == 0u ? 1u : 0u));
            put32(kData_StateBlock_7f8d20 + 0x68u, kDrawPacket182);
            put32(kData_StateBlock_7f8d20 + 0x6cu, kDrawPacket182 + 0x10u);
            put32(kData_Word_2cf360, 640u);
            put32(kData_Word_2cf364, 448u);
            const uint32_t entry = kData_AxlBss - 0x2d00u;
            put32(entry, kTestB);
            put32(entry + 4u, kTestA);
            put32(entry + 8u, kTestC);
            env.prepare();
        }
        std::vector<uint8_t> drawn182()
        {
            std::vector<uint8_t> out;
            const auto add = [&out](uint32_t address, uint32_t size) {
                out.insert(out.end(), mem(address), mem(address) + size);
            };
            add(kDrawPacket182, 0x800u);
            add(kData_StateBlock_7f8d20, 0x200u);
            add(kData_Pkt_2cf4e0, 0x40u);
            add(kData_AxlBss + 0x1d90u, 4u);
            return out;
        }

        void flash182(bool guest)
        {
            struct Case
            {
                float first, second;
                uint32_t level, word4, fixed, word8, grey;
            };
            const Case cases[] = {
                {100.25f, 20.5f, 120u, 100u, 146u, static_cast<uint32_t>(-10), 242u},
                {200.0f, 100.0f, 255u, 200u, 143u, 64u, 127u},
                {-3.5f, 0.0f, 253u, 3u, 5u, 0x7fffffffu, 0u}, // 509 * 2^23 takes the 2^31 path: low byte 0
            };
            for (const Case &c : cases)
            {
                std::vector<uint8_t> got, want;
                {
                    Env env;
                    seedFlash182(env, 7u);
                    put32(kFlash182 + 0x64u, c.word4);
                    put32(kFlash182 + 0x68u, c.word8);
                    put32(kFlash182 + 0x84u, floatBitsOf(c.first));
                    put32(kFlash182 + 0x8cu, floatBitsOf(c.second));
                    const uint64_t result = invoke<&Game_DrawScreenFlash_C02274>(env, guest, kAddr_Game_DrawScreenFlash_C02274,
                                                                                 gptr<void>(kFlash182));
                    GA2T_CHECK(result == 1u && (!guest || env.preserved()));
                    got = drawn182();
                }
                {
                    Env env;
                    seedFlash182(env, 7u);
                    const auto rectangle = [] {
                        Axl_SetRecordCentered4_2cf4e0(0u, 0u, 640u, 480u, 0u);
                        (void)Axl_CopyFloatBlock3ToPacket();
                    };
                    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                    Axl_SetFlag(4);
                    (void)Gs_SetAlphaPreset(0u, 1u);
                    Axl_SetRecordBytes_2cf4e0(255u, 255u, 255u, c.level);
                    rectangle();
                    (void)Gs_SetAlphaBlend(0u, 1u, 0u, 2u, 1u, c.fixed);
                    Axl_SetRecordBytes_2cf4e0(0u, 0u, 0u, 128u);
                    rectangle();
                    (void)Gs_SetAlphaBlend(0u, 2u, 0u, 0u, 1u, 0u);
                    Axl_SetRecordBytes_2cf4e0(c.grey, c.grey, c.grey, 128u);
                    rectangle();
                    (void)Gs_SetZStateContext(0u, kTestA, kTestC, kTestB);
                    want = drawn182();
                }
                GA2T_CHECK(got == want);
            }
            // inactive: nothing is drawn
            {
                Env env;
                seedFlash182(env, 0u);
                const std::vector<uint8_t> before = drawn182();
                const uint64_t result = invoke<&Game_DrawScreenFlash_C02274>(env, guest, kAddr_Game_DrawScreenFlash_C02274,
                                                                             gptr<void>(kFlash182));
                GA2T_CHECK(result == 1u && drawn182() == before && (!guest || env.preserved()));
            }
        }
    } // namespace

    int runW182Sprite()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            sprite182(guest);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Sprite);

    int runW182Flash()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            flash182(guest);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW182Flash);
} // namespace tests
GA2_END_DISC_NS
