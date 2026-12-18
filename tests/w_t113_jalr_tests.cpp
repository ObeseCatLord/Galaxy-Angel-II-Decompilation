// Art-free tests of the t113 natives that are a jalr through a pointer: __get_eh_context C05519 (src/lib/w_t113_eh_context.cpp) and
// C00119, C06080, C06079 (src/common/w_t113_virtual.cpp). The callee is a stub handler registered in the test function table
// (tests/w_t113_support.h). Every case runs as a guest entry (the real call-in thunk, which also checks sp / ra / pc on return)
// and as a C++ call. Expected values come from the listings: the callee's a0.. registers, the frame the original builds around the
// jalr (the callee runs below it, the call-out adds 0x10 more), the returned v0, and the stores to the objects.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t113.h"
#include "w_t113_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kHandler0 = 0x002bff00u, kHandler1 = 0x002bff40u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kMark = 0x4b5a690000000000ull;
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        uint64_t rd64(uint32_t a) { return ::ga2::load<uint64_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }

        void seedRegisters(R5900Context &ctx)
        {
            fillRegisters(ctx);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
        }
        void checkRestored(R5900Context &ctx)
        {
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn);
        }
        // the callee runs below the frame of `frame` bytes and the call-out's own 0x10, and finds the caller's ra at sp + 0x10
        void checkCallee(const Seen &s, uint32_t frame)
        {
            GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - frame);
            if (frame == 0x10u)
                GA2T_CHECK(s.savedAtSp16 == kReturn); // the frame base holds ra (the call-out's own 0x10 is below it)
        }
    }

    // ------------------------------------------------------------------------------------------------ C05519
    int runW113EhContext()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            for (const uint64_t result : {0x8877665544332211ull, 0ull, 0xffffffff00000001ull, 0x00000000ffffffffull})
            {
                stubs().seen.clear();
                stubs().result[0] = result;
                wr32(kData_Ptr_2d1cfc_t113, kHandler0);
                seedRegisters(ctx);
                uint64_t got;
                if (guest)
                {
                    ctx.pc = kAddr___get_eh_context;
                    ::ga2::abi::callin<&__get_eh_context, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                    got = get(ctx, 2u);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    got = __get_eh_context();
                }
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (stubs().seen.size() == 1u)
                {
                    const Seen &s = stubs().seen[0];
                    checkCallee(s, 0x10u);
                    // nothing in the delay slot: the argument registers pass through
                    for (unsigned i = 0; i < 4; ++i)
                        GA2T_CHECK(s.a[i] == kMark + 4u + i);
                }
                GA2T_CHECK(rd64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(got == result);
                checkRestored(ctx);
            }
            // a pointer variable naming another stub
            GA2T_CHECK(table.add<1>(kHandler1));
            stubs().seen.clear();
            stubs().result[1] = 0x1234u;
            wr32(kData_Ptr_2d1cfc_t113, kHandler1);
            seedRegisters(ctx);
            ctx.pc = 0x00400100u;
            GA2T_CHECK(__get_eh_context() == 0x1234u);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].slot == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113EhContext);

    // ------------------------------------------------------------------------------------------------ C00119
    int runW113SetFlag2AndCallVirtual()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        constexpr uint32_t object = 0x00900400u, vtable = 0x00910000u;
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            for (const int32_t adjust : {0x20, -0x10, 0, 0x7fff, -0x8000})
            {
                for (const uint32_t flags : {0u, 1u, 2u, 0xffffffffu, 0x80000000u, 0x00010004u})
                {
                    for (const uint64_t result : {0x8877665544332211ull, 0ull})
                    {
                        stubs().seen.clear();
                        stubs().result[0] = result;
                        uint32_t flagAtCall = 0;
                        stubs().hook = [&](unsigned, const Seen &) { flagAtCall = rd32(object + 0x3Cu); };
                        wr32(object + 8u, vtable);
                        wr32(object + 0x3Cu, flags);
                        ::ga2::store<uint16_t>(vtable + 0x18u, static_cast<uint16_t>(adjust));
                        wr32(vtable + 0x1Cu, kHandler0);
                        seedRegisters(ctx);
                        uint64_t got;
                        if (guest)
                        {
                            set(ctx, 4u, object);
                            ctx.pc = kAddr_Common_SetFlag2AndCallVirtual_C00119;
                            ::ga2::abi::callin<&Common_SetFlag2AndCallVirtual_C00119, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                            got = get(ctx, 2u);
                        }
                        else
                        {
                            ctx.pc = 0x00400100u;
                            got = Common_SetFlag2AndCallVirtual_C00119(gptr<void>(object));
                        }
                        GA2T_CHECK(stubs().seen.size() == 1u);
                        if (stubs().seen.size() == 1u)
                        {
                            const Seen &s = stubs().seen[0];
                            checkCallee(s, 0x10u);
                            GA2T_CHECK(s.a[0] == sxw(object + static_cast<uint32_t>(adjust)));
                            GA2T_CHECK(s.a[1] == sxw(kHandler0));                              // a1 = the function
                            GA2T_CHECK(s.a[2] == sxw(static_cast<uint32_t>(adjust)));          // a2 = the halfword, sign-extended
                            GA2T_CHECK(s.a[3] == kMark + 7u);
                        }
                        GA2T_CHECK(flagAtCall == (flags | 2u));
                        GA2T_CHECK(rd32(object + 0x3Cu) == (flags | 2u));
                        GA2T_CHECK(rd32(object + 8u) == vtable);
                        GA2T_CHECK(rd64(kStack - 0x10u) == kReturn);
                        GA2T_CHECK(got == result);
                        checkRestored(ctx);
                    }
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113SetFlag2AndCallVirtual);

    namespace
    {
        // objects of the C06080 / C06079 tests: vtable pointer at +4, the slot entry at vtable + slotOffset
        constexpr uint32_t kObjects = 0x00920000u, kVtables = 0x00921000u, kRecords = 0x00910000u;
        constexpr int32_t kAdjust[4] = {0x30, -0x20, 0, 0x7ff0};
        uint32_t objectAt(unsigned i) { return kObjects + 0x100u * i; }
        void makeObjects(uint32_t slotOffset)
        {
            for (unsigned i = 0; i < 4; ++i)
            {
                const uint32_t vt = kVtables + 0x80u * i;
                wr32(objectAt(i) + 4u, vt);
                ::ga2::store<uint16_t>(vt + slotOffset, static_cast<uint16_t>(kAdjust[i]));
                wr32(vt + slotOffset + 4u, kHandler0);
            }
        }
    }

    // ------------------------------------------------------------------------------------------------ C06080
    int runW113CallVirtualOnPointerRecords()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        struct Case
        {
            uint64_t begin, end;
            std::vector<int> objects; // per record: object index or -1 (null pointer); the calls the listing makes are the non-null ones
            uint64_t expectedCalls;   // how many records are processed
        };
        const Case cases[] = {
            {kRecords, kRecords, {}, 0},
            {kRecords, kRecords + 8u, {-1}, 0},
            {kRecords, kRecords + 8u, {2}, 1},
            {kRecords, kRecords + 32u, {0, -1, 1, 2}, 3},
            {kRecords, kRecords + 32u, {-1, -1, -1, -1}, 0},
            {kRecords, kRecords + 24u, {3, 3, 0}, 3},
            // whole-register compares: equal registers with upper bits set make no call at all
            {0x0000000100910000ull, 0x0000000100910000ull, {1}, 0},
            // a begin with upper bits set differs from end although the low words could match: the record at its low word is
            // processed, the sign-extended cursor then reaches end
            {0x0000000100910010ull, kRecords + 0x18u, {-1, -1, 1, 2, 3}, 1},
        };
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            for (const Case &c : cases)
            {
                stubs().seen.clear();
                stubs().result[0] = 0x8877665544332211ull;
                stubs().hook = nullptr;
                makeObjects(0x18u);
                for (std::size_t i = 0; i < c.objects.size(); ++i)
                {
                    wr32(kRecords + 8u * static_cast<uint32_t>(i), c.objects[i] < 0 ? 0u : objectAt(static_cast<unsigned>(c.objects[i])));
                    wr32(kRecords + 8u * static_cast<uint32_t>(i) + 4u, 0xA5A5A5A5u);
                }
                seedRegisters(ctx);
                const uint64_t third = 0x12345678abcdef99ull;
                uint64_t got;
                if (guest)
                {
                    set(ctx, 4u, c.begin);
                    set(ctx, 5u, c.end);
                    set(ctx, 6u, third);
                    ctx.pc = kAddr_Common_CallVirtualOnPointerRecords_C06080;
                    ::ga2::abi::callin<&Common_CallVirtualOnPointerRecords_C06080, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                    got = get(ctx, 2u);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    got = Common_CallVirtualOnPointerRecords_C06080(c.begin, c.end, static_cast<uint8_t>(third));
                }
                // the records the walk visits: from the low word of begin on, 8 bytes at a time
                std::vector<int> visited;
                {
                    uint64_t cursor = c.begin;
                    uint32_t at = static_cast<uint32_t>(cursor);
                    if (cursor != c.end)
                        for (;;)
                        {
                            const std::size_t index = (at - kRecords) / 8u;
                            visited.push_back(index < c.objects.size() ? c.objects[index] : -1);
                            at += 8u;
                            cursor = sxw(at);
                            if (cursor == c.end)
                                break;
                        }
                }
                std::vector<int> calls;
                for (int o : visited)
                    if (o >= 0)
                        calls.push_back(o);
                GA2T_CHECK(stubs().seen.size() == calls.size());
                for (std::size_t i = 0; i < calls.size() && i < stubs().seen.size(); ++i)
                {
                    const Seen &s = stubs().seen[i];
                    checkCallee(s, 0x30u);
                    GA2T_CHECK(s.a[0] == sxw(objectAt(static_cast<unsigned>(calls[i])) + static_cast<uint32_t>(kAdjust[calls[i]])));
                    GA2T_CHECK(s.a[1] == sxw(objectAt(static_cast<unsigned>(calls[i]))));
                }
                GA2T_CHECK(calls.size() == c.expectedCalls);
                // the frame: the low byte of the third argument at +0, s0, s1 and ra at +0x10, +0x18, +0x20
                GA2T_CHECK(*mem(kStack - 0x30u) == 0x99);
                GA2T_CHECK(rd64(kStack - 0x30u + 0x10u) == kMark + 16u && rd64(kStack - 0x30u + 0x18u) == kMark + 17u);
                GA2T_CHECK(rd64(kStack - 0x30u + 0x20u) == kReturn);
                GA2T_CHECK(got == 0x99u); // lbu: zero-extended low byte
                checkRestored(ctx);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113CallVirtualOnPointerRecords);

    // ------------------------------------------------------------------------------------------------ C06079
    int runW113ReleasePointerRecordsBackward()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        constexpr uint32_t endWord = 0x00930000u, beginWord = 0x00930010u;
        struct Case
        {
            std::vector<int> objects;
            int popExtraOnCall; // the callee of that call (0-based) also lowers the end word by 8 (-1: none)
            std::vector<unsigned> expectedRecords; // records (index) whose object is released, in order
        };
        const Case cases[] = {
            {{}, -1, {}},
            {{1}, -1, {0}},
            {{-1}, -1, {}},
            {{0, 1, 2, 3}, -1, {3, 2, 1, 0}},
            {{0, -1, 2, -1}, -1, {2, 0}},
            {{-1, -1, -1}, -1, {}},
            {{2, 3, 0, 1}, 0, {3, 1, 0}},
        };
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            for (const Case &c : cases)
            {
                stubs().seen.clear();
                stubs().result[0] = 0x8877665544332211ull;
                makeObjects(0x38u);
                const uint32_t n = static_cast<uint32_t>(c.objects.size());
                for (uint32_t i = 0; i < n; ++i)
                {
                    wr32(kRecords + 8u * i, c.objects[i] < 0 ? 0u : objectAt(static_cast<unsigned>(c.objects[i])));
                    wr32(kRecords + 8u * i + 4u, 0xA5A5A5A5u);
                }
                wr32(endWord, kRecords + 8u * n);
                wr32(beginWord, kRecords);
                unsigned callNumber = 0;
                std::vector<std::pair<uint32_t, uint32_t>> atCall; // (record word, end word) when the callee runs
                stubs().hook = [&](unsigned, const Seen &s) {
                    const uint32_t end = rd32(endWord);
                    // the record being released is the one 8 bytes below the end the original read (not yet cleared)
                    atCall.emplace_back(end, rd32(end - 8u));
                    (void)s;
                    if (static_cast<int>(callNumber) == c.popExtraOnCall)
                        wr32(endWord, end - 8u);
                    ++callNumber;
                };
                seedRegisters(ctx);
                const uint64_t third = 0xfedcba9876543217ull;
                uint64_t got;
                if (guest)
                {
                    set(ctx, 4u, endWord);
                    set(ctx, 5u, beginWord);
                    set(ctx, 6u, third);
                    ctx.pc = kAddr_Common_ReleasePointerRecordsBackward_C06079;
                    ::ga2::abi::callin<&Common_ReleasePointerRecordsBackward_C06079, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                    got = get(ctx, 2u);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    got = Common_ReleasePointerRecordsBackward_C06079(gptr<uint32_t>(endWord), gptr<uint32_t>(beginWord), static_cast<uint8_t>(third));
                }
                GA2T_CHECK(stubs().seen.size() == c.expectedRecords.size());
                for (std::size_t i = 0; i < c.expectedRecords.size() && i < stubs().seen.size(); ++i)
                {
                    const unsigned record = c.expectedRecords[i];
                    const unsigned object = static_cast<unsigned>(c.objects[record]);
                    const Seen &s = stubs().seen[i];
                    checkCallee(s, 0x30u);
                    GA2T_CHECK(s.a[0] == sxw(objectAt(object) + static_cast<uint32_t>(kAdjust[object])));
                    GA2T_CHECK(s.a[1] == 3u);
                    GA2T_CHECK(s.a[2] == sxw(objectAt(object)));
                    GA2T_CHECK(s.a[3] == kMark + 7u);
                    if (i < atCall.size())
                        GA2T_CHECK(atCall[i].second == objectAt(object)); // not yet cleared when the callee runs
                }
                // the released records are cleared, the others keep their pointer; the second words are untouched
                for (uint32_t i = 0; i < n; ++i)
                {
                    bool released = false;
                    for (unsigned r : c.expectedRecords)
                        released = released || r == i;
                    const uint32_t expected = released || c.objects[i] < 0 ? 0u : objectAt(static_cast<unsigned>(c.objects[i]));
                    GA2T_CHECK(rd32(kRecords + 8u * i) == expected);
                    GA2T_CHECK(rd32(kRecords + 8u * i + 4u) == 0xA5A5A5A5u);
                }
                GA2T_CHECK(rd32(endWord) == kRecords); // the end comes down to the begin
                GA2T_CHECK(rd32(beginWord) == kRecords);
                GA2T_CHECK(*mem(kStack - 0x30u) == 0x17);
                GA2T_CHECK(rd64(kStack - 0x30u + 0x10u) == kMark + 16u && rd64(kStack - 0x30u + 0x18u) == kMark + 17u);
                GA2T_CHECK(rd64(kStack - 0x30u + 0x20u) == kMark + 18u && rd64(kStack - 0x30u + 0x28u) == kReturn);
                GA2T_CHECK(got == 0x17u);
                checkRestored(ctx);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113ReleasePointerRecordsBackward);
}
GA2_END_DISC_NS
