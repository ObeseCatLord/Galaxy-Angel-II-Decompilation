// t175, part A: _waitIpuIdle (C05306), WaitDma (C05128), sceSifCallRpc (C05875), the MPEG end code feed (C05026) and the two
// interrupt installers (C04565, C04579). See w_t169_support.h for what the fixture observes.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t169_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kCtrl = 0x10002010u, kBp = 0x10002020u;
        constexpr uint32_t kFormatter175 = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit175 = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        std::string g_printed175;

        void captureEmit175(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_printed175.push_back(static_cast<char>(get(*ctx, 6u) & 0xffu));
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedPrinter175(PS2Runtime &runtime)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter175 + 0x7ccu);
            runtime.registerFunction(kFormatter175 + 0x59cu, &captureEmit175);
            runtime.registerFunction(kFormatter175, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            runtime.registerFunction(kEmit175, &captureEmit175);
        }

        void testIpuIdle()
        {
            World world;
            constexpr uint32_t dec = 0x00600000u;
            const auto run = [&](const std::vector<Effect> &script, int32_t expected, uint32_t mode) {
                int32_t result = 12345;
                put32(dec + 0x82cu, 0x55u);
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                GA2T_CHECK(world.replay(script, [&] { result = Sce_WaitIpuIdle_C05306(gptr<void>(dec)); }));
                GA2T_CHECK(result == expected && get32(dec + 0x82cu) == mode);
            };
            // idle, or the error bit: v0 0x80000000 and the decoder is not touched
            for (const uint32_t ctrl : {0u, 0x00004000u, 0x80004000u, 0x7fffffffu, 0xffffffffu})
                run({L(kCtrl, ctrl)}, static_cast<int32_t>(0x80000000u), 0x55u);
            // busy: the wait runs (idle again on its own first read: it clears the mode word)
            run({L(kCtrl, 0x80000000u), L(kCtrl, 0x1234u)}, static_cast<int32_t>(0x80000000u), 0u);
            // busy in both, then the error bit: the wait's masked CTRL comes back
            run({L(kCtrl, 0x80000005u), L(kCtrl, 0x80000000u), L(kBp, 0u), L(kCtrl, 0x00004000u)}, 0x4000, 0u);
        }

        void testWaitDma()
        {
            constexpr uint32_t kChcr = 0x1000b000u, ch = 0x00600100u;
            {
                World world;
                const auto run = [&](const std::vector<Effect> &script) {
                    int32_t result = 9;
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    GA2T_CHECK(world.replay(script, [&] { result = Sce_WaitDma_C05128(gptr<uint32_t>(kChcr)); }));
                    GA2T_CHECK(result == 0);
                };
                run({L(kChcr, 0u)});
                run({L(kChcr, 0xfffffeffu)});
                run({L(kChcr, 0x100u), L(kChcr, 0u)});
                run({L(kChcr, 0x101u), L(kChcr, 0x145u), L(kChcr, 0x100u), L(kChcr, 0x45u)});
            }
            // a channel that never stops: after 0x1000000 turns one message, then sceDmaPause clears STR
            {
                World world;
                seedPrinter175(world.runtime);
                // a preempted back edge resumes through the function table
                world.runtime.registerFunction(kAddr_Sce_WaitDma_C05128, &::ga2::abi::callin<&Sce_WaitDma_C05128, 0u>);
                std::memcpy(mem(kData_Str_DmaTimeout_t175), "late\n", 6u);
                g_printed175.clear();
                put32(ch, 0x101u);
                uint64_t cycles = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        const uint64_t before = rt.eeScheduler().eeCycleCount();
                        (void)enter<&Sce_WaitDma_C05128>(kAddr_Sce_WaitDma_C05128, c, rt, {ch});
                        cycles = rt.eeScheduler().eeCycleCount() - before;
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(g_printed175 == std::string("late\n\0", 6u));
                GA2T_CHECK((get32(ch) & 0x100u) == 0u);
                // 0x1000000 back edges of 32 cycles before the message; the rest is the print and sceDmaPause
                GA2T_CHECK(cycles >= 0x1000000ull * 32u && cycles < 0x1000000ull * 32u + 0x1000u);
            }
        }

        // ------------------------------------------------------------------------------------------ sceSifCallRpc
        constexpr uint32_t kEntries = 0x00610000u, kClient = 0x00611000u, kSend = 0x00612000u, kReceive = 0x00613000u;
        constexpr uint32_t kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kBadIop = 0x7f000000u, kGp = 0x00345678u;

        struct RpcCase
        {
            uint32_t mode, slots, cmdBuffer;
            int64_t sendSize;
            uint64_t endFunction;
        };

        // one packet slot; returns the native's result
        int32_t callRpc(const RpcCase &c, World &world, bool refuseSemaphore, int &semaphoreSeen)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x100u);
            std::memset(mem(kClient), 0xee, 0x40u);
            std::memset(mem(kSend), 0x5a, 0x100u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, c.slots);
            put32(kData_Word_SifCmdData_t157, c.cmdBuffer);
            put32(kClient + 0x14u, kServer);
            put32(kClient + 0x24u, 0x11223344u);
            put32(kSp, 0xcafe0001u); // the ninth argument
            semaphoreSeen = -1;
            int32_t result = 99;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    set(ctx, 28u, kGp);
                    if (refuseSemaphore)
                        rt.setEeSyscallOverride(::ga2::g_arena, 64u, 0x0000f000u);
                    result = static_cast<int32_t>(enter<&sceSifCallRpc>(
                        kAddr_sceSifCallRpc, ctx, rt,
                        {kClient, 0x42u, c.mode, kSend, static_cast<uint64_t>(c.sendSize), kReceive, 0x80u, c.endFunction}));
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    // only reached while the caller waits
                    semaphoreSeen = static_cast<int32_t>(get32(kClient + 8u));
                    GA2T_CHECK(world.count(semaphoreSeen) == 0 && world.waiters(semaphoreSeen) == 1u);
                    rt.eeScheduler().signalSemaphore(semaphoreSeen, false);
                },
                2);
            return result;
        }

        bool hasDescriptor(uint32_t source, uint32_t destination, uint32_t size)
        {
            for (uint32_t a = kSp - 0x600u; a < kSp; a += 4u)
                if (get32(a) == source && get32(a + 4u) == destination && get32(a + 8u) == size && get32(a + 12u) == 0u)
                    return true;
            return false;
        }

        void checkFilled(const RpcCase &c)
        {
            const uint32_t packet = kEntries;
            GA2T_CHECK(get32(kClient) == packet && get32(kClient + 4u) == 8u && get32(kClient + 0x20u) == 0xcafe0001u);
            GA2T_CHECK(get32(kClient + 0x1cu) == static_cast<uint32_t>(c.endFunction) && get32(kClient + 0x18u) == kGp);
            GA2T_CHECK(get32(packet + 0x14u) == packet && get32(packet + 0x1cu) == kClient);
            GA2T_CHECK(get32(packet + 0x20u) == 0x42u && get32(packet + 0x24u) == static_cast<uint32_t>(c.sendSize));
            GA2T_CHECK(get32(packet + 0x28u) == kReceive && get32(packet + 0x2cu) == 0x80u);
            GA2T_CHECK(get32(packet + 0x34u) == 0x11223344u);
        }

        void testRpc()
        {
            int sema = 0;
            { // no free packet
                World world;
                const RpcCase c{0u, 0u, kCmdBuffer, 0x40, 0u};
                GA2T_CHECK(callRpc(c, world, false, sema) == -1);
                GA2T_CHECK(get32(kClient) == 0xeeeeeeeeu && sema == -1);
            }
            for (const uint32_t mode : {1u, 3u}) // no wait: sent
                for (const uint64_t endFunction : {0ull, 0x00123450ull})
                {
                    World world;
                    const RpcCase c{mode, 1u, kCmdBuffer, 0x40, endFunction};
                    GA2T_CHECK(callRpc(c, world, false, sema) == 0);
                    checkFilled(c);
                    GA2T_CHECK(get32(kEntries + 0x30u) == (endFunction != 0u ? 1u : 0u));
                    GA2T_CHECK(get32(kClient + 8u) == 0xffffffffu && sema == -1);
                    GA2T_CHECK(get32(kEntries + 8u) == 0x8000000au && (get32(kEntries) & 0xffu) == 0x40u);
                    GA2T_CHECK(hasDescriptor(kSend, kServer, 0x40u));
                    GA2T_CHECK((get32(kEntries + 0x10u) & 1u) == 1u); // still owned until the reply
                }
            { // no wait: the send fails, the packet is released
                World world;
                const RpcCase c{1u, 1u, kBadIop, 0x40, 0u};
                GA2T_CHECK(callRpc(c, world, false, sema) == -2);
                GA2T_CHECK((get32(kEntries + 0x10u) & 1u) == 0u && get32(kEntries + 0x18u) == 0u);
            }
            { // wait: sends, sleeps until the semaphore is signalled, deletes it
                World world;
                const RpcCase c{0u, 1u, kCmdBuffer, 0x40, 0x00123450ull};
                GA2T_CHECK(callRpc(c, world, false, sema) == 0);
                checkFilled(c);
                GA2T_CHECK(get32(kEntries + 0x30u) == 1u && sema > 0 && get32(kClient + 8u) == static_cast<uint32_t>(sema));
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(sema) == nullptr);
                GA2T_CHECK(hasDescriptor(kSend, kServer, 0x40u));
            }
            { // wait, mode bit 1, send fails: the semaphore is deleted and the packet released
                World world;
                const RpcCase c{2u, 1u, kBadIop, 0x40, 0u};
                GA2T_CHECK(callRpc(c, world, false, sema) == -2);
                const int id = static_cast<int32_t>(get32(kClient + 8u));
                GA2T_CHECK(id > 0 && sema == -1 && world.runtime.eeScheduler().semaphore(id) == nullptr);
                GA2T_CHECK((get32(kEntries + 0x10u) & 1u) == 0u && get32(kEntries + 0x30u) == 1u);
            }
            { // no semaphore
                World world;
                const RpcCase c{0u, 1u, kCmdBuffer, 0x40, 0u};
                GA2T_CHECK(callRpc(c, world, true, sema) == -3);
                GA2T_CHECK(static_cast<int32_t>(get32(kClient + 8u)) < 0 && (get32(kEntries + 0x10u) & 1u) == 0u);
                GA2T_CHECK(get32(kEntries + 0x30u) == 0u);
            }
        }

        void testSequenceEnd()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(kSp);
            for (const uint32_t state : {0u, 1u, 3u, 0xfffffffdu, 0x102u})
            {
                put32(kData_Obj_MpegState_t175, state);
                GA2T_CHECK(Game_AddSequenceEndInState2_C05026() == static_cast<int32_t>(state));
            }
            World world;
            constexpr uint32_t work = 0x00620000u;
            std::memset(mem(work), 0, 0x1400u);
            put32(kData_Obj_MpegState_t175, 2u);
            put32(kData_Obj_MpegState_t175 + 8u + 0x40u, work);
            int32_t result = 0;
            world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
            const std::vector<Effect> effects = world.record([&] { result = Game_AddSequenceEndInState2_C05026(); });
            GA2T_CHECK(result == 1);
            // one DMA tag of one quadword (4 bytes rounded up to 16) that points at the end code
            const uint32_t tag = (work + 0x118fu) & 0xfffffff0u;
            GA2T_CHECK(get32(tag) == 1u && get32(tag + 4u) == kData_Str_SequenceEnd_t175);
            bool started = false;
            for (const Effect &e : effects)
                started = started || (e.kind == Effect::Store && e.addr == 0x1000b400u && e.lo == 0x105u);
            GA2T_CHECK(started);
        }

        void testTimerInterrupt()
        {
            constexpr uint32_t self = 0x00630000u, second = 0x10000020u;
            World world;
            auto &scheduler = world.runtime.eeScheduler();
            for (const uint32_t mode : {0x10000010u, 0x10000810u})
            {
                put32(self, mode);
                put32(self + 4u, second);
                put32(self + 0x10u, 5u);
                put32(self + 0x14u, 6u);
                put32(self + 0x18u, 0xffffffffu);
                const auto run = [&](uint32_t value, uint64_t enable, uint64_t count, uint32_t stored) {
                    uint32_t result = 0u;
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    const std::vector<Effect> effects = world.record([&] {
                        result = Common_StartTimerInterrupt_C04565(gptr<void>(self), value, static_cast<int64_t>(enable), count);
                    });
                    std::vector<Effect> stores;
                    for (const Effect &e : effects)
                        if (e.kind == Effect::Store)
                            stores.push_back(e);
                    GA2T_CHECK(stores.size() == 3u && stores[0].addr == mode && stores[1].addr == second && stores[1].lo == 0u);
                    GA2T_CHECK(stores.size() == 3u && (stores[0].lo & 0x80u) == 0u && (stores[0].lo & 0xc00u) == 0xc00u);
                    GA2T_CHECK(stores.size() == 3u && stores[2].addr == mode && stores[2].lo == stored);
                    GA2T_CHECK(result == (stored | 0x80u));
                    GA2T_CHECK(get32(self + 0x10u) == 0u && get32(self + 0x14u) == 0u);
                };
                run(0x3u, 0u, 0u, 0x3u); // disabled, no handler
                GA2T_CHECK(get32(self + 0x18u) == 0xffffffffu);
                run(0x3u, 0x100000000ull, 0u, 0xa03u); // the whole register is tested
                const int id = static_cast<int32_t>(get32(self + 0x18u));
                GA2T_CHECK(id >= 0);
                run(0x5u, 1u, 0x100000000ull, 0xa85u); // installed once
                GA2T_CHECK(static_cast<int32_t>(get32(self + 0x18u)) == id);
                run(0x41u, 0u, 1u, 0xc1u); // removed
                GA2T_CHECK(get32(self + 0x18u) == 0xffffffffu);
            }
            (void)scheduler;
        }

        void testInstallHandlers()
        {
            World world;
            const uint32_t state = kData_Obj_VideoIntrState_t175;
            put32(state + 0x80u, 0xffffffffu);
            put32(state + 0x84u, 0xffffffffu);
            world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
            GsPutIMR(0xff00u);
            int32_t result = -5;
            std::vector<Effect> effects = world.record([&] { result = Common_InstallDmacAndGsHandlers_C04579(); });
            GA2T_CHECK(static_cast<int32_t>(get32(state + 0x80u)) >= 0 && static_cast<int32_t>(get32(state + 0x84u)) >= 0);
            GA2T_CHECK(GsGetIMR() == 0xfd00u);
            unsigned acks = 0u;
            for (const Effect &e : effects)
                if (e.kind == Effect::Store && e.addr == 0x1000e010u && e.lo == 2u)
                    ++acks;
            GA2T_CHECK(acks == 1u && result >= 0);
            // both installed: the stored GS id comes back and nothing is touched
            put32(state + 0x80u, 0u);
            put32(state + 0x84u, 7u);
            GsPutIMR(0xff00u);
            effects = world.record([&] { result = Common_InstallDmacAndGsHandlers_C04579(); });
            GA2T_CHECK(result == 7 && GsGetIMR() == 0xff00u && get32(state + 0x80u) == 0u);
            for (const Effect &e : effects)
                GA2T_CHECK(e.kind != Effect::Store);
        }
    }

    int runW175A()
    {
        const int before = counters().failures;
        testIpuIdle();
        testWaitDma();
        testRpc();
        testSequenceEnd();
        testTimerInterrupt();
        testInstallHandlers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW175A);
}
GA2_END_DISC_NS
