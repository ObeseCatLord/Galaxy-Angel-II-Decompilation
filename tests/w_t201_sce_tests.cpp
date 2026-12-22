// t201: sceCdGetDiskType (C05217), sceCdStStat (C05230), the reentrant raise wrapper (C05657), sceOpen (C05899) and
// sceClose (C05900). The calls that block run on a fiber waiter; the lower priority thread plays the IOP.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t83.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t201.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kReent201 = 0x00600000u, kHandlers201 = 0x00601000u, kPath201 = 0x00602000u,
                           kWords201 = 0x00604000u;

        void lockSeed201(World &world, uint32_t semaWord, int *sema, int count)
        {
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            *sema = world.semaphore(count);
            put32(semaWord, static_cast<uint32_t>(*sema));
        }

        // ---------------------------------------------------------------- C05217
        void diskTypeCases201()
        {
            const uint32_t client = kData_Sif_ClientCdDiskType_t196;
            struct Case
            {
                bool free;
                uint32_t reply;
                int32_t result;
            };
            for (const Case &k : {Case{false, 0x12u, 0}, Case{true, 0x12u, 0x12}, Case{true, 0u, 0},
                                  Case{true, 0xffffffffu, 0}, Case{true, 0xfffffffeu, -2}})
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(4u);
                seedClient(client);
                int sema = 0;
                lockSeed201(world, kData_Word_CdScmdSema_t190, &sema, k.free ? 1 : 0);
                put32(kData_Word_CdScmdBound_t190, 0u);
                put32(kData_Word_CdDebug_t190, 0u);
                std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceCdGetDiskType>(kAddr_sceCdGetDiskType, c, rt, {}));
                    },
                    [&](int) {
                        put32(kData_Buf_CdDiskTypeReceive_t196, k.reply);
                        freePackets();
                    });
                GA2T_CHECK(turns == (k.free ? 1 : 0));
                GA2T_CHECK(result == k.result);
            }
        }

        // ---------------------------------------------------------------- C05230
        void statCases201()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195;
            for (const int32_t level : {-1, 0, 1})
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(4u);
                seedClient(client);
                int sema = 0;
                lockSeed201(world, kData_Word_CdNcmdSema_t190, &sema, 1);
                put32(kData_Word_CdNcmdBound_t190, 0u);
                put32(kData_Word_CdBusy_t173, 0u);
                put32(kData_Word_CdStreamDebug_t201, static_cast<uint32_t>(level));
                putText(kData_Str_CdStreamStat_t201, "stat|");
                putText(kData_Str_CdStreamCall_t195, "call|");
                putText(kData_Str_CdStreamCmd_t195, "cmd|");
                putText(kData_Str_CdStreamEnd_t195, "end|");
                const uint8_t mode[3]{0x44u, 0x55u, 0x66u};
                std::memcpy(mem(kData_Buf_CdStreamMode_t201), mode, 3u);
                std::memset(mem(block), 0xaa, 0x20u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceCdStStat>(kAddr_sceCdStStat, c, rt, {}));
                    },
                    [&](int) {
                        GA2T_CHECK(get32(block) == 0u && get32(block + 4u) == 0u && get32(block + 8u) == 0u &&
                                   get32(block + 0xcu) == 6u && get32(block + 0x10u) == 0xaa665544u);
                        put32(kData_Buf_CdStreamReceive_t195, 0x321u);
                        freePackets();
                    });
                GA2T_CHECK(turns == 1 && result == 0x321);
                GA2T_CHECK(printed() == (level > 0 ? "stat|call|cmd|end|" : ""));
            }
        }

        // ---------------------------------------------------------------- C05657
        void raiseCases201()
        {
            struct Case
            {
                uint64_t signal;
                int32_t result;
                uint32_t error;
            };
            for (const Case &k : {Case{0x20u, -1, 0x16u}, Case{0x100000003ull, -1, 0x16u}, Case{3u, 0, 0u},
                                  Case{4u, 1, 0x16u}})
            {
                World world; // one run per machine
                put32(kData_Ptr_Reent_t201, kReent201);
                put32(kReent201 + 0x1d4u, kHandlers201);
                put32(kHandlers201 + 4u * 3u, 1u);
                put32(kHandlers201 + 4u * 4u, 0xffffffffu);
                put32(kReent201, 0u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Libc_raise_C05657>(kAddr_Libc_raise_C05657, c, rt, {k.signal}));
                });
                GA2T_CHECK(result == k.result && get32(kReent201) == k.error);
            }
        }

        // ---------------------------------------------------------------- C05899, C05900
        struct Fio
        {
            int fsSema = 0, iobSema = 0;
            uint32_t function = 0, sendBytes = 0;
            unsigned calls = 0, waits = 0;
        };

        void seedFio201(World &world, Fio &f)
        {
            seedPrinter(world.runtime);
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
            std::memset(mem(kWords201), 0, 0x40u); // the three words of the check are equal: it passes
        }

        // The waiter runs `body`. Each sleep on the client's semaphore is the call (answered by `reply`), and a sleep on the
        // semaphore the packet names is answered with `result` written where the packet says.
        void fioRun201(World &world, Fio &f, const Body &body, uint32_t reply, int32_t result, uint32_t resultAt)
        {
            const uint32_t client = kData_Sif_ClientFio_t201, packet = kData_Buf_FioPacket_t201;
            bool done = false;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    body(c, rt);
                    done = true;
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    for (unsigned n = 0; n < 8u && !done; ++n)
                    {
                        int id = static_cast<int32_t>(get32(client + 8u));
                        if (rt.eeScheduler().semaphore(id) != nullptr && world.waiters(id) == 1u)
                        {
                            const uint32_t entry = kPackets + 0x40u * f.calls++;
                            f.function = get32(entry + 0x20u);
                            f.sendBytes = get32(entry + 0x24u);
                            GA2T_CHECK(get32(entry + 0x28u) == kData_Buf_FioReply_t201 && get32(entry + 0x2cu) == 4u);
                            put32(kData_Buf_FioReply_t201, reply);
                            freePackets();
                        }
                        else
                        {
                            id = static_cast<int32_t>(get32(packet));
                            if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                return;
                            GA2T_CHECK(get32(packet + 4u) == resultAt && get32(packet + 8u) == 4u);
                            ++f.waits;
                            put32(resultAt, static_cast<uint32_t>(result));
                        }
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            GA2T_CHECK(done);
        }

        // the saved registers: known values in s0-s7 and fp (30), then the frame's slots
        constexpr uint64_t kSaved201 = 0x5a5a000100000000ull;
        void seedSaved201(R5900Context &c)
        {
            for (unsigned r = 16u; r < 24u; ++r)
                set(c, r, kSaved201 + r);
            set(c, 30u, kSaved201 + 30u);
        }
        uint64_t slot201(uint32_t address)
        {
            uint64_t value;
            std::memcpy(&value, mem(address), 8u);
            return value;
        }

        void openCases201()
        {
            struct Case
            {
                uint32_t pathLength; // characters before the NUL
                uint32_t flags;
                uint64_t mode;
                uint32_t used; // table entries already taken
                bool check;    // the three words are all different
                uint32_t reply;
                int32_t service, result;
            };
            const Case cases[] = {
                {4u, 1u, 0x1ffu, 0u, true, 1u, 5, static_cast<int32_t>(0xfffefffcu)},
                {4u, 1u, 0x1ffu, 32u, false, 1u, 5, -19},
                {0u, 1u, 0x100000007ull, 0u, false, 1u, 5, 0},
                {4u, 0x80000002u, 0x1ffu, 3u, false, 1u, 9, 3},
                {4u, 1u, 0x1ffu, 0u, false, 0u, 9, -11},
                {4u, 1u, 0x1ffu, 1u, false, 1u, -5, -5},
                {0x3feu, 2u, 0u, 0u, false, 1u, 0, 0},
                {0x3ffu, 2u, 0u, 0u, false, 1u, 7, 0},
                {0x400u, 2u, 0u, 0u, false, 1u, 7, 0},
                {0x500u, 2u, 0u, 0u, false, 1u, 7, 0},
            };
            const uint32_t packet = kData_Buf_FioPacket_t201;
            for (const Case &k : cases)
            {
                World world;
                Fio f;
                seedFio201(world, f);
                for (uint32_t i = 0; i < k.used; ++i)
                    put32(kData_Table_FioIob_t201 + 0x10u * i + 4u, 0x10000000u);
                if (k.check)
                {
                    put32(kData_Word_833ba8_t83, 1u);
                    put32(kData_Word_2d2518_t83, 2u);
                    put32(kData_Ptr_2d25d0_t83, kWords201);
                    put32(kWords201, 3u);
                }
                for (uint32_t i = 0; i < k.pathLength; ++i)
                    *mem(kPath201 + i) = static_cast<uint8_t>('a' + i % 23u);
                *mem(kPath201 + k.pathLength) = 0u;
                const uint32_t resultAt = kSp - 0x150u + 0x30u;
                int32_t result = 1234;
                fioRun201(world, f,
                          [&](R5900Context &c, PS2Runtime &rt) {
                              seedSaved201(c);
                              result = static_cast<int32_t>(enter<&sceOpen>(
                                  kAddr_sceOpen, c, rt,
                                  {kPath201, k.flags, k.mode, 0x1100000003ull, 0x1100000004ull, 0x1100000005ull,
                                   0x1100000006ull, 0x1100000007ull}));
                          },
                          k.reply, k.service, resultAt);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(slot201(kSp - 0x150u + 0x40u + 0x10u * i) == kSaved201 + 16u + i);
                GA2T_CHECK(slot201(kSp - 0x150u + 0xc0u) == kSaved201 + 30u);
                GA2T_CHECK(slot201(kSp - 0x150u + 0x120u) == k.mode);
                for (uint32_t i = 3u; i < 8u; ++i)
                    GA2T_CHECK(slot201(kSp - 0x150u + 0x110u + 8u * i) == 0x1100000000ull + i);
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(world.count(f.fsSema) == 1 && world.count(f.iobSema) == 1);
                const bool called = !k.check && k.used < 32u;
                GA2T_CHECK(f.calls == (called ? 1u : 0u));
                GA2T_CHECK(f.waits == (called && k.reply != 0u ? 1u : 0u));
                if (!called)
                    continue;
                GA2T_CHECK(f.function == 0u && f.sendBytes == 0x418u);
                const uint32_t entry = kData_Table_FioIob_t201 + 0x10u * k.used;
                GA2T_CHECK(get32(packet + 0xcu) == (k.flags & 0x7fffffffu));
                GA2T_CHECK(get32(packet + 0x10u) == static_cast<uint32_t>(k.mode));
                GA2T_CHECK(get32(packet + 0x414u) == k.used);
                GA2T_CHECK(get32(kSp - 0x150u + 0x14u) == 1u && get32(kSp - 0x150u + 0x18u) == 0u &&
                           get32(kSp - 0x150u + 0x24u) == kData_Str_SceOpenSema_t201);
                const uint32_t copied = k.pathLength < 0x3ffu ? k.pathLength : 0x3ffu;
                GA2T_CHECK(std::memcmp(mem(packet + 0x14u), mem(kPath201), copied) == 0);
                if (k.pathLength < 0x400u)
                    GA2T_CHECK(*mem(packet + 0x14u + k.pathLength) == 0u);
                else
                    GA2T_CHECK(*mem(packet + 0x413u) == 0u);
                if (k.pathLength < 0x3ffu)
                    GA2T_CHECK(*mem(packet + 0x14u + k.pathLength + 1u) == 0x5au);
                if (k.reply == 0u)
                    GA2T_CHECK(get32(entry + 4u) == 0x10000000u);
                else if (k.service < 0)
                    GA2T_CHECK(get32(entry + 4u) == 0u);
                else
                    GA2T_CHECK(get32(entry + 4u) == (0x10000000u | k.flags) &&
                               get32(entry) == static_cast<uint32_t>(k.service));
            }
        }

        // sceOpen before sceFsInit: the initialisation binds, clears the table and calls; then the open call.
        void openInitCase201()
        {
            World world;
            Fio f;
            seedFio201(world, f);
            put32(kData_Word_FioInit_t201, 0u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(f.fsSema));
            put32(kData_Sif_ClientFio_t201 + 0x24u, 0u);
            for (uint32_t i = 0; i < 32u; ++i)
                put32(kData_Table_FioIob_t201 + 0x10u * i + 4u, 0x10000000u);
            *mem(kPath201) = 'x';
            *mem(kPath201 + 1u) = 0u;
            const uint32_t client = kData_Sif_ClientFio_t201, packet = kData_Buf_FioPacket_t201,
                           resultAt = kSp - 0x150u + 0x30u;
            bool done = false;
            unsigned calls = 0;
            int32_t result = 1234;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&sceOpen>(kAddr_sceOpen, c, rt, {kPath201, 1u, 0u}));
                    done = true;
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    for (unsigned n = 0; n < 8u && !done; ++n)
                    {
                        int id = static_cast<int32_t>(get32(client + 8u));
                        if (rt.eeScheduler().semaphore(id) != nullptr && world.waiters(id) == 1u)
                        {
                            ++calls;
                            put32(client + 0x24u, 0x1234u);
                            put32(kData_Buf_FioReply_t201, 1u);
                            freePackets();
                        }
                        else
                        {
                            id = static_cast<int32_t>(get32(packet));
                            if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                return;
                            put32(resultAt, 3u);
                        }
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            GA2T_CHECK(done && calls == 3u && result == 0);
            GA2T_CHECK(get32(kData_Word_FioInit_t201) == 1u);
            GA2T_CHECK(get32(kData_Table_FioIob_t201) == 3u && get32(kData_Table_FioIob_t201 + 4u) == 0x10000001u);
            GA2T_CHECK(get32(kData_Table_FioIob_t201 + 0x14u) == 0u);
        }

        void closeCases201()
        {
            struct Case
            {
                uint64_t fd;
                uint32_t init, state, reply;
                int32_t service, result;
                bool called;
            };
            const Case cases[] = {
                {2u, 0u, 1u, 1u, 0, -9, false},  {32u, 1u, 1u, 1u, 0, -9, false}, {2u, 1u, 0u, 1u, 0, -9, false},
                {2u, 1u, 1u, 0u, 0, -11, true},  {2u, 1u, 1u, 1u, 4, 0, true},    {2u, 1u, 1u, 1u, 0, 0, true},
                {31u, 1u, 3u, 1u, -12, -12, true},
            };
            const uint32_t packet = kData_Buf_FioPacket_t201;
            for (const Case &k : cases)
            {
                World world;
                Fio f;
                seedFio201(world, f);
                put32(kData_Word_FioInit_t201, k.init);
                const uint32_t entry = kData_Table_FioIob_t201 + 0x10u * static_cast<uint32_t>(k.fd);
                if (k.fd < 32u)
                {
                    put32(entry, 0x77u);
                    put32(entry + 4u, k.state);
                }
                int32_t result = 1234;
                fioRun201(world, f,
                          [&](R5900Context &c, PS2Runtime &rt) {
                              seedSaved201(c);
                              result = static_cast<int32_t>(enter<&sceClose>(kAddr_sceClose, c, rt, {k.fd}));
                          },
                          k.reply, k.service, kSp - 0xa0u + 0x30u);
                for (uint32_t i = 0; i < 5u; ++i)
                    GA2T_CHECK(slot201(kSp - 0xa0u + 0x40u + 0x10u * i) == kSaved201 + 16u + i);
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(world.count(f.fsSema) == 1);
                GA2T_CHECK(f.calls == (k.called ? 1u : 0u) && f.waits == (k.called && k.reply != 0u ? 1u : 0u));
                if (k.fd < 32u)
                    GA2T_CHECK(get32(entry + 4u) == (k.called ? 0u : k.state) && get32(entry) == 0x77u);
                if (!k.called)
                    continue;
                GA2T_CHECK(f.function == 1u && f.sendBytes == 0x14u);
                GA2T_CHECK(get32(packet + 0xcu) == 0x77u && get32(packet + 0x10u) == k.fd);
                GA2T_CHECK(get32(kSp - 0xa0u + 0x14u) == 1u && get32(kSp - 0xa0u + 0x18u) == 0u &&
                           get32(kSp - 0xa0u + 0x24u) == kData_Str_SceCloseSema_t201);
            }
        }
    }

    int runW201Sce()
    {
        diskTypeCases201();
        statCases201();
        raiseCases201();
        openCases201();
        openInitCase201();
        closeCases201();
        return 0;
    }
    GA2T_REGISTER(runW201Sce);
}
GA2_END_DISC_NS
