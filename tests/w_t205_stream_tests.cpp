// t205 tests: the stream file open and read (C05111, C05116), the stream request (C04428) and abort (C05615). Expected
// values are worked out from the listings; the services below run on fiber threads or from a kernel script.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/data_addr_wave_t83.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_t179_support.h"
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

    namespace stream205
    {
        using namespace t194test;

        constexpr uint32_t kSelf = 0x00600000u, kPath = 0x00601000u, kWords = 0x00604000u, kBuffer = 0x00610000u,
                           kOut = 0x00620000u;

        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // ---------------------------------------------------------------- C05111
        struct Fio
        {
            int fsSema = 0, iobSema = 0;
            unsigned calls = 0, waits = 0;
            uint32_t function = 0u;
        };
        void seedFio(World &world, Fio &f)
        {
            // the real formatter writes the path into memory (seedPrinter would capture what it emits)
            t185test::seedStdout();
            seedPackets(8u);
            seedClient(kData_Sif_ClientFio_t201);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            f.fsSema = world.semaphore(1);
            f.iobSema = world.semaphore(1);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(f.fsSema));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(f.iobSema));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kData_Table_FioIob_t201), 0, 0x200u);
            std::memset(mem(kData_Buf_FioPacket_t201), 0x5a, 0x440u);
            std::memset(mem(kWords), 0, 0x40u); // the three words of the check are equal: it passes
            // the seek that follows an open uses the same service, table and init word
            put32(kData_Word_2d25cc_t106, static_cast<uint32_t>(world.semaphore(1)));
            putText(kData_Str_StreamCdDevice_t205, "cdrom0");
            putText(kData_Str_StreamDefaultDevice_t205, "host9");
            putText(kData_Str_StreamPathFormat_t205, "%s|%s");
        }

        void openCases()
        {
            struct Case
            {
                const char *path;
                const char *built; // nullptr: nothing is opened
                bool checkFails;
                int32_t service, fd;
                int32_t offset;
                uint32_t mode;
            };
            const Case cases[] = {
                {"cdrom0:\\A.BIN;1", nullptr, false, 0, 0, 0, 3u},
                {"host0:dir/b.bin", "host0|dir/b.bin", true, 0, -65540, 5, 7u},
                {"cdrom:x", "cdrom|x", true, 0, -65540, 0, 1u},
                {":y", "|y", true, 0, -65540, 0, 1u},
                {"plain/name", "host9|plain/name", true, 0, -65540, 0, 2u},
                {"plain", "host9|plain", false, 5, 0, 0x800, 0x80000001u},
                {"mc0:z", "mc0|z", false, -5, -5, 4, 1u},
            };
            for (const Case &k : cases)
            {
                World world;
                Fio f;
                readOnly();
                seedFio(world, f);
                if (k.checkFails)
                {
                    put32(kData_Word_833ba8_t83, 1u);
                    put32(kData_Word_2d2518_t83, 2u);
                    put32(kData_Ptr_2d25d0_t83, kWords);
                    put32(kWords, 3u);
                }
                std::memset(mem(kSelf), 0xc3, 0x40u);
                putText(kPath, k.path);
                put32(kData_Word_CdStreamError_t205, 0x77u);
                const uint32_t sp = kSp - 0x180u;
                // the result words sit in the callees' frames: sceOpen 0x150 bytes, sceLseek 0xc0
                const uint32_t openResult = sp - 0x150u + 0x30u, seekResult = sp - 0xc0u + 0x30u;
                const uint32_t client = kData_Sif_ClientFio_t201, packet = kData_Buf_FioPacket_t201;
                const bool served = k.built != nullptr && !k.checkFails;
                const bool sought = served && k.fd >= 0;
                int32_t result = 1234;
                bool done = false;
                std::string sent;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        set(c, 29u, kSp);
                        result = static_cast<int32_t>(enter<&Sce_StreamFileOpen_C05111>(
                            kAddr_Sce_StreamFileOpen_C05111, c, rt, {kSelf, kPath, sx(static_cast<uint32_t>(k.offset)),
                                                                     k.mode}));
                        done = true;
                    },
                    [&](R5900Context &c, PS2Runtime &rt) {
                        for (unsigned n = 0; n < 8u && !done; ++n)
                        {
                            int id = static_cast<int32_t>(get32(client + 8u));
                            if (rt.eeScheduler().semaphore(id) != nullptr && world.waiters(id) == 1u)
                            { // the call
                                ++f.calls;
                                const uint32_t entry = kPackets; // the slot the reply freed is taken again
                                f.function = get32(entry + 0x20u);
                                if (f.calls == 1u)
                                {
                                    sent = reinterpret_cast<const char *>(mem(packet + 0x14u));
                                    GA2T_CHECK(f.function == 0u && get32(packet + 0xcu) == 1u);
                                }
                                else
                                { // the seek: the handle the open returned, the offset, from the start
                                    GA2T_CHECK(f.function == 4u);
                                    GA2T_CHECK(get32(packet + 0xcu) == static_cast<uint32_t>(k.service));
                                    GA2T_CHECK(get32(packet + 0x10u) == static_cast<uint32_t>(k.offset));
                                    GA2T_CHECK(get32(packet + 0x14u) == 0u && get32(packet + 0x18u) == 0u);
                                }
                                put32(get32(entry + 0x28u), 1u);
                                freePackets();
                            }
                            else
                            { // the service's result
                                id = static_cast<int32_t>(get32(packet));
                                if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                    return;
                                const uint32_t at = f.waits++ == 0u ? openResult : seekResult;
                                GA2T_CHECK(get32(packet + 4u) == at);
                                put32(at, static_cast<uint32_t>(k.service));
                            }
                            ::ga2::g_env.ctx = &c;
                            (void)SignalSema(static_cast<uint64_t>(id));
                        }
                    },
                    2);
                GA2T_CHECK(done);
                GA2T_CHECK(get32(kData_Word_CdStreamError_t205) == 0u);
                const unsigned requests = sought ? 2u : served ? 1u : 0u;
                GA2T_CHECK(f.calls == requests && f.waits == requests);
                if (k.built == nullptr)
                {
                    GA2T_CHECK(result == 0);
                    for (uint32_t i = 0; i < 0x40u; i += 4u)
                        GA2T_CHECK(get32(kSelf + i) == 0xc3c3c3c3u);
                    continue;
                }
                const std::string built = reinterpret_cast<const char *>(mem(sp));
                if (built != k.built)
                    std::fprintf(stderr, "t205 open: built '%s' want '%s'\n", built.c_str(), k.built);
                GA2T_CHECK(built == k.built);
                if (served)
                    GA2T_CHECK(sent == k.built);
                GA2T_CHECK(get32(kSelf) == 1u);
                GA2T_CHECK(get32(kSelf + 0x30u) == static_cast<uint32_t>(k.fd));
                GA2T_CHECK(result == (k.fd < 0 ? 0 : 1));
                GA2T_CHECK(get32(kSelf + 4u) == (k.fd < 0 ? 0xc3c3c3c3u : k.mode));
                GA2T_CHECK(get32(kSelf + 8u) == 0xc3c3c3c3u && get32(kSelf + 0x34u) == 0xc3c3c3c3u);
            }
        }

        // ---------------------------------------------------------------- C05116
        void readCdCases()
        {
            struct Case
            {
                uint32_t init, error;
                int64_t size;
                uint64_t mode;
                const char *printed;
                int32_t result;
            };
            const Case cases[] = {
                {0u, 0u, 0x2800, 1u, "r5;", 0},
                {0u, 9u, 0x2800, 1u, "r5;", -1},
                {0u, 0u, 0x7ff, 0u, "r0;", 0},
                {0u, 0u, 0x100000000ll + 0x1000, 0u, "r2;", 0},
                {0u, 0u, -0x800, 0u, "r-1;", 0},
                {1u, 0u, 0, 1u, "r0;n15;e;", 0},
                {1u, 0u, 0, 0u, "r0;n15;", 0},
                {1u, 0u, 0, 2u, "r0;n15;", 0},
                {1u, 0u, 0, 0x100000001ull, "r0;n15;", 0},
            };
            for (const Case &k : cases)
            {
                World world;
                readOnly();
                seedPrinter(world.runtime);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                const int sema = world.semaphore(0); // another command holds the drive: the stream call gives up
                put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(sema));
                put32(kData_Word_CdNcmdBound_t190, 0u);
                put32(kData_Word_CdBusy_t173, 0u);
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Word_CdStreamDebug_t203, 1u);
                put32(kData_Word_CdStreamInit_t203, k.init);
                putText(kData_Str_CdStRead_t203, "r%d;");
                putText(kData_Str_CdStReadError_t203, "x;");
                putText(kData_Str_CdStReadEnd_t203, "e;");
                putText(kData_Str_CdNcmdBusy_t190, "n%d;"); // the drive is held: stream command 15 is refused
                put32(kSelf, 0u);
                put32(kData_Word_CdStreamError_t205, k.error);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Sce_StreamFileRead_C05116>(
                        kAddr_Sce_StreamFileRead_C05116, c, rt,
                        {kSelf, kBuffer, static_cast<uint64_t>(k.size), k.mode}));
                });
                const std::string text = t194test::printed();
                if (text != k.printed)
                    std::fprintf(stderr, "t205 read: printed '%s' want '%s'\n", text.c_str(), k.printed);
                GA2T_CHECK(text == k.printed);
                GA2T_CHECK(result == k.result);
            }
        }
        void readFileCases()
        {
            // the request is written to the send block, and without a free packet the call fails
            for (const int64_t size : {int64_t{0x40}, int64_t{0x800}})
            {
                World world;
                readOnly();
                seedPrinter(world.runtime);
                seedPackets(0u);
                seedClient(kData_Sif_ClientFs_t200);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                const int fsSema = world.semaphore(1), iobSema = world.semaphore(1), queueSema = world.semaphore(1);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fsSema));
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iobSema));
                put32(kData_Word_2d25cc_t106, static_cast<uint32_t>(queueSema));
                put32(kData_FsInitDone_t202, 1u);
                const uint32_t fd = 5u, entry = kData_FsIobTable_t202 + (fd << 4);
                put32(entry, 0x41u);
                put32(entry + 4u, 1u);
                put32(kSelf, 1u);
                put32(kSelf + 0x30u, fd);
                std::memset(mem(kData_FsSend_t202), 0xee, 0x40u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Sce_StreamFileRead_C05116>(
                        kAddr_Sce_StreamFileRead_C05116, c, rt, {kSelf, kBuffer, static_cast<uint64_t>(size), 1u}));
                });
                GA2T_CHECK(result < 0);
                GA2T_CHECK(get32(kData_FsSend_t202 + 0xcu) == 0x41u);
                GA2T_CHECK(get32(kData_FsSend_t202 + 0x10u) == kBuffer);
                GA2T_CHECK(get32(kData_FsSend_t202 + 0x14u) == static_cast<uint32_t>(size));
            }
        }

        // ---------------------------------------------------------------- C05615
        constexpr uint32_t kHandler = 0x002bfe40u, kReent = 0x00630000u, kHandlers = 0x00631000u;
        uint64_t g_signal = 0u;
        unsigned g_raised = 0u;
        struct Raised
        {
        };
        void throwingHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_signal = get(*ctx, 4u);
            ++g_raised;
            throw Raised{};
        }
        void abortCases()
        {
            for (const bool exits : {false, true})
            {
                World world;
                readOnly();
                GA2T_CHECK(world.runtime.registerFunction(kHandler, &throwingHandler));
                put32(kData_Ptr_Reent_t201, kReent);
                put32(kReent + 0x1d4u, kHandlers);
                put32(kHandlers + 4u * 6u, kHandler);
                g_signal = 0u;
                g_raised = 0u;
                R5900Context &c = world.ctx;
                set(c, 29u, kSp);
                set(c, 31u, 0x00100400u);
                ::ga2::g_env.ctx = &c;
                if (!exits)
                {
                    bool caught = false;
                    try
                    {
                        Libc_abort_C05615();
                    }
                    catch (const Raised &)
                    {
                        caught = true;
                    }
                    GA2T_CHECK(caught);
                }
                else
                {
                    // the exit: InitTLB (memory size 0x1000 takes _InitTLB), then _Exit, which does not return
                    using ::t179test::K;
                    // replay does not run the handler: the script holds the call, with the signal as its argument
                    Effect raised;
                    raised.kind = Effect::Call;
                    raised.addr = kHandler;
                    raised.name = "indirect call";
                    raised.args.assign(24u, 0u);
                    raised.args[0] = 6u;
                    const std::vector<Effect> script{raised, K(0x7f, 1u, 0u, 0u, 0u, 0x1000u),
                                                     K(0x82, 1u, 0u, 0u, 0u),
                                                     K(0x04, 1u, 0u, 0u, 0u)};
                    bool ended = false;
                    GA2T_CHECK(::t179test::replayKernel(world, script, [&] {
                        try
                        {
                            Libc_abort_C05615();
                        }
                        catch (const ::ga2::diff::ReplayError &)
                        {
                            ended = true;
                        }
                    }));
                    GA2T_CHECK(ended);
                }
                if (!exits)
                    GA2T_CHECK(g_raised == 1u && g_signal == 6u);
            }
        }

        // ---------------------------------------------------------------- C04428
        constexpr uint32_t kEntries = 0x00640000u, kTicks = 0x00649000u, kRpcEntries = 0x00680000u,
                           kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kData = 0x0064a000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVsync = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVsync = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVsync = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVsync = 0x002f9e7cu;
