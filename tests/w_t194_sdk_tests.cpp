// t194: the sound driver position check (C05073), sceSifRebootIop (C05958), sceCdInit (C05212) and the sound command
// set-up (C04223). The callees run for real on an EE thread; a second thread plays the IOP when one of them sleeps.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t88.h"
#include "w_t194_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        // ------------------------------------------------------------------------------------------ C05073
        struct Voice
        {
            uint32_t reply, last, limit;
            bool write;
        };
        constexpr Voice kVoices[]{{0x401u, 0x200u, 0u, true},           // now == last
                                  {0x200u, 0x180u, 0x300u, true},       // now < last < limit
                                  {0x200u, 0x300u, 0x300u, false},      // last == limit
                                  {0x200u, 0x80u, 0x300u, false},       // last < now
                                  {0x600u, 0x200u, 0x100u, true},       // limit < last < now
                                  {0x600u, 0x100u, 0x100u, false},      // last == limit
                                  {0x600u, 0x400u, 0x100u, false},      // last > now
                                  {0x200u, 0x300u, 0x100u, false},      // now == limit
                                  {0xfffffffeu, 0x80000000u, 0x100u, true}, // the shift is arithmetic
                                  {0x200u, 0x80000000u, 0x300u, false}}; // the compares are unsigned: last is above the limit

        struct Call
        {
            uint32_t function, entry, value, extra;
        };

        // one run with the flags of `enabled` (bit core + 2 * pass)
        void voices(uint32_t enabled, const Voice (&v)[2][2])
        {
            World world;
            seedPrinter(world.runtime);
            const uint32_t client = kData_Obj_SdRemoteClient_t185, buf = kData_Buf_SdRemote_t185;
            seedPackets(4u);
            seedClient(client);
            std::memset(mem(buf), 0, 0x40u);
            const uint32_t flags[2]{kData_Word_SpuFlagA_t194, kData_Word_SpuFlagB_t194};
            const uint32_t limits[2]{kData_Tab_SpuAddrA_t194, kData_Tab_SpuAddrB_t194};
            // the last positions are per pass, not per core
            for (uint32_t pass = 0; pass < 2u; ++pass)
                put32(kData_Word_SpuPos_t194 + 4u * pass, v[pass][0].last);
            std::vector<Call> want;
            std::vector<uint32_t> replies;
            for (uint32_t core = 0; core < 2u; ++core)
                for (uint32_t pass = 0; pass < 2u; ++pass)
                {
                    const bool on = (enabled >> (core + 2u * pass)) & 1u;
                    put32(flags[pass] + 4u * core, on ? 1u : (core ? 2u : 0x101u));
                    put32(limits[pass] + 4u * core, v[pass][core].limit);
                    if (!on)
                        continue;
                    want.push_back({0x8020u, (pass ? 0x1280u : 0x1180u) | core, 0u, 0u});
                    replies.push_back(v[pass][core].reply);
                    if (v[pass][core].write)
                    {
                        want.push_back({0x8010u, (pass ? 0xa80u : 0x980u) | core, v[pass][0].last, 0u});
                        replies.push_back(0u);
                    }
                }
            std::vector<Call> got;
            int32_t result = 99;
            const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<int32_t>(
                    enter<&Game_UpdateSpuTransferIrq_C05073>(kAddr_Game_UpdateSpuTransferIrq_C05073, c, rt, {}));
            };
            const int turns = served(world, client, body, [&](int turn) {
                const uint32_t packet = get32(client);
                got.push_back({get32(packet + 0x20u), get32(buf + 4u), get32(buf + 8u), get32(buf + 0xcu)});
                put32(buf, turn < static_cast<int>(replies.size()) ? replies[turn] : 0u);
                freePackets();
            });
            GA2T_CHECK(result == 0);
            GA2T_CHECK(turns == static_cast<int>(want.size()) && got.size() == want.size());
            for (size_t i = 0; i < got.size() && i < want.size(); ++i)
            {
                GA2T_CHECK(got[i].function == want[i].function && got[i].entry == want[i].entry);
                // Consecutive status reads follow a skipped write. Its branch
                // cleared a3, and the first pass also loaded the position base.
                if (i && want[i].function == 0x8020u && want[i-1].function == 0x8020u)
                {
                    GA2T_CHECK(got[i].value == 0u);
                    if (want[i-1].entry < 0x1280u)
                        GA2T_CHECK(got[i].extra == ((kData_Word_SpuPos_t194 + 0x8000u) & 0xffff0000u));
                }
                if (want[i].function == 0x8010u)
                {
                    GA2T_CHECK(got[i].value == want[i].value);
                    // the first transfer's call still holds the positions' upper address half in t0
                    if (want[i].entry < 0xa80u)
                        GA2T_CHECK(got[i].extra == ((kData_Word_SpuPos_t194 + 0x8000u) & 0xffff0000u));
                }
            }
            for (uint32_t core = 0; core < 2u; ++core)
                for (uint32_t pass = 0; pass < 2u; ++pass)
                {
                    const bool on = (enabled >> (core + 2u * pass)) & 1u;
                    const uint32_t before = on ? 1u : (core ? 2u : 0x101u);
                    GA2T_CHECK(get32(flags[pass] + 4u * core) == (on && v[pass][core].write ? 0u : before));
                }
        }

        void testVoices()
        {
            const Voice none{0u, 0u, 0u, false};
            for (const Voice &c : kVoices)
                for (uint32_t slot = 0; slot < 4u; ++slot)
                {
                    Voice v[2][2]{{none, none}, {none, none}};
                    const uint32_t core = slot & 1u, pass = slot >> 1u;
                    v[pass][core] = c;
                    v[pass][0].last = c.last;
                    voices(1u << slot, v);
                }
            // all four: different limits per core, one last position per pass
            const Voice all[2][2]{{{0x200u, 0x180u, 0x300u, true}, {0x200u, 0x180u, 0x150u, false}},
                                  {{0x600u, 0x200u, 0x100u, true}, {0x600u, 0x200u, 0x280u, false}}};
            voices(0xfu, all);
            const Voice skip[2][2]{{kVoices[2], kVoices[2]}, {kVoices[2], kVoices[2]}};
            voices(0xfu, skip);
            voices(0u, all);
        }

        // ------------------------------------------------------------------------------------------ C05958
        void testReboot()
        {
            const std::string long69(69u, 'a'), long70(70u, 'b'), longer(200u, 'c');
            for (const std::string &argument : {std::string(), std::string("x"), std::string("cdrom0:\\IOP.IMG;1"),
                                                std::string("\x81\xfe"), long69, long70, longer})
                for (const std::string &prefix : {std::string("pre:"), std::string()})
                {
                    constexpr uint32_t kArgument = 0x00612000u;
                    World world;
                    seedPrinter(world.runtime);
                    seedPackets(4u);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    putText(kData_Str_IopRebootPrefix_t194, prefix.c_str());
                    putText(kData_Str_IopRebootTooLong_t194, "L%d\n");
                    putText(kArgument, argument.c_str());
                    const uint32_t packet = kData_SifResetPacket_t160;
                    std::memset(mem(packet), 0xee, 0x80u);
                    int32_t result = 99;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceSifRebootIop>(kAddr_sceSifRebootIop, c, rt, {kArgument}));
                    });
                    if (argument.size() >= 70u)
                    {
                        GA2T_CHECK(result == 0);
                        GA2T_CHECK(printed() == "L" + std::to_string(kArgument) + "\n");
                        GA2T_CHECK(allBytes(packet, 0x80u, 0xeeu));
                        continue;
                    }
                    const std::string command = prefix + argument;
                    GA2T_CHECK(result == 1);
                    GA2T_CHECK(printed().empty());
                    GA2T_CHECK(get32(packet + 0x10u) == command.size());
                    GA2T_CHECK(get32(packet + 0x14u) == 0u);
                    GA2T_CHECK(std::memcmp(mem(packet + 0x18u), command.data(), command.size()) == 0);
                    if (command.size() < 0x60u)
                        GA2T_CHECK(*mem(packet + 0x18u + static_cast<uint32_t>(command.size())) == 0xeeu);
                }
        }

        // ------------------------------------------------------------------------------------------ C05212
        enum class Trouble
        {
            None,
            NoServer,
            BindFails,
            BindFailsQuietly,
            CallFails
        };
        struct Init
        {
            int64_t mode;
            uint32_t status;
            int32_t first, second, result;
            uint32_t debug;
            Trouble trouble;
        };
        constexpr uint32_t kAlarm = 0x002bfac0u;
        void alarmHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            seedPackets(4u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void cdInit(const Init &k)
        {
            World world;
            seedPrinter(world.runtime);
            const uint32_t client = kData_Obj_CdInitClient_t194;
            const uint32_t send = kData_Buf_CdInitSend_t194, receive = kData_Buf_CdInitReceive_t194;
            const bool bindFails = k.trouble == Trouble::BindFails || k.trouble == Trouble::BindFailsQuietly;
            seedPackets(bindFails ? 0u : 4u);
            seedClient(client);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            putText(kData_Str_CdBindError_t194, "B%d %d\n");
            putText(kData_Str_CdExit_t194, "X\n");
            for (const uint32_t word :
                 {kData_Word_CdInitState_t194, kData_Word_CdSemaA_t194, kData_Word_CdSemaB_t194, kData_Word_CdSemaC_t194,
                  kData_Word_CdSemaD_t194, kData_Word_CdSemaE_t194, kData_Word_CdFlagF_t194, kData_Word_CdBoundInit_t194,
                  kData_Word_CdReady_t194})
                put32(word, 0x1234u);
            put32(kData_Word_CdInitCount_t194, 7u);
            put32(kData_Word_CdDebugLevel_t194, k.debug);
            for (const uint32_t word : {kData_Word_CdNcmdSema_t107, kData_Word_CdScmdSema_t107, kData_Word_CdRcmdSema_t107})
                put32(word, 0xffffffffu);
            put32(kData_Word_CdExitC_t194, 0x1234u);
            put32(kData_Word_2cfd94_t88, 1u);
            put32(kData_Word_2cfde0_t88, 0u);
            std::memset(mem(receive), 0x33, 0x10u);
            put32(send, 0x99u);
            if (k.trouble == Trouble::BindFails)
                printHook() = [](PS2Runtime &) {
                    if (printed().back() == '\n' && printed()[0] == 'B')
                        seedPackets(4u);
                };
            world.runtime.registerFunction(kAlarm, &alarmHandler);
            // A checkpoint in one of the delay loops keeps the thread only if its pc names a function.
            world.runtime.registerFunction(kAddr_sceCdInit, &alarmHandler);

            int64_t result = 99;
            const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                if (k.trouble == Trouble::BindFailsQuietly)
                    (void)rt.eeScheduler().setAlarm(2u, kAlarm, 0u, 0u, kSp - 0x1000u);
                result = static_cast<int32_t>(
                    enter<&sceCdInit>(kAddr_sceCdInit, c, rt, {static_cast<uint64_t>(k.mode)}));
            };
            const int binds = k.trouble == Trouble::NoServer ? 2 : 1;
            const int turns = served(world, client, body, [&](int turn) {
                const uint32_t packet = get32(client);
                if (turn < binds)
                {
                    GA2T_CHECK(get32(packet + 0x20u) == 0x80000592u);
                    if (turn == binds - 1)
                        put32(client + 0x24u, 0x11223344u);
                    freePackets();
                    if (k.trouble == Trouble::CallFails)
                        seedPackets(0u);
                    return;
                }
                GA2T_CHECK(get32(packet + 0x20u) == 0u && get32(packet + 0x24u) == 4u);
                GA2T_CHECK(get32(packet + 0x28u) == receive && get32(packet + 0x2cu) == 0x10u);
                GA2T_CHECK(get32(client + 0x1cu) == 0u);
                put32(receive + 4u, static_cast<uint32_t>(k.first));
                put32(receive + 8u, static_cast<uint32_t>(k.second));
                put32(receive + 0xcu, k.status);
                freePackets();
            });
            GA2T_CHECK(result == k.result);
            GA2T_CHECK(turns == binds + (k.trouble == Trouble::CallFails ? 0 : 1));
            GA2T_CHECK(get32(send) == static_cast<uint32_t>(k.mode));
            GA2T_CHECK(get32(kData_Word_CdInitCount_t194) == 8u);
            GA2T_CHECK(get32(kData_Word_CdInitState_t194) == 0u);
            GA2T_CHECK(get32(kData_Word_CdBoundInit_t194) == 0u);
            for (const uint32_t word : {kData_Word_CdSemaB_t194, kData_Word_CdSemaC_t194, kData_Word_CdSemaD_t194,
                                        kData_Word_CdSemaE_t194})
                GA2T_CHECK(get32(word) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_CdFlagF_t194) == 0u);
            std::string text = k.trouble == Trouble::BindFails ? "B-1 8\n" : "";
            if (k.trouble == Trouble::CallFails)
            {
                GA2T_CHECK(printed().empty());
                GA2T_CHECK(get32(kData_Word_CdReady_t194) == 0x1234u);
                GA2T_CHECK(get32(kData_Word_CdSemaA_t194) == 0xffffffffu);
                return;
            }
            GA2T_CHECK(get32(kData_Word_CdDebugLevel_t194) == (k.status == 0xfeu ? 1u : k.debug));
            if (k.mode == 5)
            {
                if (static_cast<int32_t>(k.debug) > 0 || k.status == 0xfeu)
                    text += "X\n";
                GA2T_CHECK(get32(kData_Word_CdReady_t194) == 0u);
                GA2T_CHECK(get32(kData_Word_CdSemaA_t194) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_CdExitA_t194) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_CdExitB_t194) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_CdExitC_t194) == 0xffffffffu);
                // Sce_cdvd_exit_C05201 ran
                GA2T_CHECK(get32(kData_Word_2cfde0_t88) == 0xffffffffu);
            }
            else
            {
                GA2T_CHECK(get32(kData_Word_CdReady_t194) == 1u);
                // cmd_sem_init made the semaphores, then PowerOffCB left 1 in the first word
                GA2T_CHECK(static_cast<int32_t>(get32(kData_Word_CdNcmdSema_t107)) > 0);
                GA2T_CHECK(get32(kData_Word_CdSemaA_t194) == 1u);
                GA2T_CHECK(static_cast<int32_t>(get32(kData_Word_CdExitC_t194)) > 0); // the callback semaphore of cmd_sem_init
                GA2T_CHECK(get32(kData_Word_2cfde0_t88) == 0u);
            }
            GA2T_CHECK(printed() == text);
        }

        void testCdInit()
        {
            const Init cases[]{
                {2, 0xffu, 0, 0, 1, 0u, Trouble::None},
                {0, 0xfeu, 0, 0, 1, 0u, Trouble::None},
                {1, 0u, 0x200, 0x200, 1, 0u, Trouble::None},
                {-1, 0u, 0x1ff, 0x900, 2, 0u, Trouble::None},
                {4, 0x1ffu, 0x900, 0x1ff, 2, 0u, Trouble::None},
                {0x100000005ll, 0u, -1, 0x900, 2, 0u, Trouble::None},
                {6, 0u, 0x900, -0x200, 2, 0u, Trouble::None},
                {6, 0u, INT32_MIN, 0x900, 2, 0u, Trouble::None},
                {5, 0u, 0x900, 0x900, 1, 0u, Trouble::None},
                {5, 0xffu, 0, 0, 1, 1u, Trouble::None},
                {5, 0xfeu, 0, 0, 1, 0u, Trouble::None},
                {5, 0xffu, 0, 0, 1, 0x80000000u, Trouble::None},
                {2, 0xffu, 0, 0, 1, 1u, Trouble::NoServer},
                {2, 0xffu, 0, 0, 1, 1u, Trouble::BindFails},
                {2, 0xffu, 0, 0, 1, 0u, Trouble::BindFailsQuietly},
                {2, 0xffu, 0, 0, 0, 0u, Trouble::CallFails}};
            for (const Init &k : cases)
                cdInit(k);
            { // the drive is busy: nothing else happens
                World world;
                const uint32_t packet = 0x00620000u;
                std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
                put32(kData_Obj_CdSCmdClient_t173, packet);
                put32(kData_Obj_CdSCmdClient_t173 + 4u, 5u);
                put32(packet + 0x18u, 5u);
                put32(packet + 0x10u, 1u);
                put32(kData_Word_CdInitState_t194, 0x1234u);
                put32(kData_Word_CdInitCount_t194, 7u);
                int32_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&sceCdInit>(kAddr_sceCdInit, c, rt, {2u}));
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kData_Word_CdInitState_t194) == 0x1234u && get32(kData_Word_CdInitCount_t194) == 7u);
            }
        }

        // ------------------------------------------------------------------------------------------ C04223
        void soundInit(bool fails)
        {
            World world;
            seedPrinter(world.runtime);
            const uint32_t client = kData_Obj_SndRpcClient_t185;
            seedPackets(fails ? 0u : 4u);
            seedClient(client);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            putText(kData_Str_SndBindError_t194, "N0\n");
            // another owner: the routine frees the lock before it takes it
            put32(kData_Word_SoundLockOwner_t165, 0x77u);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            struct Area
            {
                uint32_t at, size;
            };
            const Area cleared[]{{kData_Tab_SndChanState_t194, 0x30u}, {kData_Tab_SndChanB_t194, 0x30u},
                                 {kData_Tab_SndChanC_t194, 0x30u},     {kData_Tab_SndBankState_t194, 0x30u},
                                 {kData_Tab_SndHalfA_t194, 0x60u},     {kData_Tab_SndHalfB_t194, 0x60u},
                                 {kData_Tab_SndChanWord_t194, 0xc0u},  {kData_Word_SndInit1_t194, 4u},
                                 {kData_Word_SndAreaSet_t194, 4u},     {kData_Byte_SndInit2_t194, 1u},
                                 {kData_Word_SndInit3_t194, 4u},       {kData_Word_SndInit4_t194, 4u},
                                 {kData_Obj_SndStreamState_t194 + 0x14u, 8u}};
            for (const Area &a : cleared)
                std::memset(mem(a.at), 0xaa, a.size);
            std::memset(mem(kData_Tab_SndChanIndex_t194), 0xaa, 0x30u);
            std::memset(mem(kData_Tab_SndCoreA_t194), 0xaa, 0x10u);
            put32(kData_Half_SndReverbDepth_t194, 0xaaaaaaaau);
            put32(kData_Word_SndSpuTop_t194, 0xaaaaaaaau);
            if (fails)
                printHook() = [](PS2Runtime &rt) {
                    if (printed().back() == '\n')
                        rt.eeScheduler().requestStop();
                };
            int32_t result = 99;
            const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<int32_t>(
                    enter<&Game_SoundInitCommands_C04223>(kAddr_Game_SoundInitCommands_C04223, c, rt, {}));
            };
            // the first bind finds no server
            const int turns = served(world, client, body, [&](int turn) {
                const uint32_t packet = get32(client);
                GA2T_CHECK(get32(packet + 0x20u) == 0x12345u);
                if (turn == 1)
                    put32(client + 0x24u, 0x11223344u);
                freePackets();
            });
            GA2T_CHECK(turns == (fails ? 0 : 2));
            GA2T_CHECK(result == (fails ? 99 : 0));
            GA2T_CHECK(printed() == (fails ? "N0\n" : ""));
            for (const Area &a : cleared)
                GA2T_CHECK(allBytes(a.at, a.size, 0u));
            GA2T_CHECK(allBytes(kData_Tab_SndChanIndex_t194, 0x30u, 0xffu));
            for (uint32_t i = 0; i < 8u; ++i)
                GA2T_CHECK(half(kData_Tab_SndCoreA_t194 + 2u * i) == 0x1000u);
            GA2T_CHECK(get32(kData_Half_SndReverbDepth_t194) == 0x28u);
            GA2T_CHECK(get32(kData_Word_SndSpuTop_t194) == 0x5010u);
            if (!fails)
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
    }

    int runW194Sdk()
    {
        testVoices();
        testReboot();
        testCdInit();
        soundInit(false);
        soundInit(true);
        return 0;
    }
    GA2T_REGISTER(runW194Sdk);
}
GA2_END_DISC_NS
