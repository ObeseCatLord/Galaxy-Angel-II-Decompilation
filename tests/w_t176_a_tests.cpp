// t176: the DMA and IPU functions: _waitIpuIdle (C05327), sceIpuStopDMA (C05337), sceIpuRestartDMA (C05338), _clearEach
// (C05242), WatchDma (C05129) and _doCSC2 (C05274). See w_t169_support.h for what the fixture observes.
#include "ga2/data_addr_wave_t176.h"
#include "w_t169_support.h"
#include "w_t176_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kEnv = 0x00601000u;
        constexpr uint32_t kCtrl = 0x10002010u, kBp = 0x10002020u, kCmd = 0x10002000u;
        constexpr uint32_t kEnR = 0x1000f520u, kEnW = 0x1000f590u;

        // The accesses of one setD3_CHCR / setD4_CHCR call: D_ENABLER, then the write between a suspend and a resume.
        void chcr(std::vector<Effect> &s, uint32_t channel, uint32_t value)
        {
            append(s, {L(kEnR, 0x1201u), S(kEnW, 0x11201u), S(channel, value), L(kEnR, 0x13201u), S(kEnW, 0x3201u)});
        }
        void reset(World &world, uint32_t status)
        {
            world.ctx.cop0_status = status;
            world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
        }

        uint32_t g_formatterCalls = 0;
        uint32_t g_formatterFormat = 0;
        std::function<void()> g_onPrint;
        void formatter176(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_formatterCalls;
            g_formatterFormat = static_cast<uint32_t>(get(*ctx, 7u));
            if (g_onPrint)
                g_onPrint();
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        constexpr uint32_t kCallbackPc = 0x002bfb00u, kOwner = 0x00610000u, kTable = 0x00611000u;
        struct Csc
        {
            unsigned calls = 0;
            std::vector<uint32_t> events;
            uint32_t message = 0, id = 0;
            uint64_t owner = 0;
            // what the first callback leaves in the work block
            bool deliver = false, error = false;
            uint32_t seenDestination = 0, seenBlocks = 0, seenExpected = 0, seenTaken = 1, seenError = 1;
            World *world = nullptr;
        };
        Csc g_csc;
        void cscCallback(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t id = static_cast<uint32_t>(get(*ctx, 5u));
            g_csc.events.push_back(get32(id));
            g_csc.owner = get(*ctx, 4u);
            if (g_csc.calls++ == 0u)
            {
                g_csc.id = id;
                g_csc.seenTaken = get32(id + 0x20u);
                g_csc.seenError = get32(id + 0x24u);
                g_csc.seenBlocks = get32(id + 0x28u);
                g_csc.seenDestination = get32(id + 0x2cu);
                g_csc.seenExpected = get32(id + 0x30u);
                if (g_csc.deliver)
                    put32(id + 0x20u, g_csc.seenExpected);
                if (g_csc.error)
                    put32(id + 0x24u, 1u);
                g_csc.world->setReg(kCtrl, 0x40000000u); // the conversion command ends with the reset
            }
            else
                g_csc.message = get32(id + 4u);
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }

    // ---------------------------------------------------------------- C05327
    int runW176WaitIpu()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        // not busy, or busy with an error: the wait is not entered
        for (const uint32_t ctrl : {0u, 0x00004000u, 0x80004000u, 0x7fffbfffu, 0xffffffffu})
        {
            reset(world, 0x00010001u);
            put32(kObj + 0x82cu, 7u);
            int32_t result = 0;
            GA2T_CHECK(world.replay({L(kCtrl, ctrl)}, [&] { result = _waitIpuIdle(gptr<void>(kObj)); }));
            GA2T_CHECK(result == static_cast<int32_t>(0x80000000u) && get32(kObj + 0x82cu) == 7u);
        }
        // busy: _sceMpegWaitIpuIdle(dec) reads CTRL, IPU_BP and CTRL again and returns the masked value
        for (const uint32_t ctrl : {0x80000000u, 0xffffbfffu})
        {
            reset(world, 0x00010001u);
            put32(kObj + 0x82cu, 7u);
            int32_t result = 0;
            GA2T_CHECK(world.replay({L(kCtrl, ctrl), L(kCtrl, 0x80000000u), L(kBp, 0u), L(kCtrl, 0x00004000u)},
                                    [&] { result = _waitIpuIdle(gptr<void>(kObj)); }));
            GA2T_CHECK(result == 0x4000 && get32(kObj + 0x82cu) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176WaitIpu);

    // ---------------------------------------------------------------- C05337 / C05338
    int runW176StopRestart()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        for (const uint32_t busy : {0u, 3u})
        {
            reset(world, 0x00010001u);
            for (uint32_t i = 0; i < 10u; ++i)
                put32(kEnv + 4u * i, 0xeeeeeeeeu);
            std::vector<Effect> s;
            chcr(s, 0x1000b400u, 1u);
            append(s, {L(0x1000b410u, 0x11u), L(0x1000b430u, 0x22u), L(0x1000b420u, 0x33u), L(0x1000b400u, 0x44u)});
            s.insert(s.end(), busy, L(kCtrl, 0x80000010u));
            s.push_back(L(kCtrl, 0x8000000fu)); // only the IFC field matters
            chcr(s, 0x1000b000u, 0u);
            append(s, {L(0x1000b010u, 0x55u), L(0x1000b020u, 0x66u), L(0x1000b000u, 0x77u), L(kBp, 0x88u), L(kCtrl, 0x99u)});
            int32_t result = 0;
            GA2T_CHECK(world.replay(s, [&] { result = sceIpuStopDMA(gptr<void>(kEnv)); }));
            const uint32_t want[] = {0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u, 0x77u, 0x88u, 0x99u, 0xeeeeeeeeu};
            GA2T_CHECK(result == 0x99);
            for (uint32_t i = 0; i < 10u; ++i)
                GA2T_CHECK(get32(kEnv + 4u * i) == want[i]);
        }

        struct Case
        {
            uint32_t madr, tadr, qwc, chcr, outMadr, outQwc, outChcr, bp;
        };
        const Case cases[] = {
            // bp: BP 0x7a, IFC 5, FP 2 (7 quadwords back), junk in the other bits
            {0x00200100u, 0x00300000u, 0x20u, 0x005u, 0x00400000u, 0x30u, 0x001u, 0xfffcf5fau},
            {0x00200100u, 0x00300000u, 0x20u, 0x005u, 0u, 0x30u, 0x001u, 0x0002057au},
            {0x00200100u, 0x00300000u, 0x20u, 0x005u, 0x00400000u, 0u, 0x001u, 0x0002057au},
            {0x00000070u, 0x00300000u, 0x20u, 0x005u, 0u, 0u, 0u, 0x0002057au},        // MADR becomes 0
            {0x00200100u, 0x00300000u, 0xfffffff9u, 0x005u, 0u, 0u, 0u, 0x0002057au}, // QWC becomes 0
            {0u, 0x00300000u, 0u, 0x005u, 0u, 0u, 0u, 0u},                             // nothing saved
            {0x00000010u, 0x00300000u, 1u, 0x100u, 0u, 0u, 0u, 0x00030f7fu},           // MADR wraps below zero
        };
        for (const Case &c : cases)
            for (const uint32_t status : {0x00010001u, 0x00000001u})
                for (const uint32_t busy : {0u, 2u})
                {
                    reset(world, status);
                    const uint32_t words[] = {c.madr, c.tadr, c.qwc, c.chcr, c.outMadr, c.outQwc, c.outChcr, c.bp};
                    for (uint32_t i = 0; i < 8u; ++i)
                        put32(kEnv + 4u * i, words[i]);
                    const uint32_t ifc = (c.bp / 0x100u) % 16u, fp = (c.bp / 0x10000u) % 4u;
                    const uint32_t qwc = c.qwc + ifc + fp, madr = c.madr - (ifc + fp) * 16u;
                    std::vector<Effect> s;
                    if (c.outMadr != 0u && c.outQwc != 0u)
                    {
                        append(s, {S(0x1000b010u, c.outMadr), S(0x1000b020u, c.outQwc)});
                        chcr(s, 0x1000b000u, c.outChcr | 0x100u);
                    }
                    s.insert(s.end(), busy, L(kCtrl, 0x80000000u));
                    s.push_back(L(kCtrl, 0x1234u));
                    s.push_back(S(kCmd, c.bp % 0x80u));
                    s.insert(s.end(), busy, L(kCtrl, 0xffffffffu));
                    s.push_back(L(kCtrl, 0x7000000fu));
                    const bool restart = madr != 0u && qwc != 0u;
                    if (restart)
                    {
                        append(s, {S(0x1000b410u, madr), S(0x1000b430u, c.tadr), S(0x1000b420u, qwc)});
                        chcr(s, 0x1000b400u, c.chcr | 0x100u);
                    }
                    int32_t result = -5;
                    GA2T_CHECK(world.replay(s, [&] { result = sceIpuRestartDMA(gptr<void>(kEnv)); }));
                    // setD4_CHCR's v0 is EIntr's (0: interrupts were off) after DIntr found them on, else DIntr's 0
                    GA2T_CHECK(result == (restart ? 0 : 0x7000000f));
                    GA2T_CHECK(world.ctx.cop0_status == status);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176StopRestart);

    // ---------------------------------------------------------------- C05242
    int runW176ClearEach()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        for (const uint32_t status : {0x00010001u, 0x00000001u})
            for (const uint32_t busy : {0u, 2u})
            {
                reset(world, status);
                put32(kObj + 0x828u, 0x55u);
                put32(kObj + 0x1c0u, 0x66u);
                std::vector<Effect> s{L(kEnR, 0x1201u), S(kEnW, 0x11201u), S(0x1000b000u, 0u), S(0x1000b400u, 0u),
                                      S(0x1000d400u, 0u), L(kEnR, 0x13201u), S(kEnW, 0x3201u), S(0x1000b020u, 0u),
                                      S(0x1000b420u, 0u), S(0x1000d420u, 0u), S(kCtrl, 0x40000000u)};
                s.insert(s.end(), busy, L(kCtrl, 0x80000000u));
                s.push_back(L(kCtrl, 0u));
                int32_t result = 9;
                GA2T_CHECK(world.replay(s, [&] { result = _clearEach(gptr<void>(kObj)); }));
                GA2T_CHECK(result == 0 && get32(kObj + 0x828u) == 1u && get32(kObj + 0x1c0u) == 0u);
                GA2T_CHECK(world.ctx.cop0_status == status);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176ClearEach);

    // ---------------------------------------------------------------- C05129
    int runW176WatchDma()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatter176);
        constexpr uint32_t kChannel = 0x1000b400u, kMadr = kChannel + 0x10u;
        const auto run = [&](const std::vector<Effect> &s, uint64_t address, uint64_t limit) {
            reset(world, 0x00010001u);
            g_formatterCalls = 0u;
            int32_t result = 9;
            GA2T_CHECK(world.replay(s, [&] { result = WatchDma(gptr<uint32_t>(kChannel), address, limit); }));
            GA2T_CHECK(result == 0 && world.ctx.cop0_status == 0x00010001u);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(world.ctx.r[29])) == kSp);
        };
        // already there: equal, above, and a word with bit 31 set (sign-extended, then unsigned)
        run({L(kMadr, 0x1000u)}, 0x1000u, 1u);
        run({L(kMadr, 0x1001u)}, 0x1000u, 1u);
        run({L(kMadr, 0x80000000u)}, 0x1000u, 1u);
        GA2T_CHECK(g_formatterCalls == 0u);
        // the whole address register counts: 5 is below 2^32
        run({L(kMadr, 5u), L(kMadr, 0x80000000u)}, 0x100000000ull, 0u);
        GA2T_CHECK(g_formatterCalls == 0u);
        // limit 0 is 0x1000000 turns: nothing printed in a short wait
        run({L(kMadr, 0u), L(kMadr, 0u), L(kMadr, 0u), L(kMadr, 0u), L(kMadr, 0x1000u)}, 0x1000u, 0u);
        GA2T_CHECK(g_formatterCalls == 0u);

        // one print and pause per turn once the limit is used up; `quiet` further reads come first
        const struct
        {
            uint64_t limit;
            uint32_t quiet, printed;
        } cases[] = {{3u, 3u, 2u}, {0x100000002ull, 2u, 1u}, {0x100000000ull, 0u, 3u}, {1u, 1u, 2u}};
        for (const auto &c : cases)
        {
            std::vector<Effect> s{L(kMadr, 0u)};
            for (uint32_t i = 0; i < c.quiet; ++i)
                s.push_back(L(kMadr, 0u));
            for (uint32_t i = 0; i < c.printed; ++i)
            {
                // sceDmaPause; the second time the controller is already suspended
                s.push_back(L(kEnR, i ? 0x10000u : 0x1u));
                if (!i)
                    s.push_back(S(kEnW, 0x10001u));
                append(s, {L(0x1000e000u, 0u), L(kChannel, 0x105u), S(kChannel, 0x005u), S(kEnW, i ? 0x10000u : 0x1u)});
                s.push_back(L(kMadr, i + 1u == c.printed ? 0x1000u : 0u));
            }
            g_formatterFormat = 0u;
            run(s, 0x1000u, c.limit);
            GA2T_CHECK(g_formatterCalls == c.printed);
            GA2T_CHECK(g_formatterFormat == kData_Str_DmaSyncTimeout_t176);
        }
        // a negative limit word is used up at once
        {
            std::vector<Effect> s{L(kMadr, 0u), L(kEnR, 0x10000u), L(0x1000e000u, 0u), L(kChannel, 0u), S(kChannel, 0u),
                                  S(kEnW, 0x10000u), L(kMadr, 0x1000u)};
            run(s, 0x1000u, 0xffffffffull);
            GA2T_CHECK(g_formatterCalls == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176WatchDma);

    // ---------------------------------------------------------------- C05274
    int runW176DoCsc()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t destination;
            int32_t blocks;
            uint32_t expected; // interrupts
            bool deliver, error, late;
            uint32_t status;
        };
        const Case cases[] = {
            {0xf1234560u, 0x803, 3u, true, false, false, 0x00010001u},
            {0x01234560u, 0x3fe, 1u, true, false, false, 0x00000001u},
            {0x0ff80000u, 0x3ff, 2u, true, true, false, 0x00010001u},
            {0x01000000u, -0x400, 0u, false, false, false, 0x00010001u}, // nothing to wait for
            {0x01000000u, 0x7fe, 3u, false, false, true, 0x00010001u},   // the handler reports after the flag was read
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            world.runtime.registerFunction(kCallbackPc, &cscCallback);
            world.runtime.registerFunction(kAddr__doCSC2, &::ga2::abi::callin<&_doCSC2, 0u>);
            constexpr uint64_t kMpeg = 0x0000000500600000ull;
            put32(kObj + 0x868u, kOwner);
            put32(kObj + 0xcu, 1u);
            put32(kOwner + 0x40u, kTable);
            put32(kTable + 0xcu, kCallbackPc); // event 0, the error message
            put32(kTable + 0x10u, 0x1000u);
            put32(kTable + 4u * 12u + 0xcu, kCallbackPc); // event 4
            put32(kTable + 4u * 12u + 0x10u, 0x1004u);
            g_csc = Csc{};
            g_csc.deliver = c.deliver;
            g_csc.error = c.error;
            g_csc.world = &world;
            std::vector<Effect> effects;
            uint64_t result = 99u;
            unsigned seenBeforeLate = 0u;
            constexpr uint32_t handlerCycles = 37u;
            uint64_t liveAtCheckpoint = 0u;
            world.ctx.cop0_status = c.status;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    ctx.cop0_status = c.status;
                    if (c.late)
                        ::t176test::onWait(rt, [&] {
                            if (g_csc.calls != 1u || seenBeforeLate != 0u)
                                return;
                            seenBeforeLate = g_csc.calls;
                            liveAtCheckpoint = ::ga2::g_env.liveCycles;
                            rt.eeScheduler().accountCycles(handlerCycles);
                            put32(g_csc.id + 0x24u, 1u);
                            put32(g_csc.id + 0x20u, c.expected);
                        });
                    effects = world.record(
                        [&] { result = enter<&_doCSC2>(kAddr__doCSC2, ctx, rt, {kMpeg, c.destination, sx(static_cast<uint32_t>(c.blocks))}); });
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp);
                    GA2T_CHECK(ctx.cop0_status == c.status);
                },
                [](R5900Context &, PS2Runtime &) {});
            const uint32_t frame = kSp - 0x80u;
            GA2T_CHECK(g_csc.calls == (c.error ? 2u : 1u));
            GA2T_CHECK(!g_csc.events.empty() && g_csc.events[0] == 4u && g_csc.owner == kOwner && g_csc.id == frame);
            if (c.error)
                GA2T_CHECK(g_csc.events.back() == 0u && g_csc.message == kData_Str_CscHandlerError_t176);
            if (c.late)
            {
                GA2T_CHECK(seenBeforeLate == 1u && get32(frame + 0x20u) == c.expected);
#ifndef runNative
                GA2T_CHECK(::ga2::abi::g_lastLiveCycles == liveAtCheckpoint + handlerCycles);
#endif
            }
            GA2T_CHECK(g_csc.seenTaken == 0u && g_csc.seenError == 0u);
            GA2T_CHECK(g_csc.seenBlocks == static_cast<uint32_t>(c.blocks) && g_csc.seenExpected == c.expected);
            GA2T_CHECK(g_csc.seenDestination == ((c.destination + 0x000ffc00u) & 0x0fffffffu));

            // the registers, in order
            std::vector<Effect> calls;
            for (const Effect &e : effects)
                if (e.kind == Effect::Syscall)
                    calls.push_back(e);
            GA2T_CHECK(calls.size() == 4u);
            if (calls.size() == 4u)
            {
                GA2T_CHECK(calls[0].addr == 0x12u && calls[0].args[0] == 3u && calls[0].args[1] == kAddr__ch3dmaCSC &&
                           calls[0].args[2] == 0u && calls[0].args[3] == frame + 0x20u);
                GA2T_CHECK(calls[1].addr == 0x16u && calls[1].args[0] == 3u);
                GA2T_CHECK(calls[2].addr == 0x17u && calls[2].args[0] == 3u);
                GA2T_CHECK(calls[3].addr == 0x13u && calls[3].args[0] == 3u && calls[3].args[1] == calls[0].lo);
                GA2T_CHECK(result == calls[3].lo);
            }
            GA2T_CHECK(sameAccesses(effects, {L(kCtrl, 0u), S(0x1000e010u, 8u), S(0x1000b010u, c.destination & 0x0fffffffu),
                                              S(0x1000b020u, 0xffc0u), S(0x1000b000u, 0x100u), S(kCmd, 0x700003ffu),
                                              L(kCtrl, 0u)}));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW176DoCsc);
}
GA2_END_DISC_NS
