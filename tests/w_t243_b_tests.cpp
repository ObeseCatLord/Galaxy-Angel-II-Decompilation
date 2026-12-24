// t243: the DMA and pad functions, the libmpeg wrappers and callbacks, the two SIF alarms, the ELF part load and the two
// interrupt handlers. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t138.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t243.h"
#include "ga2/data_addr_wave_t50.h"
#include "w_t243_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w243b
    {
        using ::ga2::gptr;
        using namespace t243test;

        // ------------------------------------------------------------------------------------------------- C05138
        void dmaRecvCases()
        {
            constexpr uint32_t channel = 0x00600000u; // a channel image in RAM, not running
            struct Case
            {
                uint32_t chcr, want;
            };
            const Case cases[] = {{0u, 0x104u},
                                  {0x0000000du, 0x104u},
                                  {0xfffffeffu, 0xfffffff6u},
                                  {0x80000082u, 0x80000186u}};
            for (const Case &k : cases)
            {
                World world;
                std::memset(mem(channel), 0x5a, 0x40u);
                put32(channel, k.chcr);
                uint64_t sp = 0u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    (void)::t169test::enter<&sceDmaRecv>(kAddr_sceDmaRecv, c, rt, {channel});
                    sp = get(c, 29u);
                    framed = saved(0x20u, 0x10u, 31u) && saved(0x20u, 0u, 16u);
                });
                GA2T_CHECK(get32(channel) == k.want);
                GA2T_CHECK(get32(channel + 0x20u) == 0u);
                GA2T_CHECK(get32(channel + 0x10u) == 0x5a5a5a5au && get32(channel + 0x30u) == 0x5a5a5a5au);
                GA2T_CHECK(framed && sp == kSp);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05142
        void dmaWatchCases()
        {
            constexpr uint32_t channel = 0x00600000u;
            // mode 1 answers at once; MADR is sign-extended and compared unsigned with the whole address register
            struct Now
            {
                uint32_t madr;
                uint64_t address;
                uint64_t want;
            };
            const Now now[] = {{0x1000u, 0x1001u, 1u},
                               {0x1000u, 0x1000u, 0u},
                               {0x80000000u, 0x90000000u, 0u},
                               {0x80000000u, 0xffffffff80000001ull, 1u},
                               {0x500u, 0x100000000ull, 1u}};
            for (const Now &k : now)
            {
                World world;
                put32(channel + 0x10u, k.madr);
                put32(channel, 0x100u);
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&sceDmaWatch>(kAddr_sceDmaWatch, c, rt, {channel, k.address, 1u, 5u});
                    framed = saved(0x10u, 0u, 31u);
                });
                GA2T_CHECK(got == k.want && framed);
                GA2T_CHECK(get32(channel) == 0x100u);
            }
            // any other mode goes to WatchDma with the address and the limit; the message shows both, and its last
            // character moves MADR on. A mode with only the upper half set besides 1 is another mode too.
            for (const uint64_t mode : {uint64_t{0u}, uint64_t{2u}, uint64_t{0x100000001ull}})
            {
                World world;
                seedPrinter(world.runtime);
                putText(kData_Str_DmaSyncTimeout_t176, "t%d/%d|");
                put32(channel, 0x100u);
                put32(channel + 0x10u, 0x10u);
                printHook() = [&](PS2Runtime &) {
                    if (printed().back() == '|')
                        put32(channel + 0x10u, 0x1000u);
                };
                uint64_t got = 9u;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    got = ::t169test::enter<&sceDmaWatch>(kAddr_sceDmaWatch, c, rt, {channel, 0x1000u, mode, 2u});
                });
                GA2T_CHECK(got == 0u);
                GA2T_CHECK(printed() == "t4096/2|");
                GA2T_CHECK((get32(channel) & 0x100u) == 0u); // sceDmaPause ran
                printHook() = nullptr;
            }
        }

        // ------------------------------------------------------------------------------------------------- C05188
        void portMaxCases()
        {
            const uint32_t client = kData_Obj_PadClient_t189, buffer = kData_Buf_PadRpc_t189;
            for (const bool refused : {false, true})
                for (const uint32_t answer : {4u, 0x80000002u})
                {
                    World world;
                    seedPackets(refused ? 0u : 4u);
                    seedClient(client);
                    put32(buffer, 0x99u);
                    put32(buffer + 0xcu, 0x99u);
                    uint64_t got = 9u;
                    bool framed = false;
                    clearStack();
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            marks(c);
                            got = ::t169test::enter<&scePadGetPortMax>(kAddr_scePadGetPortMax, c, rt, {});
                            framed = saved(0x30u, 0x20u, 31u) && saved(0x30u, 0x10u, 16u);
                        },
                        [&](int) {
                            GA2T_CHECK(get32(buffer) == 0xcu);
                            GA2T_CHECK(get32(kPackets + 0x20u) == 1u && get32(kPackets + 0x24u) == 0x80u);
                            GA2T_CHECK(get32(kPackets + 0x28u) == buffer && get32(kPackets + 0x2cu) == 0x80u);
                            put32(buffer + 0xcu, answer);
                            freePackets();
                        });
                    GA2T_CHECK(turns == (refused ? 0 : 1));
                    GA2T_CHECK(got == (refused ? 0u : wide236(answer)));
                    GA2T_CHECK(get32(buffer) == 0xcu && framed);
                }
        }

        // ------------------------------------------------------------------------------------ C05168 C05893
        void interruptCases()
        {
            constexpr uint32_t object = 0x00600000u;
            for (const bool pad : {true, false})
                for (const bool set : {true, false})
                    for (const uint32_t status : {0x00000001u, 0x00010001u})
                    {
                        World world;
                        serveCallback243(world);
                        std::memset(mem(object), 0, 0x20u);
                        const uint32_t callback = set ? kCallStub : 0u;
                        if (pad)
                        {
                            put32(object + 0xcu, 0x80000123u);
                            put32(kData_Word_PadDmaCallback_t186, callback);
                            put32(kData_Word_PadCallbackGp_t186, 0x87654320u);
                        }
                        else
                        {
                            put32(object, callback);
                            put32(object + 4u, 0x80000456u);
                            put32(kData_Word_FsPoffGp_t243, 0x8abcdef0u);
                        }
                        uint64_t gp = 0u, sp = 0u;
                        uint32_t after = 0u;
                        bool framed = false;
                        clearStack();
                        onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                            marks(c);
                            c.cop0_status = status;
                            if (pad)
                                (void)::t169test::enter<&_pad_intr_hdr>(kAddr__pad_intr_hdr, c, rt,
                                                                       {object, 0x0123456789abcdefull});
                            else
                                (void)::t169test::enter<&_sceFs_Poff_Intr>(kAddr__sceFs_Poff_Intr, c, rt, {7u, object});
                            gp = get(c, 28u);
                            sp = get(c, 29u);
                            after = c.cop0_status;
                            framed = saved(0x20u, 0x10u, 31u) && saved(0x20u, 0u, 16u);
                        });
                        const Called243 &got = called243();
                        GA2T_CHECK(got.calls == (set ? 1 : 0));
                        if (set && pad)
                            GA2T_CHECK(got.arg[0] == wide236(0x80000123u) && got.arg[1] == 0x0123456789abcdefull &&
                                       got.gp == wide236(0x87654320u));
                        if (set && !pad)
                            GA2T_CHECK(got.arg[0] == wide236(0x80000456u) && got.arg[1] == object &&
                                       got.gp == wide236(0x8abcdef0u));
                        if (set)
                            GA2T_CHECK(callbackSp243(got.sp, 0x20u));
                        GA2T_CHECK(after == 0x00010001u); // enabled on every path
                        GA2T_CHECK(framed && sp == kSp && gp == 0x00bb1230u);
                    }
        }

        // ------------------------------------------------------------------------------------------------- C05256
        void buffTypeCases()
        {
            constexpr uint32_t mpeg = 0x00600000u, work = 0x00601000u, kIpuCtrl = 0x10002010u;
            struct Case
            {
                uint64_t type;
                bool accepted;
            };
            const Case cases[] = {{0u, true},
                                  {1u, true},
                                  {2u, false},
                                  {0x100000000ull, false},
                                  {0x100000001ull, false},
                                  {0xffffffffffffffffull, false}};
            for (const Case &k : cases)
            {
                World world;
                put32(mpeg + 0x40u, work);
                std::memset(mem(work), 0x5a, 0x900u);
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&sceMpegSetBuffType>(kAddr_sceMpegSetBuffType, c, rt, {mpeg, k.type});
                    framed = saved(0x10u, 0u, 31u);
                });
                GA2T_CHECK(got == (k.accepted ? 1u : 0xffffffffffffffffull) && framed);
                if (!k.accepted)
                {
                    GA2T_CHECK(get32(work + 0x87cu) == 0x5a5a5a5au && get32(work + 0x830u) == 0x5a5a5a5au);
                    continue;
                }
                GA2T_CHECK((world.reg(kIpuCtrl) & 0x00800000u) != 0u);
                GA2T_CHECK(get32(work + 0x87cu) == static_cast<uint32_t>(k.type));
                GA2T_CHECK(get32(work + 0x820u) == 0u);
                GA2T_CHECK(get32(work + 0x830u) == (k.type == 0u ? 0x70003600u : work + 0xe80u));
                GA2T_CHECK(get32(work + 0x5a0u) == (k.type == 0u ? 0x70000000u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------------------- C05283
        void demuxCases()
        {
            constexpr uint32_t mpeg = 0x00600000u, work = 0x00601000u, table = 0x00602000u, data = 0x00603000u;
            for (const int32_t bytes : {0x100, 0})
            {
                World world;
                serveCallback243(world);
                called243().result = 1u;
                std::memset(mem(data), 0, 0x100u);
                // one PES packet (stream 0xe0, MPEG-2 header without time stamps, 4 payload bytes), then the end code
                const uint8_t stream[]{0x00, 0x00, 0x01, 0xe0, 0x00, 0x07, 0x80, 0x00, 0x00, 0xa0, 0xa1, 0xa2, 0xa3,
                                       0x00, 0x00, 0x01, 0xb9};
                std::memcpy(mem(data), stream, sizeof stream);
                put32(mpeg + 0x40u, work);
                put32(work + 0x60u, table);
                put32(work + 0x64u, 1u);
                std::memset(mem(table), 0, 0x20u);
                put32(table + 4u, 0xbdu); // the default handler's tag 0xbdff000000
                put32(table, 0xff000000u);
                put32(table + 0x10u, kCallStub);
                put32(table + 0x14u, 0x80000077u);
                put32(table + 0x18u, 0x00665544u);
                std::memset(mem(kData_Tab_2ee680_t138), 0, 16u);
                uint64_t got = 9u;
                uint32_t reader = 0u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&Sce_MpegDemuxPss_C05283>(kAddr_Sce_MpegDemuxPss_C05283, c, rt,
                                                                     {mpeg, data, static_cast<uint32_t>(bytes)});
                    framed = saved(0x10u, 0u, 31u);
                });
                const Called243 &seen = called243();
                GA2T_CHECK(framed);
                if (bytes == 0)
                {
                    GA2T_CHECK(seen.calls == 0 && got == 0u);
                    continue;
                }
                GA2T_CHECK(seen.calls == 1 && seen.arg[0] == mpeg);
                GA2T_CHECK(seen.arg[2] == wide236(0x80000077u) && seen.gp == 0x00665544u);
                GA2T_CHECK(got == 13u);
                // the argument block is at +0x80 of the callee's frame, below ours; its ring words are 0, -1, -1
                reader = static_cast<uint32_t>(seen.arg[1]) - 0x80u;
                GA2T_CHECK(reader == kSp - 0x10u - 0x150u);
                GA2T_CHECK(get32(reader + 0x10u) == data);
                GA2T_CHECK(get32(reader + 0x1cu) == 0u && get32(reader + 0x20u) == 0xffffffffu &&
                           get32(reader + 0x24u) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------ C05267 C05268
        void dmaCallbackCases()
        {
            constexpr uint32_t mpeg = 0x00600000u, work = 0x00601000u, record = work + 0x68u;
            {
                World world;
                put32(mpeg + 0x40u, work);
                std::memset(mem(record - 8u), 0x5a, 0x40u);
                world.setReg(0x1000b410u, 0x00200100u);
                world.setReg(0x1000b420u, 0x20u);
                world.setReg(0x1000b430u, 0x00300000u);
                world.setReg(0x1000b010u, 0x00400200u);
                world.setReg(0x1000b020u, 0x30u);
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&Sce_MpegStopDmaCallback_C05267>(kAddr_Sce_MpegStopDmaCallback_C05267, c, rt,
                                                                            {mpeg});
                    framed = saved(0x10u, 0u, 31u);
                });
                GA2T_CHECK(got == 1u && framed);
                GA2T_CHECK(get32(record) == 0x00200100u && get32(record + 4u) == 0x00300000u);
                GA2T_CHECK(get32(record + 8u) == 0x20u);
                GA2T_CHECK(get32(record + 0x10u) == 0x00400200u && get32(record + 0x14u) == 0x30u);
                GA2T_CHECK(get32(record - 4u) == 0x5a5a5a5au && get32(record + 0x24u) == 0x5a5a5a5au);
            }
            {
                World world;
                put32(mpeg + 0x40u, work);
                std::memset(mem(record), 0, 0x24u);
                // Keep DMA disabled while inspecting the registers programmed by restart.
                world.setReg(0x1000e000u, 0u);
                put32(record, 0x00200100u);
                put32(record + 4u, 0x00300000u);
                put32(record + 8u, 0x20u);
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&Sce_MpegRestartDmaCallback_C05268>(kAddr_Sce_MpegRestartDmaCallback_C05268, c,
                                                                               rt, {mpeg});
                    framed = saved(0x10u, 0u, 31u);
                });
                GA2T_CHECK(got == 1u && framed);
                GA2T_CHECK(world.reg(0x1000b410u) == 0x00200100u && world.reg(0x1000b430u) == 0x00300000u);
                GA2T_CHECK(world.reg(0x1000b420u) == 0x20u);
            }
        }

        // ------------------------------------------------------------------------------------ C05868 C05872
        void refuseDma243(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void sifAlarmCases()
        {
            constexpr uint32_t packet = 0x00600000u, source = 0x00601000u, refusePc = 0x002bfcc0u;
            for (const bool data : {true, false})
                for (const bool refused : {false, true})
                {
                    World world;
                    const uint32_t iop = world.runtime.allocateIopMemory(0x200u, 64u);
                    put32(kData_Word_SifCmdData_t157, iop);
                    std::memset(mem(packet), 0, 0x40u);
                    put32(packet + 0x24u, source);
                    put32(packet + 0x28u, iop + 0x100u);
                    put32(packet + 0x2cu, 0x30u);
                    std::memset(mem(source), 0x3c, 0x40u);
                    if (refused)
                    {
                        world.runtime.registerFunction(refusePc, &refuseDma243);
                        world.runtime.setEeSyscallOverride(world.ram, static_cast<uint32_t>(-119), refusePc);
                    }
                    uint64_t got = 9u;
                    bool framed = false;
                    clearStack();
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        if (data)
                            got = ::t169test::enter<&_alarm_rdata>(kAddr__alarm_rdata, c, rt, {1u, 2u, 3u, packet});
                        else
                            got = ::t169test::enter<&_alarm_bind>(kAddr__alarm_bind, c, rt, {1u, 2u, 3u, packet});
                        framed = saved(0x10u, 0u, 31u);
                    });
                    GA2T_CHECK(got == (refused ? 0x800u : 0u) && framed);
                    // the command header: packet size 0x40, the data length and destination (0 for a bind)
                    GA2T_CHECK(get32(packet) == (data ? (0x30u << 8u) | 0x40u : 0x40u));
                    GA2T_CHECK(get32(packet + 4u) == (data ? iop + 0x100u : 0u));
                    GA2T_CHECK(get32(packet + 8u) == 0x80000008u);
                }
        }

        // ------------------------------------------------------------------------------------------------- C05952
        void loadElfCases()
        {
            const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
            constexpr uint32_t path = 0x00610800u, section = 0x00612800u, out = 0x00613000u, odd = 0x00614000u;
            for (const bool bound : {true, false})
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(bound ? 4u : 0u);
                seedClient(client);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_LfBound_t190, bound ? 0u : 0xffffffffu);
                put32(kData_Word_834068, 1u);
                put32(kData_Word_2d2518, 1u);
                put32(kData_Word_2d25dc, odd);
                put32(odd, 3u);
                putText(path, "host:a.elf");
                putText(section, ".text");
                std::memset(mem(block), 0xaa, 0x200u);
                put32(out, 0x11u);
                put32(out + 4u, 0x22u);
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        got = ::t169test::enter<&Sce_SifLoadElfPart_C05952>(kAddr_Sce_SifLoadElfPart_C05952, c, rt,
                                                                           {path, section, out});
                        framed = saved(0x10u, 0u, 31u);
                    },
                    [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 1u); // loader function 1
                        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(block + 8u)), "host:a.elf") == 0);
                        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(block + 0x104u)), ".text") == 0);
                        put32(block, 0x00100008u);
                        put32(block + 4u, 0x00200000u);
                    });
                GA2T_CHECK(framed);
                if (bound)
                {
                    GA2T_CHECK(turns == 1 && got == 0u);
                    GA2T_CHECK(get32(out) == 0x00100008u && get32(out + 4u) == 0x00200000u);
                }
                else
                {
                    GA2T_CHECK(turns == 0 && got == 0xffffffffffff0000ull);
                    GA2T_CHECK(get32(out) == 0x11u && get32(out + 4u) == 0x22u);
                }
            }
        }
    }

    using ::ga2test::counters;

    int runW243Dma()
    {
        const int before = counters().failures;
        w243b::dmaRecvCases();
        w243b::dmaWatchCases();
        w243b::portMaxCases();
        w243b::interruptCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Dma);

    int runW243Mpeg()
    {
        const int before = counters().failures;
        w243b::buffTypeCases();
        w243b::demuxCases();
        w243b::dmaCallbackCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Mpeg);

    int runW243Sif()
    {
        const int before = counters().failures;
        w243b::sifAlarmCases();
        w243b::loadElfCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Sif);
}
GA2_END_DISC_NS