#else
        constexpr uint32_t kVsync = 0x002ece3cu;
#endif

        decltype(::ga2::abi::g_checkpointService) g_real = nullptr;
        // the IOP's reply to a sent sound command clears the "sent" word from an interrupt; the sender busy-waits on it
        bool service(PS2Runtime &runtime, R5900Context *ctx)
        {
            put32(kData_Word_2cdc18, 0u);
            return ctx && runtime.hasFunction(ctx->pc) ? g_real(runtime, ctx) : true;
        }

        void seedOpen(uint32_t media)
        {
            t185test::seedStdout();
            putText(kData_Str_AxlMsErrHead_t201, "E[%s]");
            putText(kData_Str_AxlMsOpenName_t201, "N");
            putText(kData_Str_AxlMsStartFail_t201, "F%x;");
            putText(kData_Str_MsGetInfoHandle_t205, "I;");
            putText(kData_Str_MsOpenFailed_t205, "O[%s];");
            putText(kData_Str_MsErrorHead_t205, "H[%s];");
            putText(kData_Str_MsGetInfoName_t205, "G");
            putText(kData_Str_MsNoHandle_t205, "%x?;");
            putText(kData_Str_MsLongName_t205, "L%c;");
            const uint32_t state = kData_State_AxlMs_t205;
            std::memset(mem(state), 0, 0x200u);
            std::memset(mem(kEntries), 0, 4u * 0xb8u);
            put32(state + 0x1a8u, kEntries);
            put32(state + 0x1acu, 3u);
            put32(state + 0x1b0u, media);
            put32(state + 0x1ccu, 0xffffffffu);
            for (uint32_t i = 0; i < 3u; ++i)
                put32(kEntries + i * 0xb8u + 0x84u, 0x00070000u | i);
            put32(kData_Word_2ce0f4_t85, 4u);
            *mem(kData_Byte_2ce0d0_t85) = 0u;
            *mem(kData_Byte_2ce0d1_t85) = 0u;
            *mem(kData_Byte_2ce0d2_t85) = 0u;
            put32(kData_StateBlock_7f8d20 + 0x94u, 0xffffffffu);
            *mem(kData_Counter8) = 5u;
            std::memset(mem(kData_Words6), 0, 0x18u);
            putText(kData_CdromPrefix, "cdrom0:");
            putText(kData_Str_2eb5b8, "host0:");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndRpcSent_t185, 0u);
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kRpcEntries), 0, 0x800u);
            put32(table, 7u);
            put32(table + 4u, kRpcEntries);
            put32(table + 8u, 16u);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            std::memset(mem(kData_Obj_SndRpcClient_t185), 0, 0x30u);
            put32(kData_Obj_SndRpcClient_t185 + 0x14u, kServer);
        }

        void requestCases()
        {
            struct Case
            {
                uint32_t media, length; // the state's media word, the path's length
                uint32_t count;
                uint64_t offset;
                uint32_t slots;
                int32_t result;
            };
            const Case cases[] = {
                {1u, 9u, 0x40u, 0u, 3u, 1},      {1u, 9u, 0x40u, 0x800u, 3u, 1},
                {1u, 9u, 0x40u, 0x100000000ull, 3u, 1},
                {0u, 9u, 0x40u, 0u, 3u, 1},      {0u, 0x7fu, 0x22u, 0x1000u, 3u, 1},
                {0u, 0x80u, 0x22u, 0u, 3u, 0},   {1u, 9u, 0u, 0u, 0u, 0},
            };
            for (const Case &k : cases)
            {
                World world;
                readOnly();
                seedOpen(k.media);
                put32(kData_State_AxlMs_t205 + 0x1acu, k.slots);
                *mem(kData_Words6 + 0xcu) = 5u;
                put32(kData_Words6, 0x31415926u);
                put32(kData_Words6 + 4u, kData);
                std::string path = "dir/a.bin";
                while (path.size() < k.length)
                    path.push_back('q');
                path.resize(k.length);
                putText(kPath, path.c_str());
                std::memset(mem(kOut), 0xc3, 0xa0u);
                const int sema = world.semaphore(0);
                put32(kVsync, static_cast<uint32_t>(sema));
                bool done = false;
                unsigned turns = 0;
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        if (::ga2::abi::g_checkpointService != &service)
                        {
                            g_real = ::ga2::abi::g_checkpointService;
                            ::ga2::abi::g_checkpointService = &service;
                        }
                        c.cop0_cause = 0u;
                        result = static_cast<int32_t>(enter<&Axl_MsMakeRequest_C04428>(
                            kAddr_Axl_MsMakeRequest_C04428, c, rt, {kOut, kPath, k.count, k.offset}));
                        done = true;
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        while (!done && turns < 32u)
                        {
                            const int rpc = static_cast<int32_t>(get32(kData_Obj_SndRpcClient_t185 + 8u));
                            if (world.waiters(sema) == 1u)
                            {
                                ++turns;
                                rt.eeScheduler().signalSemaphore(sema, false);
                            }
                            else if (rt.eeScheduler().semaphore(rpc) != nullptr && world.waiters(rpc) == 1u)
                            {
                                for (uint32_t i = 0; i < 16u; ++i)
                                    put32(kRpcEntries + 0x40u * i + 0x10u,
                                          get32(kRpcEntries + 0x40u * i + 0x10u) & ~1u);
                                ++turns;
                                rt.eeScheduler().signalSemaphore(rpc, false);
                            }
                            else
                                break;
                            rt.eeScheduler().transferIfRequested(false);
                        }
                    },
                    2);
                GA2T_CHECK(done);
                GA2T_CHECK(result == k.result);
                const std::string text = t185test::printed();
                if (k.slots == 0u)
                {
                    GA2T_CHECK(text.find("I;O[" + path + "];") != std::string::npos);
                    GA2T_CHECK(get32(kOut) == 0xc3c3c3c3u);
                    continue;
                }
                if (k.result == 0)
                {
                    GA2T_CHECK(text.find("I;L") != std::string::npos);
                    GA2T_CHECK(get32(kOut) == 1u && get32(kOut + 0x84u) == 0xc3c3c3c3u &&
                               get32(kOut + 0x88u) == 0xc3c3c3c3u);
                }
                else
                {
                    GA2T_CHECK(text.empty());
                    if (k.media != 0u)
                        GA2T_CHECK(get32(kOut) == 0u && get32(kOut + 4u) == 0x31415926u);
                    else
                        GA2T_CHECK(get32(kOut) == 1u && std::strcmp(reinterpret_cast<const char *>(mem(kOut + 4u)),
                                                                    path.c_str()) == 0);
                    GA2T_CHECK(get32(kOut + 0x84u) == 0u);
                    GA2T_CHECK(get32(kOut + 0x88u) == kData);
                    const uint32_t offset = static_cast<uint32_t>(k.offset);
                    GA2T_CHECK(get32(kOut + 0x8cu) == (k.offset == 0u ? 0u : k.count));
                    GA2T_CHECK(get32(kOut + 0x90u) == (k.offset == 0u ? kData : offset));
                }
                GA2T_CHECK(get32(kOut + 0x94u) == 0xc3c3c3c3u);
                // the file is closed again
                GA2T_CHECK(get32(kEntries + 0x80u) == 0u);
            }
        }
    }

    int runW205Stream()
    {
        using namespace stream205;
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        openCases();
        readCdCases();
        readFileCases();
        abortCases();
        requestCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW205Stream);
}
GA2_END_DISC_NS
