// t186 tests: the SIF server loop and the RPC callers, the pad callback and libmpeg's IPU routines. See w_t169_support.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t186.h"
#include "w_t169_support.h"
#include "w_t176_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kEntries = 0x00610000u, kBuffer186 = 0x00612000u, kCmdBuffer = 0x00030000u, kServer = 0x00020000u;
        constexpr uint32_t kCtrl = 0x10002010u, kCmd = 0x10002000u;

        // the packet table of sceSifCallRpc (`slots` packets) and a bound client
        void rpcSetup(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x400u);
            std::memset(mem(client), 0, 0x40u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            put32(client + 0x14u, kServer);
        }
        // the IOP's side of one waiting call: the waiter sleeps on the client's semaphore
        void reply(World &world, PS2Runtime &rt, uint32_t client)
        {
            const int id = static_cast<int>(get32(client + 8u));
            GA2T_CHECK(world.waiters(id) == 1u);
            rt.eeScheduler().signalSemaphore(id, false);
        }
        // packet words the client's request was filled with
        bool packetIs(uint32_t packet, uint32_t function, uint32_t sendBytes, uint32_t receive, uint32_t receiveBytes)
        {
            return get32(packet + 0x20u) == function && get32(packet + 0x24u) == sendBytes && get32(packet + 0x28u) == receive &&
                   get32(packet + 0x2cu) == receiveBytes;
        }

        // ---------------------------------------------------------------- C05930
        void wordCallCases()
        {
            const uint32_t client = kData_Sif_ClientWord_t186;
            for (uint32_t gate : {0u, 5u, 0x80000000u})
                for (uint32_t slots : {0u, 2u})
                {
                    World world;
                    rpcSetup(client, slots);
                    put32(kData_Word_PadRpcReady_t186, gate);
                    put32(kData_Buf_RpcWordSend_t186, 0x1111u);
                    put32(kData_Buf_RpcWordReceive_t186, 0x44u);
                    int32_t result = 1234;
                    const bool calls = static_cast<int32_t>(gate) >= 0 && slots != 0u;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            result = static_cast<int32_t>(
                                enter<&Sce_RpcCallWord_C05930>(kAddr_Sce_RpcCallWord_C05930, ctx, rt, {sx(0x80000007u)}));
                        },
                        [&](R5900Context &, PS2Runtime &rt) {
                            if (!calls)
                                return;
                            put32(kData_Buf_RpcWordReceive_t186, 0x9abcdef0u);
                            reply(world, rt, client);
                        },
                        2);
                    if (static_cast<int32_t>(gate) < 0)
                        GA2T_CHECK(result == 0 && get32(kData_Buf_RpcWordSend_t186) == 0x1111u);
                    else
                    {
                        GA2T_CHECK(get32(kData_Buf_RpcWordSend_t186) == 0x80000007u);
                        GA2T_CHECK(result == (slots == 0u ? -1 : static_cast<int32_t>(0x9abcdef0u)));
                        if (calls)
                            GA2T_CHECK(packetIs(kEntries, 2u, 4u, kData_Buf_RpcWordReceive_t186, 4u));
                    }
                }
        }

        // ---------------------------------------------------------------- C05192
        void dmaCallbackCases()
        {
            const uint32_t client = kData_Sif_ClientPad_t186, packet = kData_Buf_PadPacket_t186;
            struct Case
            {
                uint64_t callback;
                uint32_t previous;
                bool refused;
            };
            const Case cases[] = {{0u, 0x500u, false},  {0u, 0u, true},           {0x00123450u, 0u, false},
                                  {0x00123450u, 0u, true}, {0x00123450u, 0x500u, false}, {0x100000000ull, 0x500u, false},
                                  {0x80123450u, 0u, false}};
            for (const Case &c : cases)
            {
                World world;
                const bool calls = c.callback == 0u || c.previous == 0u;
                rpcSetup(client, c.refused ? 0u : 4u);
                put32(kData_Word_PadDmaCallback_t186, c.previous);
                put32(kData_Word_PadCallbackGp_t186, 0x77u);
                put32(packet, 0x99u);
                put32(packet + 4u, 0x99u);
                int32_t result = 1234;
                uint32_t status = 0u;
                bool granted = false;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        set(ctx, 28u, 0x00345670u);
                        if (c.refused)
                            ::t176test::onWait(rt, [&] {
                                granted = true;
                                put32(kData_Obj_SifRpcPackets_t175 + 8u, 4u);
                            });
                        result = static_cast<int32_t>(
                            enter<&scePadSetDmaCallback>(kAddr_scePadSetDmaCallback, ctx, rt, {c.callback}));
                        status = ctx.cop0_status;
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        if (calls)
                            reply(world, rt, client);
                    },
                    2);
                GA2T_CHECK(result == static_cast<int32_t>(c.previous) && granted == c.refused);
                GA2T_CHECK(get32(kData_Word_PadDmaCallback_t186) == static_cast<uint32_t>(c.callback));
                GA2T_CHECK(get32(kData_Word_PadCallbackGp_t186) == (c.callback == 0u ? 0x77u : 0x00345670u));
                GA2T_CHECK(status == 0x00010001u);
                if (calls)
                    GA2T_CHECK(get32(packet) == 0x18u && get32(packet + 4u) == (c.callback == 0u ? 0u : 1u) &&
                               packetIs(kEntries, 1u, 0x80u, packet, 0x80u));
                else
                    GA2T_CHECK(get32(packet) == 0x99u && get32(client) == 0u);
            }
        }

        // ---------------------------------------------------------------- C05345
        void namedCallCases()
        {
            const uint32_t client = kData_Sif_ClientNamed_t186, send = kData_Buf_NamedSend_t186;
            struct Case
            {
                bool bound, free;
                uint64_t name;
                const char *text;
                uint32_t slots;
                int32_t result;
            };
            const Case cases[] = {{false, true, kBuffer186, "abc", 2u, -100}, {true, false, kBuffer186, "abc", 2u, -200},
                                  {true, true, 0u, "abc", 2u, -210},          {true, true, kBuffer186, "", 2u, -210},
                                  {true, true, kBuffer186, "abc", 0u, -91},   {true, true, kBuffer186, "abc", 2u, 0}};
            for (const Case &c : cases)
            {
                World world;
                rpcSetup(client, c.slots);
                put32(client + 0x24u, c.bound ? 1u : 0u);
                const int sema = world.semaphore(c.free ? 1 : 0);
                put32(kData_Word_NamedSema_t186, static_cast<uint32_t>(sema));
                put32(kData_Word_NamedState_t186, 9u);
                std::memcpy(mem(kBuffer186), c.text, std::strlen(c.text) + 1u);
                std::memset(mem(send), 0x5a, 0x420u);
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Sce_StartNamedRpc_C05345>(
                            kAddr_Sce_StartNamedRpc_C05345, ctx, rt, {sx(0x80000001u), 0x22u, c.name, 0x33u}));
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == c.result);
                GA2T_CHECK(world.count(sema) == (c.result == -200 || c.result == 0 ? 0 : 1));
                GA2T_CHECK(get32(kData_Word_NamedState_t186) == (c.result == 0 ? 2u : 9u));
                if (c.result == 0 || c.result == -91)
                {
                    GA2T_CHECK(get32(send) == 0x80000001u && get32(send + 4u) == 0x22u && get32(send + 8u) == 0x33u);
                    GA2T_CHECK(std::memcmp(mem(send + 0x14u), "abc", 4u) == 0 && mem(send + 0x412u)[0] == 0u &&
                               mem(send + 0x413u)[0] == 0u && mem(send + 0x414u)[0] == 0x5au);
                }
                else
                    GA2T_CHECK(get32(send) == 0x5a5a5a5au);
                if (c.result == 0)
                    GA2T_CHECK(packetIs(kEntries, 2u, 0x414u, kData_Buf_NamedReceive_t186, 4u) &&
                               get32(client + 0x1cu) != 0u);
            }
        }

        // ---------------------------------------------------------------- C05451
        void queueCases()
        {
            const uint32_t client = kData_Sif_ClientQueue_t186;
            constexpr uint32_t kSend0 = 0x00620000u, kSend1 = 0x00621000u, kList0 = 0x00622000u, kList1 = 0x00623000u,
                               kServe = 0x00624000u;
            for (uint32_t index : {0u, 1u})
                for (bool busy : {false, true})
                {
                    World world;
                    rpcSetup(client, 2u);
                    put32(kData_Word_QueueIndex_t186, index);
                    put32(kData_Ptr_QueueSend_t186, kSend0);
                    put32(kData_Ptr_QueueSend_t186 + 4u, kSend1);
                    put32(kData_Ptr_QueueReceive_t186, kList0);
                    put32(kData_Ptr_QueueReceive_t186 + 4u, kList1);
                    put32(kData_Word_QueueFree_t186, 0x100u);
                    put32(kData_Word_QueueFree_t186 + 4u, 0x200u);
                    put32(kData_Word_QueueQuiet_t186, 1u);
                    std::memset(mem(kSend0), 0x5a, 0x40u);
                    std::memset(mem(kSend1), 0x5a, 0x40u);
                    put32(kSend0, 3u);
                    put32(kSend1, 5u);
                    put32(client + 4u, 0x55u);
                    if (busy)
                    { // the client's last call still runs
                        put32(client, kServe);
                        put32(kServe + 0x18u, 0x55u);
                        put32(kServe + 0x10u, 1u);
                    }
                    int32_t result = 1234;
                    bool waited = false;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            if (busy)
                                ::t176test::onWait(rt, [&] {
                                    waited = true;
                                    put32(kServe + 0x10u, 0u);
                                });
                            result = static_cast<int32_t>(enter<&Sce_SendCommandQueue_C05451>(
                                kAddr_Sce_SendCommandQueue_C05451, ctx, rt, {}));
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    const uint32_t mine = index == 0u ? kSend0 : kSend1, other = index == 0u ? kSend1 : kSend0,
                                   list = index == 0u ? kList0 : kList1, count = index == 0u ? 3u : 5u,
                                   free = index == 0u ? 0x100u : 0x200u;
                    GA2T_CHECK(waited == busy && static_cast<uint32_t>(result) == other);
                    GA2T_CHECK(packetIs(kEntries, 0x32u, 0x1000u - free, list, count * 4u + 8u));
                    GA2T_CHECK(get32(list) == 0u && get32(list + count * 4u + 4u) == 0u);
                    GA2T_CHECK(get32(kData_Word_QueueIndex_t186) == (index ^ 1u));
                    GA2T_CHECK(get32(other) == 0u && get32(mine) == count);
                    GA2T_CHECK(get32(kData_Word_QueueFree_t186 + 4u * (index ^ 1u)) == 0xffcu &&
                               get32(kData_Word_QueueFree_t186 + 4u * index) == free);
                }
        }

        // ---------------------------------------------------------------- C05883
        constexpr uint32_t kQueue = 0x00630000u, kFirst = 0x00631000u, kSecond = 0x00632000u, kServerPc = 0x002bfb40u;
        std::vector<uint32_t> g_served;
        // the second request ends the run: the loop itself never returns
        void server186(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
        {
            g_served.push_back(static_cast<uint32_t>(get(*ctx, 4u)));
            if (get(*ctx, 4u) == 9u)
                runtime->eeScheduler().requestStop();
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void loopCases()
        {
            for (bool preloaded : {false, true})
            {
                World world;
                world.runtime.registerFunction(kServerPc, &server186);
                world.runtime.registerFunction(kAddr_sceSifRpcLoop, &::ga2::abi::callin<&sceSifRpcLoop, 0u>);
                const uint32_t iopData = world.runtime.allocateIopMemory(0x100u, 64u);
                std::memset(mem(kQueue), 0, 0x40u);
                std::memset(mem(kEntries), 0, 0x400u);
                std::memset(mem(kData_Obj_SifRpcPacketPool_t176), 0, 0x30u);
                put32(kData_Obj_SifRpcPacketPool_t176 + 0x14u, kEntries);
                put32(kData_Obj_SifRpcPacketPool_t176 + 0x18u, 4u);
                put32(kData_Word_SifCmdData_t157, iopData);
                const auto request = [&](uint32_t at, uint32_t fno) {
                    std::memset(mem(at), 0, 0x40u);
                    put32(at + 4u, kServerPc);
                    put32(at + 0x20u, iopData);
                    put32(at + 0x24u, fno);
                    put32(at + 0x28u, iopData);
                    put32(at + 0x30u, 1u);
                };
                request(kFirst, 7u);
                request(kSecond, 9u);
                if (preloaded)
                    put32(kQueue + 0xcu, kFirst);
                g_served.clear();
                int waiter = 0, sleeps = 0;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        waiter = rt.eeScheduler().currentThreadId();
                        (void)enter<&sceSifRpcLoop>(kAddr_sceSifRpcLoop, ctx, rt, {kQueue});
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        // runs when the loop sleeps
                        ++sleeps;
                        GA2T_CHECK(g_served.size() == (preloaded ? 1u : 0u));
                        put32(kQueue + 0xcu, kSecond);
                        rt.eeScheduler().wakeupThread(waiter, false);
                    },
                    2);
                GA2T_CHECK(sleeps == 1);
                GA2T_CHECK((g_served == (preloaded ? std::vector<uint32_t>{7u, 9u} : std::vector<uint32_t>{9u})));
                GA2T_CHECK(get32(kQueue + 0xcu) == 0u);
            }
        }

        // ---------------------------------------------------------------- C05252
        void resetCases()
        {
            constexpr uint32_t kMpeg = 0x00640000u, kDecoder = 0x00641000u;
            World world;
            std::memset(mem(kMpeg), 0x5a, 0x100u);
            std::memset(mem(kDecoder), 0x5a, 0x1000u);
            put32(kMpeg + 0x40u, kDecoder);
            int32_t result = 0;
            std::vector<Effect> effects;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    effects = world.record([&] {
                        result = static_cast<int32_t>(enter<&sceMpegReset>(kAddr_sceMpegReset, ctx, rt, {kMpeg}));
                    });
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            GA2T_CHECK(result == 1);
            for (uint32_t o : {0x878u, 0x0u, 0x4u, 0x8u, 0xc0u, 0x858u, 0x128u, 0x1c0u})
                GA2T_CHECK(get32(kDecoder + o) == 0u);
            GA2T_CHECK(get32(kDecoder + 0x98u) == 0xffffffffu && get32(kDecoder + 0x828u) == 1u && get32(kMpeg + 8u) == 0u);
            GA2T_CHECK(get32(kDecoder + 0xcu) == 0x5a5a5a5au && get32(kMpeg + 4u) == 0x5a5a5a5au);
            std::vector<Effect> accesses;
            for (const Effect &e : effects)
                if (e.kind == Effect::Load || e.kind == Effect::Store)
                    accesses.push_back(e);
            GA2T_CHECK(accesses.size() >= 2u);
            if (accesses.size() >= 2u)
            {
                const Effect &load = accesses[accesses.size() - 2u], &store = accesses.back();
                GA2T_CHECK(load.kind == Effect::Load && load.addr == kCtrl && store.kind == Effect::Store &&
                           store.addr == kCtrl && store.lo == ((load.lo & 0xff7fffffull) | 0x00800000ull));
            }
        }

        // ---------------------------------------------------------------- C05305
        void flushCases()
        {
            constexpr uint32_t kDecoder = 0x00641000u;
            struct Case
            {
                uint64_t command;
                uint32_t issued, kind, quiet;
            };
            const Case cases[] = {{0u, 0x40000000u, 0x40000000u, 0u},
                                  {0x20000000u, 0x60000000u, 0x60000000u, 1u},
                                  {0x10000123u, 0x50000123u, 0x50000000u, 1u},
                                  {0x80000001u, 0xc0000001u, 0xc0000000u, 1u},
                                  {0x100000000ull, 0x40000000u, 0x40000000u, 1u}}; // the class is the whole register's
            for (const Case &c : cases)
            {
                World world;
                std::memset(mem(kDecoder), 0x5a, 0x1000u);
                Effect idle = L(kCmd, 0x80001234u); // a 64 bit read with bit 63 clear
                idle.bytes = 8u;
                int32_t result = 0;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        GA2T_CHECK(world.replay({L(kCtrl, 0u), S(kCmd, c.issued), idle}, [&] {
                            result = static_cast<int32_t>(
                                enter<&_sceMpegFlushBuf>(kAddr__sceMpegFlushBuf, ctx, rt, {kDecoder, c.command}));
                        }));
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == static_cast<int32_t>(0x80001234u));
                GA2T_CHECK(get32(kDecoder + 0x828u) == c.quiet && get32(kDecoder + 0x848u) == 0x80001234u &&
                           get32(kDecoder + 0x84cu) == 0x20u && get32(kDecoder + 0x82cu) == 0u);
            }
        }

        // ---------------------------------------------------------------- C05275
        constexpr uint32_t kDecoder = 0x00650000u, kParams = 0x00652000u, kOwner = 0x00653000u, kTable = 0x00653100u,
                           kEventPc = 0x002bfbc0u;
        std::vector<uint32_t> g_events;
        uint32_t g_expected = 0;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kToIpu186 = 0x00250680u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kToIpu186 = 0x0026a280u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kToIpu186 = 0x00252130u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kToIpu186 = 0x00276ff8u;
