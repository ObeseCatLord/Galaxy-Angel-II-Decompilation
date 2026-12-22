// t185: the natives that call the kernel, SIF or hardware: sceSdRemote (C05234), sceSifBindRpc (C05874) and its request
// handler, the cache write-back range (C05809), sceDmaSend (C05135), _sceMpegNextBit (C05303), the sound command
// buffer (C04224 / C04231 / C04241) and the exit stub (C00002). See w_t169_support.h for what the fixture observes.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t179_support.h"

#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
// the second function of C05874 (no names.tsv row yet)
void Sce_RpcRequestCall_C05874(::ga2::gptr<void> packet);

namespace tests
{
    using ::ga2::gptr;
    using namespace ::t179test;

    namespace
    {
        constexpr uint32_t kServer185 = 0x00020000u, kCmdBuffer185 = 0x00030000u, kBadIop185 = 0x7f000000u,
                           kEntries185 = 0x00610000u, kGp185 = 0x00345678u;
        constexpr uint32_t kFormatter185 = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed185;

        void captureEmit185(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed185.push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void putText185(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t half185(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf185(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }

        void seedPrinter185(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter185 + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter185 + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            runtime.registerFunction(kFormatter185 + 0x59cu, &captureEmit185);
            runtime.registerFunction(kFormatter185, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit185);
            g_printed185.clear();
        }

        // one free packet slot; the client's server and record id
        void seedRpc(uint32_t client, uint32_t cmdBuffer, uint32_t slots = 1u)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries185), 0, 0x100u);
            put32(table, 7u);
            put32(table + 4u, kEntries185);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, cmdBuffer);
            std::memset(mem(client), 0, 0x30u);
            put32(client + 0x14u, kServer185);
            put32(client + 0x24u, 0x11223344u);
        }

        bool sent185(uint32_t source, uint32_t destination, uint32_t size)
        {
            for (uint32_t a = kSp - 0x800u; a < kSp; a += 4u)
                if (get32(a) == source && get32(a + 4u) == destination && get32(a + 8u) == size && get32(a + 12u) == 0u)
                    return true;
            return false;
        }

        // Runs `body` on the waiter thread. When it sleeps on the client's semaphore, `reply` plays the IOP and signals.
        void blocking(World &world, uint32_t client, const std::function<void(R5900Context &, PS2Runtime &)> &body,
                      const std::function<void()> &reply, int *semaphore)
        {
            world.run(
                body,
                [&](R5900Context &, PS2Runtime &rt) {
                    const int id = static_cast<int32_t>(get32(client + 8u));
                    if (semaphore)
                        *semaphore = id;
                    GA2T_CHECK(world.waiters(id) == 1u);
                    if (reply)
                        reply();
                    rt.eeScheduler().signalSemaphore(id, false);
                },
                2);
        }

        // ------------------------------------------------------------------------------------------ sceSdRemote
        struct Sd
        {
            uint64_t block, command;
            uint64_t arg[6];
        };
        struct SdSent
        {
            uint32_t function, send, sendSize, receive, receiveSize;
        };

