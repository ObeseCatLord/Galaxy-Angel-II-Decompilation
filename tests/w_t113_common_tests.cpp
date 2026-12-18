// Art-free tests of C00497 (Common_RunOpcodeStream_C00497) and C00084 (Common_UpdateSlotLists_C00084), src/common/w_t113_common.cpp.
// The handlers and virtual functions are stubs in the test function table (tests/w_t113_support.h). Each case runs as a guest entry
// through the real call-in thunk (registers seeded, f12 for the float argument) and as a C++ call. The model of what the listings do
// is written out in the test (stream steps, list walk), not computed by the natives.
#include "ga2gen.h"

#include "w_t113_support.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kHandler0 = 0x002bff00u, kHandler1 = 0x002bff40u, kHandler3 = 0x002bff80u;
        constexpr uint64_t kReturn = 0x0000000000401230ull, kMark = 0x4b5a690000000000ull;
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        uint64_t rd64(uint32_t a) { return ::ga2::load<uint64_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint32_t bits(float f) { return std::bit_cast<uint32_t>(f); }

        void seedRegisters(R5900Context &ctx)
        {
            fillRegisters(ctx);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.f[20] = std::bit_cast<float>(0x40f00000u); // 7.5
            ctx.f[21] = std::bit_cast<float>(0xc0900000u); // -4.5
        }
        void checkRestored(R5900Context &ctx)
        {
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn);
            GA2T_CHECK(bits(ctx.f[20]) == 0x40f00000u && bits(ctx.f[21]) == 0xc0900000u);
            for (unsigned r : {16u, 17u, 18u, 19u})
                GA2T_CHECK(get(ctx, r) == kMark + r);
        }
        void checkCallee(const Seen &s, uint32_t frame)
        {
            GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - frame);
        }
    }

    // ------------------------------------------------------------------------------------------------ C00497
    int runW113RunOpcodeStream()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        constexpr uint32_t self = 0x00900400u, state = 0x00900800u, table = 0x00901000u, stream = 0x00902000u;
        constexpr uint64_t argument = 0xfedcba9876543210ull;
        struct Step
        {
            uint8_t opcode, operand;
            uint64_t result;           // what the handler returns
            int64_t newWord10;         // >= 0: the handler writes this to the stream's word +0x10
        };
        struct Case
        {
            uint32_t mode;
            std::vector<Step> steps;
        };
        const Case cases[] = {
            {0u, {}},
            {2u, {}},
            {1u, {{0, 2, 0, -1}, {1, 3, 0, 6}, {3, 4, 2, -1}}},                  // 0, 0, then 2: run state becomes 2, returns 1
            {1u, {{1, 5, 7, -1}}},                                               // another value: returns 0
            {3u, {{0, 1, 0xffffffffffffffffull, -1}}},                           // -1: not 0, not 2
            {0x80000000u, {{3, 9, 0x0000000100000000ull, 0}}},                   // 64-bit result with a zero low word: not 0
            {0xffffffffu, {{0, 8, 0x0000000100000002ull, 4}}},                   // low word 2 but not 2
            {1u, {{0, 0, 0, 4}, {0, 0xff, 0, 0x100000}, {1, 1, 2, -1}}},         // operand 0, operand 0xff, a large word +0x10
        };
        const uint32_t floats[] = {0x3fc00000u, 0x80000000u, 0x7fc01234u}; // 1.5, -0.0, a quiet NaN with a payload
        for (const bool guest : {true, false})
        {
            StubTable table_(scope.runtime);
            GA2T_CHECK(table_.add<0>(kHandler0) && table_.add<1>(kHandler1) && table_.add<2>(kHandler3));
            for (const Case &c : cases)
            {
                for (const uint32_t floatBits : floats)
                {
                    stubs().seen.clear();
                    stubs().hook = nullptr;
                    wr32(self, state);
                    wr32(state + 0, table);
                    wr32(state + 8u, stream);
                    wr32(state + 0xCu, c.mode);
                    wr32(state + 0x10u, 0xdeadbeefu);
                    wr32(table + 0, kHandler0);
                    wr32(table + 4u, kHandler1);
                    wr32(table + 12u, kHandler3);
                    // the model of the run: per step the handler of the opcode (table slot) is the call, in this order
                    std::vector<uint32_t> operandsAtCall;
                    std::vector<uint32_t> positions;
                    unsigned call = 0;
                    stubs().hook = [&](unsigned slot, const Seen &) {
                        GA2T_CHECK(call < c.steps.size());
                        if (call >= c.steps.size())
                            return;
                        const Step &s = c.steps[call];
                        operandsAtCall.push_back(rd32(state + 0x10u));
                        positions.push_back(rd32(state + 8u));
                        GA2T_CHECK(slot == (s.opcode == 0 ? 0u : s.opcode == 1 ? 1u : 2u));
                        stubs().result[slot] = s.result;
                        if (s.newWord10 >= 0)
                            wr32(state + 0x10u, static_cast<uint32_t>(s.newWord10));
                        ++call;
                    };
                    // the streams place the next step at the position the handler's word +0x10 leads to: lay the steps out so
                    // that step k sits where the model's position will be
                    {
                        uint32_t p = stream;
                        uint32_t advance = 0;
                        for (std::size_t k = 0; k < c.steps.size(); ++k)
                        {
                            ::ga2::store<uint8_t>(p, c.steps[k].opcode);
                            ::ga2::store<uint8_t>(p + 1u, c.steps[k].operand);
                            advance = c.steps[k].newWord10 >= 0 ? static_cast<uint32_t>(c.steps[k].newWord10) : c.steps[k].operand;
                            p += advance;
                        }
                    }
                    seedRegisters(ctx);
                    ctx.f[12] = std::bit_cast<float>(floatBits);
                    int32_t got;
                    if (guest)
                    {
                        set(ctx, 4u, self);
                        set(ctx, 5u, argument);
                        ctx.pc = kAddr_Common_RunOpcodeStream_C00497;
                        ::ga2::abi::callin<&Common_RunOpcodeStream_C00497, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                        GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                        got = static_cast<int32_t>(get(ctx, 2u));
                        GA2T_CHECK(get(ctx, 2u) == sxw(static_cast<uint32_t>(got)));
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        got = Common_RunOpcodeStream_C00497(gptr<void>(self), argument, std::bit_cast<float>(floatBits));
                    }
                    // expected outcome from the listing
                    int32_t expected = 2;
                    uint32_t expectedMode = c.mode;
                    uint32_t expectedPosition = stream;
                    std::size_t expectedCalls = 0;
                    if (c.mode == 2u)
                        expected = 1;
                    else if (c.mode != 0u)
                    {
                        uint32_t word10 = 0xdeadbeefu;
                        for (std::size_t k = 0;; ++k)
                        {
                            GA2T_CHECK(k < c.steps.size());
                            if (k >= c.steps.size())
                                break;
                            const Step &s = c.steps[k];
                            word10 = s.operand;
                            ++expectedCalls;
                            if (s.newWord10 >= 0)
                                word10 = static_cast<uint32_t>(s.newWord10);
                            expectedPosition += word10;
                            if (s.result == 0)
                                continue;
                            if (s.result == 2)
                            {
                                expectedMode = 2u;
                                expected = 1;
                            }
                            else
                                expected = 0;
                            break;
                        }
                    }
                    GA2T_CHECK(got == expected);
                    GA2T_CHECK(stubs().seen.size() == expectedCalls);
                    for (std::size_t k = 0; k < stubs().seen.size() && k < c.steps.size(); ++k)
                    {
                        const Seen &s = stubs().seen[k];
                        checkCallee(s, 0x30u);
                        GA2T_CHECK(s.a[0] == sxw(self) && s.a[1] == argument);
                        GA2T_CHECK(bits(s.f12) == floatBits);
                        GA2T_CHECK(k < operandsAtCall.size() && operandsAtCall[k] == c.steps[k].operand);
                    }
                    GA2T_CHECK(rd32(state + 0xCu) == expectedMode);
                    GA2T_CHECK(rd32(state + 8u) == (expectedCalls != 0 ? expectedPosition : stream));
                    GA2T_CHECK(rd32(self) == state && rd32(state) == table);
                    if (expectedCalls == 0)
                        GA2T_CHECK(rd32(state + 0x10u) == 0xdeadbeefu);
                    // the frame: s0, s1, s2, ra and the float f20 as the caller had them
                    GA2T_CHECK(rd64(kStack - 0x30u) == kMark + 16u && rd64(kStack - 0x30u + 8u) == kMark + 17u);
                    GA2T_CHECK(rd64(kStack - 0x30u + 0x10u) == kMark + 18u && rd64(kStack - 0x30u + 0x18u) == kReturn);
                    GA2T_CHECK(rd32(kStack - 0x30u + 0x20u) == 0x40f00000u);
                    checkRestored(ctx);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113RunOpcodeStream);

    // ------------------------------------------------------------------------------------------------ C00084
    int runW113UpdateSlotLists()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        constexpr uint32_t base = 0x00900000u, nodes = 0x00910000u, vtables = 0x00920000u;
        auto node = [](unsigned k) { return nodes + 0x100u * k; };
        constexpr int32_t adjusts[6] = {0x30, -0x20, 0, 0x7ff0, -0x8000, 0x10};
        struct Slot
        {
            uint32_t flags;           // the slot's flag word (bit 0 skips the slot)
            uint32_t floatBits;
            std::vector<unsigned> list; // node numbers, in list order
        };
        struct Case
        {
            int64_t first, last;
            std::vector<Slot> slots;  // slot number = first + index (low word); slot -1 lives below slot 0: index 0 maps to word -1
            uint32_t scaleBits;
            std::vector<uint32_t> nodeFlags; // per node number
            int cutAfterCall;                // >= 0: the callee of that call (0-based) zeroes the link of the node it was called for
        };
        const uint32_t f1 = 0x3f800000u, f2 = 0x40000000u, fh = 0x3f000000u;
        const Case cases[] = {
            // empty and reversed ranges, whole-register compares
            {2, 2, {{0u, f2, {0}}, {0u, f2, {1}}}, f1, {0, 0, 0, 0}, -1},
            {3, 1, {{0u, f2, {0}}}, f1, {0, 0, 0, 0}, -1},
            {0x0000000100000000ll, 1, {{0u, f2, {0}}}, f1, {0}, -1},   // 64-bit: first is greater (the low word alone would make a range)
            {0xffffffffll, 1, {{0u, f2, {0}}}, f1, {0}, -1},          // +4294967295 is greater than 1 (as a 32-bit value it would be -1)
            {0, 0x0000000100000001ll, {{0u, f2, {0}}}, f1, {0}, -1},  // the count is the low word difference (1): one slot
            // one slot, one node, flags that run it or not
            {0, 1, {{0u, f2, {0}}}, f1, {0}, -1},
            {0, 1, {{0u, f2, {0}}}, f1, {1}, -1},
            {0, 1, {{0u, f2, {0}}}, f1, {2}, -1},
            {0, 1, {{0u, f2, {0}}}, f1, {3}, -1},
            {0, 1, {{0u, f2, {0}}}, f1, {0xfffffffcu}, -1},
            {0, 1, {{0u, f2, {0}}}, f1, {0x80000004u}, -1},
            // three slots (1..3), a skipped one (bit 0 of the flag word), lists of several nodes with mixed flags
            {1, 4, {{0u, fh, {0, 1, 2}}, {1u, f2, {3}}, {0xfffffffeu, f2, {4, 5}}}, 0x40a00000u, {0, 1, 2, 3, 0, 8}, -1},
            // a node the callee cuts the list after (the next link is read after the call)
            {0, 1, {{0u, f2, {0, 1, 2}}}, 0x3fc00000u, {0, 0, 0}, 0},
            {0, 1, {{0u, f2, {0, 1, 2}}}, 0x3fc00000u, {0, 0, 0}, 1},
            // a negative first slot (whole register) reaches the word below slot 0
            {-1, 1, {{0u, fh, {1}}, {0u, f2, {2, 3}}}, f2, {0, 0, 0, 0}, -1},
        };
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            for (const Case &c : cases)
            {
                installArena(); // clean memory per case (the stubs stay in the runtime's table)
                stubs().seen.clear();
                const std::size_t slotCount = c.slots.size();
                // slot numbers (low words): first, first+1, ...; the word index of slot s is s (32 bit), so -1 is the word below 0
                auto word = [&](std::size_t i) { return static_cast<uint32_t>(c.first) + static_cast<uint32_t>(i); };
                for (std::size_t i = 0; i < slotCount; ++i)
                {
                    const uint32_t s = word(i);
                    wr32(base + 0xC30u + 4u * s, c.slots[i].flags);
                    wr32(base + 0x1030u + 4u * s, c.slots[i].floatBits);
                    const auto &list = c.slots[i].list;
                    wr32(base + 0x30u + 12u * s, list.empty() ? 0u : node(list[0]) + 0x1Cu);
                    for (std::size_t j = 0; j < list.size(); ++j)
                    {
                        const unsigned k = list[j];
                        wr32(node(k) + 0x1Cu, j + 1 < list.size() ? node(list[j + 1]) + 0x1Cu : 0u);
                        wr32(node(k) + 0x3Cu, k < c.nodeFlags.size() ? c.nodeFlags[k] : 0u);
                        const uint32_t vt = vtables + 0x80u * k;
                        wr32(node(k) + 8u, vt);
                        ::ga2::store<uint16_t>(vt + 0x10u, static_cast<uint16_t>(adjusts[k]));
                        wr32(vt + 0x14u, kHandler0);
                    }
                }
                unsigned call = 0;
                std::vector<unsigned> calledNodes;
                stubs().hook = [&](unsigned, const Seen &s) {
                    // which node: a0 = node + its adjustment
                    for (unsigned k = 0; k < 6; ++k)
                        if (s.a[0] == sxw(node(k) + static_cast<uint32_t>(adjusts[k])))
                        {
                            calledNodes.push_back(k);
                            if (static_cast<int>(call) == c.cutAfterCall)
                                wr32(node(k) + 0x1Cu, 0u);
                        }
                    ++call;
                };
                seedRegisters(ctx);
                ctx.f[12] = std::bit_cast<float>(c.scaleBits);
                if (guest)
                {
                    set(ctx, 4u, base);
                    set(ctx, 5u, static_cast<uint64_t>(c.first));
                    set(ctx, 6u, static_cast<uint64_t>(c.last));
                    ctx.pc = kAddr_Common_UpdateSlotLists_C00084;
                    ::ga2::abi::callin<&Common_UpdateSlotLists_C00084, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Common_UpdateSlotLists_C00084(std::bit_cast<float>(c.scaleBits), gptr<void>(base), c.first, c.last);
                }
                // the model
                struct Expected { unsigned node; uint32_t floatBits; };
                std::vector<Expected> expected;
                if (c.first < c.last)
                {
                    int calls = 0;
                    for (std::size_t i = 0; i < slotCount; ++i)
                    {
                        if (c.slots[i].flags & 1u)
                            continue;
                        for (unsigned k : c.slots[i].list)
                        {
                            const uint32_t flags = k < c.nodeFlags.size() ? c.nodeFlags[k] : 0u;
                            if ((flags & 3u) == 0u)
                            {
                                expected.push_back({k, bits(std::bit_cast<float>(c.scaleBits) * std::bit_cast<float>(c.slots[i].floatBits))});
                                if (calls++ == c.cutAfterCall)
                                    break; // the callee zeroed this node's link: the walk ends
                            }
                        }
                    }
                }
                GA2T_CHECK(stubs().seen.size() == expected.size());
                for (std::size_t i = 0; i < expected.size() && i < stubs().seen.size(); ++i)
                {
                    const Seen &s = stubs().seen[i];
                    checkCallee(s, 0x40u);
                    GA2T_CHECK(s.a[0] == sxw(node(expected[i].node) + static_cast<uint32_t>(adjusts[expected[i].node])));
                    GA2T_CHECK(bits(s.f12) == expected[i].floatBits);
                }
                if (c.first < c.last)
                {
                    GA2T_CHECK(rd64(kStack - 0x40u) == kMark + 16u && rd64(kStack - 0x40u + 8u) == kMark + 17u);
                    GA2T_CHECK(rd64(kStack - 0x40u + 0x10u) == kMark + 18u && rd64(kStack - 0x40u + 0x18u) == kMark + 19u);
                    GA2T_CHECK(rd64(kStack - 0x40u + 0x20u) == kReturn);
                    GA2T_CHECK(rd32(kStack - 0x40u + 0x28u) == 0x40f00000u && rd32(kStack - 0x40u + 0x30u) == 0xc0900000u);
                }
                checkRestored(ctx);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113UpdateSlotLists);
}
GA2_END_DISC_NS
