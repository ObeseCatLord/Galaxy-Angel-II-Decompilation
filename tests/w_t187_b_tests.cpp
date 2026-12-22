// t187, part B: the SDK routines (kill, the retrying RPC call, the IOP heap allocation, the MPEG bit peek, the DMA send, the
// SIF RPC initialisation) and the exception context allocation. See w_t169_support.h for what the fixture observes.
#include "ga2gen.h"

#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_d1_support.h"
#include "w_t173_support.h"
#include "w_t179_support.h"

#include <cstdio>
#include <functional>
#include <vector>
#if defined(__linux__)
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace t187b
    {
        using namespace ::t179test;

        constexpr uint32_t kClient = 0x00620000u, kEntries = 0x00610000u, kSend = 0x00630000u, kReceive = 0x00630400u,
                           kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kBadIop = 0x7f000000u;
        constexpr uint32_t kRec = 0x00c60000u, kAlarm = 0x00c50000u;

        void expect(const char *what, uint64_t got, uint64_t want, int line)
        {
            if (got != want)
                std::fprintf(stderr, "t187 %s: got %llx want %llx (line %d)\n", what, static_cast<unsigned long long>(got),
                             static_cast<unsigned long long>(want), line);
            ::ga2test::check(got == want, what, GA2_DISC_NAME, line);
        }
#define EXPECT187(got, want) expect(#got, static_cast<uint64_t>(got), static_cast<uint64_t>(want), __LINE__)

        inline Effect L64(uint32_t address, uint64_t value)
        {
            Effect e = L(address, 0u);
            e.bytes = 8u;
            e.lo = value;
            return e;
        }

        void seedRpc(uint32_t buffer)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x100u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, 1u);
            put32(kData_Word_SifCmdData_t157, buffer);
        }
        uint32_t callsMade() { return get32(kData_Obj_SifRpcPackets_t175) - 7u; }

        // ------------------------------------------------------------ C05887
        void retryCases()
        {
            // interrupts off: DelayThread returns at once, so only the count of calls shows
            for (bool guest : {false, true})
                for (int32_t noWait : {0, 1, -1})
                {
                    World world;
                    seedRpc(kBadIop);
                    std::memset(mem(kClient), 0, 0x40u);
                    put32(kClient + 0x14u, kServer);
                    uint64_t result = 99u;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            ::ga2::g_env.ctx = &ctx;
                            ctx.cop0_status &= ~0x10000u;
                            set(ctx, 29u, kSp);
                            put32(kSp, 0xcafe0001u);
                            put32(kSp + 8u, static_cast<uint32_t>(noWait));
                            if (guest)
                                result = enter<&sceFsSifCallRpc_C05887>(kAddr_sceFsSifCallRpc_C05887, ctx, rt,
                                                                        {kClient, 0x42u, 1u, kSend, 0x40u, kReceive, 0x80u, 0u});
                            else
                                result = static_cast<uint32_t>(sceFsSifCallRpc_C05887(gptr<void>(kClient), 0x42u, 1u, kSend, 0x40,
                                                                                      kReceive, 0x80, 0u, 0xcafe0001u, noWait));
                        },
                        [](R5900Context &, PS2Runtime &) {});
                    EXPECT187(result, 1u);
                    EXPECT187(callsMade(), noWait != 0 ? 1u : 101u);
                    EXPECT187(get32(kClient + 0x20u), 0xcafe0001u);
                }
            // interrupts on: the delays, and success after the `good`-th delay
            for (int good : {0, 1, 3, 9, 1000})
            {
                World world;
                seedRpc(good == 0 ? kCmdBuffer : kBadIop);
                w173::seedDelayThread(world.runtime);
                std::memset(mem(kClient), 0, 0x40u);
                put32(kClient + 0x14u, kServer);
                std::vector<uint64_t> ticks;
                bool done = false;
                uint64_t result = 99u;
                // the writer is dispatched again and again (below the waiter): one turn per block of the waiter
                static std::function<void(PS2Runtime &)> step;
                static bool *finished;
                finished = &done;
                step = [&](PS2Runtime &rt) {
                    const int id = static_cast<int32_t>(get32(kRec + 0xcu));
                    const auto *sema = rt.eeScheduler().semaphore(id);
                    if (!sema || sema->waiters.size() != 1u)
                        return;
                    ticks.push_back(get64Frame(kAlarm + 0x20u));
                    if (static_cast<int>(ticks.size()) == good)
                        put32(kData_Word_SifCmdData_t157, kCmdBuffer);
                    w173::seedDelayThread(rt);
                    rt.eeScheduler().signalSemaphore(id, false);
                };
                world.runtime.registerFunction(kWriterPc, [](uint8_t *, R5900Context *ctx, PS2Runtime *rt) {
                    if (*finished)
                    {
                        ctx->pc = 0u;
                        return;
                    }
                    step(*rt);
                    ctx->pc = kWriterPc;
                });
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &) {
                        ::ga2::g_env.ctx = &ctx;
                        set(ctx, 29u, kSp);
                        result = static_cast<uint32_t>(sceFsSifCallRpc_C05887(gptr<void>(kClient), 0x42u, 1u, kSend, 0x40, kReceive,
                                                                              0x80, 0u, 0u, 0));
                        done = true;
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                const unsigned delays = good == 1000 ? 101u : static_cast<unsigned>(good);
                EXPECT187(result, good == 1000 ? 1u : 0u);
                EXPECT187(callsMade(), good == 1000 ? 101u : delays + 1u);
                EXPECT187(ticks.size(), delays);
                for (unsigned i = 0; i < ticks.size(); ++i)
                {
                    const uint64_t us = i < 7u ? 1000ull << i : 128000ull;
                    EXPECT187(ticks[i], us * 0x8ca0000ull / 1000000ull);
                }
            }
        }

        // ------------------------------------------------------------ C05928
        void iopHeapCases()
        {
            const uint32_t client = kData_Obj_IopHeapClient_t187, send = kData_Obj_IopHeapSend_t187,
                           receive = kData_Obj_IopHeapReceive_t187;
            for (bool guest : {false, true})
                for (int which = 0; which < 3; ++which) // not bound, send fails, answered
                {
                    World world;
                    seedRpc(which == 1 ? kBadIop : kCmdBuffer);
                    std::memset(mem(client), 0, 0x40u);
                    put32(client + 0x14u, kServer);
                    put32(kData_Word_IopHeapReady_t187, which == 0 ? 0x80000000u : 0u);
                    put32(send, 0x5555u);
                    put32(receive, 0x6666u);
                    uint64_t result = 99u;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            ::ga2::g_env.ctx = &ctx;
                            set(ctx, 29u, kSp);
                            if (guest)
                                result = enter<&sceSifAllocIopHeap_C05928>(kAddr_sceSifAllocIopHeap_C05928, ctx, rt, {0x1230u});
                            else
                                result = sceSifAllocIopHeap_C05928(0x1230u);
                        },
                        [&](R5900Context &, PS2Runtime &rt) {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            EXPECT187(world.waiters(id), 1u);
                            put32(receive, 0x00123400u);
                            rt.eeScheduler().signalSemaphore(id, false);
                        },
                        2);
                    EXPECT187(static_cast<uint32_t>(result), which == 2 ? 0x00123400u : 0u);
                    EXPECT187(get32(send), which == 0 ? 0x5555u : 0x1230u);
                    EXPECT187(callsMade(), which == 0 ? 0u : 1u);
                    if (which != 0)
                    {
                        EXPECT187(get32(kEntries + 0x20u), 1u);      // function
                        EXPECT187(get32(kEntries + 0x24u), 4u);      // send size
                        EXPECT187(get32(kEntries + 0x28u), receive); // receive
                        EXPECT187(get32(kEntries + 0x2cu), 4u);
                        EXPECT187(get32(client + 0x20u), 0u);
                        EXPECT187(get32(client + 0x1cu), 0u);
                    }
                }
        }

        // ------------------------------------------------------------ C05304
        void peekCases()
        {
            constexpr uint32_t dec = 0x00640000u;
            World world;
            for (uint32_t stale : {0u, 1u})
                for (int32_t cached : {0, 8, 32, -5})
                    for (int64_t n : {int64_t{0}, int64_t{1}, int64_t{8}, int64_t{9}, int64_t{32}, int64_t{-1},
                                      int64_t{0x100000000}})
                    {
                        std::memset(mem(dec), 0, 0x900u);
                        put32(dec + 0x828u, stale);
                        put32(dec + 0x848u, 0x9abcdef1u);
                        put32(dec + 0x84cu, static_cast<uint32_t>(cached));
                        const bool fetch = !(stale == 0u && !(static_cast<int64_t>(cached) < n));
                        std::vector<Effect> script;
                        if (fetch)
                            script = {L(0x10002010u, 0u), S(0x10002000u, 0x40000000u), L64(0x10002000u, 0x0000000076543210ull)};
                        uint32_t result = 0u;
                        world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                        GA2T_CHECK(world.replay(script, [&] { result = _sceMpegPeepBit_C05304(gptr<void>(dec), n); }));
                        const uint32_t word = fetch ? 0x76543210u : 0x9abcdef1u;
                        EXPECT187(result, word >> ((0u - static_cast<uint32_t>(n)) & 31u));
                        EXPECT187(get32(dec + 0x828u), fetch ? 0u : stale);
                        EXPECT187(get32(dec + 0x848u), word);
                        EXPECT187(get32(dec + 0x84cu), fetch ? 0x20u : static_cast<uint32_t>(cached));
                    }
        }

        // ------------------------------------------------------------ C05136
        void dmaCases()
        {
            constexpr uint32_t ch = 0x1000a000u;
            World world;
            for (uint32_t tadr : {0xffffffffu, 0u, 0x1234u})
                for (uint32_t address : {0x00100000u, 0x70000010u})
                    for (uint32_t chcr : {0u, 0x3eu})
                    {
                        const uint32_t madr = (address >> 28) == 7u ? 0x80000010u : address;
                        std::vector<Effect> script{L(ch, 0u), L(ch + 0x10u, tadr)};
                        if (tadr != 0xffffffffu)
                            script.push_back(S(ch + 0x10u, madr));
                        append(script, {L(ch, chcr), S(ch + 0x20u, 0x77u), S(ch, (chcr & ~0xcu) | 0x101u)});
                        world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                        GA2T_CHECK(world.replay(script, [&] { sceDmaSendN_C05136(gptr<uint32_t>(ch), address, 0x77u); }));
                    }
        }

        // ------------------------------------------------------------ C05861
        void rpcInitCases()
        {
            const uint32_t state = kData_Obj_SifRpcData_t187, packets = kData_Obj_SifRpcPacketData_t187;
            constexpr uint32_t handlerTable = 0x00650000u;
            constexpr uint64_t kReg = 0xffffffff80000002ull;
            const uint32_t handlers[5][4] = {{0x272da8u, 0x273180u, 0x2733a0u, 0x272eb8u},
                                             {0x28e9a8u, 0x28ed80u, 0x28efa0u, 0x28eab8u},
                                             {0x274868u, 0x274c40u, 0x274e60u, 0x274978u},
                                             {0x29b728u, 0x29bb00u, 0x29bd20u, 0x29b838u},
                                             {0x28fa28u, 0x28fe00u, 0x290020u, 0x28fb38u}};
            // already initialised: only the two interrupt calls
            {
                World world;
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(state, 0x1234u);
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                world.ctx.cop0_status = 0x00010001u;
                (void)DIntr();
                const int32_t model = EIntr();
                world.ctx.cop0_status = 0x00010001u;
                EXPECT187(sceSifInitRpc_C05861(), model);
                EXPECT187(get32(state), 0x1234u);
            }
            // mode 0: the register is set; 1: the answer is already there; 2: the answer arrives while waiting
            for (int mode = 0; mode < 3; ++mode)
            {
                World world;
                // Game_LoadIndexedWord_C05851(0)'s word lies 0x80 below the packet buffer
                const uint32_t answer = packets - 0x80u;
                put32(kData_Word_SifRpcInitialized_t187, 0u);
                put32(kData_Word_SifCmdInitialised_t176, 1u);
                put32(kData_Word_SifCmdData_t157, kCmdBuffer);
                put32(kData_SifCmdTableSys_t81, handlerTable);
                std::memset(mem(handlerTable), 0, 0x200u);
                std::memset(mem(state), 0x5e, 0x40u);
                std::memset(mem(packets), 0, 0x80u);
                put32(answer, mode == 1 ? 1u : 0u);
                int32_t result = 99;
                uint32_t regAfter = 99u;
                bool waited = false, done = false;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &) {
                        ::ga2::g_env.ctx = &ctx;
                        set(ctx, 29u, kSp);
                        if (mode == 0)
                            (void)sceSifSetReg(kReg, 0x55u);
                        else
                            (void)sceSifSetReg(kReg, 0u);
                        result = sceSifInitRpc_C05861();
                        regAfter = static_cast<uint32_t>(sceSifGetReg(kReg));
                        done = true;
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        if (mode == 2)
                        {
                            waited = !done;
                            put32(answer, 1u);
                        }
                    });
                EXPECT187(get32(kData_Word_SifRpcInitialized_t187), 1u);
                const uint32_t want[10] = {1u, packets | 0x20000000u, 0x20u, 0u, 0u,
                                           kData_Obj_SifRpcClientData_t187 | 0x20000000u, 0x20u,
                                           kData_Obj_SifRpcReplyData_t187 | 0x20000000u, 0x20u, 0u};
                for (uint32_t i = 0; i < 10u; ++i)
                    EXPECT187(get32(state + 4u * i), want[i]);
                EXPECT187(get32(state + 0x28u), 0x5e5e5e5eu);
                const uint32_t ids[4] = {8u, 9u, 0xau, 0xcu};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    EXPECT187(get32(handlerTable + 12u * ids[i]), handlers[GA2_DISC][i]);
                    EXPECT187(get32(handlerTable + 12u * ids[i] + 4u), state);
                }
                EXPECT187(get32(handlerTable + 12u * 0xbu), 0u);
                EXPECT187(get32(packets + 0x4cu), mode == 0 ? 0u : 1u);
                if (mode == 0)
                    EXPECT187(result, 0x55);
                else
                    EXPECT187(regAfter, 1u);
                if (mode == 2)
                    GA2T_CHECK(waited && done);
            }
        }

        // ------------------------------------------------------------ C05805
        void killCases()
        {
            World world;
            R5900Context &c = world.ctx;
            for (bool guest : {false, true})
            {
                for (int64_t pid : {int64_t{0}, int64_t{2}, int64_t{-1}, int64_t{0x100000001}})
                {
                    set(c, 29u, kSp);
                    set(c, 31u, kReturnTo);
                    c.pc = guest ? kAddr_Libc_Kill_C05805 : 0x00104000u;
                    if (guest)
                        GA2T_CHECK(replayKernel(world, {}, [&] {
                            EXPECT187(enter<&Libc_Kill_C05805>(kAddr_Libc_Kill_C05805, c, world.runtime,
                                                               {static_cast<uint64_t>(pid), 0x42u}),
                                      0u);
                        }));
                    else
                        GA2T_CHECK(replayKernel(world, {}, [&] { EXPECT187(Libc_Kill_C05805(pid, 0x42u), 0); }));
                }
                const uint64_t status = 0x1122334455667788ull;
                for (unsigned r = 4u; r < 8u; ++r)
                    set(c, r, 0x7100u + r);
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                c.cop0_status = 0x00010001u;
                c.pc = guest ? kAddr_Libc_Kill_C05805 : 0x00104000u;
                const uint64_t a1 = guest ? status : 0x7105u;
                if (guest)
                {
                    set(c, 4u, 1u);
                    set(c, 5u, status);
                }
                const std::vector<Effect> script{K(0x7f, status, a1, 0x7106u, 0x7107u, 0x1000u), K(0x82, status, a1, 0x7106u, 0x7107u),
                                                 K(0x04, status, a1, 0x7106u, 0x7107u)};
                bool ended = false;
                const bool same = replayKernel(world, script, [&] {
                    try
                    {
                        if (guest)
                            ::ga2::abi::callin<&Libc_Kill_C05805, 0u>(::ga2::g_arena, &c, &world.runtime);
                        else
                            (void)Libc_Kill_C05805(1, status);
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                });
                GA2T_CHECK(same && ended);
                ::ga2::g_env.ctx = &c;
            }
        }

        // ------------------------------------------------------------ C05517
        void leaveT187(uint8_t *, R5900Context *, PS2Runtime *) { _exit(42); }

        void ehCases()
        {
            using namespace ::ga2test;
            constexpr uint32_t top = 0x00800400u;
            {
                d1::Rig rig;
                d1::seedNewlibHeap(top, 0x4000u);
                std::memset(mem(top + 8u), 0x5e, 0x100u);
                rig.f.enter(d1::kNativePc);
                rig.armLock();
                const uint32_t block = Libc_NewEhContext_C05517().addr;
                EXPECT187(block, top + 8u);
                for (uint32_t o = 0; o < 0xf0u; o += 4u)
                    EXPECT187(t36test::get32(block + o), o == 4u ? block + 0xe0u : 0u);
                EXPECT187(t36test::get32(block + 0xf8u), 0x5e5e5e5eu);
            }
#if defined(__linux__)
            { // no memory: the terminate handler is called
                d1::Rig rig;
                d1::seedNewlibHeap(top, 0x20u);
                t36test::put32(kData_Word_Brk_C05801, 0x7f000000u);
                constexpr uint32_t handler = 0x002bff00u;
                rig.f.runtime.registerFunction(handler, &leaveT187);
                t36test::put32(kData_Ptr_TerminateHandler_t184, handler);
                std::fflush(nullptr);
                const pid_t child = fork();
                if (child == 0)
                {
                    prctl(PR_SET_DUMPABLE, 0);
                    alarm(20);
                    rig.f.enter(d1::kNativePc);
                    rig.armLock();
                    (void)Libc_NewEhContext_C05517();
                    _exit(0);
                }
                int status = 0;
                GA2T_CHECK(child > 0 && waitpid(child, &status, 0) == child);
                GA2T_CHECK(WIFEXITED(status));
                EXPECT187(WEXITSTATUS(status), 42);
            }
#endif
        }
    }

    int runW187Sdk()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        t187b::retryCases();
        t187b::iopHeapCases();
        t187b::peekCases();
        t187b::dmaCases();
        t187b::rpcInitCases();
        t187b::killCases();
        t187b::ehCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW187Sdk);
}
GA2_END_DISC_NS
