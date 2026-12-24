// t230: two sound command entries, the MPEG display extension and the three SIF remote calls.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t176_support.h"
#include "w_t179_support.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t179test;

    namespace
    {
        constexpr uint32_t kEntries230s = 0x00610000u, kServer230 = 0x00020000u, kCmdBuffer230 = 0x00030000u,
                           kBadIop230 = 0x7f000000u, kPath230 = 0x00620000u, kDst230 = 0x00621000u,
                           kDec230 = 0x00640000u;
        constexpr uint32_t kFormatter230 = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed230;

        void captureEmit230(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed230.push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void text230s(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        void printer230(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter230 + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter230 + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            runtime.registerFunction(kFormatter230 + 0x59cu, &captureEmit230);
            runtime.registerFunction(kFormatter230, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit230);
            g_printed230.clear();
        }

        // ------------------------------------------------------------------------------------------ the sound commands
        void seedSound230(PS2Runtime &runtime, uint32_t pending, uint16_t full)
        {
            printer230(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0x77, 0x40u);
            text230s(kData_Str_SndStartError_t230, "A\n");
            text230s(kData_Str_SndStartPrevious_t230, "B %d\n");
            text230s(kData_Str_SndStartMustEnd_t230, "C\n");
            text230s(kData_Str_SndAddError_t230, "D\n");
            text230s(kData_Str_SndAddFull_t230, "F\n");
            put32(kData_Word_SndCmd_t230, pending);
            put32(kData_Word_SndCmdCount_t230, 3u);
            std::memset(mem(kData_Half_SndCmdFull_t230), 0, 4u);
            std::memcpy(mem(kData_Half_SndCmdFull_t230), &full, 2u);
            std::memset(mem(kData_Buf_SndCmdData_t230), 0xee, 0x20u);
        }
        uint32_t half230(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }

        void soundCases()
        {
            for (const bool guest : {false, true})
                for (const uint32_t pending : {0xffffffffu, 0x42u})
                    for (const uint16_t full : {uint16_t{0}, uint16_t{1}, uint16_t{2}})
                    {
                        World world;
                        seedSound230(world.runtime, pending, full);
                        uint64_t result = 99u;
                        // the lock asks for the thread's id, so the call runs on a thread
                        world.run(
                            [&](R5900Context &c, PS2Runtime &rt) {
                                ::ga2::g_env.ctx = &c;
                                set(c, 29u, kSp);
                                if (guest)
                                    result = enter<&Game_SoundCommand17_C04303>(kAddr_Game_SoundCommand17_C04303, c, rt, {0x12345u});
                                else
                                    result = static_cast<uint32_t>(Game_SoundCommand17_C04303(0x12345u));
                            },
                            [](R5900Context &, PS2Runtime &) {}, 2);
                        GA2T_CHECK(static_cast<uint32_t>(result) == 0xffffffffu);
                        const bool free = pending == 0xffffffffu;
                        const uint32_t before = free ? 0u : 3u, count = before + (full == 1u ? 0u : 1u);
                        // the ended command: number, count and data behind the four halfwords in use, nothing pending
                        const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
                        GA2T_CHECK(half230(record + 4u) == (free ? 0x17u : pending) && half230(record + 6u) == count);
                        for (uint32_t i = 0; i < count; ++i)
                            GA2T_CHECK(half230(record + 8u + 2u * i) == (i < before ? 0xeeeeu : 0x2345u));
                        GA2T_CHECK(half230(record + 8u + 2u * count) == 0x7777u);
                        GA2T_CHECK(get32(kData_Word_SndCmd_t230) == 0xffffffffu && get32(kData_Word_SndCmdCount_t230) == 0u);
                        GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 6u + count);
                        GA2T_CHECK(half230(kData_Half_SndCmdFull_t230) == 0u);
                        GA2T_CHECK(g_printed230 ==
                                   std::string(free ? "" : "A\nB 66\nC\n") + (full == 1u ? "D\nF\n" : ""));
                    }
            for (const bool guest : {false, true})
                for (const uint32_t pending : {0xffffffffu, 0x42u, 0u})
                    for (const uint32_t id : {0x12348001u, 0x00007fffu})
                    {
                        World world;
                        seedSound230(world.runtime, pending, 0u);
                        world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                        ::ga2::g_env.ctx = &world.ctx;
                        if (guest)
                            (void)enter<&Game_SoundStartCommand_C04335>(kAddr_Game_SoundStartCommand_C04335, world.ctx, world.runtime,
                                                                      {id});
                        else
                            Game_SoundStartCommand_C04335(id);
                        const bool free = pending == 0xffffffffu;
                        const uint32_t extended = id == 0x12348001u ? 0xffff8001u : 0x7fffu;
                        GA2T_CHECK(get32(kData_Word_SndCmd_t230) == (free ? extended : pending));
                        GA2T_CHECK(get32(kData_Word_SndCmdCount_t230) == (free ? 0u : 3u));
                        GA2T_CHECK(g_printed230 ==
                                   (free ? std::string() : pending == 0u ? std::string("A\nB 0\nC\n") : std::string("A\nB 66\nC\n")));
                    }
        }

        // ------------------------------------------------------------------------------------------ the extension
        void extensionCases()
        {
            constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u;
            const auto peek = [](uint32_t value) {
                Effect e = L(kCmd, value);
                e.bytes = 8u;
                return e;
            };
            struct Case
            {
                uint32_t progressive, repeat, topFirst, structure, count;
            };
            const Case cases[] = {{0u, 0u, 0u, 1u, 1u}, {0u, 0u, 0u, 3u, 2u}, {0u, 0u, 1u, 3u, 3u}, {1u, 1u, 0u, 3u, 1u},
                                  {1u, 0u, 1u, 0u, 2u}, {1u, 1u, 1u, 0u, 3u}};
            for (const Case &c : cases)
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return;
                std::memset(mem(kDec230), 0, 0x900u);
                put32(kDec230 + 0x14cu, c.progressive);
                put32(kDec230 + 0x188u, c.repeat);
                put32(kDec230 + 0x194u, c.topFirst);
                put32(kDec230 + 0x184u, c.structure);
                put32(kDec230 + 0x848u, 0x11110000u);
                put32(kDec230 + 0x84cu, 32u);
                // four reads per offset; read k returns the top bits of the word the read before it left
                std::vector<uint32_t> words{0x11110000u};
                std::vector<Effect> script;
                for (uint32_t i = 0; i < 4u * c.count; ++i)
                {
                    const uint32_t bits = (i % 2u == 0u) ? 16u : 1u;
                    words.push_back(0x80000000u + ((0x1230u + i) << 16));
                    script.push_back(L(kCtrl, 0u));
                    script.push_back(S(kCmd, bits | 0x40000000u));
                    script.push_back(peek(words.back()));
                }
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                ::ga2::g_env.ctx = &world.ctx;
                int32_t result = 0;
                GA2T_CHECK(world.replay(script, [&] { result = _pictureDisplayExtension(gptr<void>(kDec230)); }));
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t horizontal = i < c.count ? words[4u * i] >> 16 : 0u;
                    const uint32_t vertical = i < c.count ? words[4u * i + 2u] >> 16 : 0u;
                    GA2T_CHECK(get32(kDec230 + 0x19cu + 4u * i) == horizontal);
                    GA2T_CHECK(get32(kDec230 + 0x1a8u + 4u * i) == vertical);
                }
                GA2T_CHECK(static_cast<uint32_t>(result) == words[4u * c.count - 1u] >> 31);
            }
        }

        // ------------------------------------------------------------------------------------------ the remote calls
        void rpc230(uint32_t client, uint32_t buffer)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries230s), 0, 0x100u);
            put32(table, 7u);
            put32(table + 4u, kEntries230s);
            put32(table + 8u, 1u);
            put32(kData_Word_SifCmdData_t157, buffer);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, kServer230);
        }
        uint32_t calls230() { return get32(kData_Obj_SifRpcPackets_t175) - 7u; }

        void loadIopHeapCases()
        {
            const uint32_t client = kData_Obj_LoadHeapClient_t230, send = kData_Buf_LoadHeapSend_t230,
                           reply = kData_Buf_LoadHeapReply_t230;
            for (const bool guest : {false, true})
                for (const int length : {-1, 0, 1, 5, 251, 252, 300})
                    for (const bool fails : {false, true})
                    {
                        World world;
                        rpc230(client, fails ? kBadIop230 : kCmdBuffer230);
                        put32(kData_Word_IopHeapReady_t230, length < 0 ? 0x80000000u : 0u);
                        std::memset(mem(send), 0x5a, 0x110u);
                        std::memset(mem(kPath230), 0, 0x200u);
                        for (int i = 0; i < length; ++i)
                            mem(kPath230 + i)[0] = static_cast<uint8_t>('a' + i % 26);
                        put32(reply, 0x6666u);
                        uint64_t result = 99u;
                        world.run(
                            [&](R5900Context &ctx, PS2Runtime &rt) {
                                ::ga2::g_env.ctx = &ctx;
                                set(ctx, 29u, kSp);
                                if (guest)
                                    result = enter<&sceSifLoadIopHeap>(kAddr_sceSifLoadIopHeap, ctx, rt, {kPath230, 0x00abc000u});
                                else
                                    result = static_cast<uint32_t>(sceSifLoadIopHeap(gptr<const uint8_t>(kPath230), 0x00abc000u));
                            },
                            [&](R5900Context &, PS2Runtime &rt) {
                                const int id = static_cast<int32_t>(get32(client + 8u));
                                put32(reply, 0x00123400u);
                                rt.eeScheduler().signalSemaphore(id, false);
                            },
                            2);
                        const uint32_t want = length < 0 ? 0u : fails ? 0xffffffffu : 0x00123400u;
                        GA2T_CHECK(static_cast<uint32_t>(result) == want);
                        if (length < 0)
                        {
                            GA2T_CHECK(calls230() == 0u && get32(send) == 0x5a5a5a5au);
                            continue;
                        }
                        const uint32_t kept = length < 252 ? static_cast<uint32_t>(length) : 251u;
                        GA2T_CHECK(get32(send) == 0x00abc000u);
                        for (uint32_t i = 0; i < kept; ++i)
                            GA2T_CHECK(mem(send + 4u + i)[0] == static_cast<uint8_t>('a' + i % 26u));
                        if (length < 252)
                            GA2T_CHECK(mem(send + 4u + kept)[0] == 0u);
                        GA2T_CHECK(mem(send + 0xffu)[0] == 0u);
                        GA2T_CHECK(mem(send + 0x100u)[0] == 0x5au);
                        GA2T_CHECK(calls230() == 1u);
                        GA2T_CHECK(get32(kEntries230s + 0x20u) == 3u);
                        GA2T_CHECK(get32(kEntries230s + 0x24u) == kept + 5u);
                        GA2T_CHECK(get32(kEntries230s + 0x28u) == reply);
                        GA2T_CHECK(get32(kEntries230s + 0x2cu) == 4u);
                    }
        }

        void getIopAddrCases()
        {
            const uint32_t client = kData_Obj_GetIopClient_t230, buffer = kData_Buf_GetIopSend_t230;
            for (const bool guest : {false, true})
                for (const uint64_t type : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{3}, uint64_t{0x100000000u}})
                    for (const int mode : {0, 1, 2}) // answered, call fails, bind fails
                    {
                        World world;
                        rpc230(client, mode == 1 ? kBadIop230 : kCmdBuffer230);
                        put32(kData_Word_LfBound_t190, mode == 2 ? 0xffffffffu : 0u);
                        if (mode == 2)
                        {
                            put32(kData_Word_SifCmdData_t157, kBadIop230); // the bind request cannot be sent
                            put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u);
                        }
                        std::memset(mem(buffer), 0, 0x40u);
                        std::memset(mem(kDst230), 0x5a, 0x10u);
                        uint64_t result = 99u;
                        world.run(
                            [&](R5900Context &ctx, PS2Runtime &rt) {
                                ::ga2::g_env.ctx = &ctx;
                                set(ctx, 29u, kSp);
                                if (guest)
                                {
                                    set(ctx, 4u, 0x00abc000u);
                                    set(ctx, 5u, kDst230);
                                    set(ctx, 6u, type);
                                    ctx.pc = kAddr_sceSifGetIopAddr;
                                    ::ga2::abi::callin<&sceSifGetIopAddr, 0u>(::ga2::g_arena, &ctx, &rt);
                                    result = static_cast<uint32_t>(get(ctx, 2u));
                                }
                                else
                                    result = static_cast<uint32_t>(sceSifGetIopAddr(0x00abc000u, gptr<void>(kDst230), type));
                            },
                            [&](R5900Context &, PS2Runtime &rt) {
                                const int id = static_cast<int32_t>(get32(client + 8u));
                                put32(buffer, 0x44332211u);
                                rt.eeScheduler().signalSemaphore(id, false);
                            },
                            2);
                        const uint32_t want = mode == 2 ? 0xffff0000u
                                              : type >= 3u ? 0xfffefffeu
                                              : mode == 1 ? 0xfffeffffu
                                                          : 0u;
                        GA2T_CHECK(static_cast<uint32_t>(result) == want);
                        const bool stored = mode == 0 && type < 3u;
                        const uint32_t size = !stored ? 0u : type == 0u ? 1u : type == 1u ? 2u : 4u;
                        const uint8_t bytes[4]{0x11u, 0x22u, 0x33u, 0x44u};
                        for (uint32_t i = 0; i < 6u; ++i)
                            GA2T_CHECK(mem(kDst230 + i)[0] == (i < size ? bytes[i] : 0x5au));
                        if (mode == 0 && type < 3u)
                        {
                            GA2T_CHECK(get32(buffer + 4u) == static_cast<uint32_t>(type));
                            GA2T_CHECK(get32(kEntries230s + 0x20u) == 3u && get32(kEntries230s + 0x24u) == 0x20u);
                            GA2T_CHECK(get32(kEntries230s + 0x28u) == buffer && get32(kEntries230s + 0x2cu) == 0x20u);
                        }
                    }
        }
        void setPrioCases()
        {
            const uint32_t client = kData_Obj_FsClient_t230, send = kData_Buf_FsPrioSend_t230,
                           reply = kData_Buf_FsPrioReply_t230;
            constexpr uint32_t kWords = 0x00622000u;
            for (const bool guest : {false, true})
                for (const int mode : {0, 1, 2, 3}) // answered, busy check differs, a file is open, the call fails
                {
                    World world;
                    printer230(world.runtime);
                    rpc230(client, mode == 3 ? kBadIop230 : kCmdBuffer230);
                    const int fio = world.semaphore(1), iob = world.semaphore(1);
                    put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                    put32(kData_Word_2d25c8_t119, static_cast<uint32_t>(iob));
                    put32(kData_Word_FsInit_t230, 1u);
                    std::memset(mem(kData_Table_833980_t119), 0, 0x200u);
                    std::memset(mem(kWords), 0, 0x40u);
                    put32(kData_Word_833ba8_t83, mode == 1 ? 1u : 0u);
                    put32(kData_Word_2d2518_t83, mode == 1 ? 2u : 0u);
                    put32(kData_Ptr_2d25d0_t83, kWords);
                    put32(kWords, mode == 1 ? 3u : 0u);
                    if (mode == 2)
                        put32(kData_Table_833980_t119 + 0x74u, 0x10000000u);
                    put32(send, 0x5555u);
                    put32(reply, 0x6666u);
                    uint64_t result = 99u;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            ::ga2::g_env.ctx = &ctx;
                            set(ctx, 29u, kSp);
                            if (mode == 3)
                                ctx.cop0_status &= ~0x10000u; // the retries' delays return at once
                            if (guest)
                                result = enter<&sceFsSetIopPrio>(kAddr_sceFsSetIopPrio, ctx, rt, {0x21u});
                            else
                                result = static_cast<uint32_t>(sceFsSetIopPrio(0x21));
                        },
                        [&](R5900Context &, PS2Runtime &rt) {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            put32(reply, 0x00000037u);
                            rt.eeScheduler().signalSemaphore(id, false);
                        },
                        2);
                    const uint32_t want = mode == 0   ? 0x37u
                                          : mode == 1 ? 0xfffefffcu
                                          : mode == 2 ? 0xfffffff0u
                                                      : 0x6666u; // C05887 is never below 0: the old reply word
                    GA2T_CHECK(static_cast<uint32_t>(result) == want);
                    GA2T_CHECK(world.count(fio) == 1 && world.count(iob) == 1);
                    const bool called = mode == 0 || mode == 3;
                    GA2T_CHECK(get32(send) == (called ? 0x21u : 0x5555u));
                    if (mode == 0)
                    {
                        GA2T_CHECK(calls230() == 1u);
                        GA2T_CHECK(get32(kEntries230s + 0x20u) == 0xfdu && get32(kEntries230s + 0x24u) == 8u);
                        GA2T_CHECK(get32(kEntries230s + 0x28u) == reply && get32(kEntries230s + 0x2cu) == 4u);
                    }
                    if (mode == 3)
                        GA2T_CHECK(calls230() == 101u);
                    if (mode == 1 || mode == 2)
                        GA2T_CHECK(calls230() == 0u);
                }
        }

    }

    int runW230Sound()
    {
        const int before = counters().failures;
        soundCases();
        extensionCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW230Sound);

    int runW230Rpc()
    {
        const int before = counters().failures;
        loadIopHeapCases();
        getIopAddrCases();
        setPrioCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW230Rpc);
}
GA2_END_DISC_NS
