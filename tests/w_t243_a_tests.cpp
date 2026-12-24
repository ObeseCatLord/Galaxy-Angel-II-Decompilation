// t243: the libdeci2 wrappers, the stream commands, the power off handler, the SIF and kernel wrappers. Expected values
// come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t243.h"
#include "ga2/data_addr_wave_t93.h"
#include "w_t243_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w243a
    {
        using ::ga2::gptr;
        using namespace t243test;

        // ------------------------------------------------------------------------- C06033 C06037 C06040 C06041 C06036
        void deciCases()
        {
            struct Case
            {
                int which;
                uint64_t number;
                uint64_t result;
            };
            const Case cases[] = {{0, 2u, 0x1234u},
                                  {1, 0x21u, 0xfffffffffffffffbull},
                                  {2, 0xfffffffffffffff8ull, 1u},
                                  {3, 0xfffffffffffffff7ull, 0u},
                                  {4, 0x20u, 0x77u}};
            for (const Case &k : cases)
            {
                World world;
                serveKernel243(world, 0x7cu);
                kernel243().result = k.result;
                uint64_t got = 0x999u, sp = 0u, ra = 0u;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    if (k.which == 0)
                        got = ::t169test::enter<&sceDeci2Close>(kAddr_sceDeci2Close, c, rt, {0x89abcdefu});
                    else if (k.which == 1)
                        got = ::t169test::enter<&sceDeci2GrpClose>(kAddr_sceDeci2GrpClose, c, rt, {0x89abcdefu});
                    else if (k.which == 2)
                        got = ::t169test::enter<&sceDeci2ExLock>(kAddr_sceDeci2ExLock, c, rt, {0x89abcdefu});
                    else if (k.which == 3)
                        got = ::t169test::enter<&sceDeci2ExUnLock>(kAddr_sceDeci2ExUnLock, c, rt, {0x89abcdefu});
                    else
                        got = ::t169test::enter<&sceDeci2GrpOpen>(kAddr_sceDeci2GrpOpen, c, rt,
                                                                  {0x1ffabcde42ull, 0x80001111u, 0x22223333u});
                    sp = get(c, 29u);
                    ra = get(c, 31u);
                });
                const uint32_t size = k.which == 4 ? 0x30u : 0x20u;
                GA2T_CHECK(kernel243().calls == 1);
                GA2T_CHECK(kernel243().arg[0] == k.number);
                GA2T_CHECK(kernel243().arg[1] == kSp - size);
                if (k.which == 4)
                    GA2T_CHECK(kernel243().words[0] == 0x42u && kernel243().words[1] == 0x80001111u &&
                               kernel243().words[2] == 0x22223333u);
                else
                    GA2T_CHECK(kernel243().words[0] == 0x89abcdefu);
                GA2T_CHECK(got == k.result);
                GA2T_CHECK(saved(size, size - 0x10u, 31u));
                GA2T_CHECK(sp == kSp && ra == kReturnTo);
            }
        }

        // ------------------------------------------------------------------------------------ C05224 C05225 C05229
        void cdSeed243(World &world, int *command, bool free)
        {
            seedPrinter(world.runtime);
            seedPackets(4u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            *command = world.semaphore(free ? 1 : 0);
            put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(*command));
            put32(kData_Word_CdNcmdBound_t190, 0u);
            put32(kData_Word_CdNcmdNumber_t190, 0x11u);
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_CdBusy_t173, 0u);
            seedClient(kData_CdNcmdClient_t202);
        }

        void streamCases()
        {
            const uint32_t client = kData_Sif_ClientCdStream_t195, block = kData_Buf_CdStreamSend_t195,
                           answer = kData_Buf_CdStreamReceive_t195;
            struct Case
            {
                int which; // 0 SeekF, 1 Seek, 2 Resume
                bool free;
                int32_t level;
            };
            const Case cases[] = {{0, true, 0},  {0, false, 0}, {1, true, 0},          {1, false, 0},
                                  {2, true, 0},  {2, true, 7},  {2, true, -1},         {2, false, 0},
                                  {2, true, 1},  {2, true, INT32_MIN}};
            for (const Case &k : cases)
            {
                World world;
                int command = 0;
                cdSeed243(world, &command, k.free);
                seedClient(client);
                std::memset(mem(block), 0xaa, 0x20u);
                const uint8_t mode[3]{0x11u, 0x22u, 0x33u};
                std::memcpy(mem(kData_Buf_CdStreamMode_t201), mode, 3u);
                put32(kData_CdStMode_t202, 0x99u);
                put32(kData_Word_CdDebug_t190, static_cast<uint32_t>(k.level));
                putText(kData_Str_CdStResume_t243, "resume%d|");
                putText(kData_Str_CdStreamCall_t195, "call|");
                putText(kData_Str_CdStreamCmd_t195, "cmd|");
                putText(kData_Str_CdStreamEnd_t195, "end|");
                putText(kData_Str_CdNcmdBusy_t190, "");
                int32_t result = 1234;
                bool framed = false;
                clearStack();
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        if (k.which == 0)
                            result = static_cast<int32_t>(
                                ::t169test::enter<&sceCdStSeekF>(kAddr_sceCdStSeekF, c, rt, {0x89abcdefu}));
                        else if (k.which == 1)
                            result = static_cast<int32_t>(
                                ::t169test::enter<&sceCdStSeek>(kAddr_sceCdStSeek, c, rt, {0x89abcdefu}));
                        else
                            result = static_cast<int32_t>(
                                ::t169test::enter<&sceCdStResume>(kAddr_sceCdStResume, c, rt, {}));
                        framed = saved(0x10u, 0u, 31u);
                    },
                    [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 9u && get32(kPackets + 0x24u) == 0x14u);
                        GA2T_CHECK(get32(block) == (k.which == 2 ? 0u : 0x89abcdefu));
                        GA2T_CHECK(get32(block + 4u) == 0u && get32(block + 8u) == 0u);
                        GA2T_CHECK(get32(block + 0xcu) == (k.which == 0 ? 9u : k.which == 1 ? 4u : 8u));
                        GA2T_CHECK(get32(block + 0x10u) == 0xaa332211u);
                        put32(answer, 0x77u);
                        freePackets();
                    });
                GA2T_CHECK(turns == (k.free ? 1 : 0) && result == (k.free ? 0x77 : 0));
                GA2T_CHECK(framed);
                GA2T_CHECK(get32(kData_CdStMode_t202) == (k.which == 2 ? 1u : 0x99u));
                if (k.which == 2 && k.level > 0)
                    GA2T_CHECK(printed() == (k.level == 7 ? "resume7|call|cmd|end|" : "resume1|call|cmd|end|"));
                else
                    GA2T_CHECK(printed().empty());
                GA2T_CHECK(world.count(command) == (k.free ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------------- C05203
        void cdPowerOffCases()
        {
            struct Case
            {
                uint32_t callback, state;
                bool runs;
            };
            const Case cases[] = {{0u, 0u, false}, {kCallStub, 1u, false}, {kCallStub, 0x80000000u, false},
                                  {kCallStub, 0u, true}, {0u, 1u, false}};
            for (const Case &k : cases)
            {
                World world;
                serveCallback243(world);
                put32(kData_Word_825a48_t93, k.callback);
                put32(kData_Word_825a4c_t93, 0x87654320u);
                put32(kData_Word_825a50_t93, 0x80001234u);
                put32(kData_Word_CdInitState_t194, k.state);
                uint64_t gp = 0u, sp = 0u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    (void)::t169test::enter<&_sceCd_Poff_Intr>(kAddr__sceCd_Poff_Intr, c, rt, {});
                    gp = get(c, 28u);
                    sp = get(c, 29u);
                    framed = saved(0x20u, 0x10u, 31u) && saved(0x20u, 0u, 16u);
                });
                const Called243 &got = called243();
                GA2T_CHECK(got.calls == (k.runs ? 1 : 0));
                if (k.runs)
                {
                    GA2T_CHECK(got.arg[0] == wide236(0x80001234u) && got.arg[1] == kCallStub);
                    GA2T_CHECK(got.gp == wide236(0x87654320u) && callbackSp243(got.sp, 0x20u));
                }
                GA2T_CHECK(framed && sp == kSp && gp == 0x00bb1230u);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05956
        void aliveCases()
        {
            struct Case
            {
                uint64_t reg;
                uint64_t want;
            };
            const Case cases[] = {{0x10000u, 1u}, {0xffffffffffffffffull, 1u}, {0xfffffffffffeffffull, 0u}, {0u, 0u},
                                  {0x8000u, 0u},  {0x20000u, 0u}};
            for (const Case &k : cases)
            {
                World world;
                serveKernel243(world, 0x7au);
                kernel243().result = k.reg;
                uint64_t got = 9u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&sceSifIsAliveIop>(kAddr_sceSifIsAliveIop, c, rt, {});
                    framed = saved(0x10u, 0u, 31u);
                });
                GA2T_CHECK(kernel243().calls == 1 && kernel243().arg[0] == 4u);
                GA2T_CHECK(got == k.want && framed);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05966
        void syscallEntryCases()
        {
            constexpr uint32_t kTable = 0x80001000u;
            struct Case
            {
                uint32_t number, address, word;
            };
            const Case cases[] = {{0u, kTable, 0x12345678u},
                                  {0x83u, kTable + 0x20cu, 0x80000180u},
                                  {0xffffffffu, kTable - 4u, 7u},
                                  {0x40000001u, kTable + 4u, 9u}};
            for (const Case &k : cases)
            {
                World world;
                serveKernel243(world, 0x5au);
                kernel243().copies = true;
                kernel243().copyWord = k.word;
                put32(kData_Word_SyscallTable_t243, kTable);
                uint64_t got = 0u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&GetSystemCallEntry>(kAddr_GetSystemCallEntry, c, rt, {k.number});
                    framed = saved(0x20u, 0x10u, 31u);
                });
                GA2T_CHECK(kernel243().calls == 1);
                GA2T_CHECK(kernel243().arg[0] == kSp - 0x20u && kernel243().arg[1] == wide236(k.address) &&
                           kernel243().arg[2] == 4u);
                GA2T_CHECK(got == wide236(k.word) && framed);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05983
        void execOsdCases()
        {
            constexpr uint32_t area = 0x00640000u, argv = 0x00650000u, text = 0x00650100u, number = 0xf0u,
                               handler = 0x002bff00u;
            for (const int64_t count : {int64_t{1}, int64_t{0}, int64_t{-3}, int64_t{INT64_MIN}})
            {
                World world;
                R5900Context &c = world.ctx;
                std::memcpy(mem(text), "xy", 3u);
                put32(argv, text);
                *mem(kData_Str_ExecOsdName_t243) = 0u;
                put32(kData_Word_KernelArgBase_t159, area);
                put32(kData_Syscall_CopyPatch_t159, number);
                put32(kData_Syscall_CopyPatch_t159 + 4u, handler);
                c.r[29] = _mm_cvtsi64_si128(kSp);
                set(c, 6u, 0x7106u);
                set(c, 7u, 0x7107u);
                const uint64_t a0 = static_cast<uint64_t>(count), name = wide236(kData_Str_ExecOsdName_t243);
                const uint32_t copySp = kSp - 0x20u - 0x80u;
                // SetSyscall (a2 still the argument array), the copies of C05979, InitTLB's size test and _InitTLB, _ExecOSD
                std::vector<Effect> script{K(0x74, number, handler, argv, 0x7107u),
                                           K(0x5a, area, copySp, 4u, 0x7107u),
                                           K(0x5a, area + 0x40u, name, 1u, 0x7107u)};
                uint64_t a[3]{area + 0x40u, name, 1u};
                if (count > 0)
                {
                    script.push_back(K(0x5a, area + 4u, copySp, 4u, 0x7107u));
                    script.push_back(K(0x5a, area + 0x41u, text, 3u, 0x7107u));
                    a[0] = area + 0x41u;
                    a[1] = text;
                    a[2] = 3u;
                }
                script.push_back(K(0x7f, a[0], a[1], a[2], 0x7107u, 0x1000u));
                script.push_back(K(0x82, a[0], a[1], a[2], 0x7107u, 0u));
                script.push_back(K(0x7b, a0, area + 4u, a[2], 0x7107u, 0xfffffffffffffffbull));
                int32_t got = 0;
                GA2T_CHECK(replayKernel(world, script, [&] { got = ExecOSD(count, gptr<void>(argv)); }));
                GA2T_CHECK(got == -5);
            }
        }

        // ------------------------------------------------------------------------------------------------- C06012
        void stopTimerCases()
        {
            constexpr uint32_t record = 0x00600000u, handle = (record >> 6u) << 10u;
            struct Case
            {
                uint64_t id;
                uint32_t current;
                uint64_t want;
            };
            const Case cases[] = {{0xffffffffffffffffull, 0u, 0xffffffff80008002ull},
                                  {handle | 6u, 0u, 0xffffffff80008002ull},
                                  {handle | 5u, handle | 5u, 0xffffffff80000010ull},
                                  {handle | 5u, 0u, 0u}};
            for (const Case &k : cases)
                for (const uint32_t status : {0x00010001u, 0x00000001u})
                {
                    World world;
                    std::memset(mem(record), 0, 0x40u);
                    put32(record + 8u, 5u);
                    put32(record + 0xcu, 2u); // not running
                    put32(kData_Word_TimerSysCur_t107, k.current);
                    uint64_t got = 9u;
                    uint32_t after = 0u;
                    bool framed = false;
                    clearStack();
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        c.cop0_status = status;
                        got = ::t169test::enter<&StopTimerCounter>(kAddr_StopTimerCounter, c, rt, {k.id});
                        after = c.cop0_status;
                        framed = saved(0x30u, 0x20u, 31u) && saved(0x30u, 0u, 16u) && saved(0x30u, 0x10u, 17u);
                    });
                    GA2T_CHECK(got == k.want);
                    GA2T_CHECK(after == status && framed);
                    GA2T_CHECK(get32(record + 0xcu) == 2u);
                }
        }

        // ------------------------------------------------------------------------------------------------- C06024
        void alarmHandlerCases()
        {
            constexpr uint32_t record = 0x00600010u;
            struct Case
            {
                uint64_t id, result, a0;
            };
            const Case cases[] = {{0x1234567890abcdefull, 0u, 0x060001efu},
                                  {0u, 5u, 0x06000101u},
                                  {0xffffffffffffffffull, 0x100000000ull, 0x060001ffu},
                                  {0x100u, 0xffffffffffffffffull, 0x06000101u}};
            for (const Case &k : cases)
            {
                World world;
                serveCallback243(world);
                called243().result = k.result;
                std::memset(mem(record), 0x5a, 0x20u);
                put32(record + 8u, kCallStub);
                put32(record + 0xcu, 0x80000044u);
                put32(kData_Word_836500_t118, 0x00601000u);
                uint64_t got = 9u, sp = 0u;
                bool framed = false;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    got = ::t169test::enter<&Sce_TimerAlarmHandler_C06024>(
                        kAddr_Sce_TimerAlarmHandler_C06024, c, rt,
                        {k.id, 0x1111222233334444ull, 0x5555666677778888ull, record});
                    sp = get(c, 29u);
                    framed = saved(0x20u, 0x10u, 31u) && saved(0x20u, 0u, 16u);
                });
                const Called243 &seen = called243();
                GA2T_CHECK(seen.calls == 1 && seen.arg[0] == k.a0);
                GA2T_CHECK(seen.arg[1] == 0x1111222233334444ull && seen.arg[2] == 0x5555666677778888ull);
                GA2T_CHECK(seen.arg[3] == wide236(0x80000044u) && callbackSp243(seen.sp, 0x20u));
                GA2T_CHECK(framed && sp == kSp);
                if (k.result == 0u)
                {
                    GA2T_CHECK(got == 0xffffffffffffffffull);
                    GA2T_CHECK(get32(kData_Word_836500_t118) == record);
                    GA2T_CHECK(get32(record) == 0x00601000u && get32(record + 4u) == 0u);
                }
                else
                {
                    GA2T_CHECK(got == k.result);
                    GA2T_CHECK(get32(kData_Word_836500_t118) == 0x00601000u);
                    GA2T_CHECK(get32(record) == 0x5a5a5a5au && get32(record + 4u) == 0x5a5a5a5au);
                }
            }
        }
    }

    using ::ga2test::counters;

    int runW243Deci()
    {
        const int before = counters().failures;
        w243a::deciCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Deci);

    int runW243Cd()
    {
        const int before = counters().failures;
        w243a::streamCases();
        w243a::cdPowerOffCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Cd);

    int runW243Kernel()
    {
        const int before = counters().failures;
        w243a::aliveCases();
        w243a::syscallEntryCases();
        w243a::execOsdCases();
        w243a::stopTimerCases();
        w243a::alarmHandlerCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW243Kernel);
}
GA2_END_DISC_NS