        void testSdRemote()
        {
            const uint32_t buf = kData_Buf_SdRemote_t185, client = kData_Obj_SdRemoteClient_t185;
            constexpr uint32_t kEnd = 0x00123450u, kEndGp = 0x00456780u, kSend = 0x00612000u, kReceive = 0x00613000u,
                               kOut = 0x00614000u;
            const auto run = [&](const Sd &sd, const SdSent &sent, int32_t expected, const std::function<void()> &seedMore,
                                 const std::function<void()> &reply, const std::function<void()> &after) {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                seedRpc(client, kCmdBuffer185);
                std::memset(mem(buf), 0, 0x40u);
                put32(kData_Word_SdRemoteEndFunc_t185, kEnd);
                put32(kData_Word_SdRemoteEndGp_t185, kEndGp);
                if (seedMore)
                    seedMore();
                int32_t result = 0x7777;
                uint64_t gpAfter = 0u;
                int semaphore = -1;
                const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 28u, kGp185);
                    result = static_cast<int32_t>(enter<&sceSdRemote>(
                        kAddr_sceSdRemote, c, rt,
                        {sd.block, sd.command, sd.arg[0], sd.arg[1], sd.arg[2], sd.arg[3], sd.arg[4], sd.arg[5]}));
                    gpAfter = get(c, 28u);
                };
                if (sd.block != 0u)
                    blocking(world, client, body, reply, &semaphore);
                else
                    world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == expected);
                GA2T_CHECK(gpAfter == kGp185);
                const uint32_t packet = kEntries185;
                GA2T_CHECK(get32(packet + 0x20u) == sent.function);
                GA2T_CHECK(get32(packet + 0x24u) == sent.sendSize);
                GA2T_CHECK(get32(packet + 0x28u) == sent.receive);
                GA2T_CHECK(get32(packet + 0x2cu) == sent.receiveSize);
                GA2T_CHECK(sent.sendSize == 0u || sent185(sent.send, kServer185, sent.sendSize));
                // no wait (block 0) has the end function and runs the call with its gp
                const bool noWait = sd.block == 0u;
                GA2T_CHECK(get32(client + 0x1cu) == (noWait ? kEnd : 0u));
                GA2T_CHECK(get32(client + 0x18u) == (noWait ? kEndGp : kGp185));
                GA2T_CHECK(noWait ? semaphore == -1 : semaphore > 0);
                if (after)
                    after();
            };
            const uint32_t self = buf;
            const auto words = [&](uint64_t a2, uint64_t a3, uint64_t a4) {
                GA2T_CHECK(get32(buf + 4u) == static_cast<uint32_t>(a2) && get32(buf + 8u) == static_cast<uint32_t>(a3) &&
                           get32(buf + 0xcu) == static_cast<uint32_t>(a4));
            };
            for (const uint64_t block : {0ull, 1ull, 0x100000000ull}) // the whole register picks the mode
            {
                // the result of the waiting form is the reply's first word; without waiting it is the buffer's address
                const auto reply = [&] { put32(buf, 0x5150u); };
                const int32_t got = block == 0u ? static_cast<int32_t>(self) : 0x5150;
                for (const uint64_t command : {0x8130ull, 0x81a0ull, 0x81b0ull})
                    run({block, command, {3u, kSend, 4u, 5u, 6u, 7u}},
                        {static_cast<uint32_t>(command) | 3u, kSend, 0x40u, buf, 0x40u}, got, nullptr, reply, [&] {
                            words(3u, kSend, 4u);
                            GA2T_CHECK(get32(buf + 0x10u) == 5u && get32(buf + 0x14u) == 6u && get32(buf + 0x18u) == 7u);
                        });
                run({block, 0x8140u, {2u, kReceive, 0u, 0u, 0u, 0u}}, {0x8142u, buf, 0x40u, kReceive, 0x40u}, 0, nullptr,
                    reply, nullptr);
                for (const uint64_t command : {0x9000ull, 0x90f0ull})
                    run({block, command, {kSend, 0x80u, 0u, 0u, 0u, 0u}},
                        {static_cast<uint32_t>(command), kSend, 0x80u, buf, 0x10u}, got, nullptr, reply, nullptr);
                for (const uint64_t command : {0x8ff0ull, 0x90f1ull, 0x8010ull})
                    run({block, command, {1u, 2u, 3u, 0u, 0u, 0u}},
                        {static_cast<uint32_t>(command), buf, 0x40u, buf, 0x10u}, got, nullptr, reply, nullptr);
                // 0x81c0 / 0x81d0: a half word (and a word) into the send block
                for (const uint64_t command : {0x81c0ull, 0x81d0ull})
                    for (const bool given : {false, true})
                    {
                        const uint32_t receive = given ? kReceive : 0u, size = given ? 0x40u : 0x99u;
                        const uint32_t stackResult = kSp - 0x100u + 0x10u;
                        const auto more = [&] {
                            std::memset(mem(kOut), 0xaa, 0x10u);
                            put32(kReceive, 0x1111u);
                        };
                        // the result is the first word of the receive block when one is given
                        const auto answer = [&] { put32(kReceive, 0x4242u); };
                        run({block, command, {kOut, 0x12345u, receive, size, 0x0badf00du, 0u}},
                            {static_cast<uint32_t>(command), kOut, (0x12345u + 1u) << 3u,
                             given ? kReceive : stackResult, given ? 0x40u : 4u},
                            given ? (block == 0u ? 0x1111 : 0x4242) : 0, more, block == 0u ? std::function<void()>() : answer, [&] {
                                GA2T_CHECK(half185(kOut + 2u) == 0x2345u && half185(kOut) == 0xaaaau);
                                GA2T_CHECK(get32(kOut + 4u) == (command == 0x81d0u ? 0x0badf00du : 0xaaaaaaaau));
                            });
                    }
            }
            // the handler registrations: the old handler comes back, the new one, its argument and gp are stored
            for (const uint64_t channel : {0ull, 1ull})
            {
                const uint32_t slot = channel ? kData_Word_SdRemoteHandlerB_t185 : kData_Word_SdRemoteHandlerA_t185;
                const uint32_t argument = channel ? kData_Word_SdRemoteArgB_t185 : kData_Word_SdRemoteArgA_t185;
                const uint32_t gp = channel ? kData_Word_SdRemoteGpB_t185 : kData_Word_SdRemoteGpA_t185;
                for (const uint64_t block : {0ull, 1ull})
                    run({block, 0x8160u, {channel, 0x00234560u, 0x77u, 0u, 0u, 0u}}, {0x8160u, buf, 0x40u, buf, 0x10u},
                        0x00abcdef, [&] { put32(slot, 0x00abcdefu); }, nullptr, [&] {
                            GA2T_CHECK(get32(slot) == 0x00234560u && get32(argument) == 0x77u && get32(gp) == kGp185);
                        });
            }
            run({0u, 0x8170u, {0x00234560u, 0x88u, 0u, 0u, 0u, 0u}}, {0x8170u, buf, 0x40u, buf, 0x10u}, 0x00fedcba,
                [&] { put32(kData_Word_SdRemoteHandlerC_t185, 0x00fedcbau); }, nullptr, [&] {
                    GA2T_CHECK(get32(kData_Word_SdRemoteHandlerC_t185) == 0x00234560u &&
                               get32(kData_Word_SdRemoteArgC_t185) == 0x88u && get32(kData_Word_SdRemoteGpC_t185) == kGp185);
                });
        }

        // ------------------------------------------------------------------------------------------ sceSifBindRpc
        void testBind()
        {
            constexpr uint32_t kClient = 0x00611000u;
            struct Case
            {
                uint64_t mode;
                uint32_t slots, cmdBuffer;
                bool refuse;
                int32_t result;
            };
            for (const Case &c : {Case{0u, 0u, kCmdBuffer185, false, -1}, Case{1u, 1u, kCmdBuffer185, false, 0},
                                  Case{3u, 1u, kBadIop185, false, -2}, Case{0u, 1u, kCmdBuffer185, false, 0},
                                  Case{2u, 1u, kBadIop185, false, -2}, Case{0u, 1u, kCmdBuffer185, true, -3}})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                seedRpc(kClient, c.cmdBuffer, c.slots);
                put32(kClient + 8u, 0x66u);
                put32(kClient + 0x10u, 0x66u);
                put32(kClient + 0x24u, 0x66u);
                std::memcpy(mem(kData_Str_BeforeSifRpcCall_t175), "x", 2u);
                int32_t result = 0x7777;
                const bool waits = c.result == 0 && (c.mode & 1u) == 0u;
                int semaphore = -1;
                const auto body = [&](R5900Context &ctx, PS2Runtime &rt) {
                    if (c.refuse)
                        rt.setEeSyscallOverride(::ga2::g_arena, 64u, 0x0000f000u);
                    result = static_cast<int32_t>(
                        enter<&sceSifBindRpc>(kAddr_sceSifBindRpc, ctx, rt, {kClient, 0x8000123u, c.mode}));
                };
                if (waits)
                    blocking(world, kClient, body, nullptr, &semaphore);
                else
                    world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == c.result);
                GA2T_CHECK(get32(kClient + 0x10u) == 0u && get32(kClient + 0x24u) == 0u);
                const uint32_t packet = kEntries185;
                if (c.slots == 0u)
                {
                    GA2T_CHECK(get32(kClient) == 0u && get32(kClient + 8u) == 0x66u);
                    continue;
                }
                GA2T_CHECK(get32(kClient) == packet && get32(kClient + 4u) == 8u);
                GA2T_CHECK(get32(packet + 0x20u) == 0x8000123u && get32(packet + 0x14u) == packet &&
                           get32(packet + 0x1cu) == kClient);
                if ((c.mode & 1u) != 0u)
                {
                    GA2T_CHECK(get32(kClient + 8u) == 0xffffffffu);
                    GA2T_CHECK((get32(packet + 0x10u) & 1u) == (c.result == 0 ? 1u : 0u));
                }
                else if (c.refuse)
                    GA2T_CHECK(static_cast<int32_t>(get32(kClient + 8u)) < 0 && (get32(packet + 0x10u) & 1u) == 0u);
                else
                {
                    const int id = static_cast<int32_t>(get32(kClient + 8u));
                    GA2T_CHECK(id > 0 && world.runtime.eeScheduler().semaphore(id) == nullptr);
                    GA2T_CHECK(!waits || id == semaphore);
                    if (c.result == -2)
                        GA2T_CHECK((get32(packet + 0x10u) & 1u) == 0u);
                }
                if (c.result == 0)
                    GA2T_CHECK(get32(packet + 8u) == 0x80000009u && (get32(packet) & 0xffu) == 0x40u);
            }
        }

        void testRequestCall()
        {
            constexpr uint32_t kPacket = 0x00600000u, kServerData = 0x00601000u, kQueue = 0x00602000u, kLast = 0x00603000u;
            struct Case
            {
                uint32_t start;
                int32_t thread;
                uint32_t active;
                bool wakes;
            };
            for (const Case &c : {Case{0u, -1, 0u, false}, Case{kLast, -5, 0u, false}, Case{0u, 7, 1u, false},
                                  Case{kLast, 7, 0u, true}, Case{0u, 0, 0u, true}})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                for (uint32_t o = 0x10u; o <= 0x30u; o += 4u)
                    put32(kPacket + o, 0x1000u + o);
                put32(kPacket + 0x34u, kServerData);
                std::memset(mem(kServerData), 0xee, 0x44u);
                put32(kServerData + 0x40u, kQueue);
                put32(kQueue, static_cast<uint32_t>(c.thread));
                put32(kQueue + 4u, c.active);
                put32(kQueue + 0xcu, c.start);
                put32(kQueue + 0x10u, kLast);
                put32(kLast + 0x3cu, 0u);
                std::vector<Effect> script;
                if (c.wakes)
                {
                    script.push_back(K(-0x2f, sx(static_cast<uint32_t>(c.thread)), 0u, 0u, 0u, 3u));
                    script.push_back(K(-0x34, sx(static_cast<uint32_t>(c.thread)), 0u, 0u, 0u, 0u));
                }
                for (unsigned r = 4u; r < 8u; ++r)
                    set(world.ctx, r, 0u);
                GA2T_CHECK(replayKernel(world, script, [&] { Sce_RpcRequestCall_C05874(gptr<void>(kPacket)); }));
                GA2T_CHECK(get32(kQueue + 0xcu) == (c.start == 0u ? kServerData : kLast));
                GA2T_CHECK(get32(kLast + 0x3cu) == (c.start == 0u ? 0u : kServerData));
                GA2T_CHECK(get32(kQueue + 0x10u) == kServerData);
                const uint32_t pairs[][2]{{0x14u, 0x20u}, {0x1cu, 0x1cu}, {0x20u, 0x24u}, {0x24u, 0x0cu},
                                          {0x28u, 0x28u}, {0x2cu, 0x2cu}, {0x30u, 0x30u}, {0x10u, 0x34u}};
                for (const auto &p : pairs)
                    GA2T_CHECK(get32(kServerData + p[1]) == 0x1000u + p[0]);
                GA2T_CHECK(get32(kServerData + 0x3cu) == 0xeeeeeeeeu && get32(kServerData + 0x18u) == 0xeeeeeeeeu);
            }
        }

        // ------------------------------------------------------------------------------------------ cache, DMA, IPU
        void testWriteBack()
        {
            for (const bool enabled : {true, false})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                world.ctx.cop0_status = enabled ? 0x00010001u : 0x00000001u;
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                set(world.ctx, 16u, 0x1616u);
                const uint32_t result = Sce_WriteBackDataCacheRange_C05809(0x1122334455667799ull, 0x00700123u);
                GA2T_CHECK(result == 0u);
                GA2T_CHECK(world.ctx.cop0_status == (enabled ? 0x00010001u : 0x00000001u));
                // the sweep's arguments, both rounded down to 64 as whole registers
                GA2T_CHECK(get(world.ctx, 4u) == 0x1122334455667780ull && get(world.ctx, 5u) == 0x00700100u);
                GA2T_CHECK(get64Frame(kSp - 0x40u) == 0x1616u);
            }
        }

        void testDmaSend()
        {
            constexpr uint32_t kChannel = 0x1000a000u;
            struct Case
            {
                uint32_t address, tag, tadr, control, written;
            };
            for (const Case &c : {Case{0x00700010u, 0x00700010u, 0u, 0u, 0x105u},
                                  Case{0x70000040u, 0x80000040u, 0x123u, 0x0000004cu, 0x00000145u},
                                  Case{0x00700010u, 0u, 0xffffffffu, 0xfffffe00u, 0xffffff05u},
                                  Case{0x00700010u, 0x00700010u, 0xfffffffeu, 0xfffffef3u, 0xfffffff7u}})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                std::vector<Effect> script{L(kChannel, c.control & ~0x100u), L(kChannel + 0x30u, c.tadr)};
                if (c.tadr != 0xffffffffu)
                    script.push_back(S(kChannel + 0x30u, c.tag));
                append(script, {L(kChannel, c.control), S(kChannel + 0x20u, 0u), S(kChannel, c.written)});
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                uint32_t result = 0u;
                GA2T_CHECK(world.replay(script, [&] { result = sceDmaSend(gptr<void>(kChannel), c.address); }));
                GA2T_CHECK(result == c.written);
            }
        }

        void testNextBit()
        {
            constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u, dec = 0x00600000u;
            const auto peek = [](uint32_t value) {
                Effect e = L(kCmd, value);
                e.bytes = 8u;
                return e;
            };
            struct Case
            {
                uint32_t dirty, left;
                uint64_t count;
                bool refill;
                uint32_t dirtyAfter;
            };
            for (const Case &c : {Case{1u, 32u, 8u, true, 0u}, Case{0u, 7u, 8u, true, 0u}, Case{0u, 8u, 8u, false, 0u},
                                  Case{0u, 32u, 1u, false, 0u}, Case{0u, 0xffffffffu, 0u, true, 0u},
                                  Case{0u, 32u, 32u, false, 0u}, Case{5u, 0u, 16u, true, 0u}})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                put32(dec + 0x828u, c.dirty);
                put32(dec + 0x82cu, 0x55u);
                put32(dec + 0x848u, 0xa1b2c3d4u);
                put32(dec + 0x84cu, c.left);
                std::vector<Effect> script{L(kCtrl, 0u)};
                const uint32_t peeked = c.refill ? 0x9abcdef0u : 0xa1b2c3d4u;
                if (c.refill)
                    append(script, {S(kCmd, 0x40000000u), peek(peeked)});
                append(script, {S(kCmd, static_cast<uint32_t>(c.count) | 0x40000000u), peek(0x13572468u)});
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                int32_t result = 0;
                GA2T_CHECK(world.replay(script, [&] { result = _sceMpegNextBit(gptr<void>(dec), c.count); }));
                const uint32_t shift = (32u - static_cast<uint32_t>(c.count)) & 31u;
                GA2T_CHECK(static_cast<uint32_t>(result) == peeked >> shift);
                GA2T_CHECK(get32(dec + 0x828u) == c.dirtyAfter && get32(dec + 0x82cu) == 0u);
                GA2T_CHECK(get32(dec + 0x848u) == 0x13572468u && get32(dec + 0x84cu) == 32u);
            }
            { // a count that reaches past the command nibble: not a FIFO mode, the word is marked for a refill
                World world;
                put32(dec + 0x828u, 0u);
                put32(dec + 0x848u, 0x80000000u);
                put32(dec + 0x84cu, 32u);
                const uint64_t count = 0xffffffff90000000ull; // negative: fits
                std::vector<Effect> script{L(kCtrl, 0u), S(kCmd, 0xd0000000u), peek(1u)};
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                int32_t result = 0;
                GA2T_CHECK(world.replay(script, [&] { result = _sceMpegNextBit(gptr<void>(dec), count); }));
                GA2T_CHECK(static_cast<uint32_t>(result) == 0x80000000u && get32(dec + 0x828u) == 1u);
            }
        }

        // ------------------------------------------------------------------------------------------ sound commands
        constexpr const char *kTexts185[11]{"E0\n", "E1 %d\n", "E2\n", "E3\n", "E4\n", "E5\n", "E6\n", "E7\n", "E8\n", "E9\n",
                                            "F\n"};
        void seedSound(PS2Runtime &runtime)
        {
            seedPrinter185(runtime);
            const uint32_t strings[11]{kData_Str_SndStartError_t185,   kData_Str_SndStartPrevious_t185,
                                       kData_Str_SndStartMustEnd_t185, kData_Str_SndEndError_t185,
                                       kData_Str_SndEndBeforeStart_t185, kData_Str_SndEndExiting_t185,
                                       kData_Str_SndEndFull_t185,      kData_Str_SndFlushBusy_t185,
                                       kData_Str_SndFlushDone_t185,    kData_Str_SndAddError_t185,
                                       kData_Str_SndAddFull_t185};
            for (unsigned i = 0; i < 11u; ++i)
                putText185(strings[i], kTexts185[i]);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedRpc(kData_Obj_SndRpcClient_t185, kCmdBuffer185);
        }
        std::string texts(std::initializer_list<unsigned> ids)
        {
            std::string all;
            for (const unsigned i : ids)
                all += kTexts185[i];
            return all;
        }
        void pending(uint32_t command, uint32_t offset, std::initializer_list<uint16_t> data)
        {
            put32(kData_Word_SndCmd_t185, command);
            put32(kData_Word_SndCmdOffset_t185, offset);
            put32(kData_Word_SndCmdCount_t185, static_cast<uint32_t>(data.size()));
            uint32_t at = kData_Buf_SndCmdData_t185;
            for (const uint16_t v : data)
            {
                putHalf185(at, v);
                at += 2u;
            }
        }
        // the record at halfword `offset` of the command buffer
        void checkRecord(uint32_t offset, uint32_t command, std::initializer_list<uint16_t> data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 2u * offset;
            GA2T_CHECK(half185(record + 4u) == command && half185(record + 6u) == data.size());
            uint32_t at = record + 8u;
            for (const uint16_t v : data)
            {
                GA2T_CHECK(half185(at) == v);
                at += 2u;
            }
        }
        template <class Body>
        void onThread(World &world, Body body)
        {
            world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
        }

        void testSoundEndAndCommand()
        {
            { // no command pending
                World world;
                seedSound(world.runtime);
                int64_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int64_t>(enter<&Game_SoundEndCommand_C04224>(kAddr_Game_SoundEndCommand_C04224, c, rt, {}));
                });
                GA2T_CHECK(result == 0 && g_printed185 == texts({3u, 4u, 5u}));
            }
            for (const uint32_t offset : {4u, 0x3fau}) // 0x3fa + 2 + 3 = 0x3ff still fits
            {
                World world;
                seedSound(world.runtime);
                pending(5u, offset, {0x1111u, 0x2222u});
                put32(kData_Word_SndCmdSerial_t185, 7u);
                putHalf185(kData_Half_SndCmdFull_t185, 1u);
                int64_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int64_t>(enter<&Game_SoundEndCommand_C04224>(kAddr_Game_SoundEndCommand_C04224, c, rt, {}));
                });
                GA2T_CHECK(result == offset + 4u && g_printed185.empty());
                checkRecord(offset, 5u, {0x1111u, 0x2222u});
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdCount_t185) == 0u);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == offset + 4u && get32(kData_Word_SndCmdSerial_t185) == 8u);
                GA2T_CHECK(half185(kData_Half_SndCmdFull_t185) == 0u);
            }
            { // no data
                World world;
                seedSound(world.runtime);
                pending(6u, 0u, {});
                putHalf185(kData_Buf_SndCmd_t185 + 8u, 0xbeefu);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Game_SoundEndCommand_C04224>(kAddr_Game_SoundEndCommand_C04224, c, rt, {});
                });
                checkRecord(0u, 6u, {});
                GA2T_CHECK(half185(kData_Buf_SndCmd_t185 + 8u) == 0xbeefu && get32(kData_Word_SndCmdOffset_t185) == 2u);
            }
            // full: flush first (mode 0: waits for the reply); then the command goes to the empty buffer
            {
                World world;
                seedSound(world.runtime);
                pending(5u, 0x3fbu, {0x1111u, 0x2222u});
                put32(kData_Byte_SndCmdBusy_t185, 0u);
                int64_t result = 99;
                int semaphore = -1;
                blocking(
                    world, kData_Obj_SndRpcClient_t185,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int64_t>(
                            enter<&Game_SoundEndCommand_C04224>(kAddr_Game_SoundEndCommand_C04224, c, rt, {}));
                    },
                    nullptr, &semaphore);
                GA2T_CHECK(semaphore > 0 && result == 4 && g_printed185 == texts({6u, 8u}));
                checkRecord(0u, 5u, {0x1111u, 0x2222u});
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u && *mem(kData_Byte_SndCmdBusy_t185) == 0u);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                GA2T_CHECK(get32(kEntries185 + 0x24u) == 0x800u);
            }
            // full and the RPC still running: the command is dropped, the flag set
            {
                World world;
                seedSound(world.runtime);
                pending(5u, 0x3fbu, {0x1111u, 0x2222u});
                constexpr uint32_t kRunning = 0x00616000u;
                put32(kData_Obj_SndRpcClient_t185, kRunning);
                put32(kData_Obj_SndRpcClient_t185 + 4u, 9u);
                put32(kRunning + 0x18u, 9u);
                put32(kRunning + 0x10u, 1u);
                int64_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int64_t>(enter<&Game_SoundEndCommand_C04224>(kAddr_Game_SoundEndCommand_C04224, c, rt, {}));
                });
                GA2T_CHECK(result == 0 && g_printed185 == texts({6u, 7u}));
                GA2T_CHECK(half185(kData_Half_SndCmdFull_t185) == 1u && get32(kData_Word_SndCmd_t185) == 5u);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0x3fbu && *mem(kData_Byte_SndCmdBusy_t185) == 0u);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            }
            // command 9
            struct Nine
            {
                uint64_t value0;
                uint32_t previous;
                bool full;
            };
            for (const Nine &n : {Nine{0x12345u, 0xffffffffu, false}, Nine{~0ull, 0xffffffffu, false},
                                  Nine{0xffffffffu, 0xffffffffu, false}, Nine{0x12345u, 5u, false},
                                  Nine{0x12345u, 5u, true}})
            {
                World world;
                seedSound(world.runtime);
                if (n.previous == 0xffffffffu)
                    pending(n.previous, 0u, {});
                else
                    pending(n.previous, 0u, {0x7777u});
                putHalf185(kData_Half_SndCmdFull_t185, n.full ? 1u : 0u);
                put32(kData_Word_SndOwnerA_t185, 0x55u);
                put32(kData_Word_SndOwnerB_t185, 0x55u);
                int64_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int64_t>(enter<&Game_SoundCommand9_C04231>(kAddr_Game_SoundCommand9_C04231, c, rt,
                                                                                     {n.value0, 0xabcdu}));
                });
                GA2T_CHECK(result == -1 && get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                const bool minusOne = n.value0 == ~0ull;
                GA2T_CHECK(get32(kData_Word_SndOwnerA_t185) == (minusOne ? 0x55u : 1u));
                GA2T_CHECK(get32(kData_Word_SndOwnerB_t185) == (minusOne ? 0x55u : 0xffffffffu));
                const uint16_t low = static_cast<uint16_t>(n.value0);
                std::string expected;
                if (n.previous != 0xffffffffu)
                    expected = "E0\nE1 5\nE2\n";
                if (n.full)
                {
                    expected += texts({9u, 10u, 9u, 10u});
                    checkRecord(0u, 5u, {0x7777u});
                }
                else if (n.previous != 0xffffffffu)
                    checkRecord(0u, 5u, {0x7777u, low, 0xabcdu});
                else
                    checkRecord(0u, 9u, {low, 0xabcdu});
                GA2T_CHECK(g_printed185 == expected);
                GA2T_CHECK(*mem(kData_Byte_SndCmdBusy_t185) == 1u && get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            }
        }

        void testSoundFlush()
        {
            const uint32_t client = kData_Obj_SndRpcClient_t185;
            const auto flush = [](R5900Context &c, PS2Runtime &rt, uint64_t mode, int32_t &result) {
                result = static_cast<int32_t>(
                    enter<&Game_SoundFlushIOPCommand_C04241>(kAddr_Game_SoundFlushIOPCommand_C04241, c, rt, {mode}));
            };
            for (const bool running : {false, true}) // gives up: the last flush not finished, or the RPC running
            {
                World world;
                seedSound(world.runtime);
                put32(kData_Word_SndRpcSent_t185, running ? 0u : 1u);
                if (running)
                {
                    put32(client, 0x00616000u);
                    put32(client + 4u, 9u);
                    put32(0x00616018u, 9u);
                    put32(0x00616010u, 1u);
                }
                put32(kData_Word_SndCmdOffset_t185, 4u);
                int32_t result = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) { flush(c, rt, 1u, result); });
                GA2T_CHECK(result == -1 && get32(kData_Word_SndCmdOffset_t185) == 4u);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu && get32(kEntries185 + 0x14u) == 0u);
            }
            for (const bool busy : {true, false}) // sent, without waiting
                for (const uint32_t state : {0u, 1u})
                {
                    World world;
                    seedSound(world.runtime);
                    put32(kData_Word_SndCmdOffset_t185, 4u);
                    put32(kData_Word_SndCmdSerial_t185, 0x30003u);
                    put32(kData_Word_SndRpcState_t185, state);
                    *mem(kData_Byte_SndCmdBusy_t185) = busy ? 1u : 0u;
                    for (uint32_t i = 2u; i < 14u; ++i)
                        putHalf185(kData_Buf_SndCmd_t185 + 2u * i, 0x100u + i);
                    int32_t result = 99;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) { flush(c, rt, 1u, result); });
                    // with the busy byte clear, command 9 (-1, 0) is appended first (record at halfword 4)
                    const int32_t sent = busy ? 4 : 8;
                    GA2T_CHECK(result == sent);
                    GA2T_CHECK(half185(kData_Buf_SndRpcSend_t185) == 0x48u);
                    GA2T_CHECK(half185(kData_Buf_SndRpcSend_t185 + 2u) == (busy ? 3u : 4u));
                    for (uint32_t i = 2u; i < 6u; ++i)
                        GA2T_CHECK(half185(kData_Buf_SndRpcSend_t185 + 2u * i) == 0x100u + i);
                    if (!busy)
                    {
                        checkRecord(4u, 9u, {0xffffu, 0u});
                        for (uint32_t i = 6u; i < 10u; ++i)
                            GA2T_CHECK(half185(kData_Buf_SndRpcSend_t185 + 2u * i) ==
                                       half185(kData_Buf_SndCmd_t185 + 2u * i));
                    }
                    GA2T_CHECK(half185(kData_Buf_SndRpcSend_t185 + 2u * static_cast<uint32_t>(sent + 2)) == 0u);
                    GA2T_CHECK(*mem(kData_Byte_SndCmdBusy_t185) == 0u && get32(kData_Word_SndRpcSent_t185) == 1u);
                    GA2T_CHECK(get32(kData_Word_SndRpcState_t185) == (state == 1u ? 2u : 0u));
                    GA2T_CHECK(get32(kData_Word_SndCmdSerial_t185) == 0u && get32(kData_Word_SndCmdOffset_t185) == 0u);
                    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                    GA2T_CHECK(get32(kEntries185 + 0x20u) == 0u && get32(kEntries185 + 0x24u) == 0x800u);
                    GA2T_CHECK(get32(kEntries185 + 0x28u) == kData_Buf_SndRpcReceive_t185 &&
                               get32(kEntries185 + 0x2cu) == 0x800u);
                    GA2T_CHECK(sent185(kData_Buf_SndRpcSend_t185, kServer185, 0x800u));
