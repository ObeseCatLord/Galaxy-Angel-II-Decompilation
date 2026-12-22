// t191: the sdk and hardware routines (C05342, C05297, C05240, C04642, C05307, C05931, C05062).
//
// What a store to the hardware does in these tests: the IPU registers (0x10002000..) are either scripted (replay: each
// load returns the script's value, each access must be the next entry, so the command words and their order are exact) or,
// for sceMpegCreate, the runtime's IPU model (a CTRL write with bit 23 only selects MPEG-1). C04642 gets a DMA channel in
// RAM through the channel table, so its starts are captured at the wait's back edge; sceGsSyncPath reads the idle devices.
// SIF RPC calls are answered by a writer thread below the waiter, which gets a turn each time the waiter blocks.
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "w_t169_support.h"
#include "w_t173_support.h"
#include "w_t176_support.h"
#include "w_t191_support.h"

#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;
    using t191test::Print;
    using t191test::PrintSpy;
    using t191test::prints;

    namespace
    {
        constexpr uint32_t kEntries191 = 0x00610000u, kCmdBuffer191 = 0x00030000u, kServer191 = 0x00020000u;

        void half191s(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }
        void rpcSetup191(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries191), 0, 0x400u);
            std::memset(mem(client), 0, 0x40u);
            put32(table, 7u);
            put32(table + 4u, kEntries191);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer191);
            put32(client + 0x14u, kServer191);
        }

        std::function<void(PS2Runtime &)> &turn191()
        {
            static std::function<void(PS2Runtime &)> step;
            return step;
        }
        void turnThread191(uint8_t *, R5900Context *ctx, PS2Runtime *rt)
        {
            turn191()(*rt);
            ctx->pc = kWriterPc;
        }
        // Runs `body` above a writer that calls `reply(client)` each time the body sleeps on the client's semaphore.
        void served(World &world, uint32_t client, const Body &body, std::function<void(PS2Runtime &)> reply)
        {
            turn191() = [client, reply](PS2Runtime &rt) {
                // the library's DelayThread waits for its own semaphore (w173's record): its alarm is given here
                const int delay = static_cast<int32_t>(get32(0x00c60000u + 0xcu));
                if (const auto *waiting = delay > 0 ? rt.eeScheduler().semaphore(delay) : nullptr;
                    waiting && waiting->waiters.size() == 1u)
                {
                    w173::seedDelayThread(rt);
                    rt.eeScheduler().signalSemaphore(delay, false);
                    return;
                }
                const int id = static_cast<int32_t>(get32(client + 8u));
                if (id <= 0)
                    return;
                const auto *sema = rt.eeScheduler().semaphore(id);
                if (!sema || sema->waiters.size() != 1u)
                    return;
                reply(rt);
                put32(client + 8u, 0u); // the id may be given out again
                rt.eeScheduler().signalSemaphore(id, false);
            };
            world.runtime.registerFunction(kWriterPc, &turnThread191);
            world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
            turn191() = nullptr;
        }

        // ---------------------------------------------------------------- C05342
        struct Mc
        {
            bool fresh;       // the semaphores do not exist yet
            int bindTries;    // the bind that finds the server; 0: never
            uint32_t version, module;
            int fail;         // 0 none, 1 no thread
            int32_t result;
        };

        void mcInitCases()
        {
            constexpr uint32_t entries[]{0x0025a468u, 0x00274068u, 0x0025bf18u, 0x00280de8u, 0x002750d8u};
            const uint32_t client = kData_Sif_McClient_t191, reply = kData_Buf_McReceive_t191;
            const Mc cases[] = {{true, 1, 0x20au, 0x20eu, 0, 0x42},
                                {false, 1, 0x20au, 0x20eu, 0, 0x42},
                                {false, 3, 0x7fffffffu, 0x7fffffffu, 0, 0x42},
                                {true, 1, 0x209u, 0x20eu, 0, -0x78},
                                {false, 1, 0x80000000u, 0x20eu, 0, -0x78},
                                {true, 1, 0x20au, 0x20du, 0, -0x79},
                                {false, 1, 0x20au, 0xffffffffu, 0, -0x79},
                                {false, 1, 0x20au, 0x20eu, 1, -0x65},
                                {false, 0, 0x20au, 0x20eu, 0, -0x5b}};
            for (const bool guest : {false, true})
                for (const Mc &c : cases)
                {
                    World world;
                    PrintSpy spy(world.runtime);
                    w173::seedDelayThread(world.runtime);
                    world.runtime.registerFunction(entries[GA2_DISC], [](uint8_t *, R5900Context *ctx, PS2Runtime *) {
                        ctx->pc = 0u;
                    });
                    rpcSetup191(client, 4u);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    put32(kData_Word_McThread_t191, 0x7777u);
                    int command = -1, timer = -1;
                    if (c.fresh)
                    {
                        put32(kData_Word_McSemaphore_t191, 0xffffffffu);
                        put32(kData_Word_McTimerSemaphore_t191, 0x1234u);
                        put32(kData_Word_ResultPending_t159, 0u);
                    }
                    else
                    {
                        // a result is pending: taking it takes the second semaphore and gives the first
                        command = world.semaphore(0);
                        timer = world.semaphore(1);
                        put32(kData_Word_McSemaphore_t191, static_cast<uint32_t>(command));
                        put32(kData_Word_McTimerSemaphore_t191, static_cast<uint32_t>(timer));
                        put32(kData_Word_ResultPending_t159, 1u);
                    }
                    int binds = 0, calls = 0;
                    uint32_t function = 0u, sendSize = 0u, receive = 0u, receiveSize = 0u;
                    int32_t result = 1234;
                    served(
                        world, client,
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            if (c.fail == 1)
                                rt.setEeSyscallOverride(::ga2::g_arena, 32u, 0x0000f000u);
                            if (guest)
                                result = static_cast<int32_t>(
                                    enter<&Sce_McInit_C05342>(kAddr_Sce_McInit_C05342, ctx, rt, {}));
                            else
                            {
                                set(ctx, 29u, kSp);
                                ::ga2::g_env.ctx = &ctx;
                                result = Sce_McInit_C05342();
                            }
                            if (c.fresh)
                            {
                                command = static_cast<int32_t>(get32(kData_Word_McSemaphore_t191));
                                timer = static_cast<int32_t>(get32(kData_Word_McTimerSemaphore_t191));
                            }
                        },
                        [&](PS2Runtime &) {
                            if (get32(client + 0x24u) == 0u)
                            {
                                // the answered packet goes back to the pool (the server does that)
                                std::memset(mem(kEntries191), 0, 0x400u);
                                if (++binds == c.bindTries)
                                    put32(client + 0x24u, kServer191);
                                return;
                            }
                            ++calls;
                            const uint32_t packet = get32(client);
                            function = get32(packet + 0x20u);
                            sendSize = get32(packet + 0x24u);
                            receive = get32(packet + 0x28u);
                            receiveSize = get32(packet + 0x2cu);
                            put32(reply, 0x42u);
                            put32(reply + 4u, c.version);
                            put32(reply + 8u, c.module);
                        });
                    if (result != c.result)
                        std::fprintf(stderr, "t191 mc guest=%d case=%d: result %d want %d binds %d calls %d\n", guest,
                                     static_cast<int>(&c - cases), result, c.result, binds, calls);
                    GA2T_CHECK(result == c.result);
                    GA2T_CHECK(binds == (c.bindTries ? c.bindTries : 0x200));
                    const bool called = c.bindTries != 0 && c.fail == 0;
                    GA2T_CHECK(calls == (called ? 1 : 0));
                    if (called)
                        GA2T_CHECK(function == 0xfeu && sendSize == 0x30u && receive == reply && receiveSize == 0xcu);
                    GA2T_CHECK(get32(kData_Word_ResultPending_t159) == 0u);
                    GA2T_CHECK(get32(kData_Word_McThread_t191) == (c.bindTries == 0 ? 0x7777u
                                                                   : c.fail == 1    ? 0xffffffffu
                                                                                    : get32(kData_Word_McThread_t191)));
                    if (called)
                        GA2T_CHECK(static_cast<int32_t>(get32(kData_Word_McThread_t191)) > 0);
                    std::vector<Print> want;
                    if (c.bindTries == 0)
                        want.push_back({kData_Str_McBindTimeout_t191, 0u, 0u});
                    if (c.result == -0x78)
                        want.push_back({kData_Str_McServerOld_t191, 0u, 0u});
                    if (c.result == -0x79)
                        want.push_back({kData_Str_McModuleOld_t191, 0u, 0u});
                    GA2T_CHECK(prints() == want);
                    if (c.result == 0x42)
                    {
                        GA2T_CHECK(world.count(command) == 1 && world.count(timer) == 0);
                        GA2T_CHECK(get32(client + 0x24u) == kServer191);
                    }
                    else if (c.bindTries == 0) // the semaphore stays held
                        GA2T_CHECK(world.count(command) == 0 && world.count(timer) == 0);
                    else
                    {
                        GA2T_CHECK(get32(kData_Word_McSemaphore_t191) == 0xffffffffu);
                        GA2T_CHECK(get32(kData_Word_McTimerSemaphore_t191) == 0xffffffffu);
                        if (!c.fresh)
                            GA2T_CHECK(world.runtime.eeScheduler().semaphore(command) == nullptr &&
                                       world.runtime.eeScheduler().semaphore(timer) == nullptr);
                        if (c.fail != 1)
                            GA2T_CHECK(get32(client + 0x24u) == 0u);
                    }
                }
        }

        // the call that cannot be sent, and a bind that is refused (the original hangs there)
        void mcInitFailures()
        {
            const uint32_t client = kData_Sif_McClient_t191;
            { // no packet left for the call
                World world;
                PrintSpy spy(world.runtime);
                world.runtime.registerFunction(0x0025a468u, [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
                rpcSetup191(client, 4u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                const int command = world.semaphore(1), timer = world.semaphore(0);
                put32(kData_Word_McSemaphore_t191, static_cast<uint32_t>(command));
                put32(kData_Word_McTimerSemaphore_t191, static_cast<uint32_t>(timer));
                put32(kData_Word_ResultPending_t159, 0u);
                int32_t result = 1234;
                served(
                    world, client,
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Sce_McInit_C05342>(kAddr_Sce_McInit_C05342, ctx, rt, {}));
                    },
                    [&](PS2Runtime &) {
                        put32(client + 0x24u, kServer191);
                        put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u);
                    });
                GA2T_CHECK(result == -0x5b && get32(client + 0x24u) == 0u && prints().empty());
                GA2T_CHECK(get32(kData_Word_McSemaphore_t191) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_McTimerSemaphore_t191) == 0xffffffffu);
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(command) == nullptr &&
                           world.runtime.eeScheduler().semaphore(timer) == nullptr);
            }
            { // the bind is refused
                World world;
                PrintSpy spy(world.runtime);
                rpcSetup191(client, 0u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                const int command = world.semaphore(1), timer = world.semaphore(0);
                put32(kData_Word_McSemaphore_t191, static_cast<uint32_t>(command));
                put32(kData_Word_McTimerSemaphore_t191, static_cast<uint32_t>(timer));
                put32(kData_Word_ResultPending_t159, 0u);
                struct Hang
                {
                };
                bool hung = false;
                std::function<void()> watch;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        watch = [&] {
                            if (!prints().empty())
                                throw Hang{};
                            ::t176test::onWait(rt, watch);
                        };
                        ::t176test::onWait(rt, watch);
                        set(ctx, 29u, kSp);
                        ::ga2::g_env.ctx = &ctx;
                        try
                        {
                            (void)Sce_McInit_C05342();
                        }
                        catch (const Hang &)
                        {
                            hung = true;
                        }
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(hung && world.count(command) == 0);
                GA2T_CHECK((prints() == std::vector<Print>{{kData_Str_McBindError_t191, 0u, 0u}}));
            }
            // the semaphores cannot be made
            for (const bool second : {false, true})
            {
                World world;
                put32(kData_Word_McSemaphore_t191, 0xffffffffu);
                put32(kData_Word_McTimerSemaphore_t191, 0x1234u);
                const uint32_t param = kSp - 0x90u + 0x10u;
                std::vector<Effect> script;
                Effect create;
                create.kind = Effect::Syscall;
                create.addr = 0x40u;
                create.args = {sx(param), 0u, 0u, 0u};
                create.lo = second ? 7u : ~0ull;
                script.push_back(create);
                if (second)
                {
                    create.lo = ~0ull;
                    script.push_back(create);
                    Effect drop = create;
                    drop.addr = 0x41u;
                    drop.args = {7u, 0u, 0u, 0u};
                    drop.lo = 0u;
                    script.push_back(drop);
                }
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                int32_t result = 0;
                GA2T_CHECK(world.replay(script, [&] {
                    ::ga2::diff::detail::log().serveSyscalls = true;
                    result = Sce_McInit_C05342();
                }));
                GA2T_CHECK(result == -0x65);
                GA2T_CHECK(get32(kData_Word_McSemaphore_t191) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_McTimerSemaphore_t191) == (second ? 0xffffffffu : 0x1234u));
                GA2T_CHECK(get32(param + 4u) == 1u && get32(param + 8u) == (second ? 0u : 1u));
                GA2T_CHECK(get32(param + 0x14u) == (second ? kData_Str_McTimerName_t191 : kData_Str_McSemaName_t191));
            }
        }

        // ---------------------------------------------------------------- C05297
        constexpr uint32_t kIpuCmd = 0x10002000u, kIpuCtrl = 0x10002010u, kIpuBp = 0x10002020u, kIpuTop = 0x10002030u;
        Effect L64(uint32_t address, uint64_t value)
        {
            Effect e = L(address, 0u);
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        void vdec(std::vector<Effect> &to, uint32_t command, int32_t code, uint32_t bp, uint64_t top)
        {
            // the result has the decoded length above the value; bit 63 clear: the unit is done
            const uint64_t value = 0x00050000u | (static_cast<uint32_t>(code) & 0xffffu);
            append(to, {L(kIpuCtrl, 0u), S(kIpuCmd, command), L64(kIpuCmd, code == 999 ? 0u : value), L(kIpuBp, bp),
                        L64(kIpuTop, top)});
        }
        void bits(std::vector<Effect> &to, uint32_t size, uint32_t next)
        {
            append(to, {L(kIpuCtrl, 0u), S(kIpuCmd, size | 0x40000000u), L64(kIpuCmd, next)});
        }
        // MPEG-2 7.6.3.1: the vector from its prediction, motion code and residual of r bits
        int32_t decodeVector(int32_t prediction, int32_t code, int32_t residual, uint32_t r)
        {
            if (code == 0)
                return prediction;
            const int32_t f = 1 << r;
            const int32_t magnitude = ((code < 0 ? -code : code) - 1) * f + residual + 1;
            const int32_t delta = code < 0 ? -magnitude : magnitude;
            int32_t v = prediction + delta;
            if (delta > 0 && v > 16 * f - 1)
                v -= 32 * f;
            if (delta < 0 && v < -16 * f)
                v += 32 * f;
            return v;
        }

        void motionCases()
        {
            constexpr uint32_t kDec = 0x00600000u, kVector = 0x00601000u, kDm = 0x00601100u;
            uint32_t seed = 0x1234567u;
            const auto random = [&](uint32_t n) {
                seed = seed * 1103515245u + 12345u;
                return (seed >> 8) % n;
            };
            const uint32_t sizes[] = {0u, 1u, 4u, 8u};
            unsigned seen[5] = {}; // no code, up without and with the wrap, down without and with it
            for (unsigned turnNo = 0; turnNo < 400u; ++turnNo)
            {
                const uint32_t h = sizes[turnNo % 4u], v = sizes[(turnNo / 4u) % 4u];
                const bool dmv = (turnNo & 16u) != 0u, half = (turnNo & 32u) != 0u, full = (turnNo & 64u) != 0u;
                const int32_t codes[2] = {turnNo % 7u == 0u ? 0 : static_cast<int32_t>(random(33u)) - 16,
                                          turnNo % 11u == 0u ? 0 : static_cast<int32_t>(random(33u)) - 16};
                const int32_t residual[2] = {static_cast<int32_t>(random(1u << h)), static_cast<int32_t>(random(1u << v))};
                const uint32_t rs[2] = {h, v};
                int32_t start[2], want[2];
                for (int i = 0; i < 2; ++i)
                {
                    // a prediction in range, stored as the original keeps it (doubled for full-pel and field-in-frame)
                    const int32_t f = 1 << rs[i];
                    const int32_t prediction = static_cast<int32_t>(random(static_cast<uint32_t>(32 * f))) - 16 * f;
                    const bool halved = i == 1 && half;
                    start[i] = prediction * (full ? 2 : 1) * (halved ? 2 : 1) + (turnNo % 3u == 0u && (full || halved) ? 1 : 0);
                    const int32_t decoded = decodeVector(prediction, codes[i], residual[i], rs[i]);
                    ++seen[codes[i] == 0 ? 0 : codes[i] > 0 ? (decoded > prediction ? 1 : 2) : (decoded < prediction ? 3 : 4)];
                    want[i] = decoded * (full ? 2 : 1) * (halved ? 2 : 1);
                }
                const int32_t extra[2] = {static_cast<int32_t>(random(3u)) - 1, static_cast<int32_t>(random(3u)) - 1};

                World world;
                put32(kVector, static_cast<uint32_t>(start[0]));
                put32(kVector + 4u, static_cast<uint32_t>(start[1]));
                put32(kDm, 0x5151u);
                put32(kDm + 4u, 0x5252u);
                put32(kDec + 0x12cu, 0x77u);
                std::vector<Effect> script;
                uint32_t stream = 0u, left = 0u;
                for (int i = 0; i < 2; ++i)
                {
                    const uint32_t r = rs[i];
                    const bool reads = r != 0u && codes[i] != 0;
                    // what the bits left are: a full word, or from the bit position when the top bit is set
                    const uint32_t word = reads ? static_cast<uint32_t>(residual[i]) << (32u - r) : 0x13579u;
                    const unsigned kind = (turnNo + static_cast<unsigned>(i)) % 3u;
                    const uint32_t bp = kind == 1u ? 0x103u : 0x20u; // 29 bits left, or none
                    const bool negative = kind != 0u;
                    const uint32_t first = kind == 2u ? 0x80000000u : word;
                    vdec(script, 0x38000000u, codes[i], bp, negative ? (0xffffffff00000000ull | first) : first);
                    stream = first;
                    left = !negative ? 32u : kind == 1u ? 29u : 0u;
                    if (reads)
                    {
                        if (left < r)
                        {
                            append(script, {L(kIpuCtrl, 0u), S(kIpuCmd, 0x40000000u), L64(kIpuCmd, word)});
                            append(script, {S(kIpuCmd, r | 0x40000000u), L64(kIpuCmd, 0x2468u)});
                        }
                        else
                        {
                            if (kind == 2u)
                                script.back().lo = 0xffffffff00000000ull | word, stream = word;
                            bits(script, r, 0x2468u);
                        }
                        stream = 0x2468u;
                        left = 32u;
                    }
                    if (dmv)
                    {
                        vdec(script, 0x3c000000u, extra[i], 0u, 0x97531u);
                        stream = 0x97531u;
                        left = 32u;
                    }
                }
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                const bool replayed = world.replay(script, [&] {
                    Sce_MpegMotionVector_C05297(gptr<void>(kDec), gptr<int32_t>(kVector), gptr<int32_t>(kDm), h, v, dmv ? 1u : 0u,
                                                half ? 0x100000000ull : 0u, full ? 0x100000000ull : 0u);
                });
                GA2T_CHECK(replayed);
                const bool same = static_cast<int32_t>(get32(kVector)) == want[0] &&
                                  static_cast<int32_t>(get32(kVector + 4u)) == want[1];
                if (!same)
                    std::fprintf(stderr, "t191 motion %u: got %d %d want %d %d\n", turnNo, static_cast<int32_t>(get32(kVector)),
                                 static_cast<int32_t>(get32(kVector + 4u)), want[0], want[1]);
                GA2T_CHECK(same);
                GA2T_CHECK(get32(kDm) == (dmv ? static_cast<uint32_t>(extra[0]) : 0x5151u));
                GA2T_CHECK(get32(kDm + 4u) == (dmv ? static_cast<uint32_t>(extra[1]) : 0x5252u));
                GA2T_CHECK(get32(kDec + 0x848u) == stream && get32(kDec + 0x84cu) == left);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u && get32(kDec + 0x82cu) == 0u);
                if (!replayed || !same)
                    break;
            }
            for (const unsigned n : seen)
                GA2T_CHECK(n >= 10u);
            { // no code at all: the result is 0
                World world;
                put32(kVector, 5u);
                put32(kVector + 4u, static_cast<uint32_t>(-7));
                std::vector<Effect> script;
                vdec(script, 0x38000000u, 999, 0u, 0u);
                vdec(script, 0x38000000u, 999, 0u, 0u);
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                GA2T_CHECK(world.replay(script, [&] {
                    Sce_MpegMotionVector_C05297(gptr<void>(kDec), gptr<int32_t>(kVector), gptr<int32_t>(kDm), 4u, 4u, 0u, 0u, 0u);
                }));
                GA2T_CHECK(get32(kVector) == 5u && get32(kVector + 4u) == static_cast<uint32_t>(-7) && get32(kDec + 0x12cu) == 1u);
            }
        }

        // ---------------------------------------------------------------- C05240
        void createCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kSmall = 0x002ee4d8u, kAlign = 0x002ee488u, kA = 0x0024f390u, kB = 0x0024f3b8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kSmall = 0x0030bc78u, kAlign = 0x0030bc28u, kA = 0x00268f90u, kB = 0x00268fb8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kSmall = 0x002f0178u, kAlign = 0x002f0128u, kA = 0x00250e40u, kB = 0x00250e68u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSmall = 0x0031a4e8u, kAlign = 0x0031a498u, kA = 0x00275d08u, kB = 0x00275d30u;
