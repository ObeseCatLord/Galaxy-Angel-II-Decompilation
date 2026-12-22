// t169: _cpr8 (C05269), sceIpuInit (C05341), _clearOnce (C05239) and _sceMpegWaitIpuIdle (C05301). See w_t169_support.h
// for what the fixture observes.
#include "ga2/data_addr_wave_t169.h"
#include "ga2/data_addr_wave_t91.h"
#include "w_t169_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kDec = 0x00600000u, kRequest = 0x00601000u;
        struct Picture
        {
            uint32_t format, width, step, rows, columns, source, destination;
        };
        void writePicture(const Picture &p)
        {
            put32(kRequest, p.source);
            put32(kRequest + 0xcu, p.rows);
            put32(kRequest + 0x10u, p.columns);
            put32(kDec + 0xecu, p.destination);
            put32(kDec + 0xf4u, p.width);
            put32(kDec + 0xf8u, p.step);
            put32(kDec + 0x184u, p.format);
        }
        struct Copy
        {
            uint32_t from, to;
        };
        struct Plan
        {
            uint32_t passes, block, stride;
            std::vector<Copy> copies;
        };
        Plan plan(const Picture &p)
        {
            Plan m{};
            const int32_t width = static_cast<int32_t>(p.width), columns = static_cast<int32_t>(p.columns);
            const bool two = p.format != 3u && width != 0;
            m.passes = two ? 2u : 1u;
            m.block = static_cast<uint32_t>(two ? (columns >> 1) * 0x180 : columns * 0x180);
            m.stride = two ? static_cast<uint32_t>((width >> 4) * 0xc0)
                           : width != 0 ? static_cast<uint32_t>((width >> 4) * 0x180) : m.block;
            uint32_t from = p.source & 0x0fffffffu;
            for (uint32_t pass = 0; pass < m.passes; ++pass)
            {
                uint32_t to = (p.destination & 0x0fffffffu) + pass * p.step * 0xc0u;
                for (int32_t row = 0; row < static_cast<int32_t>(p.rows); ++row)
                {
                    m.copies.push_back({from, to});
                    from += m.block;
                    to += m.stride;
                }
            }
            return m;
        }
    }

    // ---------------------------------------------------------------- C05269
    int runW169Cpr8()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        const Picture pictures[] = {
            {3u, 0u, 7u, 2u, 3u, 0x00200000u, 0x00400000u},
            {3u, 0x80u, 7u, 3u, 2u, 0x30200000u, 0x20400000u},
            {0u, 0u, 9u, 2u, 3u, 0x00200000u, 0x00400000u},
            {1u, 0x87u, 0x100u, 3u, 5u, 0x00200000u, 0x00400000u},
            {2u, 0xfffffff0u, 0xffffffffu, 2u, 4u, 0x00200000u, 0x00400000u}, // negative width and step
            {3u, 0x40u, 1u, 0u, 3u, 0x00200000u, 0x00400000u},               // no rows
            {0u, 0x40u, 1u, 0xffffffffu, 2u, 0x00200000u, 0x00400000u},      // negative rows, two passes
            {3u, 0u, 5u, 1u, 0xfffffffeu, 0x00200000u, 0x00400000u},         // negative columns
        };
        for (const Picture &p : pictures)
            for (const uint32_t status : {0x00010001u, 0x00000001u})
                for (const unsigned busy : {0u, 2u})
                {
                    writePicture(p);
                    const Plan m = plan(p);
                    const uint32_t qwc = static_cast<uint32_t>(static_cast<int32_t>(m.block) >> 4);
                    std::vector<Effect> script;
                    for (const Copy &c : m.copies)
                    {
                        append(script, {S(0x1000d480u, 0u), S(0x1000d410u, c.from), S(0x1000d420u, qwc), S(0x1000d400u, 0x101u)});
                        script.insert(script.end(), busy, L(0x1000d400u, 0x101u));
                        script.push_back(L(0x1000d400u, 0x001u));
                        append(script, {S(0x1000d080u, 0u), S(0x1000d010u, c.to), S(0x1000d020u, qwc), S(0x1000d000u, 0x100u)});
                        script.insert(script.end(), busy, L(0x1000d000u, 0xffffffffu));
                        script.push_back(L(0x1000d000u, 0xfffffeffu));
                        script.insert(script.end(), busy, L(0x1000d020u, 1u));
                        script.push_back(L(0x1000d020u, 0u));
                    }
                    world.ctx.cop0_status = status;
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    int32_t result = -5;
                    GA2T_CHECK(world.replay(script, [&] { result = _cpr8(gptr<void>(kDec), gptr<void>(kRequest)); }));
                    GA2T_CHECK(result == static_cast<int32_t>(p.step) && world.ctx.cop0_status == status);
                    const uint32_t sp = kSp - 0xb0u;
                    GA2T_CHECK(get32(sp) == kDec && get32(sp + 4u) == m.passes);
                    GA2T_CHECK(get32(sp + 8u) == (p.destination & 0x0fffffffu) + m.passes * p.step * 0xc0u);
                }
        // live: the planes really move through the scratchpad
        const Picture moves[] = {
            {3u, 0u, 7u, 3u, 3u, 0x00200000u, 0x00400000u},
            {1u, 0x100u, 0x200u, 2u, 6u, 0x00200000u, 0x00400000u},
        };
        for (const Picture &p : moves)
        {
            writePicture(p);
            const Plan m = plan(p);
            for (uint32_t i = 0; i < 0x6000u; ++i)
                *mem(0x00200000u + i) = static_cast<uint8_t>(i * 7u + (i >> 8));
            std::memset(mem(0x00400000u), 0xee, 0x30000u);
            std::vector<uint8_t> expected(0x30000u, 0xee);
            for (const Copy &c : m.copies)
                std::memcpy(expected.data() + (c.to - 0x00400000u), mem(c.from), m.block);
            world.ctx.cop0_status = 0x00010001u;
            (void)_cpr8(gptr<void>(kDec), gptr<void>(kRequest));
            GA2T_CHECK(std::memcmp(expected.data(), mem(0x00400000u), expected.size()) == 0);
            GA2T_CHECK(world.reg(0x1000d420u) == 0u && world.reg(0x1000d020u) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169Cpr8);

    // ---------------------------------------------------------------- C05341
    int runW169IpuInit()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        constexpr uint32_t table = kData_Obj_IpuInitTables_t169;
        for (uint32_t i = 0; i < 0x70u; ++i)
            *mem(table + i) = static_cast<uint8_t>(i + 1u);
        const auto quad = [&](uint32_t offset) {
            uint64_t lo, hi;
            std::memcpy(&lo, mem(table + offset), 8);
            std::memcpy(&hi, mem(table + offset + 8u), 8);
            return S128(0x10007010u, lo, hi);
        };
        // busy[n]: how often the n-th wait reads busy before idle
        const auto script = [&](const std::array<unsigned, 8> &busy, uint32_t idle) {
            std::vector<Effect> s{L(0x1000f520u, 0u), S(0x1000f590u, 0x10000u), S(0x1000b400u, 1u), L(0x1000f520u, 0x10000u),
                                  S(0x1000f590u, 0u)};
            const auto wait = [&](unsigned n) {
                s.insert(s.end(), busy[n], L(0x10002010u, 0x80000000u + n));
                s.push_back(L(0x10002010u, idle + n));
            };
            s.push_back(S(0x10002010u, 0x40000000u));
            wait(0);
            s.push_back(S(0x10002000u, 0u));
            wait(1);
            for (const uint32_t offset : {0x00u, 0x10u, 0x20u, 0x30u, 0x40u, 0x40u, 0x40u, 0x40u})
                s.push_back(quad(offset));
            s.push_back(S(0x10002000u, 0x50000000u));
            wait(2);
            s.push_back(S(0x10002000u, 0x58000000u));
            wait(3);
            s.push_back(quad(0x50u));
            s.push_back(quad(0x60u));
            s.push_back(S(0x10002000u, 0x60000000u));
            wait(4);
            s.push_back(S(0x10002000u, 0x90000000u));
            wait(5);
            s.push_back(S(0x10002010u, 0x40000000u));
            wait(6);
            s.push_back(S(0x10002000u, 0u));
            wait(7);
            return s;
        };
        std::vector<std::array<unsigned, 8>> patterns{{0, 0, 0, 0, 0, 0, 0, 0}, {3, 3, 3, 3, 3, 3, 3, 3}};
        for (unsigned n = 0; n < 8u; ++n)
        {
            std::array<unsigned, 8> one{};
            one[n] = 2u;
            patterns.push_back(one);
        }
        for (const auto &busy : patterns)
        {
            int32_t result = -5;
            GA2T_CHECK(world.replay(script(busy, 0x00001230u), [&] { result = sceIpuInit(); }));
            GA2T_CHECK(result == 0x1237);
        }
        // live: the device takes the whole sequence and is left idle with an empty input, even from a busy start
        world.setReg(0x10002000u, 0x40000000u); // FDEC with no data: busy
        GA2T_CHECK((world.reg(0x10002010u) >> 31) == 1u);
        int32_t result = -5;
        const auto effects = world.record([&] { result = sceIpuInit(); });
        GA2T_CHECK(result >= 0 && static_cast<uint32_t>(result) == world.reg(0x10002010u));
        GA2T_CHECK((world.reg(0x10002010u) & 0x8000ffffu) == 0u && world.reg(0x1000b400u) == 1u);
        unsigned loads = 0, pushes = 0;
        for (const Effect &e : effects)
        {
            loads += e.kind == Effect::Load && e.addr == 0x10002010u;
            pushes += e.kind == Effect::Store && e.addr == 0x10007010u;
        }
        GA2T_CHECK(loads == 8u && pushes == 10u); // no wait had to repeat
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169IpuInit);

    // ---------------------------------------------------------------- C05239
    namespace
    {
        struct Spy169
        {
            unsigned calls = 0;
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0;
            uint64_t slot[7]{};
            uint32_t event[2]{};
        };
        Spy169 g_spy169;
        void formatter169(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_spy169.calls;
            g_spy169.a3 = get(*ctx, 7u);
            g_spy169.t0 = get(*ctx, 8u);
            for (unsigned i = 0; i < 7u; ++i)
                g_spy169.slot[i] = static_cast<uint64_t>(get32(static_cast<uint32_t>(g_spy169.t0) + i * 8u)) |
                                   (static_cast<uint64_t>(get32(static_cast<uint32_t>(g_spy169.t0) + i * 8u + 4u)) << 32u);
            set(*ctx, 2u, 0x1122334455667788ull);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void callback169(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_spy169.calls;
            g_spy169.a0 = get(*ctx, 4u);
            g_spy169.a1 = get(*ctx, 5u);
            g_spy169.a2 = get(*ctx, 6u);
            g_spy169.event[0] = get32(static_cast<uint32_t>(g_spy169.a1));
            g_spy169.event[1] = get32(static_cast<uint32_t>(g_spy169.a1) + 4u);
            set(*ctx, 2u, 0x99aabbccddeeff00ull);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }
    int runW169ClearOnce()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        constexpr uint32_t kObj = 0x00600000u;
        for (const uint32_t ctrl : {0u, 0x00800000u, 0xffffffffu, 0x7f7fffffu})
            for (const uint32_t mode : {0u, 1u})
            {
                for (const uint32_t o : {0x5a0u, 0x5a4u, 0x6e0u, 0x6e4u, 0x820u, 0x830u})
                    put32(kObj + o, 0xdeadbeefu);
                put32(kObj + 0x87cu, mode);
                uint64_t result = 0;
                GA2T_CHECK(world.replay({L(0x10002010u, ctrl), S(0x10002010u, (ctrl & 0xff7fffffu) | 0x00800000u)},
                                        [&] { result = _clearOnce(kObj); }));
                GA2T_CHECK(get32(kObj + 0x820u) == 0u && get32(kObj + 0x87cu) == mode);
                if (mode == 0u)
                {
                    GA2T_CHECK(result == 0x70003600u && get32(kObj + 0x830u) == 0x70003600u);
                    GA2T_CHECK(get32(kObj + 0x5a0u) == 0x70000000u && get32(kObj + 0x5a4u) == 0x70001800u);
                    GA2T_CHECK(get32(kObj + 0x6e0u) == 0x70001b00u && get32(kObj + 0x6e4u) == 0x70003300u);
                }
                else
                {
                    GA2T_CHECK(result == kObj + 0xe80u && get32(kObj + 0x830u) == kObj + 0xe80u);
                    GA2T_CHECK(get32(kObj + 0x5a4u) == 0x30600880u && get32(kObj + 0x6e4u) == 0x30600b80u);
                    GA2T_CHECK(get32(kObj + 0x5a0u) == 0u && get32(kObj + 0x6e0u) == 0u);
                }
            }
        // another mode: the tail call of _sceMpegError. Without a callback owner it prints: a2 = 0x800000, a3 = mpeg,
        // t0..t3 as they came in.
        world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatter169);
        for (const uint32_t mode : {2u, 0xffffffffu})
        {
            put32(kObj + 0x87cu, mode);
            put32(kObj + 0x868u, 0u);
            for (unsigned r = 8u; r < 12u; ++r)
                set(world.ctx, r, 0x1111111100000000ull + r);
            set(world.ctx, 29u, kSp);
            set(world.ctx, 31u, kReturnTo);
            world.ctx.cop0_status = mode == 0u ? 0x00010001u : 0u;
            g_spy169 = Spy169{};
            uint64_t result = 0;
            GA2T_CHECK(sameAccesses(world.record([&] { result = _clearOnce(kObj); }),
                                    {L(0x10002010u, 0u), S(0x10002010u, 0x00800000u)}));
            // v0 is what the print chain leaves: EIntr's 0 when DIntr found interrupts on, else the formatter's result
            GA2T_CHECK(g_spy169.calls == 1u && result == (mode == 0u ? 0u : 0x1122334455667788ull));
            GA2T_CHECK(g_spy169.a3 == kData_Str_2ee6e0_t91 && g_spy169.slot[0] == kData_Str_ClearOnce_t169);
            GA2T_CHECK(g_spy169.slot[1] == 0x800000u && g_spy169.slot[2] == kObj);
            for (unsigned r = 8u; r < 12u; ++r)
                GA2T_CHECK(g_spy169.slot[r - 5u] == 0x1111111100000000ull + r);
            world.setReg(0x10002010u, 0u);
        }
        world.ctx.cop0_status = 0x00010001u;
        // with an owner and a callback the message is dispatched as event 0
        constexpr uint32_t kOwner = 0x00610000u, kTable = 0x00611000u, kStub = 0x002bff00u;
        world.runtime.registerFunction(kStub, &callback169);
        put32(kObj + 0x87cu, 3u);
        put32(kObj + 0x868u, kOwner);
        put32(kObj + 0xcu, 1u);
        put32(kOwner + 0x40u, kTable);
        put32(kTable + 0xcu, kStub);
        put32(kTable + 0x10u, 0x1234u);
        g_spy169 = Spy169{};
        set(world.ctx, 29u, kSp);
        set(world.ctx, 31u, kReturnTo);
        uint64_t result = 0;
        (void)world.record([&] { result = _clearOnce(kObj); });
        GA2T_CHECK(g_spy169.calls == 1u && result == 0x99aabbccddeeff00ull && g_spy169.a0 == kOwner && g_spy169.a2 == 0x1234u);
        GA2T_CHECK(g_spy169.event[0] == 0u && g_spy169.event[1] == kData_Str_ClearOnce_t169);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169ClearOnce);

    // ---------------------------------------------------------------- C05301
    namespace
    {
        constexpr uint32_t kIdleDec = 0x00600000u, kMpegObj = 0x00601000u, kCbTable = 0x00602000u, kCallbackPc = 0x002bff40u;
        struct Callback169
        {
            unsigned calls = 0, stopAt = 0, feedAt = 0;
            World *world = nullptr;
            uint64_t a0 = 0, a2 = 0;
            uint32_t event = 0;
        };
        Callback169 g_cb169;
        void noData169(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_cb169.calls;
            g_cb169.a0 = get(*ctx, 4u);
            g_cb169.a2 = get(*ctx, 6u);
            g_cb169.event = get32(static_cast<uint32_t>(get(*ctx, 5u)));
            if (g_cb169.calls == g_cb169.stopAt)
                put32(kIdleDec + 0x878u, 1u);
            if (g_cb169.calls == g_cb169.feedAt)
                for (int i = 0; i < 4; ++i)
                    g_cb169.world->fifoWrite(1u, 2u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        // _sceMpegStopIpuDma's accesses (C05286) with D_ENABLER reading 0
        void appendStop(std::vector<Effect> &s)
        {
            append(s, {L(0x1000f520u, 0u), S(0x1000f590u, 0x10000u), S(0x1000b000u, 0u), S(0x1000b400u, 0u),
                       L(0x1000f520u, 0x10000u), S(0x1000f590u, 0u), S(0x1000b020u, 0u), S(0x1000b420u, 0u),
                       S(0x10002010u, 0x40000000u)});
        }
    }
    int runW169WaitIpuIdle()
    {
        const int before = counters().failures;
        constexpr uint32_t kBusy = 0x80000000u, kBig = 0x0000ff00u;
        const auto seed = [](uint32_t mode, uint32_t stop) {
            put32(kIdleDec + 0x82cu, mode);
            put32(kIdleDec + 0x878u, stop);
            put32(kIdleDec + 0x868u, kMpegObj);
            put32(kMpegObj + 0x40u, 0u); // no callback table: the dispatcher returns at once
        };
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            const auto run = [&](const std::vector<Effect> &script, int32_t expected) {
                int32_t result = 12345;
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                GA2T_CHECK(world.replay(script, [&] { result = _sceMpegWaitIpuIdle(gptr<void>(kIdleDec)); }));
                GA2T_CHECK(result == expected && get32(kIdleDec + 0x82cu) == 0u);
            };
            // not busy, or in error, on entry
            for (const uint32_t ctrl : {0u, 0x00004000u, 0x80004000u, 0x7fffffffu, 0xffffffffu})
            {
                seed(0x20000000u, 0u);
                run({L(0x10002010u, ctrl)}, static_cast<int32_t>(0x80000000u));
            }
            // busy, then idle or in error: the masked CTRL comes back
            for (const uint32_t end : {0u, 0x00004000u, 0x7fff0000u, 0x80004000u, 0xffffffffu})
            {
                seed(0u, 0u);
                run({L(0x10002010u, kBusy | 0x1234u), L(0x10002020u, 0u), L(0x10002010u, kBusy), L(0x10002020u, 0u),
                     L(0x10002010u, end)},
                    static_cast<int32_t>(end & 0x80004000u));
            }
            // The FIFO's fill in bits: IFC * 128 + FP * 128 - BP. The three DMA modes look at D4_QWC only below 0x20 bits;
            // other modes never.
            struct Fifo
            {
                uint32_t mode, bp;
                bool looks;
            };
            const Fifo fifos[] = {
                {0x20000000u, 0x00000000u, true}, {0x30000000u, 0x00000000u, true}, {0x40000000u, 0x00000000u, true},
                {0x20000001u, 0x00000000u, false}, {0x10000000u, 0x00000000u, false}, {0u, 0u, false},
                {0x20000000u, 0x00000161u, true},  // IFC 1, BP 0x61: 31 bits
                {0x20000000u, 0x00000160u, false}, // 32 bits
                {0x20000000u, 0x00010061u, true},  // FP 1, BP 0x61: 31
                {0x20000000u, 0x00010060u, false}, // 32
                {0x20000000u, 0x00000100u, false}, // one quadword: 128
                {0x20000000u, 0x00000001u, false}, // 0 - 1 is large unsigned
                {0x20000000u, 0x00020261u, false}, // 0x200 + 0x100 - 0x61
                {0x20000000u, 0xfffc0080u, true}, // the bits outside the three fields are ignored: 0
            };
            for (const Fifo &f : fifos)
            {
                // nothing queued and a stop requested: the dispatcher (no table) and the stop path
                seed(f.mode, 1u);
                std::vector<Effect> s{L(0x10002010u, kBusy), L(0x10002020u, f.bp)};
                if (f.looks)
                {
                    s.push_back(L(0x1000b420u, 0u));
                    appendStop(s);
                    run(s, 0x40000000);
                }
                else
                {
                    s.push_back(L(0x10002010u, 0u));
                    run(s, 0);
                }
                // something queued: no callback
                if (f.looks)
                {
                    seed(f.mode, 1u);
                    run({L(0x10002010u, kBusy), L(0x10002020u, f.bp), L(0x1000b420u, 7u), L(0x10002010u, 0u)}, 0);
                }
            }
            // the late callback: the 5002nd turn (5001 counted turns before it), none before
            for (const uint32_t mode : {0u, 0x20000000u})
            {
                seed(mode, 1u);
                std::vector<Effect> s{L(0x10002010u, kBusy)};
                for (unsigned i = 0; i < 5001u; ++i)
                    append(s, {L(0x10002020u, kBig), L(0x10002010u, kBusy)});
                s.push_back(L(0x10002020u, kBig));
                appendStop(s);
                run(s, 0x40000000);
            }
        }
        // live: a busy IPU and a real callback through the table (one World each: its scheduler runs once)
        {
            struct Live
            {
                uint32_t mode;
                unsigned stopAt, feedAt, turns;
                int32_t result;
            };
            const Live lives[] = {
                {0x20000000u, 3u, 0u, 3u, 0x40000000},     // nothing queued: a callback every turn, the third stops
                {0x40000000u, 0u, 4u, 4u, 0},              // the fourth callback feeds the IPU: the wait ends
                {0u, 2u, 0u, 10004u, 0x40000000}, // only late callbacks: turns 5002 and 10004 (5001 counted turns each time)
            };
            for (const Live &l : lives)
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                world.runtime.registerFunction(kCallbackPc, &noData169);
                world.runtime.registerFunction(kAddr__sceMpegWaitIpuIdle, &::ga2::abi::callin<&_sceMpegWaitIpuIdle, 0u>);
                put32(kCbTable + 0x18u, kCallbackPc);
                put32(kCbTable + 0x20u, 0x00123450u);
                put32(kCbTable + 0x1cu, 0x90000001u);
                world.setReg(0x10002010u, 0x40000000u);
                world.setReg(0x10002000u, 0x50000000u); // SETIQ without data: busy
                put32(kIdleDec + 0x82cu, l.mode);
                put32(kIdleDec + 0x878u, 0u);
                put32(kIdleDec + 0x868u, kMpegObj);
                put32(kMpegObj + 0x40u, kCbTable);
                g_cb169 = Callback169{};
                g_cb169.stopAt = l.stopAt;
                g_cb169.feedAt = l.feedAt;
                g_cb169.world = &world;
                uint64_t result = 99u;
                std::vector<Effect> effects;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        effects = world.record([&] { result = enter<&_sceMpegWaitIpuIdle>(kAddr__sceMpegWaitIpuIdle, c, rt, {kIdleDec}); });
                        GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                unsigned turns = 0;
                for (const Effect &e : effects)
                    turns += e.kind == Effect::Load && e.addr == 0x10002020u;
                GA2T_CHECK(result == sx(static_cast<uint32_t>(l.result)));
                GA2T_CHECK(turns == l.turns);
                GA2T_CHECK(g_cb169.calls == (l.stopAt ? l.stopAt : l.feedAt));
                GA2T_CHECK(g_cb169.a0 == kMpegObj && g_cb169.a2 == sx(0x90000001u) && g_cb169.event == 1u);
                GA2T_CHECK(get32(kIdleDec + 0x82cu) == 0u);
                GA2T_CHECK(get64Frame(kSp - 0xa0u + 0x90u) == kReturnTo);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169WaitIpuIdle);
}
GA2_END_DISC_NS
