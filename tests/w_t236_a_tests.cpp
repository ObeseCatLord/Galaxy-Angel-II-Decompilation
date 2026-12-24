// t236: the DMA starts, the pad requests, sceCdCallback and _copyrightExtension. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t222.h"
#include "w_t236_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w236a
    {
        using ::ga2::gptr;
        using namespace t236test;

        // ------------------------------------------------------------------------------------- C05137 C05139 C05140
        void dmaCases()
        {
            constexpr uint32_t kChannel = 0x00660000u;
            struct Case
            {
                int which;
                uint32_t chcr, madr, address, wantChcr, wantMadr;
            };
            // CHCR: bit 8 (busy) clear, every other bit set, then one with only the low mode and direction bits
            const Case cases[] = {
                {0, 0xfffffeffu, 0x11111111u, 0x00123450u, 0xfffffffbu, 0x00123450u},
                {0, 0x0000000du, 0xffffffffu, 0x00123450u, 0x00000109u, 0xffffffffu},
                {1, 0xfffffeffu, 0x11111111u, 0x70001230u, 0xfffffff2u, 0x80001230u},
                {1, 0x0000000du, 0xffffffffu, 0x00123450u, 0x00000100u, 0xffffffffu},
                {2, 0xfffffeffu, 0x11111111u, 0x70001230u, 0xfffffffau, 0x80001230u},
                {2, 0x0000000du, 0x11111111u, 0x00123450u, 0x00000108u, 0x00123450u},
            };
            for (const Case &k : cases)
            {
                World world;
                std::memset(mem(kChannel), 0x22, 0x40u);
                put32(kChannel, k.chcr);
                put32(kChannel + 0x10u, k.madr);
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    const uint32_t count = 0x12345678u;
                    if (k.which == 0)
                        (void)::t169test::enter<&sceDmaSendI>(kAddr_sceDmaSendI, c, rt, {kChannel, k.address, count});
                    else if (k.which == 1)
                        (void)::t169test::enter<&sceDmaRecvN>(kAddr_sceDmaRecvN, c, rt, {kChannel, k.address, count});
                    else
                        (void)::t169test::enter<&sceDmaRecvI>(kAddr_sceDmaRecvI, c, rt, {kChannel, k.address, count});
                });
                GA2T_CHECK(get32(kChannel) == k.wantChcr);
                GA2T_CHECK(get32(kChannel + 0x10u) == k.wantMadr);
                GA2T_CHECK(get32(kChannel + 0x20u) == 0x12345678u);
                GA2T_CHECK(get32(kChannel + 4u) == 0x22222222u && get32(kChannel + 0x24u) == 0x22222222u);
                GA2T_CHECK(saved(0x40u, 0x00u, 16u) && saved(0x40u, 0x10u, 17u) && saved(0x40u, 0x20u, 18u) &&
                           saved(0x40u, 0x30u, 31u));
            }
        }

        // ------------------------------------------------------------------------------------- C05187 C05189 C05191
        void seedPad(World &world, uint32_t slots)
        {
            seedPrinter(world.runtime);
            seedPackets(slots);
            seedClient(kData_Sif_ClientPad_t186);
            std::memset(mem(kData_Buf_PadPacket_t186), 0x5a, 0x80u);
        }
        bool padSent(uint32_t client)
        {
            const uint32_t packet = get32(client);
            return get32(packet + 0x20u) == 1u && get32(packet + 0x24u) == 0x80u &&
                   get32(packet + 0x28u) == kData_Buf_PadPacket_t186 && get32(packet + 0x2cu) == 0x80u &&
                   get32(client + 0x1cu) == 0u && get32(client + 0x20u) == 0u;
        }

        void padWordCases()
        {
            for (const bool level : {false, true})
                for (const uint32_t slots : {0u, 4u})
                {
                    World world;
                    seedPad(world, slots);
                    const uint32_t client = kData_Sif_ClientPad_t186, packet = kData_Buf_PadPacket_t186;
                    int32_t result = 1234;
                    clearStack();
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            marks(c);
                            result = static_cast<int32_t>(
                                level ? ::t169test::enter<&scePadSetWarningLevel>(kAddr_scePadSetWarningLevel, c, rt,
                                                                                  {0x80000003u})
                                      : ::t169test::enter<&scePadGetSlotMax>(kAddr_scePadGetSlotMax, c, rt, {0x80000003u}));
                        },
                        [&](int) {
                            GA2T_CHECK(padSent(client));
                            GA2T_CHECK(get32(packet) == (level ? 0x14u : 0xdu) && get32(packet + 4u) == 0x80000003u);
                            GA2T_CHECK(get32(packet + 8u) == 0x5a5a5a5au);
                            put32(packet + 8u, 0x88888888u);
                            put32(packet + 0xcu, 0xcccccccdu);
                            freePackets();
                        });
                    GA2T_CHECK(turns == (slots == 0u ? 0 : 1));
                    const uint32_t want = slots == 0u ? 0u : (level ? 0x88888888u : 0xcccccccdu);
                    GA2T_CHECK(result == static_cast<int32_t>(want));
                    GA2T_CHECK(get32(packet) == (level ? 0x14u : 0xdu));
                    GA2T_CHECK(saved(0x30u, 0x10u, 16u) && saved(0x30u, 0x20u, 31u));
                }
        }

        void vrefCases()
        {
            constexpr uint32_t kParams = 0x00650001u; // unaligned
            constexpr uint32_t kPort = 1u, kSlot = 0u, kDma = 0x00670000u;
            struct Case
            {
                uint32_t slots, answer;
                int32_t want;
            };
            const Case cases[] = {{0u, 0u, 0}, {4u, 0u, 0}, {4u, 2u, 2}, {4u, 0xffffffffu, -1}, {4u, 1u, 1}};
            for (const Case &k : cases)
            {
                World world;
                seedPad(world, k.slots);
                const uint32_t client = kData_Sif_ClientPad_t186, packet = kData_Buf_PadPacket_t186;
                for (uint32_t i = 0; i < 16u; ++i)
                    *mem(kParams + i) = static_cast<uint8_t>(0x30u + i);
                // the open port that the request state is written to
                const uint32_t entry = kData_Ptr_PadDmaTable_t190 + kSlot * 0x1cu + kPort * 0x70u;
                std::memset(mem(entry), 0, 0x1cu);
                std::memset(mem(kDma), 0x66, 0x100u);
                put32(entry, kDma);
                put32(entry + 0x10u, 1u);
                put32(kDma + 0x58u, 1u);
                put32(kDma + 0xd8u, 2u);
                int32_t result = 1234;
                clearStack();
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        result = static_cast<int32_t>(::t169test::enter<&scePadSetVrefParam>(
                            kAddr_scePadSetVrefParam, c, rt, {kPort, kSlot, kParams}));
                    },
                    [&](int) {
                        GA2T_CHECK(padSent(client));
                        GA2T_CHECK(get32(packet) == 0xbu && get32(packet + 4u) == kPort && get32(packet + 8u) == kSlot);
                        for (uint32_t i = 0; i < 12u; ++i)
                            GA2T_CHECK(*mem(packet + 0xcu + i) == 0x30u + i);
                        GA2T_CHECK(get32(packet + 0x18u) == 0x5a5a5a5au);
                        put32(packet + 0x1cu, k.answer);
                        freePackets();
                    });
                GA2T_CHECK(turns == (k.slots == 0u ? 0 : 1));
                GA2T_CHECK(result == k.want);
                // only an answer of 1 writes the request state 2 (the second buffer half is the newer one)
                const bool set2 = k.answer == 1u && k.slots != 0u;
                GA2T_CHECK(*mem(kDma + 0x80u + 0x71u) == (set2 ? 2u : 0x66u));
                GA2T_CHECK(*mem(kDma + 0x71u) == 0x66u);
                GA2T_CHECK(saved(0x50u, 0x10u, 16u) && saved(0x50u, 0x20u, 17u) && saved(0x50u, 0x30u, 18u) &&
                           saved(0x50u, 0x40u, 31u));
            }
        }

        // ------------------------------------------------------------------------------------------------- C05197
        void callbackCases()
        {
            constexpr uint32_t kServer = 0x00c30000u;
            for (const bool busy : {false, true})
                for (const bool enabled : {false, true})
                {
                    World world;
                    const uint32_t client = kData_Obj_CdNCmdClient_t173;
                    put32(kData_Word_CdBusy_t173, busy ? 1u : 0u);
                    put32(client, 0u); // the RPC client is idle
                    put32(client + 4u, 0x55u);
                    put32(kServer + 0x18u, 0x55u);
                    put32(kData_Ptr_CdCallback_t222, 0x80012340u);
                    put32(kData_Word_CdCallbackGp_t222, 0x1111u);
                    const uint32_t status = enabled ? 0x00010001u : 0x00000001u;
                    int64_t result = 1234;
                    uint32_t after = 0u;
                    clearStack();
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        c.cop0_status = status;
                        result = static_cast<int64_t>(
                            ::t169test::enter<&sceCdCallback>(kAddr_sceCdCallback, c, rt, {0x00345678u}));
                        after = c.cop0_status;
                    });
                    GA2T_CHECK(result == (busy ? 0 : static_cast<int64_t>(static_cast<int32_t>(0x80012340u))));
                    GA2T_CHECK(get32(kData_Ptr_CdCallback_t222) == (busy ? 0x80012340u : 0x00345678u));
                    const uint32_t gp = get32(kData_Word_CdCallbackGp_t222);