#else
        constexpr uint32_t kToIpu186 = 0x0026b2f0u;
#endif
        void event186(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t id = static_cast<uint32_t>(get(*ctx, 5u));
            g_events.push_back(get32(id));
            // _doCSC2 reports event 4 with its own work block: the interrupts are all in
            if (get32(id) == 4u && g_expected != 0u)
                put32(id + 0x20u, g_expected);
            set(*ctx, 2u, get32(id) * 0x111u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        constexpr uint32_t kSource = 0xf1700000u, kDestination = 0xf1800040u;
        void quiet186(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void convertSetup(World &world, uint32_t height, uint32_t width, uint32_t owner)
        {
            world.runtime.registerFunction(kEventPc, &event186);
            std::memset(mem(kDecoder), 0x5a, 0x1000u);
            std::memset(mem(kTable), 0, 0x100u);
            put32(kDecoder + 0x868u, owner);
            put32(kOwner + 0x40u, kTable);
            for (uint32_t id : {2u, 3u, 4u})
                put32(kTable + 12u * id + 0xcu, kEventPc);
            put32(kParams, kSource);
            put32(kParams + 0xcu, height);
            put32(kParams + 0x10u, width);
            put32(kDecoder + 0xecu, kDestination);
            g_events.clear();
        }
        void checkHandlerPair(uint32_t blocks)
        {
            const uint32_t frame = kSp - 0xd0u, quadwords = blocks * 0x18u;
            if (quadwords > 0xffffu)
                GA2T_CHECK(get32(frame + 0x24u) == (((kSource & 0x0fffffffu) + 0x000ffff0u) & 0x0fffffffu) &&
                           get32(frame + 0x20u) == quadwords - 0xffffu);
            else
                GA2T_CHECK(get32(frame + 0x24u) == (kSource & 0x0fffffffu) && get32(frame + 0x20u) == 0u);
        }
        // FlushCache(0) as a script entry. FlushCache takes only a0; the other registers are compared as well, but their
        // values are just what the native's registers happen to hold there (a1: kParams; the original has its stack pointer
        // in a1 before the preceding call), not an expectation from the listing.
        Effect flush186()
        {
            Effect e;
            e.kind = Effect::Syscall;
            e.addr = 0x64u;
            e.args = {0u, kParams, 0u, 0u};
            return e;
        }
        // Below 1024 macroblocks in one transfer, scripted: every register access in order, with busy reads on each wait (no
        // callbacks: a script has no place for them). The chunked transfer is in the case on the live devices.
        void convertScriptCases()
        {
            constexpr uint32_t kD3Chcr = 0x1000b000u, kD3Madr = 0x1000b010u, kD3Qwc = 0x1000b020u, kD4Chcr = 0x1000b400u,
                               kD4Madr = 0x1000b410u, kD4Qwc = 0x1000b420u;
            struct Case
            {
                uint32_t height, width;
                bool error;
            };
            const Case cases[] = {{2u, 3u, false}, {2u, 3u, true}, {1u, 0x3ffu, false}};
            for (const Case &c : cases)
            {
                World world;
                convertSetup(world, c.height, c.width, 0u);
                const uint32_t blocks = c.height * c.width, quadwords = blocks * 0x18u;
                std::vector<Effect> script{L(kCtrl, c.error ? 0x4000u : 0u)};
                if (c.error)
                    script.push_back(S(kCtrl, 0x40000000u));
                append(script, {L(kCtrl, 0x80000000u), L(kCtrl, 0u), S(kCmd, 0u), L(kCtrl, 0u), flush186(),
                                S(kD4Madr, kSource & 0x0fffffffu), S(kD4Qwc, quadwords), S(kD4Chcr, 0x101u)});
                append(script, {L(kCtrl, 0u), S(kD3Madr, kDestination & 0x0fffffffu), S(kD3Qwc, blocks << 6u),
                                S(kD3Chcr, 0x100u), S(kCmd, blocks | 0x70000000u), L(kD3Chcr, 0x100u), L(kD3Chcr, 0u),
                                L(kCtrl, 0x80000000u), L(kCtrl, 0u)});
                uint64_t result = 99u;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        GA2T_CHECK(world.replay(script, [&] {
                            result = enter<&Sce_MpegColorConvert_C05275>(kAddr_Sce_MpegColorConvert_C05275, ctx, rt,
                                                                         {kDecoder, kParams});
                        }));
                        GA2T_CHECK(ctx.cop0_status == 0x00010001u && get(ctx, 29u) == kSp);
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == 0u);
                checkHandlerPair(blocks);
                GA2T_CHECK(get32(kDecoder + 0x828u) == 1u &&
                           get32(kDecoder + 0x82cu) == ((blocks | 0x70000000u) & 0xf0000000u));
            }
        }
        // With the callbacks, on the live devices: events 2, 4, 3 and the last one's result, below and from 1024 macroblocks.
        // The chunked and small arm (only a negative count reaches it, zettai 0x250208-0x250334) is checked against the
        // listing only: the device model never finishes that transfer.
        void convertEventCases()
        {
            for (const uint32_t blocks : {6u, 0x400u, 0xb00u})
            {
                World world;
                convertSetup(world, 1u, blocks, kOwner);
                world.runtime.registerFunction(kToIpu186, &quiet186);
                world.runtime.registerFunction(kAddr__ch3dmaCSC, &quiet186);
                g_expected = blocks < 0x400u ? 0u : blocks / 0x3ffu + 1u;
                uint64_t result = 0u;
                std::vector<Effect> effects;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        effects = world.record([&] {
                            result = enter<&Sce_MpegColorConvert_C05275>(kAddr_Sce_MpegColorConvert_C05275, ctx, rt,
                                                                         {kDecoder, kParams});
                        });
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == 0x333u);
                GA2T_CHECK((g_events == std::vector<uint32_t>{2u, 4u, 3u}));
                checkHandlerPair(blocks);
                std::vector<Effect> calls;
                for (const Effect &e : effects)
                    if (e.kind == Effect::Syscall)
                        calls.push_back(e);
                if (blocks * 0x18u > 0xffffu)
                { // AddDmacHandler2(4, C05277, 0, the pair on the stack) .. RemoveDmacHandler(4, its id) last
                    GA2T_CHECK(calls.size() >= 4u);
                    bool added = false;
                    for (const Effect &e : calls)
                        added = added || (e.addr == 0x12u && e.args[0] == 4u && e.args[1] == kToIpu186 && e.args[2] == 0u &&
                                          e.args[3] == kSp - 0xd0u + 0x20u);
                    GA2T_CHECK(added && !calls.empty() && calls.back().addr == 0x13u && calls.back().args[0] == 4u);
                }
            }
        }
    }

    int runW186Sif()
    {
        const int before = counters().failures;
        wordCallCases();
        dmaCallbackCases();
        namedCallCases();
        queueCases();
        loopCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW186Sif);

    int runW186Mpeg()
    {
        const int before = counters().failures;
        resetCases();
        flushCases();
        convertScriptCases();
        convertEventCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW186Mpeg);
}
GA2_END_DISC_NS
