// t184: InitTLB32MB (C06052), InitTLB (C06051), its jump (C05980) and Exit (C05982). The kernel calls are answered from
// a script, so numbers, a0..a3 and order are checked and no TLB or thread of the port is touched. A scripted _Exit
// does not return (the effect log ends the native run there), as the kernel's does not. The formatter behind the
// diagnostic printer is a stub that records the format and the variadic words.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t184.h"
#include "w_t179_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t179test;

    namespace
    {
        constexpr uint32_t kTables184 = 0x00600000u; // the three entry tables, 0x1000 apart

        struct Print
        {
            uint32_t format, wired;
            uint64_t arg[7];
        };
        std::vector<Print> gPrints;

        void formatterT184(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            Print p{};
            p.format = static_cast<uint32_t>(get(*ctx, 7u)); // a3
            p.wired = ctx->cop0_wired;
            const uint32_t words = static_cast<uint32_t>(get(*ctx, 8u)); // t0: the variadic area
            std::memcpy(p.arg, mem(words), sizeof p.arg);
            gPrints.push_back(p);
            set(*ctx, 2u, 0u);
            for (unsigned r = 4u; r < 8u; ++r) // a callee clobbers a0..a3; fixed values, so later calls are predictable
                set(*ctx, r, 0x11u + (r - 4u));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        uint64_t entryWord(uint32_t table, uint32_t i, uint32_t word)
        {
            // signs differ per column so that a widening mistake shows
            return (word & 1u ? 0x80000000u : 0u) + (table << 24u) + (i << 8u) + word + 1u;
        }

        struct Setup
        {
            uint32_t n1, n2, n3;
        };

        void seed(const Setup &s)
        {
            const uint32_t t = kData_Obj_TlbEntryTables_t184;
            put32(t, s.n1);
            put32(t + 4u, s.n2);
            put32(t + 8u, s.n3);
            put32(t + 0xcu, 0x5a5a5a5au);
            for (uint32_t k = 0; k < 3u; ++k)
            {
                put32(t + 0x10u + 4u * k, kTables184 + 0x1000u * k);
                for (uint32_t i = 0; i < 64u; ++i)
                    for (uint32_t w = 0; w < 4u; ++w)
                        put32(kTables184 + 0x1000u * k + 0x10u * i + 4u * w, static_cast<uint32_t>(entryWord(k, i, w)));
            }
        }

        // The kernel calls of one complete InitTLB32MB run, from the listing's rules; returns the index after the third
        // table (the clearing calls and the result start there). *fixed gets the index after the second table, which is
        // what Wired and settings + 0xc receive: both are set before the third table is loaded.
        uint32_t expect(const Setup &s, std::vector<Effect> &script, uint32_t *fixed = nullptr)
        {
            uint32_t index = 0u;
            const auto table = [&](uint32_t k, int32_t end) {
                for (uint32_t i = 0; static_cast<int32_t>(index) < end; ++i, ++index)
                    script.push_back(K(0x56, sx(index), sx(static_cast<uint32_t>(entryWord(k, i, 0))),
                                       sx(static_cast<uint32_t>(entryWord(k, i, 1))),
                                       sx(static_cast<uint32_t>(entryWord(k, i, 2)))));
            };
            table(0u, static_cast<int32_t>(s.n1));
            table(1u, static_cast<int32_t>(index + s.n2));
            if (fixed)
                *fixed = index;
            if (static_cast<int32_t>(s.n3) > 0)
                table(2u, static_cast<int32_t>(index + s.n3));
            const uint32_t wired = index;
            for (uint32_t i = wired; static_cast<int32_t>(i) < 0x30; ++i)
                script.push_back(K(0x56, sx(i), 0u, sx(0xe0000000u + (wired << 13u) + (i - wired) * 0x2000u), 0u));
            return wired;
        }

        bool layoutPrint(const Print &p, const Setup &s)
        {
            const uint32_t two = s.n1 + s.n2;
            return p.format == kData_Str_TlbLayout_t184 && p.arg[0] == sx(s.n1 - 1u) && p.arg[1] == sx(s.n1) &&
                   p.arg[2] == sx(two - 1u) && p.arg[3] == sx(two) && p.arg[4] == sx(two + s.n3 - 1u);
        }
    }

    int runW184Tlb()
    {
        const int before = counters().failures;
        installArena();
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            R5900Context &c = world.ctx;
            GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatterT184));

            const auto prepare = [&] {
                gPrints.clear();
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                for (unsigned r = 4u; r < 12u; ++r)
                    set(c, r, 0x7100u + r);
                c.cop0_wired = 0x2au;
                c.cop0_random = 5u;
                c.cop0_status = 0x00010001u;
                c.pc = 0x00104000u;
            };

            // complete runs, no table past entry 48
            const Setup runs[] = {{13u, 18u, 8u},     {0u, 0u, 0u},      {1u, 0u, 0u},   {0u, 1u, 0u},  {0u, 0u, 1u},
                                  {48u, 0u, 0u},      {47u, 0u, 0u},     {16u, 16u, 16u}, {46u, 1u, 1u}, {20u, 28u, 0u},
                                  {0xfffffffdu, 5u, 0xffffffffu},        // a negative first and third count
                                  {4u, 0xfffffffeu, 3u},                 // a negative second count
                                  {1u, 0x7fffffffu, 2u},                 // the second sum wraps: no message, no entries
                                  {1u, 1u, 0x7fffffffu},                 // the third sum wraps
                                  {4u, 2u, 0x80000000u}};
            for (const Setup &s : runs)
            {
                prepare();
                seed(s);
                std::vector<Effect> script;
                uint32_t fixed = 0u;
                const uint32_t wired = expect(s, script, &fixed);
                int32_t result = -1;
                GA2T_CHECK(replayKernel(world, script, [&] { result = InitTLB32MB(); }));
                GA2T_CHECK(result == static_cast<int32_t>(wired << 13u));
                GA2T_CHECK(get32(kData_Obj_TlbEntryTables_t184 + 0xcu) == fixed);
                GA2T_CHECK(c.cop0_wired == (fixed & 0x3fu) && c.cop0_random == 47u);
                GA2T_CHECK(gPrints.size() == 1u && layoutPrint(gPrints[0], s));
                // t2, t3 are passed on; the message comes before Wired is cleared
                GA2T_CHECK(gPrints.size() == 1u && gPrints[0].arg[5] == 0x710au && gPrints[0].arg[6] == 0x710bu &&
                           gPrints[0].wired == 0x2au);
                GA2T_CHECK(get(c, 29u) == kSp);
                // the fifth argument of the last call (the kernel takes it in t0)
                if (wired < 0x30u)
                    GA2T_CHECK(get(c, 8u) == 0u);
                else if (wired == 0x30u && static_cast<int32_t>(s.n3) <= 0)
                {
                    const bool firstOnly = s.n2 == 0u;
                    GA2T_CHECK(get(c, 8u) == sx(static_cast<uint32_t>(
                                                 entryWord(firstOnly ? 0u : 1u, firstOnly ? 47u : s.n2 - 1u, 3u))));
                }
            }
            // t0 of a call in the middle: the entry with the last wired index, followed by no clearing call
            {
                const Setup s{40u, 7u, 1u};
                prepare();
                seed(s);
                std::vector<Effect> script;
                (void)expect(s, script);
                GA2T_CHECK(replayKernel(world, script, [&] { (void)InitTLB32MB(); }));
                GA2T_CHECK(get(c, 8u) == sx(static_cast<uint32_t>(entryWord(2u, 0u, 3u))));
            }

            // Overflow: the message, then Exit(1), which runs InitTLB again and ends in _Exit. The script answers
            // GetMemorySize with another size so that the second InitTLB takes the kernel's.
            const auto exitTail = [](std::vector<Effect> &script, uint64_t status, uint64_t a1, uint64_t a2, uint64_t a3) {
                script.push_back(K(0x7f, status, a1, a2, a3, 0x01000000u));
                script.push_back(K(0x82, status, a1, a2, a3));
                script.push_back(K(0x04, status, a1, a2, a3));
            };
            const auto expectExit = [&](const std::vector<Effect> &script, auto &&fn) {
                bool ended = false;
                const bool same = replayKernel(world, script, [&] {
                    try
                    {
                        fn();
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                });
                return same && ended;
            };
            struct Over
            {
                Setup s;
                uint32_t which, message, wiredAtMessage;
            };
            const Over overs[] = {{{49u, 0u, 0u}, 1u, kData_Str_TlbOverflow1_t184, 0u},
                                  {{100u, 2u, 2u}, 1u, kData_Str_TlbOverflow1_t184, 0u},
                                  {{40u, 9u, 0u}, 2u, kData_Str_TlbOverflow2_t184, 0u},
                                  {{0u, 49u, 0u}, 2u, kData_Str_TlbOverflow2_t184, 0u},
                                  {{40u, 0u, 9u}, 3u, kData_Str_TlbOverflow3_t184, 40u},
                                  {{3u, 4u, 42u}, 3u, kData_Str_TlbOverflow3_t184, 7u}};
            for (const Over &o : overs)
            {
                prepare();
                seed(o.s);
                Setup done = o.s; // the tables loaded before the failing one
                std::vector<Effect> script;
                if (o.which >= 2u)
                {
                    done.n2 = o.which == 3u ? o.s.n2 : 0u;
                    done.n3 = 0u;
                    std::vector<Effect> all;
                    const uint32_t loaded = expect(done, all);
                    script.assign(all.begin(), all.begin() + loaded);
                }
                exitTail(script, 1u, 0x12u, 0x13u, 0x14u);
                GA2T_CHECK(expectExit(script, [&] { (void)InitTLB32MB(); }));
                GA2T_CHECK(gPrints.size() == 2u && layoutPrint(gPrints[0], o.s));
                GA2T_CHECK(gPrints.size() == 2u && gPrints[1].format == o.message && gPrints[1].wired == o.wiredAtMessage);
            }

            // InitTLB: 32 MB takes InitTLB32MB, any other size _InitTLB, whose result is returned
            for (const uint32_t size : {0x02000000u, 0x01ffffffu, 0x02000001u, 0u, 0x01000000u, 0x04000000u, 0x82000000u})
                for (int jump = 0; jump < 2; ++jump)
                {
                    prepare();
                    seed({2u, 1u, 1u});
                    std::vector<Effect> script{K(0x7f, 0x7104u, 0x7105u, 0x7106u, 0x7107u, size)};
                    const bool big = size == 0x02000000u;
                    if (big)
                        (void)expect({2u, 1u, 1u}, script);
                    else
                        script.push_back(K(0x82, 0x7104u, 0x7105u, 0x7106u, 0x7107u, 0xfffffffbu));
                    int32_t result = 0;
                    GA2T_CHECK(replayKernel(world, script, [&] { result = jump ? Sce_JumpInitTLB_C05980() : InitTLB(); }));
                    GA2T_CHECK(result == (big ? 4 << 13 : -5));
                    GA2T_CHECK(gPrints.size() == (big ? 1u : 0u));
                    GA2T_CHECK(get(c, 29u) == kSp);
                    GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
                }

            // Exit: the status in a0 for every call, the whole register; s0 and ra saved; does not return
            for (const uint64_t status : {uint64_t{0}, uint64_t{1}, uint64_t{0x1122334455667788}, ~uint64_t{0}})
                for (const bool big : {false, true})
                {
                    prepare();
                    seed({1u, 0u, 0u});
                    set(c, 16u, 0x5151515151515151ull);
                    std::vector<Effect> script{K(0x7f, status, 0x7105u, 0x7106u, 0x7107u, big ? 0x02000000u : 0x1000u)};
                    uint64_t a1 = 0x7105u, a2 = 0x7106u, a3 = 0x7107u;
                    if (big)
                    {
                        (void)expect({1u, 0u, 0u}, script);
                        // the clearing calls leave a1 = 0, a2 = the last EntryHi, a3 = 0
                        a1 = 0u, a2 = sx(0xe0000000u + 0x2000u + 46u * 0x2000u), a3 = 0u;
                    }
                    else
                        script.push_back(K(0x82, status, a1, a2, a3));
                    script.push_back(K(0x04, status, a1, a2, a3));
                    GA2T_CHECK(expectExit(script, [&] { Sce_Exit_C05982(status); }));
                    GA2T_CHECK(get64Frame(kSp - 0x20u) == 0x5151515151515151ull);
                    GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
                    GA2T_CHECK(get(c, 29u) == kSp && get(c, 16u) == 0x5151515151515151ull);
                }

            // through the call-in thunks
            {
                prepare();
                seed({0u, 0u, 0u});
                std::vector<Effect> script{K(0x7f, 0x7104u, 0x7105u, 0x7106u, 0x7107u, 0x02000000u)};
                (void)expect({0u, 0u, 0u}, script);
                c.pc = kAddr_InitTLB;
                GA2T_CHECK(replayKernel(world, script, [&] {
                    ::ga2::abi::callin<&InitTLB, 0u>(::ga2::g_arena, &c, &world.runtime);
                }));
                ::ga2::g_env.ctx = &c;
                GA2T_CHECK(get(c, 2u) == 0u && c.pc == kReturnTo && get(c, 29u) == kSp);

                prepare();
                seed({1u, 1u, 0u});
                std::vector<Effect> direct;
                (void)expect({1u, 1u, 0u}, direct);
                c.pc = kAddr_InitTLB32MB;
                GA2T_CHECK(replayKernel(world, direct, [&] {
                    ::ga2::abi::callin<&InitTLB32MB, 0u>(::ga2::g_arena, &c, &world.runtime);
                }));
                ::ga2::g_env.ctx = &c;
                GA2T_CHECK(get(c, 2u) == 2u << 13u && c.pc == kReturnTo && get(c, 29u) == kSp);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW184Tlb);
} // namespace tests
GA2_END_DISC_NS