#ifdef runNative // origcheck.py runs the original with the game's own gp instead of the test's
                    constexpr uint32_t gps[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
                    GA2T_CHECK(gp == (busy ? 0x1111u : 0x00bb1230u) || (!busy && gp == gps[GA2_DISC]));
#else
                    GA2T_CHECK(gp == (busy ? 0x1111u : 0x00bb1230u));
#endif
                    GA2T_CHECK((after & 0x10000u) == (status & 0x10000u));
                    GA2T_CHECK(saved(0x30u, 0x00u, 16u) && saved(0x30u, 0x10u, 17u) && saved(0x30u, 0x20u, 31u));
                }
        }

        // ------------------------------------------------------------------------------------------------- C05333
        void copyrightCases()
        {
            constexpr uint32_t kDec = 0x00641000u, kCtrl = 0x10002010u, kCmd = 0x10002000u;
            const uint32_t counts[10]{1u, 8u, 1u, 7u, 1u, 20u, 1u, 22u, 1u, 22u};
            for (const uint32_t ninth : {0xfedcba98u, 0x12345678u})
            {
                std::vector<Effect> script;
                for (uint32_t i = 0; i < 10u; ++i)
                {
                    // the word each command leaves: what the next request reads
                    Effect wide = L(kCmd, i == 8u ? ninth : 0x11111111u * (i + 1u));
                    wide.bytes = 8u;
                    append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u | counts[i]), wide});
                }
                World world;
                std::memset(mem(kDec), 0, 0x1000u);
                put32(kDec + 0x848u, 0x80000000u);
                put32(kDec + 0x84cu, 0x20u);
                int32_t result = -5;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    GA2T_CHECK(world.replay(script, [&] {
                        result = static_cast<int32_t>(
                            ::t169test::enter<&_copyrightExtension>(kAddr__copyrightExtension, c, rt, {kDec}));
                    }));
                });
                GA2T_CHECK(result == static_cast<int32_t>(ninth >> 10u));
                GA2T_CHECK(get32(kDec + 0x848u) == 0x11111111u * 10u);
                GA2T_CHECK(saved(0x20u, 0x00u, 16u) && saved(0x20u, 0x10u, 31u));
            }
        }
    }

    int runW236A()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        w236a::dmaCases();
        w236a::padWordCases();
        w236a::vrefCases();
        w236a::callbackCases();
        w236a::copyrightCases();
        ::ga2::g_env = kept;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW236A);
}
GA2_END_DISC_NS
