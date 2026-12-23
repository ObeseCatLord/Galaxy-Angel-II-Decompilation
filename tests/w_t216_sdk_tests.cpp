// t216 tests: the IOP start-up (C00624), the movie stream start (C05015) and the request made at once by C04449. The IOP
// is played by a thread that answers every SIF RPC bind and call; the order of the calls and what each sends is logged.
// With `reboot` set the IOP's side of the reboot and of the second RPC handshake is played from the checkpoint service,
// as tests/w_t187_b_tests.cpp seeds it.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t81.h"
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
#include "ga2/data_addr_wave_t204.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/data_addr_wave_t83.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t88.h"
#include "w_t179_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace ps2_stubs
{
    bool writeIopSifRegister(uint32_t reg, uint32_t value);
}

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sdk216
    {
        using namespace t194test;

        constexpr uint32_t kObj = 0x00600000u, kPath = 0x00601000u, kWords = 0x00604000u, kBuffer = 0x00610000u,
                           kOut = 0x00620000u, kEntries = 0x00640000u, kTicks = 0x00649000u, kData = 0x0064a000u,
                           kRpcEntries = 0x00680000u, kServer216 = 0x00020000u, kCmdBuffer216 = 0x00030000u,
                           kSource = 0x00690000u, kModules = 0x006a0000u,
                           kHandlers216 = 0x006b0000u;
        constexpr uint32_t kGp[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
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
        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        decltype(::ga2::abi::g_checkpointService) g_real = nullptr;
        // the IOP's reply to a sent sound command clears the "sent" word from an interrupt; the sender busy-waits on it
        bool service(PS2Runtime &runtime, R5900Context *ctx)
        {
            put32(kData_Word_2cdc18, 0u);
            return ctx && runtime.hasFunction(ctx->pc) ? g_real(runtime, ctx) : true;
        }

        // After the reset packet the IOP raises its ready bits and answers the RPC layer's first command. The command layer
        // is left initialised, so the handshake of sceSifInitCmd is not repeated.
        bool rebootService(PS2Runtime &runtime, R5900Context *ctx)
        {
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u); // stay due
            if (get32(kData_Word_SifRpcInitialized_t187) == 0u ||
                (static_cast<uint32_t>(sceSifGetReg(4u)) & 0x40000u) == 0u)
            {
                (void)ps2_stubs::writeIopSifRegister(4u, 0x60000u);
                put32(kData_Word_SifCmdInitialised_t176, 1u);
                put32(kData_Obj_SifRpcPacketData_t187 - 0x80u, 1u);
            }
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


        // ---------------------------------------------------------------- the IOP
        // `body` on the waiter thread; while it sleeps on a client's semaphore `reply` answers for that client. Semaphore
        // ids are given out again, so the client is the one whose packet is still in use with its record id.
        template <class Body>
        void servedMany(World &world, const std::vector<uint32_t> &clients, Body body,
                        const std::function<void(uint32_t)> &reply)
        {
            unsigned turns = 0u;
            world.run(
                body,
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (turns < 200u)
                    {
                        uint32_t which = 0u;
                        for (const uint32_t client : clients)
                        {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            const uint32_t packet = get32(client);
                            if (id <= 0 || packet == 0u || rt.eeScheduler().semaphore(id) == nullptr ||
                                world.waiters(id) != 1u)
                                continue;
                            if ((get32(packet + 0x10u) & 1u) == 0u || get32(packet + 0x18u) != get32(client + 4u))
                                continue;
                            which = client;
                        }
                        if (which == 0u)
                            return;
                        ++turns;
                        reply(which);
                        // the pool of a second sceSifInitRpc is not the seeded one: release this packet itself too
                        const uint32_t used = get32(which) & 0x1fffffffu;
                        put32(used + 0x10u, get32(used + 0x10u) & ~1u);
                        freePackets();
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(get32(which + 8u))); // the waiter preempts here
                    }
                },
                2);
        }

        std::string text(uint32_t at) { return std::string(reinterpret_cast<const char *>(mem(at))); }
        std::string hex(uint32_t v)
        {
            char out[12];
            std::snprintf(out, sizeof out, "%x", v);
            return out;
        }

        // ---------------------------------------------------------------- C00624
        void seedIop(World &world)
        {
            seedPrinter(world.runtime);
            seedPackets(16u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            for (const uint32_t client : {kData_Obj_CdInitClient_t194, kData_Sif_ClientLf_t190,
                                          kData_Sif_ClientCdScmd_t190, kData_Sif_ClientIopHeap_t206,
                                          kData_Obj_CdSCmdClient_t173})
                std::memset(mem(client), 0, 0x30u);
            const uint32_t scmd = kData_Sif_ClientCdScmd_t190;
            put32(scmd + 0x28u, 0x22u);
            put32(scmd + 0x2cu, 4u);
            put32(scmd + 0x30u, 4u);
            for (const uint32_t word : {kData_Word_CdNcmdSema_t107, kData_Word_CdScmdSema_t107,
                                        kData_Word_CdRcmdSema_t107, kData_Word_CdScmdBound_t190,
                                        kData_Word_LfBound_t190})
                put32(word, 0xffffffffu);
            put32(kData_Word_CdDebugLevel_t194, 0u);
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_2cfd94_t88, 1u);
            put32(kData_Word_2cfde0_t88, 0u);
            put32(kData_Word_2d2518, 0u);
            put32(kData_Word_IopHeapReady_t206, 9u);
        }

        void moduleCases()
        {
            for (const uint64_t media : {uint64_t{0u}, uint64_t{1u}, uint64_t{0x100000000ull}})
                for (const uint64_t first : {uint64_t{0u}, uint64_t{0x100000000ull}})
                for (const uint64_t reboot : {uint64_t{0u}, uint64_t{0x100000000ull}})
                {
                    World world;
                    readOnly();
                    seedIop(world);
                    const uint32_t which = media != 0u ? 1u : 0u;
                    for (uint32_t w = 0; w < 2u; ++w)
                    {
                        const std::string name = "first" + std::to_string(w);
                        putText(kModules + 0x40u * w, name.c_str());
                        put32(kData_Table_IopFirstModule_t216 + 4u * w, kModules + 0x40u * w);
                    }
                    for (uint32_t row = 0; row < 9u; ++row)
                    {
                        const uint32_t at = kData_Table_IopModules_t216 + 0x10u * row;
                        const uint32_t args = row == 0u ? 0u : kModules + 0x800u + 0x20u * row;
                        for (uint32_t w = 0; w < 2u; ++w)
                        {
                            const uint32_t name = kModules + 0x100u + 0x40u * (2u * row + w);
                            const std::string value = "m" + std::to_string(row) + "." + std::to_string(w);
                            putText(name, value.c_str());
                            put32(at + 4u * w, name);
                        }
                        put32(at + 8u, row);
                        put32(at + 0xcu, args);
                        if (args != 0u)
                            for (uint32_t i = 0; i < row; ++i)
                                *mem(args + i) = static_cast<uint8_t>(0x30u + row + i);
                    }
                    const uint32_t boot = static_cast<uint32_t>(sceSifGetReg(4u));
                    const uint32_t main = static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull));
                    const uint32_t ms = static_cast<uint32_t>(sceSifGetReg(0xffffffff80000002ull));
                    putText(kData_Str_IopRebootPrefix_t194, "rom0:UDNL ");
                    for (uint32_t w = 0; w < 2u; ++w)
                    {
                        const std::string image = "img" + std::to_string(w);
                        putText(kModules + 0xc00u + 0x40u * w, image.c_str());
                        put32(kData_Table_IopImage_t216 + 4u * w, kModules + 0xc00u + 0x40u * w);
                    }
                    put32(kData_SifCmdTableSys_t81, kHandlers216);
                    std::memset(mem(kHandlers216), 0, 0x200u);
                    put32(kData_Table_C06031, 0u);
                    put32(kData_Ptr_C06031 + 4u, 0u);
                    std::memset(mem(kData_SifResetPacket_t160), 0, 0x68u);
                    std::vector<std::string> log;
                    unsigned loads = 0u;
                    const uint32_t cd = kData_Obj_CdInitClient_t194, lf = kData_Sif_ClientLf_t190,
                                   scmd = kData_Sif_ClientCdScmd_t190, heap = kData_Sif_ClientIopHeap_t206;
                    const auto reply = [&](uint32_t client) {
                        const uint32_t function = get32(get32(client) + 0x20u);
                        const char *name = client == cd ? "cd" : client == lf ? "lf" : client == scmd ? "sc" : "heap";
                        if ((function & 0x80000000u) != 0u) // a bind: the server's number
                        {
                            log.push_back(std::string(name) + " bind " + hex(function));
                            put32(client + 0x24u, 0x11223344u);
                            return;
                        }
                        if (client == cd)
                        {
                            log.push_back("cd init " + hex(get32(kData_Buf_CdInitSend_t194)));
                            put32(kData_Buf_CdInitReceive_t194 + 0xcu, 0xffu);
                            return;
                        }
                        if (client == scmd)
                        {
                            log.push_back("sc " + hex(function) + " " + hex(get32(kData_Buf_CdMmodeSend_t203)));
                            put32(kData_Buf_CdMmodeReceive_t203, 1u);
                            return;
                        }
                        const uint32_t block = kData_Buf_LfReceive_t190;
                        if (function == 0xffu) // the call _lf_bind makes once after its bind
                        {
                            log.push_back("lf ff");
                            put32(block, 0u);
                            return;
                        }
                        std::string line = "lf " + hex(function) + " " + text(block + 8u) + " " + hex(get32(block)) + " ";
                        for (uint32_t i = 0; i < get32(block); ++i)
                            line.push_back(static_cast<char>(*mem(block + 0x104u + i)));
                        log.push_back(line);
                        // the first load of a sequence and the fourth one fail once
                        const bool fail = loads == 0u || loads == 4u;
                        ++loads;
                        put32(block, fail ? 0xfffffffeu : 0x10u);
                        put32(block + 4u, 0u);
                    };
                    int32_t result = 1234;
                    servedMany(
                        world, {cd, lf, scmd, heap},
                        [&](R5900Context &c, PS2Runtime &rt) {
                            set(c, 29u, kSp);
                            set(c, 28u, kGp[GA2_DISC]);
                            ::ga2::g_env.ctx = &c;
                            if (reboot != 0u)
                            {
                                (void)sceSifSetReg(0xffffffff80000000ull, kServer216); // where the reset packet goes
                                if (::ga2::abi::g_checkpointService != &rebootService)
                                {
                                    g_real = ::ga2::abi::g_checkpointService;
                                    ::ga2::abi::g_checkpointService = &rebootService;
                                }
                                rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
                            }
                            result = Common_LoadIopModules_C00624(reboot, media, first);
                            if (reboot != 0u)
                                ::ga2::abi::g_checkpointService = g_real;
                        },
                        reply);

                    std::vector<std::string> want{"cd bind 80000592", "cd init 0"};
                    unsigned n = 0u;
                    const auto once = [&](const std::string &line) {
                        const bool fail = n == 0u || n == 4u;
                        ++n;
                        want.push_back(line);
                        return !fail;
                    };
                    if (first != 0u)
                    {
                        want.insert(want.end(), {"lf bind 80000006", "lf ff"});
                        const std::string line = "lf 0 first" + std::to_string(which) + " 0 ";
                        while (!once(line))
                        {
                        }
                    }
                    want.insert(want.end(), {"cd bind 80000592", "cd init 0", "sc bind 80000593", "sc 22 2",
                                             "lf bind 80000006", "lf ff"});
                    for (uint32_t row = 0; row < 9u; ++row)
                    {
                        std::string args;
                        const uint32_t length = row == 0u ? 0u : row;
                        for (uint32_t i = 0; i < length; ++i)
                            args.push_back(static_cast<char>(0x30u + row + i));
                        const std::string line = "lf 0 m" + std::to_string(row) + "." + std::to_string(which) + " " +
                                                 hex(length) + " " + args;
                        while (!once(line))
                        {
                        }
                    }
                    want.push_back("heap bind 80000003");
                    GA2T_CHECK(log.size() == want.size());
                    for (size_t i = 0; i < log.size() && i < want.size(); ++i)
                    {
                        if (log[i] != want[i])
                            std::fprintf(stderr, "t216 iop line %zu: got '%s' want '%s'\n", i, log[i].c_str(),
                                         want[i].c_str());
                        GA2T_CHECK(log[i] == want[i]);
                    }
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(get32(kData_Word_IopHeapReady_t206) == 0u);
                    if (reboot != 0u)
                    {
                        const std::string image = "rom0:UDNL img" + std::to_string(which);
                        GA2T_CHECK(get32(kData_SifResetPacket_t160 + 0x10u) == image.size());
                        GA2T_CHECK(std::memcmp(mem(kData_SifResetPacket_t160 + 0x18u), image.data(), image.size()) == 0);
                        GA2T_CHECK(get32(kData_Word_SifRpcInitialized_t187) == 1u);
                        GA2T_CHECK(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000002ull)) == 1u);
                    }
                    else
                        GA2T_CHECK(get32(kData_SifResetPacket_t160 + 0x10u) == 0u);
                    // the SIF registers as they were
                    sceSifSetReg(4u, 0xffffffffu);
                    (void)ps2_stubs::writeIopSifRegister(4u, boot);
                    sceSifSetReg(0xffffffff80000000ull, main);
                    sceSifSetReg(0xffffffff80000002ull, ms);
                }
        }

        // ---------------------------------------------------------------- C05015
        void movieCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            // 26a250 block
            constexpr uint32_t kProduct = 0x88u, kBase = 0x80u, kTags = 0x7cu, kRingSize = 0x84u,
                               kFrames = 0x90u;