#if GA2_DISC_IS(ZETTAI)
                    constexpr uint32_t kEnd = 0x00216820u;
#elif GA2_DISC_IS(MUGEN_1)
                    constexpr uint32_t kEnd = 0x00230050u;
#elif GA2_DISC_IS(MUGEN_2)
                    constexpr uint32_t kEnd = 0x002182d0u;
#elif GA2_DISC_IS(EIGOU_1)
                    constexpr uint32_t kEnd = 0x0023cd50u;
#else
                    constexpr uint32_t kEnd = 0x002310c0u;
#endif
                    GA2T_CHECK(get32(client + 0x1cu) == kEnd);
                }
            { // mode 0 spins until the previous flush is done, then waits for this one
                World world;
                seedSound(world.runtime);
                world.runtime.registerFunction(kAddr_Game_SoundFlushIOPCommand_C04241,
                                               &::ga2::abi::callin<&Game_SoundFlushIOPCommand_C04241, 0u>);
                put32(kData_Word_SndRpcSent_t185, 1u);
                put32(kData_Word_SndCmdOffset_t185, 4u);
                *mem(kData_Byte_SndCmdBusy_t185) = 1u;
                int32_t result = 99;
                bool cleared = false;
                world.run([&](R5900Context &c, PS2Runtime &rt) { flush(c, rt, 0u, result); },
                          [&](R5900Context &c, PS2Runtime &rt) {
                              ::ga2::g_env.ctx = &c; // spin() needs the running thread's context
                              cleared = true;
                              put32(kData_Word_SndRpcSent_t185, 0u);
                              // same priority: give the waiter its turn until it has created the RPC's semaphore
                              for (int turn = 0; turn < 100000 && static_cast<int32_t>(get32(client + 8u)) <= 0; ++turn)
                                  ::ga2::abi::spin(10000u);
                              rt.eeScheduler().signalSemaphore(static_cast<int32_t>(get32(client + 8u)), false);
                          },
                          1);
                GA2T_CHECK(cleared && result == 4 && get32(kData_Word_SndCmdOffset_t185) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------ the exit stub
        void testExitStub()
        {
            for (const uint64_t status : {uint64_t{0}, uint64_t{0x1122334455667788}})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                R5900Context &c = world.ctx;
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                for (unsigned r = 4u; r < 12u; ++r)
                    set(c, r, 0x7100u + r);
                // Exit's InitTLB: memory size 0x1000 takes _InitTLB; then _Exit, which does not return
                const std::vector<Effect> script{K(0x7f, status, 0x7105u, 0x7106u, 0x7107u, 0x1000u),
                                                 K(0x82, status, 0x7105u, 0x7106u, 0x7107u),
                                                 K(0x04, status, 0x7105u, 0x7106u, 0x7107u)};
                bool ended = false;
                GA2T_CHECK(replayKernel(world, script, [&] {
                    try
                    {
                        Sce_ExitStub_C00002(status);
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                }));
                GA2T_CHECK(ended);
            }
        }
    }

    int runW185SdRemote()
    {
        const int before = counters().failures;
        testSdRemote();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185SdRemote);

    int runW185Sif()
    {
        const int before = counters().failures;
        testBind();
        testRequestCall();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185Sif);

    int runW185Hardware()
    {
        const int before = counters().failures;
        testWriteBack();
        testDmaSend();
        testNextBit();
        testExitStub();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185Hardware);

    int runW185SoundCommand()
    {
        const int before = counters().failures;
        testSoundEndAndCommand();
        testSoundFlush();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185SoundCommand);
} // namespace tests
GA2_END_DISC_NS
