// t176: sceSifInitCmd (C05852), sceSifExitCmd (C05853) and sceSifExecRequest (C05882) against the runtime's SIF model
// (w_t169_support.h), and the sampler, hash table, save slice and node latch functions on synthetic memory.
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t82.h"
#include "test_support.h"
#include "w_fp_support.h"
#include "w_t169_support.h"
#include "w_t176_support.h"
#include "w_t57_env.h"

#include <cstring>

namespace ps2_stubs
{
    bool writeIopSifRegister(uint32_t reg, uint32_t value);
}

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;
    namespace t176b
    {
        inline uint8_t *at(uint32_t address) { return ::ga2test::mem(address); }

        struct SifRegs
        {
            uint32_t boot, sub, main, ms;
            SifRegs()
                : boot(static_cast<uint32_t>(sceSifGetReg(4u))), sub(static_cast<uint32_t>(sceSifGetReg(2u))),
                  main(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull))),
                  ms(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000001ull)))
            {
            }
            static void setBoot(uint32_t value)
            {
                sceSifSetReg(4u, 0xffffffffu);
                ps2_stubs::writeIopSifRegister(4u, value);
            }
            static void setSub(uint32_t value)
            {
                ps2_stubs::writeIopSifRegister(2u, 0xffffffffu);
                sceSifSetReg(2u, value);
            }
            ~SifRegs()
            {
                setBoot(boot);
                setSub(sub);
                sceSifSetReg(0xffffffff80000000ull, main);
                sceSifSetReg(0xffffffff80000001ull, ms);
            }
        };

        std::vector<Effect> syscalls(const std::vector<Effect> &effects)
        {
            std::vector<Effect> out;
            for (const Effect &e : effects)
                if (e.kind == Effect::Syscall)
                    out.push_back(e);
            return out;
        }

        void nothing(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        struct Server
        {
            unsigned calls = 0;
            uint64_t a0 = 0, a1 = 0, a2 = 0, result = 0;
            uint32_t sp = 0;
            uint64_t saved[6] = {};
        };
        Server g_server;
        constexpr uint32_t kServerPc = 0x002bfb40u;
        void server(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_server.calls;
            g_server.a0 = get(*ctx, 4u);
            g_server.a1 = get(*ctx, 5u);
            g_server.a2 = get(*ctx, 6u);
            g_server.sp = static_cast<uint32_t>(get(*ctx, 29u));
            const uint32_t slots[] = {0x20u, 0x30u, 0x40u, 0x50u, 0x60u, 0x70u};
            for (unsigned i = 0; i < 6u; ++i)
                g_server.saved[i] = get64Frame(g_server.sp + 0x10u + slots[i]); // ga2::call leaves 0x10 bytes
            set(*ctx, 2u, g_server.result);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }

    // ---------------------------------------------------------------- C05853
    int runW176SifExit()
    {
        const int before = counters().failures;
        for (const uint32_t id : {0x17u, 0x80000005u})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            put32(kData_Word_SifCmdDmacHandlerId_t176, id);
            put32(kData_Word_SifCmdInitialised_t176, 1u);
            uint64_t result = 99u;
            std::vector<Effect> effects;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    effects = world.record([&] { result = enter<&sceSifExitCmd>(kAddr_sceSifExitCmd, ctx, rt, {}); });
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp);
                },
                [](R5900Context &, PS2Runtime &) {});
            const auto calls = t176b::syscalls(effects);
            GA2T_CHECK(calls.size() == 2u);
            if (calls.size() == 2u)
            {
                GA2T_CHECK(calls[0].addr == 0x17u && calls[0].args[0] == 5u);
                GA2T_CHECK(calls[1].addr == 0x13u && calls[1].args[0] == 5u && calls[1].args[1] == sx(id));
                GA2T_CHECK(result == calls[1].lo);
            }
            GA2T_CHECK(get32(kData_Word_SifCmdInitialised_t176) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176SifExit);

    // ---------------------------------------------------------------- C05852
    int runW176SifInit()
    {
        using namespace t176b;
        const int before = counters().failures;
        const uint32_t state = kData_Obj_SifCmdState_t176, handlers = kData_Obj_SifCmdSystemHandlers_t176;
        const uint32_t registers = kData_Obj_SifCmdUserRegisters_t176, init = kData_Obj_SifCmdInitPacket_t176;
        const uint32_t receive = kData_Obj_SifCmdReceivePacket_t176, transmit = kData_Obj_SifCmdSendBuffer_t176;
        GA2T_CHECK(kData_Word_SifCmdData_t157 == state + 8u);
        // 0: the IOP's buffer is in register 0x80000000. 1: the IOP is waited for. 2: it was already up.
        for (const unsigned path : {0u, 1u, 2u})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            SifRegs saved;
            world.runtime.registerFunction(kAddr_sceSifSendCmd + 0x80u, &nothing);
            const uint32_t iop = world.runtime.allocateIopMemory(0x100u, 64u);
            GA2T_CHECK(iop != 0u);
            std::memset(at(state), 0xa5, 0x20u);
            std::memset(at(handlers), 0xa5, 0x190u);
            std::memset(at(registers), 0xa5, 0x88u);
            std::memset(at(init), 0, 0x20u);
            put32(init + 0xcu, 0x5555u);
            put32(kData_Word_SifCmdInitialised_t176, 0u);
            sceSifSetReg(0xffffffff80000000ull, path == 0u ? iop : 0u);
            sceSifSetReg(0xffffffff80000001ull, 0u);
            SifRegs::setBoot(path == 2u ? 0x20000u : 0x10000u);
            SifRegs::setSub(path == 0u ? 0u : iop); // natives have no context in the writer thread
            uint64_t result = 99u;
            std::vector<Effect> effects;
            bool waited = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    if (path == 1u)
                        ::t176test::onWait(rt, [&] {
                            if (waited)
                                return;
                            waited = get32(kData_Word_SifCmdInitialised_t176) == 1u && get32(state + 8u) == 0u;
                            ps2_stubs::writeIopSifRegister(4u, 0x20000u);
                        });
                    effects = world.record([&] { result = enter<&sceSifInitCmd>(kAddr_sceSifInitCmd, ctx, rt, {}); });
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp && (ctx.cop0_status & 0x10000u) != 0u);
                },
                [](R5900Context &, PS2Runtime &) {});
            if (path == 1u)
                GA2T_CHECK(waited);
            GA2T_CHECK(get32(kData_Word_SifCmdInitialised_t176) == 1u);
            GA2T_CHECK(get32(state) == (receive | 0x20000000u) && get32(state + 4u) == (transmit | 0x20000000u));
            GA2T_CHECK(get32(state + 8u) == iop && get32(state + 0xcu) == handlers && get32(state + 0x10u) == 0x20u);
            GA2T_CHECK(get32(state + 0x14u) == 0u && get32(state + 0x18u) == 0u && get32(state + 0x1cu) == registers);
            GA2T_CHECK(get32(handlers) == kAddr_Common_C05850 + 0x20u && get32(handlers + 4u) == state);
            GA2T_CHECK(get32(handlers + 0xcu) == kAddr_Common_C05850 && get32(handlers + 0x10u) == state);
            for (uint32_t i = 2u; i < 32u; ++i)
                GA2T_CHECK(get32(handlers + i * 12u) == 0u && get32(handlers + i * 12u + 4u) == 0u);
            for (uint32_t i = 0u; i < 32u; ++i)
                GA2T_CHECK(get32(handlers + i * 12u + 8u) == 0xa5a5a5a5u && get32(registers + i * 4u) == 0u);
            // the 32 registers follow the 32 handlers directly
            GA2T_CHECK(registers == handlers + 0x180u && get32(registers + 0x80u) == 0xa5a5a5a5u);
            // the init packet: 0x14 bytes, command, our receive buffer
            const bool waits = path != 0u;
            const uint32_t command = waits ? 0x80000002u : 0x80000000u;
            GA2T_CHECK((get32(init) & 0xffu) == 0x14u && get32(init + 8u) == command && get32(init + 0x10u) == receive);
            GA2T_CHECK(get32(init + 0xcu) == (waits ? 0u : 0x5555u));
            uint8_t sent[0x14] = {};
            GA2T_CHECK(world.runtime.readIopMemory(iop, sent, sizeof(sent)));
            GA2T_CHECK(std::memcmp(sent, at(init), sizeof(sent)) == 0);
            if (waits)
            {
                GA2T_CHECK(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull)) == iop);
                GA2T_CHECK(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000001ull)) == state);
            }
            bool added = false;
            for (const Effect &e : syscalls(effects))
                if (e.addr == 0x12u)
                    added = e.args[0] == 5u && e.args[1] == kAddr_sceSifSendCmd + 0x80u && e.args[2] == 0u &&
                            e.lo == get32(kData_Word_SifCmdDmacHandlerId_t176);
            GA2T_CHECK(added);
            const auto calls = syscalls(effects);
            GA2T_CHECK(!calls.empty() && result == calls.back().lo && result != 0u);

            // the same kernel answers with D_STAT's channel 5 bit set and the SIF0 channel already running
            if (path == 0u)
                for (const bool running : {false, true})
                {
                    std::vector<Effect> script = effects;
                    bool sawStat = false, sawChcr = false;
                    for (size_t i = 0; i < script.size(); ++i)
                    {
                        if (script[i].kind == Effect::Load && script[i].addr == 0x1000e010u && !sawStat)
                        {
                            sawStat = true;
                            script[i].lo = 0x20u;
                            script.insert(script.begin() + static_cast<long>(i) + 1, S(0x1000e010u, 0x20u));
                        }
                        else if (script[i].kind == Effect::Load && script[i].addr == 0x1000c000u && running)
                        {
                            sawChcr = true;
                            script[i].lo = 0x100u;
                            // the sceSifSetDChain call that followed is left out
                            GA2T_CHECK(i + 1 < script.size() && script[i + 1].kind == Effect::Syscall);
                            script.erase(script.begin() + static_cast<long>(i) + 1);
                        }
                    }
                    GA2T_CHECK(sawStat && sawChcr == running);
                    put32(kData_Word_SifCmdInitialised_t176, 0u);
                    world.ctx.cop0_status = 0x00010001u;
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    for (unsigned r = 4u; r <= 7u; ++r)
                        world.ctx.r[r] = _mm_setzero_si128(); // unused kernel call arguments are part of the comparison
                    GA2T_CHECK(world.replay(script, [&] { (void)sceSifInitCmd(); }));
                }
        }
        // already initialised: interrupts are disabled and re-enabled, nothing else
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            put32(kData_Word_SifCmdInitialised_t176, 7u);
            std::memset(at(state), 0xa5, 0x20u);
            for (const uint32_t status : {0x00010001u, 0x00000001u})
            {
                world.ctx.cop0_status = status;
                int32_t result = -1;
                GA2T_CHECK(world.replay({}, [&] { result = sceSifInitCmd(); }));
                GA2T_CHECK(result == 0 && (world.ctx.cop0_status & 0x10000u) != 0u);
            }
            GA2T_CHECK(get32(state) == 0xa5a5a5a5u && get32(kData_Word_SifCmdInitialised_t176) == 7u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176SifInit);

    // ---------------------------------------------------------------- C05882
    int runW176SifExec()
    {
        using namespace t176b;
        const int before = counters().failures;
        constexpr uint32_t kRequest = 0x00620000u, kReceived = 0x00621000u, kReply = 0x00622000u;
        constexpr uint32_t kPool = 0x00623000u, kIndexed = 0x00625000u;
        struct Case
        {
            uint32_t mode, flags, replyBytes;
            bool reply, retry;
            uint32_t packet, index; // the packet expected, and the ring index after
        };
        const Case cases[] = {
            {1u, 0u, 0x30u, true, false, kPool + 2u * 64u, 3u},
            {1u, 0x00020004u, 0x30u, false, false, kIndexed + 2u * 64u, 6u},
            {1u, 0x00030004u, 0x20u, true, false, kPool + 2u * 64u, 3u}, // index past the indexed pool: the ring
            {1u, 0x00020000u, 0x30u, true, true, kPool + 2u * 64u, 3u},
            {1u, 0u, 0u, true, false, kPool + 2u * 64u, 3u},
            {0u, 0u, 0x30u, true, false, kPool + 2u * 64u, 3u},
            {0u, 0x00010004u, 0x30u, false, false, kIndexed + 64u, 6u},
            {0u, 0x00010000u, 0u, true, true, kPool + 2u * 64u, 3u},
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            SifRegs saved;
            world.runtime.registerFunction(kServerPc, &server);
            const uint32_t iopData = world.runtime.allocateIopMemory(0x100u, 64u);
            const uint32_t iopReply = world.runtime.allocateIopMemory(0x100u, 64u);
            const uint32_t iopClient = world.runtime.allocateIopMemory(0x100u, 64u);
            GA2T_CHECK(iopData != 0u && iopReply != 0u && iopClient != 0u);
            std::memset(at(kPool), 0, 0x200u);
            std::memset(at(kIndexed), 0, 0x100u);
            // +0x18 of every packet starts non-zero: only the two-descriptor path clears it
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kPool + i * 64u + 0x18u, 0x18181818u);
            for (uint32_t i = 0; i < 3u; ++i)
                put32(kIndexed + i * 64u + 0x18u, 0x18181818u);
            std::memset(at(kData_Obj_SifRpcPacketPool_t176), 0, 0x30u);
            put32(kData_Obj_SifRpcPacketPool_t176 + 0x14u, kPool);
            put32(kData_Obj_SifRpcPacketPool_t176 + 0x18u, 4u);
            put32(kData_Obj_SifRpcPacketPool_t176 + 0x24u, 6u);
            put32(kData_Obj_SifRpcPacketPool_t176 + 0x1cu, kIndexed);
            put32(kData_Obj_SifRpcPacketPool_t176 + 0x20u, 3u);
            put32(kData_Word_SifCmdData_t157, iopData);
            for (uint32_t i = 0; i < 0x40u; ++i)
                *at(kReply + i) = static_cast<uint8_t>(0x40u + i);
            const bool badFirst = c.retry;
            const uint32_t bad = 0xfff00000u;
            const uint32_t words[][2] = {{4u, kServerPc}, {8u, kReceived}, {0xcu, 0x20u}, {0x1cu, 0x00777000u},
                                         {0x20u, c.mode == 0u && badFirst ? bad : iopClient}, {0x24u, 0x80000009u},
                                         {0x28u, c.mode != 0u && badFirst ? bad : iopReply}, {0x2cu, c.replyBytes},
                                         {0x30u, c.mode}, {0x34u, c.flags}};
            for (const auto &w : words)
                put32(kRequest + w[0], w[1]);
            g_server = Server{};
            g_server.result = c.reply ? kReply : 0u;
            const uint32_t frame = kSp - 0x80u;
            uint64_t result = 99u;
            std::vector<Effect> effects;
            bool refused = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    for (unsigned r = 16u; r <= 20u; ++r)
                        set(ctx, r, 0x1111000000000000ull + r);
                    if (badFirst)
                        ::t176test::onWait(rt, [&] {
                            if (refused)
                                return;
                            refused = true;
                            if (c.mode != 0u)
                                put32(kRequest + 0x28u, iopReply);
                            else
                                put32(frame + 4u, iopClient); // the only descriptor
                        });
                    effects = world.record(
                        [&] { result = enter<&sceSifExecRequest>(kAddr_sceSifExecRequest, ctx, rt, {sx(kRequest)}); });
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp);
                    for (unsigned r = 16u; r <= 20u; ++r)
                        GA2T_CHECK(get(ctx, r) == 0x1111000000000000ull + r);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(refused == badFirst);
            GA2T_CHECK(g_server.calls == 1u && g_server.a0 == sx(0x80000009u) && g_server.a1 == kReceived &&
                       g_server.a2 == 0x20u && g_server.sp == frame - 0x10u);
            for (unsigned i = 0; i < 5u; ++i)
                GA2T_CHECK(g_server.saved[i] == 0x1111000000000000ull + 16u + i);
            GA2T_CHECK(g_server.saved[5] == kReturnTo);
            const uint32_t packet = c.packet;
            GA2T_CHECK(get32(packet + 0x20u) == 0x8000000au && get32(packet + 0x1cu) == 0x00777000u);
            GA2T_CHECK(get32(packet + 0x18u) == (c.mode != 0u ? 0x18181818u : 0u));
            GA2T_CHECK(get32(kData_Obj_SifRpcPacketPool_t176 + 0x24u) == c.index);
            const uint32_t bytes = c.reply ? c.replyBytes : 0u;
            uint8_t got[0x40] = {};
            GA2T_CHECK(world.runtime.readIopMemory(iopReply, got, sizeof(got)));
            for (uint32_t i = 0; i < 0x40u; ++i)
                GA2T_CHECK(got[i] == (i < bytes ? static_cast<uint8_t>(0x40u + i) : 0u));
            GA2T_CHECK(world.runtime.readIopMemory(c.mode != 0u ? iopData : iopClient, got, sizeof(got)));
            GA2T_CHECK(std::memcmp(got, at(packet), sizeof(got)) == 0);
            if (c.mode != 0u)
            {
                GA2T_CHECK((get32(packet) & 0xffu) == 0x40u && get32(packet + 8u) == 0x80000008u);
                GA2T_CHECK((get32(packet) >> 8) == bytes && get32(packet + 4u) == (bytes ? iopReply : 0u));
            }
            else
            {
                GA2T_CHECK(get32(packet + 0x10u) == 0u && get32(packet + 8u) == 0u);
                const uint32_t entry = frame + (bytes ? 0x10u : 0u);
                if (bytes)
                    GA2T_CHECK(get32(frame) == kReply && get32(frame + 4u) == iopReply && get32(frame + 8u) == bytes &&
                               get32(frame + 0xcu) == 0u);
                GA2T_CHECK(get32(entry) == packet && get32(entry + 4u) == iopClient && get32(entry + 8u) == 0x40u &&
                           get32(entry + 0xcu) == 0u);
            }
            const auto calls = syscalls(effects);
            GA2T_CHECK(!calls.empty() && result == calls.back().lo && result != 0u);
            GA2T_CHECK(!calls.empty() && (!badFirst || calls.size() >= 2u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176SifExec);

    // ---------------------------------------------------------------- C00638 / C04889
    int runW176Quat()
    {
        using namespace t176b;
        const int before = counters().failures;
        constexpr uint32_t kChannel = 0x00900000u, kKeys = 0x00900100u, kOut = 0x00900400u, kWant = 0x00900500u,
                           kFrom = 0x00900600u, kTo = 0x00900700u;
        constexpr uint32_t kStack = 0x01f00000u;
        constexpr uint64_t kRa = 0x1234567800401230ull;
        const uint16_t times[] = {60u, 120u, 180u, 300u, 600u};
        const float quats[5][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.5f, 0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f, 0.0f},
                                   {0.6f, 0.0f, 0.8f, 0.0f}, {0.0f, 0.28f, 0.0f, 0.96f}};
        const float samples[] = {0.25f, 1.0f, 1.25f, 2.0f, 2.25f, 3.0f, 3.5f, 5.0f, 8.0f, 10.0f, 11.0f};
        struct Disc
        {
            void (*fn)(gptr<float>, gptr<void>, gptr<void>, float);
            uint32_t entry, format, file, line, function, expression;
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t line = 0x253u;
#else
        const uint32_t line = 0x254u;
#endif
        const Disc bodies[] = {
            {&Common_CalcChannelQuat_C00638, kAddr_Common_CalcChannelQuat_C00638, kData_Str_CalcChannelQuatFormat_C00638,
             kData_Str_CalcChannelQuatFile_C00638, line, kData_Str_CalcChannelQuatFunction_C00638,
             kData_Str_CalcChannelQuatExpr_C00638},
            {&Axl_CalcChannelQuat_C04889, kAddr_Axl_CalcChannelQuat_C04889, kData_Str_CalcChannelQuatFormat_C04889,
             kData_Str_CalcChannelQuatFile_C04889, 0x736u, kData_Str_CalcChannelQuatFunction_C04889,
             kData_Str_CalcChannelQuatExpr_C04889}};
        const auto key = [&](uint32_t i, uint16_t flag) {
            const uint16_t head[2] = {flag, times[i]};
            std::memcpy(at(kKeys + i * 20u), head, 4u);
            std::memcpy(at(kKeys + i * 20u + 4u), quats[i], 16u);
        };
        const auto start = [&] {
            ::ga2test::installArena();
            R5900Context &ctx = ::ga2test::installContext();
            ctx.r[29] = _mm_cvtsi64_si128(kStack);
            ctx.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(kRa));
        };
        for (const Disc &body : bodies)
            for (const uint16_t count : {uint16_t(1), uint16_t(2), uint16_t(4), uint16_t(5)})
                for (const float t : samples)
                {
                    start();
                    for (uint32_t i = 0; i < 5u; ++i)
                        key(i, 0u);
                    const uint16_t channel[2] = {0x7777u, count};
                    std::memcpy(at(kChannel), channel, 4u);
                    std::memset(at(kOut), 0xcd, 0x40u);
                    std::memset(at(kWant), 0xcd, 0x40u);
                    // the key at or behind t, the last one when t is past all of them
                    uint32_t index = 0u;
                    if (count != 1u && t > static_cast<float>(times[0]) / 60.0f)
                        while (index + 1u < count && static_cast<float>(times[index]) / 60.0f < t)
                            ++index;
                    if (index == 0u)
                        for (uint32_t i = 0; i < 4u; ++i)
                            std::memcpy(at(kWant + 0x10u * i), &quats[0][i], 4u);
                    else
                    {
                        const float previous = static_cast<float>(times[index - 1u]) / 60.0f;
                        const float next = static_cast<float>(times[index]) / 60.0f;
                        std::memcpy(at(kFrom), quats[index - 1u], 16u);
                        std::memcpy(at(kTo), quats[index], 16u);
                        Axl_QuatSlerp_C04807(gptr<float>(kWant), gptr<float>(kFrom), gptr<float>(kTo),
                                             (t - previous) / (previous - next));
                    }
                    body.fn(gptr<float>(kOut), gptr<void>(kChannel), gptr<void>(kKeys), t);
                    GA2T_CHECK(std::memcmp(at(kOut), at(kWant), 0x40u) == 0);
                    GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kStack);
                    GA2T_CHECK(get64Frame(kStack - 0x10u) == kRa);
                }
        // a key whose flag is set ends the call in the assertion; the flag of the key before it does not count
        for (const Disc &body : bodies)
        {
            start();
            fp::Machine m;
            fp::wrStr(body.format, "A|%s|%d|%s|%s;");
            fp::wrStr(body.file, "file.c");
            fp::wrStr(body.function, "sample");
            fp::wrStr(body.expression, "FALSE");
            for (uint32_t i = 0; i < 5u; ++i)
                key(i, i == 2u ? 0x8000u : 0u);
            const uint16_t channel[2] = {0u, 5u};
            std::memcpy(at(kChannel), channel, 4u);
            std::memset(at(kOut), 0xcd, 0x40u);
            body.fn(gptr<float>(kOut), gptr<void>(kChannel), gptr<void>(kKeys), 2.5f);
            m.finish();
            GA2T_CHECK(m.out == "A|file.c|" + std::to_string(body.line) + "|sample|FALSE;");
            GA2T_CHECK((m.breaks == std::vector<uint32_t>{body.entry + 0x204u}));
            for (uint32_t i = 0; i < 0x10u; ++i)
                GA2T_CHECK(get32(kOut + 4u * i) == 0xcdcdcdcdu);
            m.clear();
            body.fn(gptr<float>(kOut), gptr<void>(kChannel), gptr<void>(kKeys), 4.0f);
            m.finish();
            GA2T_CHECK(m.out.empty() && m.breaks.empty() && get32(kOut) != 0xcdcdcdcdu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176Quat);

    // ---------------------------------------------------------------- C05370
    int runW176SliceData()
    {
        using namespace t176b;
        const int before = counters().failures;
        constexpr uint32_t kSlice = 0x00920000u, kImage = 0x00921000u, kEccAt = 0x00923000u, kDest = 0x00a10040u;
        const auto seedEcc = [] {
            for (uint32_t b = 0; b < 256u; ++b)
            {
                uint32_t entry = static_cast<uint32_t>(__builtin_parity(b)) << 7;
                for (uint32_t x = 0; x < 3u; ++x)
                {
                    uint32_t ones = 0u, zeros = 0u;
                    for (uint32_t k = 0; k < 8u; ++k)
                        ((k >> x) & 1u ? ones : zeros) |= 1u << k;
                    entry |= static_cast<uint32_t>(__builtin_parity(b & ones)) << (4u + x);
                    entry |= static_cast<uint32_t>(__builtin_parity(b & zeros)) << x;
                }
                *::ga2test::mem(kData_Table_C05367_t82 + b) = static_cast<uint8_t>(entry);
            }
        };
        struct Case
        {
            uint32_t bytes, slices, block;
            int32_t left;
            int flipData, flipEcc; // slice whose data / ECC gets one bit flipped
            int32_t result;
            uint32_t delivered;
        };
        const Case cases[] = {
            {128u, 3u, 66u, 306, -1, -1, 0, 306u},  {128u, 3u, 66u, 384, -1, -1, 0, 384u},
            {128u, 3u, 66u, 1, -1, -1, 0, 1u},      {144u, 2u, 74u, 200, -1, -1, 0, 200u},
            {256u, 2u, 132u, 300, -1, -1, 0, 300u}, {128u, 3u, 66u, 0, 0, -1, 0, 0u},
            {128u, 3u, 66u, -5, 0, -1, 0, 0u},      {128u, 3u, 66u, 306, 1, -1, -1, 128u},
            {128u, 3u, 66u, 306, -1, 0, -2, 0u},    {128u, 3u, 66u, 100, 1, -1, 0, 100u},
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            R5900Context &ctx = world.ctx;
            seedEcc();
            const uint32_t stride = c.bytes + c.bytes / 32u, total = stride * c.slices;
            const uint32_t blocks = total / c.block;
            GA2T_CHECK(blocks * c.block == total);
            std::vector<uint8_t> image(total), payload;
            for (uint32_t s = 0; s < c.slices; ++s)
            {
                uint8_t *const data = image.data() + s * stride;
                for (uint32_t i = 0; i < stride; ++i)
                    data[i] = static_cast<uint8_t>(i * 7u + s * 31u + 5u);
                std::memcpy(at(kImage), data, c.bytes);
                for (uint32_t n = 0; n < c.bytes / 128u; ++n)
                {
                    Sce_mceEncEcc_C05367(gptr<const uint8_t>(kImage + n * 128u), gptr<uint8_t>(kEccAt));
                    std::memcpy(data + c.bytes + 3u * n, at(kEccAt), 3u);
                }
                payload.insert(payload.end(), data, data + c.bytes);
                if (c.flipData == static_cast<int>(s))
                    data[9] ^= 4u;
                if (c.flipEcc == static_cast<int>(s))
                    data[c.bytes] ^= 2u;
            }
            std::memset(at(kData_Obj_MceSliceSource_t176), 0xee, 0x900u);
            for (uint32_t i = 0; i < blocks; ++i)
                std::memcpy(at(kData_Obj_MceSliceSource_t176 + ((i + 1u) << 8)), image.data() + i * c.block, c.block);
            std::memset(at(kData_Obj_MceSliceBuffer_t176), 0, total + 0x10u);
            std::memset(at(kDest - 0x10u), 0xcd, 0x300u);
            put32(kSlice + 8u, c.bytes);
            put32(kSlice + 0xcu, static_cast<uint32_t>(c.left));
            put32(kSlice + 0x10u, blocks + 1u);
            put32(kSlice + 0x14u, c.block);
            put32(kData_Word_MceSliceDestination_t176, kDest);
            const int32_t result = mceExtractSliceData(gptr<void>(kSlice));
            GA2T_CHECK(result == c.result);
            GA2T_CHECK(get32(kData_Word_MceSliceDestination_t176) == kDest + c.delivered);
            GA2T_CHECK(std::memcmp(at(kDest), payload.data(), c.delivered) == 0);
            for (uint32_t i = c.delivered; i < c.delivered + 0x20u; ++i)
                GA2T_CHECK(*at(kDest + i) == 0xcdu);
            GA2T_CHECK(*at(kDest - 1u) == 0xcdu);
            if (c.left <= 0 || (c.flipData < 0 && c.flipEcc < 0))
                GA2T_CHECK(std::memcmp(at(kData_Obj_MceSliceBuffer_t176), image.data(), total) == 0);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == 0x01f00000u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176SliceData);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------- C04473
    int runW176FreeTable()
    {
        using namespace t57env;
        const int before = counters().failures;
        struct Case
        {
            int32_t count;
            std::vector<unsigned> chains;
        };
        const Case cases[] = {{4, {2u, 0u, 3u, 1u}}, {3, {0u, 0u, 0u}}, {2, {0u, 2u}}, {0, {}}, {-3, {}}};
        for (const Case &c : cases)
        {
            Env57 env;
            const uint32_t table = allocate57(0x20u).addr, buckets = allocate57(0x40u).addr;
            put32(table + 4u, static_cast<uint32_t>(c.count));
            put32(table + 0xcu, buckets);
            std::vector<uint32_t> order;
            for (uint32_t b = 0; b < c.chains.size(); ++b)
            {
                std::vector<uint32_t> nodes;
                for (unsigned i = 0; i < c.chains[b]; ++i)
                    nodes.push_back(allocate57(0x30u).addr);
                for (size_t i = 0; i < nodes.size(); ++i)
                    put32(nodes[i] + 0xcu, i + 1 < nodes.size() ? nodes[i + 1] : 0u);
                put32(buckets + 4u * b, nodes.empty() ? 0u : nodes[0]);
                order.insert(order.end(), nodes.begin(), nodes.end());
            }
            order.push_back(buckets);
            order.push_back(table);
            put32(kData_Word_AsnFreeCount_t157, 100u);
            const std::vector<uint8_t> start = heapImage57();
            // reference: the frees one at a time, in the listing's order
            for (const uint32_t block : order)
                (void)Asn_FreeBlock_C04487(gptr<void>(block));
            const std::vector<uint8_t> expected = heapImage57();
            GA2T_CHECK(expected != start);
            std::memcpy(::t36test::mem(kData_Heap_Default - 0x100u), start.data(), 0x300u);
            std::memcpy(::t36test::mem(kBlock57), start.data() + 0x300u, kBlockSize57 + 0x40u);
            put32(kData_Word_AsnFreeCount_t157, 100u);
            const int32_t result = Asn_FreeHashTable_C04473(gptr<void>(table));
            const uint32_t frees = 100u + static_cast<uint32_t>(order.size());
            GA2T_CHECK(static_cast<uint32_t>(result) == frees && get32(kData_Word_AsnFreeCount_t157) == frees);
            GA2T_CHECK(heapImage57() == expected);
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176FreeTable);
#endif

    // ---------------------------------------------------------------- C04220
    int runW176LatchNode()
    {
        using namespace t176b;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00b00000u, kDesc = 0x00b00100u, kTable = 0x00b03000u, kObject = 0x00b04000u,
                           kNode = 0x00b05000u, link = kNode + 0x88u;
        constexpr uint64_t kState = 0x8877665544332211ull;
        struct Case
        {
            uint32_t bits, busy;
            const char *name;
            int32_t result;
            uint32_t after;
        };
        const Case cases[] = {
            {0xffffff01u, 0u, "Text8", 1, 0xffffff02u}, {0x00000003u, 0u, "Text8", 1, 0x00000002u},
            {0x00000001u, 1u, "Text8", 1, 0x00000002u}, {0x00000001u, 1u, "Other", 0, 0x00000001u},
            {0xfffffffeu, 0u, "Text8", 0, 0xfffffffeu},
        };
        for (const Case &c : cases)
        {
            ::ga2test::installArena();
            R5900Context &ctx = ::ga2test::installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01f00000);
            std::memset(at(kSelf), 0, 0x200u);
            std::memset(at(kObject), 0, 0x200u);
            std::memset(at(kNode), 0, 0x100u);
            put32(kSelf + 0x48u, c.bits);
            put32(kSelf + 0x58u, kDesc);
            put32(kSelf + 0x60u, c.busy);
            put32(kSelf + 0x64u, 0x64646464u);
            put32(kSelf + 0x70u, 0x70707070u);
            put32(kDesc, 8u);
            std::strcpy(reinterpret_cast<char *>(at(kDesc + 8u)), c.name);
            put32(kData_Ptr_NodeTable_C04209_t166, kTable);
            put32(kTable + 4u, kObject);
            put32(kObject + 0x78u, link);
            std::strcpy(reinterpret_cast<char *>(at(kNode)), "Text8");
            put32(link, kObject + 0x78u);
            ::ga2::store<uint64_t>(kData_AxlBss + 0x25c8u, kState);
            GA2T_CHECK(Game_LatchAdvNodeTime_C04220(gptr<void>(kSelf)) == c.result);
            GA2T_CHECK(get32(kSelf + 0x48u) == c.after);
            GA2T_CHECK(get32(kSelf + 0x68u) == (c.result ? 0x44332211u : 0u));
            GA2T_CHECK(get32(kSelf + 0x6cu) == (c.result ? 0x88776655u : 0u));
            GA2T_CHECK(get32(kSelf + 0x64u) == 0x64646464u && get32(kSelf + 0x70u) == 0x70707070u);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == 0x01f00000u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176LatchNode);
}
GA2_END_DISC_NS
