// t125 part B: C00528 (stack record handed to a callback), C03491 (active child records) and C00857 (handle list sweep). Indirect
// calls go to stubs in the test function table (tests/w_t115_support.h); every case runs as a guest entry through the call-in
// thunk and as a C++ call. Expected values are written out from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;
        constexpr uint32_t F(float f) { return __builtin_bit_cast(uint32_t, f); }
        void putF(uint32_t addr, float f) { put32(addr, F(f)); }

        bool frameIs(const Seen &s, std::initializer_list<unsigned> regs, uint32_t raSlot, uint32_t size)
        {
            uint32_t slot = 0;
            for (unsigned reg : regs)
                if (s.frame[slot++] != pattern(reg))
                    return false;
            return s.frame[raSlot] == kReturn && s.sp == kStack - size - kCalloutGap;
        }

        // ---------------------------------------------------------------- C00528
        uint32_t g_record[16];
        uint64_t g_t0;
        void captureRecord(unsigned, R5900Context *ctx)
        {
            const uint32_t a3 = static_cast<uint32_t>(get(*ctx, 7u));
            for (unsigned i = 0; i < 16u; ++i)
                g_record[i] = get32(a3 + 4u * i);
            g_t0 = get(*ctx, 8u);
        }
    }

    // C00528: the record the callback receives in a3, built from the object (and its sub-object at +0x14).
    int runW125RecordCallback()
    {
        const int before = counters().failures;
        constexpr uint32_t kSub = 0x00903000u;
        struct Case
        {
            uint32_t flagWord, color, byte10, sub;
            uint64_t arg;
        };
        const Case cases[] = {
            {0, 0x12345678u, 0xabu, kSub, 0x1122334455667788ull},
            {0, 0xfedcba98u, 0x0fu, 0, 0xffffffff00000001ull},
            {1, 0x80402010u, 0xf0u, kSub, 0},
            {0x80000000u, 0x01020304u, 0x5cu, 0, 0x100000000ull},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                stubs().effect = &captureRecord;
                for (uint32_t off = 0; off < 0x100u; off += 4u)
                    put32(kSelf + off, 0x0a0b0000u + off); // distinct filler
                put32(kSelf + 8u, c.flagWord);
                put32(kSelf + 0x10u, 0x11111100u | c.byte10);
                put32(kSelf + 0x14u, c.sub);
                put32(kSelf + 0x28u, 0xcafe0028u);
                put32(kSelf + 0x34u, 0x80000001u);
                put32(kSelf + 0x38u, c.color);
                putF(kSelf + 0x3cu, 1.5f);
                putF(kSelf + 0x40u, -2.25f);
                put32(kSelf + 0x44u, 0x7fa00001u); // raw words (a signalling NaN pattern) when there is no sub-object
                put32(kSelf + 0x48u, 0x55667788u);
                putF(kSelf + 0x4cu, 0.5f);
                putF(kSelf + 0x50u, 4.0f);
                put32(kSelf + 0x54u, 0xa0000054u);
                put32(kSelf + 0x58u, 0xa0000058u);
                put32(kSelf + 0x5cu, 0xa000005cu);
                put32(kSelf + 0x60u, 0xa0000060u);
                put32(kSelf + 0x64u, 0xa0000064u);
                put32(kSelf + 0x78u, stubAddress(0));
                put32(kSelf + 0x7cu, 0xfffffff5u);
                putF(kSub + 0x3cu, 3.0f);
                putF(kSub + 0x40u, 8.0f);
                putF(kSub + 0x44u, 0.25f);
                putF(kSub + 0x48u, 1.0f);
                stubs().results[0] = {0xfeedfacecafebabeull};
                const uint64_t got = invoke<&Common_CallRecordCallback_C00528>(env, guest, kAddr_Common_CallRecordCallback_C00528, gptr<void>(kSelf), c.arg);
                GA2T_CHECK(got == 0xfeedfacecafebabeull);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() != 1u)
                    continue;
                GA2T_CHECK(seen[0].a0 == c.arg && seen[0].a1 == sx(kSelf) && seen[0].a2 == sx(0x80000001u));
                GA2T_CHECK(seen[0].a3 == kStack - 0x50u && g_t0 == sx(0xfffffff5u));
                GA2T_CHECK(seen[0].sp == kStack - 0x50u - kCalloutGap && seen[0].frame[0] == (c.flagWord | (static_cast<uint64_t>(kSelf + 0x28u) << 32)) && seen[0].frame[8] == kReturn);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra, 0x40(sp)
                const uint32_t bytes = ((c.color >> 16) & 0xffu) | (((c.color >> 8) & 0xffu) << 8) | ((c.color & 0xffu) << 16) | ((c.color >> 24) << 24);
                const uint32_t expect[16] = {
                    c.flagWord,
                    kSelf + 0x28u,
                    c.byte10 >> 4,
                    c.flagWord == 0u ? 0xcafe0028u : 0u,
                    bytes,
                    F(1.5f),
                    F(-2.25f),
                    F(2.0f),  // 1.5 + 0.5
                    F(1.75f), // -2.25 + 4.0
                    c.sub ? F(1.75f) : 0x7fa00001u,  // (3.0 + 0.25) - 1.5
                    c.sub ? F(11.25f) : 0x55667788u, // (8.0 + 1.0) - -2.25
                    0xa0000054u, 0xa0000058u, 0xa000005cu, 0xa0000060u, 0xa0000064u,
                };
                for (unsigned i = 0; i < 16u; ++i)
                    GA2T_CHECK(g_record[i] == expect[i]);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125RecordCallback);

    namespace
    {
        // ---------------------------------------------------------------- C03491
        constexpr uint32_t kOut = 0x00950002u, kAlt = 0x0091f800u, kVt = 0x00921000u, kAltVt = 0x00922000u;
        constexpr uint32_t kChild[16] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u, 0x00914000u, 0x00915000u, 0x00916000u, 0x00917000u,
                                         0x00918000u, 0x00919000u, 0x0091a000u, 0x0091b000u, 0x0091c000u, 0x0091d000u, 0x0091e000u, 0x0091f000u};
        bool g_reread;
        unsigned g_firstCalls;
        void rereadEffect(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_reread && ++g_firstCalls == 1u)
                put32(kSelf + 0x4cu + 4u, kAlt); // the first child is replaced after its first call
        }
        void setActive(unsigned index, int16_t first, int16_t second)
        {
            put32(kSelf + 0x4cu + 4u * index, kChild[index]);
            put32(kChild[index] + 0x18u, kVt + 0x100u * index);
            put16(kVt + 0x100u * index + 0x10u, static_cast<uint16_t>(first));
            put32(kVt + 0x100u * index + 0x14u, stubAddress(0));
            put16(kVt + 0x100u * index + 0x28u, static_cast<uint16_t>(second));
            put32(kVt + 0x100u * index + 0x2cu, stubAddress(1));
            put32(kVt + 0x100u * index + 0x1cu, 0xdeadbeefu); // decoys next to the used slots
            put32(kVt + 0x100u * index + 0x24u, 0xdeadbeefu);
        }
    }

    // C03491: the children whose slots 0x10 and 0x28 both return nonzero (whole register) have their 16 byte record copied.
    int runW125CollectChildRecords()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (int variant = 0; variant < 3; ++variant)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                g_reread = variant == 1;
                g_firstCalls = 0;
                stubs().effect = &rereadEffect;
                // the active children and what their first / second slot return
                setActive(1, 0x30, 0x10);
                setActive(4, -0x20, 0);
                setActive(7, 0, -0x40);
                setActive(12, 0x7ff0, 0x4);
                put32(kAlt + 0x18u, kAltVt);
                put16(kAltVt + 0x28u, static_cast<uint16_t>(0x18));
                put32(kAltVt + 0x2cu, stubAddress(2));
                stubs().results[0] = {3u, 0u, 0x100000000ull, 5u};          // children 1, 4, 7, 12
                if (variant == 0 || variant == 1)
                    stubs().results[1] = {9u, 0u, 0x200000000ull};            // children 1 (variant 0), 7, 12
                if (variant == 1)
                    stubs().results[1] = {0u, 0x200000000ull};                // children 7, 12 (child 1 goes to the replacement)
                if (variant == 2)
                    stubs().results[1] = {0u, 0u, 0u};                        // nobody passes the second slot
                stubs().results[2] = {7u};
                for (uint32_t i = 0; i < 16u; ++i)
                    for (uint32_t k = 0; k < 16u; ++k)
                        *mem(kSelf + 0x8cu + 16u * i + k) = static_cast<uint8_t>(0x10u * i + k + 1u);
                for (uint32_t off = 0; off < 0x120u; ++off)
                    *mem(kOut - 2u + off) = 0xee;
                (void)invoke<&Game_CollectActiveChildRecords_C03491>(env, guest, kAddr_Game_CollectActiveChildRecords_C03491, gptr<void>(kSelf), gptr<void>(kOut));
                const auto &seen = stubs().seen;
                // expected call sequence: slot 0x10 of 1, [slot 0x28 of 1 (or of the replacement)], 4, 7 then 7's second, 12 and 12's second
                struct Call
                {
                    unsigned stub;
                    uint64_t a0, a1;
                };
                std::vector<Call> calls;
                calls.push_back({0u, sx(kChild[1] + 0x30u), sx(kChild[1])});
                if (variant == 1)
                    calls.push_back({2u, sx(kAlt + 0x18u), sx(kAlt)});
                else
                    calls.push_back({1u, sx(kChild[1] + 0x10u), sx(kChild[1])});
                calls.push_back({0u, sx(kChild[4] - 0x20u), sx(kChild[4])});
                calls.push_back({0u, sx(kChild[7]), sx(kChild[7])});
                calls.push_back({1u, sx(kChild[7] - 0x40u), sx(kChild[7])});
                calls.push_back({0u, sx(kChild[12] + 0x7ff0u), sx(kChild[12])});
                calls.push_back({1u, sx(kChild[12] + 0x4u), sx(kChild[12])});
                GA2T_CHECK(seen.size() == calls.size());
                if (seen.size() == calls.size())
                    for (size_t i = 0; i < calls.size(); ++i)
                    {
                        GA2T_CHECK(seen[i].stub == calls[i].stub);
                        GA2T_CHECK(seen[i].a0 == calls[i].a0 && seen[i].a1 == calls[i].a1);
                        GA2T_CHECK(frameIs(seen[i], {16u, 17u, 18u, 19u, 20u, 21u}, 6u, 0x40u));
                    }
                // kept: child 1 (variants 0 and 1: both slots nonzero) and child 12 (variants 0 and 1); none in variant 2
                std::vector<unsigned> kept;
                if (variant != 2)
                    kept = {1u, 12u};
                GA2T_CHECK(get32(kOut) == kept.size());
                for (size_t k = 0; k < kept.size(); ++k)
                    for (uint32_t b = 0; b < 16u; ++b)
                        GA2T_CHECK(*mem(kOut + 4u + 16u * static_cast<uint32_t>(k) + b) == static_cast<uint8_t>(0x10u * kept[k] + b + 1u));
                // nothing written beyond the copied records (and below the count word)
                const uint32_t end = kOut + 4u + 16u * static_cast<uint32_t>(kept.size());
                for (uint32_t a = end; a < kOut + 0x100u; ++a)
                    GA2T_CHECK(*mem(a) == 0xeeu);
                GA2T_CHECK(*mem(kOut - 1u) == 0xeeu && *mem(kOut - 2u) == 0xeeu);
                GA2T_CHECK(get32(kSelf + 0x8cu) == 0x04030201u); // the source is untouched
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125CollectChildRecords);

    namespace
    {
        // ---------------------------------------------------------------- C00857
        constexpr uint32_t kG = 0x00940000u, kG2 = 0x00960000u, kObj[3] = {0x00970000u, 0x00971000u, 0x00972000u}, kVtbl = 0x00973000u;
        bool g_switch;
        unsigned g_calls;
        void switchEffect(unsigned, R5900Context *)
        {
            if (g_switch && ++g_calls == 1u)
                put32(kData_Ptr_C00857_t125, kG2);
        }
        // object i with the node at obj + 4, the handle at obj + 0xc, the vtable slot 0x18 at kVtbl + 0x100 i
        void setObject(unsigned i, uint32_t object, uint32_t handle, int16_t adjust)
        {
            put32(object, kVtbl + 0x100u * i);
            put32(object + 0xcu, handle);
            put16(kVtbl + 0x100u * i + 0x18u, static_cast<uint16_t>(adjust));
            put32(kVtbl + 0x100u * i + 0x1cu, stubAddress(0));
        }
        void link(uint32_t node, uint32_t next, uint32_t prev)
        {
            put32(node, next);
            put32(node + 4u, prev);
        }
        constexpr uint32_t cellOf(uint32_t g, uint32_t slot) { return g + 0x2cu + 0x800u + 4u * slot; }
        constexpr uint32_t linkOf(uint32_t g, uint32_t slot) { return g + 0x2cu + 4u * slot; }
    }

    // C00857: for each object on the list: free its handle slot when the table cell still holds the handle (generation + 1,
    // wrapping to 1), unlink it, call its vtable slot 0x18 with 3. The global is read again for every node.
    int runW125ReleaseHandleList()
    {
        const int before = counters().failures;
        struct Case
        {
            int n;               // objects on the list (0..2)
            uint32_t handle[2];  // object handles
            uint32_t cell[2];    // the table word the handle's slot holds
            bool switchGlobal;   // the first destructor call points the global at another table
            bool lowNode;        // the list is the single node at address 4 (object address 0: no destructor call)
        };
        const Case cases[] = {
            {0, {0, 0}, {0, 0}, false, false},
            {2, {(5u << 9) | 0x23u, (0x7fffffu << 9) | 0x1ffu}, {(5u << 9) | 0x23u, (0x7fffffu << 9) | 0x1ffu}, false, false},
            {2, {(5u << 9) | 0x23u, (3u << 9) | 0x24u}, {(6u << 9) | 0x23u, (3u << 9) | 0x24u}, false, false}, // first stale
            {2, {0x23u, 0x24u}, {0x23u, 0x24u}, false, false},                                                  // generation 0 -> 1
            {1, {(8u << 9) | 0x40u, 0}, {(8u << 9) | 0x41u, 0}, false, false},                                  // slot word differs
            {2, {(7u << 9) | 0x10u, (8u << 9) | 0x11u}, {(7u << 9) | 0x10u, (8u << 9) | 0x11u}, true, false},   // the table switches
            {1, {0u, 0}, {0u, 0}, false, true},                                                                  // node at address 4
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                g_switch = c.switchGlobal;
                g_calls = 0;
                stubs().effect = &switchEffect;
                put32(kData_Ptr_C00857_t125, kG);
                for (uint32_t g : {kG, kG2})
                {
                    put32(g + 0x28u, 0xabcd0000u + g);     // the free list word
                    put32(g + 0x182cu, g == kG ? 3u : 9u); // the count
                }
                const uint32_t head = kG + 0x20u;
                uint32_t nodes[2] = {kObj[0] + 4u, kObj[1] + 4u};
                int total = c.n;
                if (c.lowNode)
                {
                    nodes[0] = 4u;
                    total = 1;
                }
                for (int i = 0; i < total; ++i)
                    link(nodes[i], i + 1 < total ? nodes[i + 1] : head, i == 0 ? head : nodes[i - 1]);
                link(head, total ? nodes[0] : head, total ? nodes[total - 1] : head);
                for (int i = 0; i < total; ++i)
                {
                    if (c.lowNode)
                        put32(0xcu, c.handle[0]); // the handle word of the object at address 0
                    else
                        setObject(static_cast<unsigned>(i), kObj[i], c.handle[i], i == 0 ? 0x40 : -0x8);
                    const uint32_t g = (c.switchGlobal && i >= 1) ? kG2 : kG;
                    put32(cellOf(g, c.handle[i] & 0x1ffu), c.cell[i]);
                }
                (void)invoke<&Common_ReleaseHandleListObjects_C00857>(env, guest, kAddr_Common_ReleaseHandleListObjects_C00857);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == static_cast<size_t>(c.lowNode ? 0 : total));
                for (int i = 0; i < total && !c.lowNode && static_cast<size_t>(i) < seen.size(); ++i)
                {
                    GA2T_CHECK(seen[i].a0 == sx(kObj[i] + (i == 0 ? 0x40u : static_cast<uint32_t>(-0x8))) && seen[i].a1 == 3u);
                    GA2T_CHECK(frameIs(seen[i], {16u, 17u, 18u, 19u, 20u, 21u}, 6u, 0x40u));
                }
                // the list is empty again
                GA2T_CHECK(get32(head) == head && get32(head + 4u) == head);
                // the table updates: object i's slot, in the global read for that node
                uint32_t count[2] = {3u, 9u};
                for (int i = 0; i < total; ++i)
                {
                    const unsigned which = (c.switchGlobal && i >= 1) ? 1u : 0u;
                    const uint32_t g = which ? kG2 : kG;
                    const uint32_t slot = c.handle[i] & 0x1ffu;
                    if (c.cell[i] == c.handle[i])
                    {
                        const uint32_t gen = c.handle[i] >> 9;
                        const uint32_t next = gen == 0x7fffffu ? 1u : gen + 1u;
                        GA2T_CHECK(get32(cellOf(g, slot)) == ((next << 9) | slot));
                        GA2T_CHECK(get32(linkOf(g, slot)) == 0xabcd0000u + g);
                        GA2T_CHECK(get32(g + 0x102cu + 4u * count[which]) == slot);
                        ++count[which];
                    }
                    else
                        GA2T_CHECK(get32(cellOf(g, slot)) == c.cell[i]);
                }
                GA2T_CHECK(get32(kG + 0x182cu) == count[0] && get32(kG2 + 0x182cu) == count[1]);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125ReleaseHandleList);
}
GA2_END_DISC_NS
