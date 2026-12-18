// t115: art-free tests of the jalr slice, part B: the callback records (C04725, C04540) and the gp record table (C06031).
// Stub handlers stand in for the indirect-call targets (tests/w_t115_support.h); cases run as a guest entry through the call-in
// thunk and as a C++ call. The state record and table addresses are the lui/addiu sums of each disc's listing.
#include "ga2gen.h"

#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        // C04725: zettai lui 0x80 / addiu -0x4880, mugen-1 0x52 / -0x6d40, mugen-2 0x80 / -0x2c00, eigou-1 0x52 / 0x7b40, eigou-2 0x52 / -0x58c0
        constexpr uint32_t kState[5] = {0x800000u - 0x4880u, 0x520000u - 0x6d40u, 0x800000u - 0x2c00u, 0x520000u + 0x7b40u, 0x520000u - 0x58c0u};
        // C06031: the built-in table (lui / addiu) and the pointer word (lui / lw offset) of each disc
        constexpr uint32_t kTable[5] = {0x830000u + 0x6508u, 0x550000u + 0x4048u, 0x840000u - 0x7e78u, 0x560000u + 0x28c8u, 0x550000u + 0x54c8u};
        constexpr uint32_t kPointer[5] = {0x2d0000u + 0x3590u, 0x2f0000u - 0x470u, 0x2d0000u + 0x5090u, 0x300000u - 0x2370u, 0x2f0000u + 0xc50u};
    }

    // C04725: make the object current and call its callback at +0x18 when forced or when the first words differ.
    int runW115SetCurrent()
    {
        const int before = counters().failures;
        constexpr uint32_t A = 0x00910000u, B = 0x00911000u;
        const uint32_t G = kState[GA2_DISC];
        struct Case
        {
            uint32_t force;
            uint32_t aFirst, bFirst;
            uint32_t current; // the word at G + 0 (0: null, the word at address 0 is compared)
            uint64_t object;  // a0
            bool calls;
        };
        const Case cases[] = {
            {0, 0x12345678u, 0x12345678u, B, A, false},
            {0, 0x12345678u, 0x12345679u, B, A, true},
            {0, 0x91234567u, 0x12345678u, B, A, true},                              // a0 = the word sign-extended
            {0, 0x91234567u, 0x91234567u, B, 0x5500000000000000ull | A, false},
            {1, 0x12345678u, 0x12345678u, B, 0x5500000000000000ull | A, true},      // forced: a0 untouched (whole register)
            {0x80000000u, 0x12345678u, 0x12345678u, B, A, true},
            {0, 0x12345678u, 0x12345678u, 0, A, false},                              // null current: the word at address 0
            {0, 0x12345678u, 0x12345677u, 0, A, true},
            {5, 0x11111111u, 0x11111111u, 0, 0xffffffff00000000ull | A, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(A, c.aFirst);
                put32(A + 0x18u, stubAddress(0));
                put32(B, c.current == 0u ? 0u : c.bFirst);
                put32(0u, c.current == 0u ? c.bFirst : 0u);
                put32(G, c.current);
                put32(G + 0x4cu, c.force);
                (void)invoke<&Axl_SetCurrentObject_C04725>(env, guest, kAddr_Axl_SetCurrentObject_C04725, c.object);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == (c.calls ? 1u : 0u));
                if (c.calls && seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == (c.force != 0u ? c.object : sx(c.aFirst)));
                    GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap && seen[0].frame[0] == kReturn); // sd ra, 0(sp)
                    GA2T_CHECK(seen[0].peek == 0u);
                    GA2T_CHECK(get32(G) == A && get32(G + 0x4cu) == 0u);
                }
                else
                {
                    GA2T_CHECK(get32(G) == c.current && get32(G + 0x4cu) == c.force);
                }
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115SetCurrent);

    // C04540: unlink a node (children first, recursively, when bit 1 of the halfword at +8 is set), then the owner's hook.
    int runW115UnlinkTree()
    {
        const int before = counters().failures;
        constexpr uint32_t O = 0x00920000u, P = 0x00921000u, N = 0x00922000u, Q = 0x00923000u, C1 = 0x00924000u, C2 = 0x00925000u,
                           G1 = 0x00926000u;
        // variant 0: flags set, children C1 (with grandchild G1) and C2; 1: bit 1 clear (children untouched); 2: empty child
        // list; 3: no hook; 4: flags set (halfword 2 with other bits in the word above it), hook set
        for (bool guest : {true, false})
            for (int variant = 0; variant < 5; ++variant)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(O + 0x3cu, variant == 3 ? 0u : stubAddress(0));
                put32(O + 0x40u, 0x91234567u);
                put32(P, N);
                put32(P + 4u, 0u);
                put32(Q + 4u, N);
                put32(N, Q);
                put32(N + 4u, P);
                put32(N + 8u, variant == 1 ? 0xabcd0001u : variant == 4 ? 0xffff0002u : 0xabcd0002u);
                const bool tree = variant == 0 || variant == 3 || variant == 4;
                if (variant == 2)
                {
                    put32(N + 0x10u, N + 0x10u);
                    put32(N + 0x14u, N + 0x10u);
                }
                else
                {
                    put32(N + 0x10u, C1);
                    put32(N + 0x14u, C2);
                    put32(C1, C2);
                    put32(C1 + 4u, N + 0x10u);
                    put32(C1 + 8u, 0x0002u); // has a child list too
                    put32(C1 + 0x10u, G1);
                    put32(C1 + 0x14u, G1);
                    put32(G1, C1 + 0x10u);
                    put32(G1 + 4u, C1 + 0x10u);
                    put32(C2, N + 0x10u);
                    put32(C2 + 4u, C1);
                    put32(C2 + 8u, 0x0000u);
                    put32(C2 + 0x10u, 0x77777777u); // not a list head: bit 1 is clear
                }
                const uint64_t got = invoke<&Axl_UnlinkNodeTree_C04540>(env, guest, kAddr_Axl_UnlinkNodeTree_C04540, gptr<void>(O), gptr<void>(N));
                GA2T_CHECK(got == sx(Q));
                const auto &seen = stubs().seen;
                const bool hook = variant != 3;
                std::vector<uint32_t> order;
                if (tree)
                    order = {G1, C1, C2};
                if (variant == 1 || variant == 2)
                    order.clear();
                order.push_back(N);
                if (!hook)
                    order.clear();
                GA2T_CHECK(seen.size() == order.size());
                if (seen.size() == order.size())
                    for (size_t i = 0; i < order.size(); ++i)
                    {
                        GA2T_CHECK(seen[i].a0 == 0u && seen[i].a1 == sx(order[i]) && seen[i].a2 == sx(0x91234567u));
                        // one 0x30 byte frame per level: N at depth 0, C1/C2 below it, G1 below C1
                        const uint32_t depth = order[i] == N ? 0u : order[i] == G1 ? 2u : 1u;
                        GA2T_CHECK(seen[i].sp == kStack - 0x30u * (depth + 1u) - kCalloutGap);
                    }
                if (hook && !seen.empty())
                {
                    const Seen &top = seen.back(); // N's own call: the frame of the entry level
                    GA2T_CHECK(top.frame[0] == pattern(16u) && top.frame[1] == pattern(17u) && top.frame[2] == pattern(18u));
                    GA2T_CHECK(top.frame[3] == pattern(19u) && top.frame[4] == pattern(20u) && top.frame[5] == kReturn);
                }
                // the lists: *prev = next, next->prev = prev for every node unlinked
                GA2T_CHECK(get32(P) == Q && get32(Q + 4u) == P);
                if (tree)
                {
                    GA2T_CHECK(get32(N + 0x10u) == N + 0x10u && get32(N + 0x14u) == N + 0x10u); // the child list is empty again
                    GA2T_CHECK(get32(C1 + 0x10u) == C1 + 0x10u && get32(C1 + 0x14u) == C1 + 0x10u);
                }
                else if (variant == 1)
                {
                    GA2T_CHECK(get32(N + 0x10u) == C1 && get32(N + 0x14u) == C2 && get32(C1) == C2); // untouched
                }
                else
                {
                    GA2T_CHECK(get32(N + 0x10u) == N + 0x10u && get32(N + 0x14u) == N + 0x10u);
                }
                GA2T_CHECK(get32(N) == Q && get32(N + 4u) == P); // the node itself keeps its links
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115UnlinkTree);

    // C06031: walk records (function, argument, gp), each call under the record's gp; the result is the gp left by the walk.
    int runW115GpRecords()
    {
        const int before = counters().failures;
        const uint32_t table = kTable[GA2_DISC], pointer = kPointer[GA2_DISC];
        constexpr uint32_t kOther = 0x00940000u;
        struct Rec
        {
            unsigned index;
            unsigned stub; // 4: no function
            uint32_t arg, gp;
        };
        const auto fill = [](uint32_t base, std::initializer_list<Rec> recs) {
            for (const Rec &r : recs)
            {
                put32(base + 0x10u * r.index, r.stub == 4u ? 0u : stubAddress(r.stub));
                put32(base + 0x10u * r.index + 4u, r.arg);
                put32(base + 0x10u * r.index + 8u, r.gp);
                put32(base + 0x10u * r.index + 12u, 0xdeadbeefu);
            }
        };
        const auto frameOk = [](const Seen &s) {
            return s.sp == kStack - 0x50u - kCalloutGap && s.frame[0] == pattern(16u) && s.frame[2] == pattern(17u) && s.frame[4] == pattern(18u) &&
                   s.frame[6] == pattern(19u) && s.frame[8] == kReturn;
        };
        const uint64_t arg = 0x1122334455667788ull;
        for (bool guest : {true, false})
        {
            // the built-in table: 0x20 records (the one after is not walked); builtin is a whole register
            for (uint64_t builtin : {1ull, 0x100000000ull, 0x8000000000000000ull})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                fill(table, {{0, 0, 0x91111111u, 0x92222222u}, {1, 4, 5u, 0x95555555u}, {2, 1, 7u, 0x00333333u}, {3, 4, 0x80000000u, 0x96666666u},
                             {31, 2, 0x80000000u, 0x94444444u}, {32, 3, 1u, 0x97777777u}});
                put32(pointer, 0u);
                put32(pointer + 4u, 0u);
                const uint64_t got = invoke<&Sce_RunGpRecords_C06031>(env, guest, kAddr_Sce_RunGpRecords_C06031, builtin, arg);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 3u);
                if (seen.size() == 3u)
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[1].stub == 1u && seen[2].stub == 2u);
                    GA2T_CHECK(seen[0].a0 == arg && seen[0].a1 == sx(0x91111111u) && seen[0].gp == sx(0x92222222u));
                    GA2T_CHECK(seen[1].a0 == arg && seen[1].a1 == 7u && seen[1].gp == 0x00333333u);
                    GA2T_CHECK(seen[2].a0 == arg && seen[2].a1 == sx(0x80000000u) && seen[2].gp == sx(0x94444444u));
                    for (const Seen &s : seen)
                        GA2T_CHECK(frameOk(s));
                }
                GA2T_CHECK(got == sx(0x94444444u)); // the gp the last called record left
                GA2T_CHECK(get(env.ctx, 28u) == pattern(28u)); // gp is back, all 64 bits
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
            // the table of the pointer word
            struct Case
            {
                int32_t count;
                unsigned calls;
                uint64_t expect;
            };
            const Case cases[] = {{3, 3, sx(0x00a00003u)}, {1, 1, sx(0x00a00001u)}, {0, 0, pattern(28u)}, {-5, 0, pattern(28u)}, {2, 2, sx(0x00a00002u)}};
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                fill(table, {{0, 3, 1u, 0x99999999u}});
                fill(kOther, {{0, 0, 0x11u, 0x00a00001u}, {1, 1, 0x22u, 0x00a00002u}, {2, 2, 0x33u, 0x00a00003u}, {3, 3, 0x44u, 0x00a00004u}});
                put32(pointer, kOther);
                put32(pointer + 4u, static_cast<uint32_t>(c.count));
                const uint64_t got = invoke<&Sce_RunGpRecords_C06031>(env, guest, kAddr_Sce_RunGpRecords_C06031, uint64_t{0}, arg);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == c.calls);
                for (size_t i = 0; i < seen.size() && i < 4u; ++i)
                {
                    GA2T_CHECK(seen[i].stub == i && seen[i].a0 == arg && seen[i].a1 == 0x11u * (i + 1u) && seen[i].gp == sx(0x00a00001u + static_cast<uint32_t>(i)));
                    GA2T_CHECK(frameOk(seen[i]));
                }
                GA2T_CHECK(got == c.expect);
                GA2T_CHECK(get(env.ctx, 28u) == pattern(28u));
                GA2T_CHECK(env.preserved());
            }
            // no function in any record: the result is the caller's gp
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                fill(kOther, {{0, 4, 1u, 0x1u}, {1, 4, 2u, 0x2u}});
                put32(pointer, kOther);
                put32(pointer + 4u, 2u);
                const uint64_t got = invoke<&Sce_RunGpRecords_C06031>(env, guest, kAddr_Sce_RunGpRecords_C06031, uint64_t{0}, arg);
                GA2T_CHECK(stubs().seen.empty() && got == pattern(28u) && get(env.ctx, 28u) == pattern(28u));
                GA2T_CHECK(env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115GpRecords);
}
GA2_END_DISC_NS
