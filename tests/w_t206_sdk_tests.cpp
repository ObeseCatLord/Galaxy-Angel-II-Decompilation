// t206: sceCdStStop (C05226), sceSifInitIopHeap (C05927), sceSdRemoteInit (C05232), _send_to_iop (C05171), the screen
// shot writer (C04656) and the file head reader (C05117). Expected values come from the listings; the server threads
// follow w_t198_sdk_tests.cpp and w_t201_sce_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kPathD = 0x00a00000u, kOutD = 0x00a01000u, kDestD = 0x00a02000u, kWordsD = 0x00a03000u,
                           kBlockD = 0x00a04000u, kWorkD = 0x00a10000u;

        void readOnlyD()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        template <class Body>
        void inThreadD(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                readOnlyD();
                ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                body(c);
            });
        }

        // the libcdvd state the calls need: initialised, nothing running; then one semaphore at a time
        void cdCommonD(World &world)
        {
            seedPrinter(world.runtime);
            seedPackets(4u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 2u);
            put32(kData_Word_CdRcmdSema_t107, 3u);
            put32(kData_Word_CdBusy_t173, 0u);
        }
        void cdSemaD(World &world, uint32_t semaWord, uint32_t boundWord, int count)
        {
            put32(semaWord, static_cast<uint32_t>(world.semaphore(count)));
            put32(boundWord, 0u);
        }

        // ------------------------------------------------------------------------------------------- C05226
        void streamStopCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195,
                           answer = kData_Buf_CdStreamReceive_t195;
            World world;
            cdCommonD(world);
            cdSemaD(world, kData_Word_CdNcmdSema_t190, kData_Word_CdNcmdBound_t190, 1);
            seedClient(client);
            put32(kData_Word_CdDebug_t192, 0u);
            put32(kData_Word_CdStStop_t206, 0x99u);
            std::memset(mem(block), 0xaa, 0x20u);
            const uint8_t mode[3]{0x11u, 0x22u, 0x33u};
            std::memcpy(mem(kData_Buf_CdStMode_t206), mode, 3u);
            int32_t result = 1234;
            const int turns = served(
                world, client,
                [&](R5900Context &c, PS2Runtime &) {
                    readOnlyD();
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    result = sceCdStStop();
                },
                [&](int) {
                    GA2T_CHECK(get32(kPackets + 0x20u) == 9u && get32(kPackets + 0x24u) == 0x14u);
                    GA2T_CHECK(get32(block) == 0u && get32(block + 4u) == 0u && get32(block + 8u) == 0u);
                    GA2T_CHECK(get32(block + 0xcu) == 3u && get32(block + 0x10u) == 0xaa332211u);
                    put32(answer, 0x77u);
                });
            GA2T_CHECK(turns == 1 && result == 0x77);
            GA2T_CHECK(get32(kData_Word_CdStStop_t206) == 0u);
        }

        // ------------------------------------------------------------------------------------------- C05927, C05232
        void bindCases()
        {
            for (const bool sound : {false, true})
                for (const int rounds : {0, 1, 2})
                {
                    World world;
                    seedPrinter(world.runtime);
                    const uint32_t client = sound ? kData_Sif_ClientSdRemote_t206 : kData_Sif_ClientIopHeap_t206;
                    seedPackets(rounds == 0 ? 0u : 4u); // no free packet: the bind fails
                    seedClient(client);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    putText(kData_Str_SdRemoteBindFailed_t206, "bind failed|");
                    put32(kData_Word_IopHeapReady_t206, 9u);
                    put32(kData_Word_SdRemoteA_t206, 9u);
                    put32(kData_Word_SdRemoteB_t206, 9u);
                    int32_t result = 1234;
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &) {
                            readOnlyD();
                            ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                            result = sound ? sceSdRemoteInit() : sceSifInitIopHeap();
                        },
                        [&](int turn) {
                            const uint32_t packet = get32(client);
                            GA2T_CHECK(get32(packet + 0x20u) == (sound ? 0x80000701u : 0x80000003u));
                            put32(client + 0x24u, turn + 1 == rounds ? 0x1234u : 0u);
                            freePackets();
                        });
                    GA2T_CHECK(turns == rounds);
                    GA2T_CHECK(result == (rounds == 0 ? -1 : 0));
                    GA2T_CHECK(printed() == (sound && rounds == 0 ? "bind failed|" : ""));
                    const bool heapDone = !sound && rounds != 0, soundDone = sound && rounds != 0;
                    GA2T_CHECK(get32(kData_Word_IopHeapReady_t206) == (heapDone ? 0u : 9u));
                    GA2T_CHECK(get32(kData_Word_SdRemoteA_t206) == (soundDone ? 0u : 9u));
                    GA2T_CHECK(get32(kData_Word_SdRemoteB_t206) == (soundDone ? 0u : 9u));
                }
        }

        // ------------------------------------------------------------------------------------------- C05171
        constexpr uint32_t kStatStub = 0x002bfc00u, kDmaStub = 0x002bfc40u;
        int32_t g_statResult = 0, g_dmaResult = 0;
        unsigned g_statCalls = 0, g_dmaCalls = 0;
        uint32_t g_statId = 0, g_descriptor[4] = {};
        void statStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_statCalls;
            g_statId = static_cast<uint32_t>(get(*ctx, 4u));
            set(*ctx, 2u, static_cast<uint64_t>(static_cast<int64_t>(g_statResult)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void dmaStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_dmaCalls;
            const uint32_t at = static_cast<uint32_t>(get(*ctx, 4u));
            for (uint32_t i = 0; i < 4u; ++i)
                g_descriptor[i] = get32(at + 4u * i);
            set(*ctx, 2u, static_cast<uint64_t>(static_cast<int64_t>(g_dmaResult)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void sendCases()
        {
            struct Case
            {
                uint32_t port, slot, last;
                int32_t stat, dma, verbose;
            };
            const Case cases[] = {{0u, 0u, 0u, 0, 5, 1}, {1u, 2u, 9u, -1, 6, 0}, {1u, 3u, 9u, 0, 7, 1},
                                  {0u, 1u, 9u, 1, 7, 0}, {1u, 1u, 0u, 0, 0, 1},  {0u, 2u, 9u, -1, 0, 0}};
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                world.runtime.registerFunction(kStatStub, &statStub);
                world.runtime.registerFunction(kDmaStub, &dmaStub);
                const uint32_t entry = kData_Table_PadSend_t206 + 0x1cu * k.slot + 0x70u * k.port;
                std::memset(mem(kData_Table_PadSend_t206), 0, 0x100u);
                put32(entry + 4u, kBlockD);
                put32(entry + 8u, 0x00123400u);
                put32(entry + 0xcu, k.last);
                put32(kBlockD, 4u + k.slot);
                put32(kData_Word_PadVerbose_t206, static_cast<uint32_t>(k.verbose));
                putText(kData_Str_PadSendFailed_t206, "send failed|");
                g_statResult = k.stat;
                g_dmaResult = k.dma;
                g_statCalls = g_dmaCalls = 0u;
                int32_t result = 1234;
                inThreadD(world, [&](R5900Context &) {
                    (void)SetSyscall_C05970(0x76u, kStatStub);
                    (void)SetSyscall_C05970(0x77u, kDmaStub);
                    result = _send_to_iop(k.port, k.slot);
                });
                const bool busy = k.last != 0u && k.stat >= 0;
                const bool sent = !busy && k.dma != 0;
                GA2T_CHECK(g_statCalls == (k.last != 0u ? 1u : 0u));
                GA2T_CHECK(k.last == 0u || g_statId == k.last);
                GA2T_CHECK(g_dmaCalls == (busy ? 0u : 1u));
                GA2T_CHECK(result == (sent ? 1 : 0));
                const uint32_t counter = 4u + k.slot + (busy ? 0u : 1u);
                GA2T_CHECK(get32(kBlockD) == counter);
                if (!busy)
                {
                    GA2T_CHECK(g_descriptor[0] == kBlockD);
                    GA2T_CHECK(g_descriptor[1] == 0x00123400u + ((counter & 1u) != 0u ? 0x20u : 0u));
                    GA2T_CHECK(g_descriptor[2] == 0x20u && g_descriptor[3] == 0u);
                }
                GA2T_CHECK(get32(entry + 0xcu) == (sent ? static_cast<uint32_t>(k.dma) : k.last));
                GA2T_CHECK(printed() == (!sent && k.verbose != 0 ? "send failed|" : ""));
            }
        }

        // ------------------------------------------------------------------------------------------- C04656
        // the file service refuses at once: the three words of its check differ (-65540)
        void seedFileRefusal(World &world)
        {
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kWordsD), 0, 0x40u);
            put32(kData_Word_833ba8_t83, 1u);
            put32(kData_Word_2d2518_t83, 2u);
            put32(kData_Ptr_2d25d0_t83, kWordsD);
            put32(kWordsD, 3u);
        }

        void shotStrings()
        {
            putText(kData_Str_ShotWarnFmt_t206, "W:%s|");
            putText(kData_Str_ShotOpenFailed_t206, "open");
            putText(kData_Str_ShotOpenPath_t206, "path %s|");
            putText(kData_Str_ShotExecFailedA_t206, "exec");
            putText(kData_Str_ShotExecFailedB_t206, "store|");
            putText(kData_Str_ShotNameFmt_t206, "%s%d");
            putText(kData_Str_ShotPrefix_t206, "shot");
            putText(kData_Str_ShotInfo_t206, "%s %d %d %d %d %d|");
            putText(kData_Str_ShotDone_t206, "done|");
            putText(kData_Str_StoreImageDma1_t179, "[dma1]");
            putText(kData_Str_StoreImageDma2_t179, "[dma2]");
            putText(kData_Str_StoreImageGs_t179, "[gs]");
            putText(kData_Str_StoreImageVif_t179, "[vif]");
        }

        uint32_t wide5(uint32_t c) { return ((c << 3) | (c >> 2)) & 0xffu; }

        void shotRefusalCases()
        {
            struct Case
            {
                uint64_t psm, size;
                uint32_t width, height;
            };
            // the smallest buffers: 16 bit 5x3: (1 + 2) * 64 = 192; 24 bit 5x3: (1 + 2) * 64 = 192
            const Case cases[] = {{3u, 0x10000u, 5u, 3u},   {0x100000000ull, 0x10000u, 5u, 3u},
                                  {2u, 191u, 5u, 3u},       {0u, 191u, 5u, 3u}};
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                shotStrings();
                put32(kData_Word_ShotCounter_t206, 4u);
                std::memset(mem(kWorkD), 0x5c, 0x400u);
                int32_t result = 1234;
                inThreadD(world, [&](R5900Context &) {
                    result = Game_SaveScreenShot_C04656(0x100u, k.width, k.height, k.psm, kWorkD, k.size);
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kData_Word_ShotCounter_t206) == 4u);
                for (uint32_t i = 0; i < 0x400u; ++i)
                    GA2T_CHECK(*mem(kWorkD + i) == 0x5cu);
            }
        }

        void shotCases()
        {
            for (const uint64_t psm : {2u, 10u, 0u, 1u})
                for (const uint32_t width : {5u, 8u})
                {
                    const bool half16 = psm == 2u || psm == 10u;
                    // whole groups of 128 bytes: the runtime delivers a store by DMA only, not through the VIF1 FIFO
                    const uint32_t height = half16 ? 64u : 128u;
                    const uint32_t imageBytes = width * height * (half16 ? 2u : 3u);
                    const uint32_t out = kWorkD + ((imageBytes + 63u) / 64u) * 64u;
                    World world;
                    seedPrinter(world.runtime);
                    t185test::seedStdout();
                    shotStrings();
                    seedFileRefusal(world);
                    put32(kData_Word_ShotCounter_t206, 4u);
                    std::memset(mem(kWorkD), 0, 0x8000u);
                    // the GS takes the store's packet (and raises FINISH) once the runtime has wired it
                    GA2T_CHECK(world.runtime.syncCoreSubsystems());
                    // the picture in GS memory is whatever the store brings; the conversion below reads what it wrote
                    for (uint32_t i = 0; i < 0x100000u; ++i)
                        world.runtime.memory().getGSVRAM()[i] = static_cast<uint8_t>(i * 7u + (i >> 8) + 1u);
                    int32_t result = 1234;
                    inThreadD(world, [&](R5900Context &) {
                        result = Game_SaveScreenShot_C04656(0x100u, width, height, psm, kWorkD, 0x8000u);
                    });
                    const std::string text = t185test::printed();
                    GA2T_CHECK(result == 1);
                    GA2T_CHECK(*mem(kWorkD + 1u) != 0u); // the stored picture is not blank
                    GA2T_CHECK(get32(kData_Word_ShotCounter_t206) == 5u);
                    const uint32_t row = (width * 3u + 3u) / 4u * 4u;
                    const uint32_t data = row * height, file = data + 0x36u;
                    GA2T_CHECK(half(out) == 0x4d42u && get32(out + 2u) == file && get32(out + 6u) == 0u);
                    GA2T_CHECK(get32(out + 0xau) == 0x36u && get32(out + 0xeu) == 0x28u);
                    GA2T_CHECK(get32(out + 0x12u) == width && get32(out + 0x16u) == height);
                    GA2T_CHECK(half(out + 0x1au) == 1u && half(out + 0x1cu) == 0x18u);
                    GA2T_CHECK(get32(out + 0x1eu) == 0u && get32(out + 0x22u) == data);
                    uint32_t at = out + 0x36u;
                    for (int32_t y = static_cast<int32_t>(height) - 1; y >= 0; --y)
                    {
                        for (uint32_t x = 0; x < width; ++x, at += 3u)
                        {
                            const uint32_t index = static_cast<uint32_t>(y) * width + x;
                            if (half16)
                            {
                                const uint32_t v = half(kWorkD + 2u * index);
                                GA2T_CHECK(*mem(at) == wide5((v >> 10) & 31u) && *mem(at + 1u) == wide5((v >> 5) & 31u) &&
                                           *mem(at + 2u) == wide5(v & 31u));
                            }
                            else
                                GA2T_CHECK(*mem(at) == *mem(kWorkD + 3u * index + 2u) &&
                                           *mem(at + 1u) == *mem(kWorkD + 3u * index + 1u) &&
                                           *mem(at + 2u) == *mem(kWorkD + 3u * index));
                        }
                        if (half16)
                            at += row - 3u * width; // the 16 bit path pads its rows, the 24 bit path does not
                    }
                    const std::string want = "shot4 256 " + std::to_string(width) + " " + std::to_string(height) + " " + std::to_string(psm) + " " +
                                             std::to_string(file) + "|done|";
                    GA2T_CHECK(text == want);
                }
        }

        // ------------------------------------------------------------------------------------------- C05117
        void loadStrings()
        {
            putText(kData_Str_LoadCdrom_t206, "cdrom0");
            putText(kData_Str_LoadVersionNone_t206, "");
            putText(kData_Str_LoadVersion_t206, ";1");
            putText(kData_Str_LoadFmtCd_t206, "%s%s");
            putText(kData_Str_LoadFmtJoin_t206, "%s:%s");
            std::memcpy(mem(kData_Str_LoadDevice_t206), "host0", 6u);
            for (uint32_t c = 'a'; c <= 'z'; ++c)
                *mem(kData_CtypeTable + c) = 2u;
        }

        std::string frameText(uint32_t at) { return reinterpret_cast<const char *>(mem(at)); }

        void loadCases()
        {
            struct Case
            {
                const char *path, *full, *after;
                bool disc;
            };
            const Case cases[] = {
                {"data/a.bin", "host0:data/a.bin", "data/a.bin", false},
                {"host:dir/b.x", "host:dir/b.x", "host:dir/b.x", false},
                {"cdrom0:/dir/c-1.bin", "\\DIR\\C-1.BIN;1", "cdrom0:\\DIR\\C-1.BIN", true},
                {"cdrom0:\\d.e;2", "\\D.E;2", "cdrom0:\\D.E;2", true},
                {"cdrom0:", ";1", "cdrom0:", true},
            };
            const uint32_t sp = kSp - 0x1c0u;
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                loadStrings();
                seedFileRefusal(world);
                if (k.disc)
                {
                    cdCommonD(world);
                    cdSemaD(world, kData_Word_CdScmdSema_t190, kData_Word_CdScmdBound_t190, 0);     // status: -1
                    cdSemaD(world, kData_Word_CdSearchSema_t192, kData_Word_CdSearchBound_t192, 0); // not found
                    put32(kData_Word_CdDebug_t190, 0u);
                    put32(kData_Word_CdDebug_t192, 0u);
                }
                putText(kPathD, k.path);
                put32(kOutD, 0x99u);
                int32_t result = 1234;
                inThreadD(world, [&](R5900Context &) {
                    result = Common_ReadFileHead_C05117(gptr<const char>(kPathD), kDestD, gptr<uint32_t>(kOutD));
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kOutD) == 0x99u);
                GA2T_CHECK(frameText(sp) == k.full);
                GA2T_CHECK(frameText(kPathD) == k.after);
            }
            // found on the disc: the size is stored and one sector is asked for
            {
                const uint32_t client = kData_Sif_ClientCdSearch_t192, block = kData_Buf_CdSearchSend_t192,
                               answer = kData_Buf_CdSearchReceive_t192;
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                loadStrings();
                cdCommonD(world);
                cdSemaD(world, kData_Word_CdScmdSema_t190, kData_Word_CdScmdBound_t190, 0);
                cdSemaD(world, kData_Word_CdSearchSema_t192, kData_Word_CdSearchBound_t192, 1);
                cdSemaD(world, kData_Word_CdNcmdSema_t190, kData_Word_CdNcmdBound_t190, 1);
                seedClient(client);
                seedClient(kData_CdNcmdClient_t202);
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Word_CdDebug_t192, 0u);
                put32(kData_CdFlags_t202, 1u);
                putText(kPathD, "cdrom0:\\A.BIN");
                std::memset(mem(kData_CdReadSend_t202), 0xaa, 0x18u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &) {
                        readOnlyD();
                        ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                        result = Common_ReadFileHead_C05117(gptr<const char>(kPathD), kDestD, gptr<uint32_t>(kOutD));
                    },
                    [&](int) {
                        put32(block, 0x1234u);
                        put32(block + 4u, 0x5678u);
                        put32(answer, 1u);
                        freePackets();
                        put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u); // the read's call is not sent
                    });
                GA2T_CHECK(turns == 1 && result == 1);
                GA2T_CHECK(get32(kOutD) == 0x5678u);
                GA2T_CHECK(get32(kData_CdReadSend_t202) == 0x1234u && get32(kData_CdReadSend_t202 + 4u) == 1u);
                GA2T_CHECK(get32(kData_CdReadSend_t202 + 8u) == kDestD);
                GA2T_CHECK((get32(kData_CdReadSend_t202 + 0xcu) & 0xffffffu) == 0u);
            }
        }
    }

    int runW206Sdk()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        streamStopCases();
        bindCases();
        sendCases();
        shotRefusalCases();
        shotCases();
        loadCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Sdk);
}
GA2_END_DISC_NS