#else
            // 243948 block
            constexpr uint32_t kProduct = 0x84u, kBase = 0x7cu, kTags = 0x78u, kRingSize = 0x80u,
                               kFrames = 0x8cu;
#endif
            constexpr uint32_t kRecord = 0x00700000u, kRingData = 0x00300000u, kTagData = 0x00380000u,
                               kContext = 0x00701000u, kTable = 0x00702000u;
            const uint32_t movie = kData_Obj_Movie_t216;
            for (const uint32_t sound : {0u, 1u})
                for (const uint32_t mode : {1u, 2u})
                {
                    World world;
                    readOnly();
                    seedIop(world);
                    std::memset(mem(movie - 0x20u), 0, 0x220u);
                    std::memset(mem(kRecord), 0xc3, 0x20u);
                    std::memset(mem(kTable), 0, 0x800u);
                    put32(movie - 0x18u, mode);
                    put32(movie + kProduct, kRecord);
                    put32(movie + 0x1bcu, 640u);
                    put32(movie + 0x1b8u, 448u);
                    put32(movie + kBase, kRingData);
                    put32(movie + kTags, kTagData);
                    put32(movie + 0x1c0u, 3u);
                    put32(movie + 0x19cu, sound);
                    put32(movie + 0x1b4u, 0x1800u);
                    put32(movie + kRingSize, 0x6000u);
                    put32(movie + kFrames, 77u);
                    put32(movie + 8u + 0x40u, kContext);
                    put32(kContext + 0x60u, kTable);
                    put32(kContext + 0x64u, 0u);
                    for (const uint32_t type : {0u, 2u})
                    {
                        put64(kData_Table_2d19c8 + 0x10u * type, 0x1e0ull + type);
                        put64(kData_Table_2d19c8 + 0x10u * type + 8u, 0xffffffffffull); // the mask: shift 0
                    }
                    const uint32_t sd = kData_Sif_ClientSdRemote_t206, call = kData_Obj_SdRemoteClient_t185,
                                   alloc = kData_Obj_IopHeapClient_t187;
                    for (const uint32_t client : {sd, call, alloc})
                        std::memset(mem(client), 0, 0x30u);
                    put32(kData_Word_IopHeapReady_t187, 0u);
#if GA2_DISC_IS(EIGOU_1)
                    put32(kData_Flag_SoundFixedIop_t204, 0x80000000u); // a fixed buffer address that reads as failed
#endif
                    std::vector<std::string> log;
                    int32_t result = 1234;
                    servedMany(
                        world, {sd, call, alloc},
                        [&](R5900Context &c, PS2Runtime &) {
                            set(c, 29u, kSp);
                            set(c, 28u, kGp[GA2_DISC]);
                            ::ga2::g_env.ctx = &c;
                            result = Common_StartMovieStreams_C05015();
                        },
                        [&](uint32_t client) {
                            const uint32_t function = get32(get32(client) + 0x20u);
                            if ((function & 0x80000000u) != 0u)
                            {
                                log.push_back("bind " + hex(function));
                                put32(client + 0x24u, 0x11223344u);
                                return;
                            }
                            if (client == alloc)
                            {
                                log.push_back("alloc " + hex(get32(kData_Obj_IopHeapSend_t187)));
                                put32(kData_Obj_IopHeapReceive_t187, 0xffffffffu); // no memory: the set-up stops
                                return;
                            }
                            log.push_back("sd " + hex(function) + " " + hex(get32(kData_Buf_SdRemote_t185 + 4u)));
                        });
                    GA2T_CHECK(result == 1);
                    std::vector<std::string> want;
                    if (sound != 0u)
                    {
                        want.push_back("bind 80000701");
                        if (mode == 1u)
                            want.push_back("sd 8000 0");
#if !GA2_DISC_IS(EIGOU_1)
                        want.push_back("alloc 1800");
#endif
                    }
                    GA2T_CHECK(log == want);
                    GA2T_CHECK(get32(kRecord + 4u) == 0u && get32(kRecord + 8u) == 0u);
                    GA2T_CHECK(get32(kRecord + 0xcu) == 640u * 448u);
                    GA2T_CHECK(get32(movie + 0xc0u) == kRingData && get32(movie + 0xc4u) == (kTagData | 0x20000000u) &&
                               get32(movie + 0xc8u) == 3u);
                    if (sound != 0u)
                    {
                        GA2T_CHECK(get32(movie + 0x118u + 0x34u) == 0x6000u);
                        GA2T_CHECK(get32(movie + 0x118u + 0x40u) == 0x3000u);
                        GA2T_CHECK(get32(movie + 0x118u + 0x4cu) == 0x1800u);
                        GA2T_CHECK((get32(movie + 0x118u + 0x48u) & 0x80000000u) != 0u);
                    }
                    GA2T_CHECK(get32(kContext + 0x64u) == (sound != 0u ? 2u : 1u));
                    GA2T_CHECK(get64(kTable) == 0x1e0ull);
                    GA2T_CHECK(get32(kTable + 0x10u) == kAddr_Common_RingWritePending_C05049);
                    GA2T_CHECK(get32(kTable + 0x14u) == kRecord);
                    if (sound != 0u)
                    {
                        GA2T_CHECK(get64(kTable + 0x20u) == 0x1e2ull);
                        GA2T_CHECK(get32(kTable + 0x30u) == kAddr_Common_FeedRingFromSegment_C05050);
                        GA2T_CHECK(get32(kTable + 0x34u) == kRecord);
                    }
                    else
                        GA2T_CHECK(get32(kTable + 0x30u) == 0u);
                    GA2T_CHECK(get32(movie + 0x1b0u) == 1u && get32(movie + 0x194u) == 77u &&
                               get32(movie + 0x190u) == 77u);
                }
        }

        // ---------------------------------------------------------------- C04449, at once
        void immediateCases()
        {
            struct Case
            {
                uint32_t media, slots, count;
                uint64_t offset;
                int32_t result;
            };
            const Case cases[] = {{1u, 3u, 0x40u, 0x100000000ull, 1}, {0u, 3u, 0x22u, 0x1000u, 1}, {1u, 0u, 0u, 0u, 0}};
            for (const Case &k : cases)
            {
                World world;
                readOnly();
                seedOpen(k.media);
                put32(kData_State_AxlMs_t205 + 0x1acu, k.slots);
                *mem(kData_Words6 + 0xcu) = 5u;
                put32(kData_Words6, 0x31415926u);
                put32(kData_Words6 + 4u, kData);
                const std::string path = "dir/a.bin";
                putText(kPath, path.c_str());
                std::memset(mem(kObj), 0xc3, 0xa0u);
                put32(kObj + 0x94u, kBuffer);
                put32(kObj + 0x98u, 0x40u);
                std::memset(mem(kBuffer), 0, 0x40u);
                for (uint32_t i = 0; i < 0x20u; ++i)
                    *mem(kSource + i) = static_cast<uint8_t>(i + 1u);
                const int sema = world.semaphore(0);
                put32(kVsync, static_cast<uint32_t>(sema));
                bool done = false;
                unsigned turns = 0u;
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &) {
                        if (::ga2::abi::g_checkpointService != &service)
                        {
                            g_real = ::ga2::abi::g_checkpointService;
                            ::ga2::abi::g_checkpointService = &service;
                        }
                        c.cop0_cause = 0u;
                        set(c, 29u, kSp);
                        set(c, 28u, kGp[GA2_DISC]);
                        ::ga2::g_env.ctx = &c;
                        result = Axl_MsRequestLoad_C04449(gptr<void>(kObj), gptr<const void>(kSource), 0x20u,
                                                          gptr<const char>(kPath), k.count, k.offset, 0u);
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
                GA2T_CHECK(std::memcmp(mem(kBuffer), mem(kSource), 0x20u) == 0);
                GA2T_CHECK(get32(kObj + 0x9cu) == (k.result != 0 ? 2u : 3u));
                GA2T_CHECK(get32(kObj + 0x94u) == kBuffer);
                if (k.result == 0)
                    continue;
                GA2T_CHECK(get32(kObj) == (k.media != 0u ? 0u : 1u));
                GA2T_CHECK(get32(kObj + 0x8cu) == k.count);
                GA2T_CHECK(get32(kObj + 0x90u) == static_cast<uint32_t>(k.offset));
            }
        }
    }

    int runW216Sdk()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        sdk216::immediateCases();
        sdk216::movieCases();
        sdk216::moduleCases();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Sdk);
} // namespace tests
GA2_END_DISC_NS