#else
            constexpr uint32_t kSmall = 0x0030d108u, kAlign = 0x0030d0b8u, kA = 0x0026a000u, kB = 0x0026a028u;
#endif
            constexpr uint32_t kMpeg = 0x00600000u, kWork = 0x00700000u;
            struct Case
            {
                uint32_t offset, size;
                int32_t result;
                int print; // 0 none, 1 too small, 2 alignment, 3 work overflow
            };
            const Case cases[] = {{0u, 0x3000u, 1, 0}, {0u, 0x21a0u, 1, 0}, {0u, 0x219fu, 1, 3}, {0u, 0x19a0u, 1, 3},
                                  {0u, 0x199fu, 0, 1}, {0u, 0x10u, 0, 1},   {4u, 0x3000u, 0, 2}, {1u, 0x3000u, 0, 2},
                                  {0x40u, 0x3000u, 1, 0}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    World world;
                    PrintSpy spy(world.runtime);
                    const uint32_t work = kWork + c.offset, decoder = (work + 3u) / 4u * 4u;
                    std::memset(mem(kWork), 0xa5, 0x4000u);
                    std::memset(mem(kMpeg), 0xa5, 0x80u);
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    int32_t result = 99;
                    if (guest)
                        result = static_cast<int32_t>(enter<&sceMpegCreate>(kAddr_sceMpegCreate, world.ctx, world.runtime,
                                                                            {kMpeg, work, c.size}));
                    else
                        result = sceMpegCreate(gptr<void>(kMpeg), work, c.size);
                    GA2T_CHECK(result == c.result);
                    GA2T_CHECK(mem(work + c.size)[0] == 0xa5u && (c.offset == 0u || mem(work - 1u)[0] == 0xa5u));
                    const int32_t room = static_cast<int32_t>(c.size - (decoder - work));
                    if (c.print == 1)
                    {
                        GA2T_CHECK(prints().size() == 1u);
                        if (prints().size() == 1u)
                            GA2T_CHECK(prints()[0].first == kSmall &&
                                       prints()[0].second == static_cast<uint64_t>(static_cast<int64_t>(room)));
                        GA2T_CHECK(get32(kMpeg + 0x40u) == 0xa5a5a5a5u);
                        continue;
                    }
                    if (c.print == 2)
                    {
                        // _sceMpegError1 formats into a buffer (a first call of the formatter), then prints "[MPEG ERROR]%s"
                        GA2T_CHECK(prints().size() == 2u);
                        if (prints().size() == 2u)
                        {
                            GA2T_CHECK(prints()[0].format == kData_Str_MpegWorkAlign_t191 &&
                                       prints()[0].first == (decoder & 0x3cu));
                            GA2T_CHECK(prints()[1].format == kData_Str_2ee6e0_t91);
                        }
                    }
                    else
                        GA2T_CHECK(prints().size() == (c.print ? 1u : 0u));
                    const uint32_t stream = decoder + 0x118u, area = decoder + 0x19a0u;
                    const uint32_t end = c.print == 3 ? area : ((area + 7u) & ~7u) + 0x800u;
                    GA2T_CHECK(get32(kMpeg + 0x40u) == decoder);
                    for (const uint32_t o : {0x0u, 0x4u, 0x8u, 0x20u, 0x24u, 0x38u, 0x3cu})
                        GA2T_CHECK(get32(kMpeg + o) == 0u);
                    for (const uint32_t o : {0x10u, 0x18u, 0x28u, 0x30u})
                        GA2T_CHECK(get32(kMpeg + o) == 0xffffffffu && get32(kMpeg + o + 4u) == 0xffffffffu);
                    GA2T_CHECK(get32(kMpeg + 0xcu) == 0xa5a5a5a5u && get32(kMpeg + 0x44u) == 0xa5a5a5a5u);
                    GA2T_CHECK(get32(stream) == area && get32(stream + 4u) == static_cast<uint32_t>(room) - 0x19a0u);
                    GA2T_CHECK(get32(stream + 8u) == end && get32(stream + 0xcu) == end);
                    GA2T_CHECK(get32(decoder + 0x60u) == (c.print == 3 ? 0u : (area + 7u) & ~7u));
                    GA2T_CHECK(get32(decoder + 0x24u) == kA && get32(decoder + 0x30u) == kB);
                    GA2T_CHECK(get32(decoder + 0x100u) == 0xffffffffu && get32(decoder + 0x104u) == 0xffffffffu);
                    for (const uint32_t o : {0x98u, 0xa8u, 0xacu, 0xb0u, 0x860u})
                        GA2T_CHECK(get32(decoder + o) == 0xffffffffu);
                    for (const uint32_t o : {0x64u, 0x10cu, 0x110u, 0x114u, 0x8cu, 0x90u, 0x94u, 0x9cu, 0xa0u, 0xa4u, 0xc0u,
                                             0x85cu, 0x864u})
                        GA2T_CHECK(get32(decoder + o) == 0u);
                    GA2T_CHECK(get32(decoder + 0x868u) == kMpeg && get32(decoder + 0xc4u) == 1u);
                    const uint32_t blocks[9]{0x1c8u, 0x1ccu, 0x1d4u, 0x1d8u, 0x1dcu, 0x1e4u, 0x1e8u, 0x1ecu, 0x1f4u};
                    for (uint32_t i = 0; i < 9u; ++i)
                        GA2T_CHECK(get32(decoder + blocks[i]) == decoder + 0x1f8u + 0x68u * i);
                    GA2T_CHECK(get32(decoder + 0x830u) == 0x70003600u); // _clearOnce ran on a cleared mode
                }
        }

        // ---------------------------------------------------------------- C04642
        void gsSetupCases()
        {
            constexpr uint32_t kChannel = 0x00601000u;
            const uint32_t env = kData_GsSetupBlock_t191;
            struct Op
            {
                uint32_t at, bytes;
                uint64_t keep, set;
            };
            constexpr uint64_t all = ~0ull;
            // one line per field of the listing: what survives of the old value and what is put in
            const Op ops[] = {
                {0x00, 8, 0x00003fffffff8000ull, 0x100000000000800eull}, {0x08, 8, ~0xfull, 0xeull},
                {0x10, 8, ~(0x1ffull | 0x3full << 16 | 0x3full << 24), 1ull << 16},
                {0x14, 4, 0, 0},                 {0x18, 8, 0, 0x4c},
                {0x20, 8, ~(0x1ffull | 0xfull << 24), 1ull << 32 | 1ull << 24},
                {0x28, 8, 0, 0x4e},              {0x30, 2, 0, 0},
                {0x34, 2, 0, 0},                 {0x38, 8, 0, 0x18},
                {0x40, 8, 0xf800f800f800f800ull, 0x3ffull << 48 | 0x3full << 16},
                {0x48, 8, 0, 0x40},              {0x50, 8, all, 1},
                {0x58, 8, 0, 0x1a},              {0x60, 8, all, 1},
                {0x68, 8, 0, 0x46},              {0x70, 8, ~1ull, 0},
                {0x78, 8, 0, 0x45},              {0x80, 8, 0xfffffffffff90000ull, 0x30000},
                {0x88, 8, 0, 0x47},              {0x90, 8, ~3ull, 0},
                {0x98, 8, 0, 0x22},              {0xa0, 8, ~1ull, 0},
                {0xa8, 8, 0, 0x4a},              {0xb0, 8, ~0x7ffull, 6},
                {0xb8, 8, 0, 0},                 {0xc0, 1, 0, 0},
                {0xc1, 1, 0, 0},                 {0xc2, 1, 0, 0},
                {0xc3, 1, 0, 0},                 {0xc4, 4, 0, 0x3f800000},
                {0xc8, 8, 0, 1},                 {0xd0, 2, 0, 0},
                {0xd2, 2, 0, 0},                 {0xd4, 4, 0, 0},
                {0xd8, 8, 0, 5},                 {0xe0, 2, 0, 0x400},
                {0xe2, 2, 0, 0x4000},            {0xe4, 4, 0, 0},
                {0xe8, 8, 0, 5}};
            for (const bool guest : {false, true})
                for (const uint32_t pattern : {0u, 0xffu, 0x5au, 0xa5u})
                {
                    World world;
                    std::memset(mem(env - 0x10u), 0x3c, 0x110u);
                    for (uint32_t i = 0; i < 0xf0u; ++i)
                        mem(env + i)[0] = static_cast<uint8_t>(pattern == 0x5au ? i * 7u : pattern);
                    std::vector<uint8_t> want(mem(env - 0x10u), mem(env - 0x10u) + 0x110u);
                    for (const Op &op : ops)
                    {
                        uint64_t v = 0;
                        std::memcpy(&v, want.data() + 0x10u + op.at, op.bytes);
                        v = (v & op.keep) | op.set;
                        std::memcpy(want.data() + 0x10u + op.at, &v, op.bytes);
                    }
                    std::memset(mem(kChannel), 0, 0x40u);
                    put32(kData_SceTable10 + 8u, kChannel);
                    struct Sent
                    {
                        uint32_t field, address, quads, control;
                    };
                    std::vector<Sent> sent;
                    const auto capture = [&] {
                        sent.push_back({get32(env + 0x10u) & 0x1ffu, get32(kChannel + 0x10u), get32(kChannel + 0x20u),
                                        get32(kChannel)});
                        put32(kChannel, get32(kChannel) & ~0x100u);
                    };
                    std::function<void()> watch;
                    int32_t result = 99;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            watch = [&] {
                                if ((get32(kChannel) & 0x100u) != 0u)
                                    capture();
                                ::t176test::onWait(rt, watch);
                            };
                            ::t176test::onWait(rt, watch);
                            if (guest)
                                result = static_cast<int32_t>(enter<&Axl_InitGsSetupBlock_C04642>(
                                    kAddr_Axl_InitGsSetupBlock_C04642, ctx, rt, {}));
                            else
                            {
                                set(ctx, 29u, kSp);
                                ::ga2::g_env.ctx = &ctx;
                                result = Axl_InitGsSetupBlock_C04642();
                            }
                            capture(); // the last transfer is not waited for
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(sent.size() == 16u);
                    for (uint32_t i = 0; i < sent.size(); ++i)
                        GA2T_CHECK(sent[i].field == (i < 15u ? ((i + 1u) * 0x20u) & 0x1e0u : 0x1e0u) && sent[i].address == env && sent[i].quads == 0xfu &&
                                   sent[i].control == 0x101u);
                    // the field of the last transfer
                    uint64_t v = 0;
                    std::memcpy(&v, want.data() + 0x20u, 8);
                    v = (v & ~0x1ffull) | 0x1e0u;
                    std::memcpy(want.data() + 0x20u, &v, 8);
                    for (uint32_t i = 0; i < want.size(); ++i)
                        if (mem(env - 0x10u)[i] != want[i])
                        {
                            std::fprintf(stderr, "t191 gs block +%x: got %02x want %02x\n", i - 0x10u, mem(env - 0x10u)[i], want[i]);
                            break;
                        }
                    GA2T_CHECK(std::memcmp(mem(env - 0x10u), want.data(), want.size()) == 0);
                }
        }

        // ---------------------------------------------------------------- C05307
        void flushCases()
        {
            constexpr uint32_t kDec = 0x00600000u;
            for (const bool guest : {false, true})
                for (const uint64_t command : {0ull, 8ull, 0x100000020ull, 0x80000007ull})
                    for (const uint32_t value : {0u, 0x89abcdefu})
                    {
                        World world;
                        put32(kDec + 0x848u, 0x11u);
                        put32(kDec + 0x84cu, 0x22u);
                        std::vector<Effect> script{L(kIpuCtrl, 0u),
                                                   S(kIpuCmd, static_cast<uint32_t>(command) | 0x40000000u),
                                                   L64(kIpuCmd, value)};
                        world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                        uint64_t result = 99u;
                        GA2T_CHECK(world.replay(script, [&] {
                            if (guest)
                                result = enter<&Sce_MpegFlushBufThunk_C05307>(kAddr_Sce_MpegFlushBufThunk_C05307, world.ctx,
                                                                              world.runtime, {kDec, command});
                            else
                                result = static_cast<uint64_t>(static_cast<int64_t>(
                                    Sce_MpegFlushBufThunk_C05307(gptr<void>(kDec), command)));
                        }));
                        GA2T_CHECK(result == sx(value));
                        GA2T_CHECK(get32(kDec + 0x848u) == value && get32(kDec + 0x84cu) == 32u);
                    }
        }

        // ---------------------------------------------------------------- C05931
        void forwardCases()
        {
            const uint32_t client = kData_Sif_ClientWord_t186;
            for (const bool guest : {false, true})
                for (const uint32_t gate : {0u, 0xffffffffu})
                    for (const uint32_t value : {0x80000007u, 5u})
                    {
                        World world;
                        rpcSetup191(client, 2u);
                        put32(kData_Word_PadRpcReady_t186, gate);
                        put32(kData_Buf_RpcWordSend_t186, 0x1111u);
                        put32(kData_Buf_RpcWordReceive_t186, 0x44u);
                        int32_t result = 1234;
                        unsigned calls = 0;
                        served(
                            world, client,
                            [&](R5900Context &ctx, PS2Runtime &rt) {
                                if (guest)
                                    result = static_cast<int32_t>(enter<&Sce_RpcCallWordForward_C05931>(
                                        kAddr_Sce_RpcCallWordForward_C05931, ctx, rt, {sx(value)}));
                                else
                                {
                                    set(ctx, 29u, kSp);
                                    ::ga2::g_env.ctx = &ctx;
                                    result = Sce_RpcCallWordForward_C05931(value);
                                }
                            },
                            [&](PS2Runtime &) {
                                ++calls;
                                put32(kData_Buf_RpcWordReceive_t186, 0x9abcdef0u);
                            });
                        const bool sends = gate == 0u;
                        GA2T_CHECK(calls == (sends ? 1u : 0u));
                        GA2T_CHECK(result == (sends ? static_cast<int32_t>(0x9abcdef0u) : 0));
                        GA2T_CHECK(get32(kData_Buf_RpcWordSend_t186) == (sends ? value : 0x1111u));
                    }
        }

        // ---------------------------------------------------------------- C05062
        void restartCases()
        {
            const uint32_t client = kData_Obj_SdRemoteClient_t185, buf = kData_Buf_SdRemote_t185;
            constexpr uint32_t kSelf = 0x00600000u;
            struct Case
            {
                uint32_t core, base, size, status;
            };
            const Case cases[] = {{0u, 0u, 0x1000u, 0x00123456u},
                                  {1u, 0x200u, 0x80000000u, 0xff000100u},
                                  {0xffffu, 0x1000u, 0xfffffff0u, 0x80000010u}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    World world;
                    rpcSetup191(client, 8u);
                    std::memset(mem(buf), 0, 0x40u);
                    std::memset(mem(kSelf), 0, 0x80u);
                    half191s(kSelf + 4u, c.core);
                    put32(kSelf + 0x48u, c.base);
                    put32(kSelf + 0x5cu, c.size);
                    struct Call
                    {
                        uint32_t function, words[6];
                    };
                    std::vector<Call> calls;
                    int32_t result = 0;
                    served(
                        world, client,
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            for (unsigned r = 8u; r < 12u; ++r)
                                set(ctx, r, 0x1010u * (r - 7u));
                            if (guest)
                                result = static_cast<int32_t>(enter<&Game_SoundStreamRestart_C05062>(
                                    kAddr_Game_SoundStreamRestart_C05062, ctx, rt, {kSelf}));
                            else
                            {
                                set(ctx, 29u, kSp);
                                ::ga2::g_env.ctx = &ctx;
                                result = Game_SoundStreamRestart_C05062(gptr<void>(kSelf));
                            }
                        },
                        [&](PS2Runtime &) {
                            Call call{get32(get32(client) + 0x20u), {}};
                            for (uint32_t i = 0; i < 6u; ++i)
                                call.words[i] = get32(buf + 4u + 4u * i);
                            calls.push_back(call);
                            put32(buf, calls.size() == 1u ? c.status : calls.size() == 2u ? 0x2222u : 0x5150u);
                        });
                    GA2T_CHECK(result == 0x5150);
                    GA2T_CHECK(get32(kSelf) == 3u && get32(kSelf + 0x54u) == (c.status & 0x00ffffffu) - c.base);
                    GA2T_CHECK(calls.size() == 3u);
                    if (calls.size() != 3u)
                        continue;
                    GA2T_CHECK(calls[0].function == 0x80e0u && calls[0].words[0] == c.core && calls[0].words[1] == 2u &&
                               calls[0].words[2] == 0u && calls[0].words[3] == 0u);
                    GA2T_CHECK(calls[1].function == 0x80d0u && calls[1].words[0] == c.core && calls[1].words[1] == 0u &&
                               calls[1].words[2] == c.size && calls[1].words[3] == 0x4000u && calls[1].words[4] == 0x800u);
                    GA2T_CHECK(calls[2].function == 0x80f0u && calls[2].words[0] == c.core && calls[2].words[1] == 1u);
                }
        }
    }

    int runW191Sdk()
    {
        const int before = counters().failures, checks = counters().checks;
        mcInitCases();
        mcInitFailures();
        motionCases();
        createCases();
        gsSetupCases();
        flushCases();
        forwardCases();
        restartCases();
        std::printf("[t191] sdk %s: %d checks\n", GA2_DISC_NAME, counters().checks - checks);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW191Sdk);
}
GA2_END_DISC_NS
