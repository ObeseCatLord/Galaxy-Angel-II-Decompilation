// t114: art-free tests of the three "ask every child" natives C00347, C00360 and C00363 (src/common/w_t114_dispatch16.cpp), the
// first slice with indirect calls. The children's vtable entries point at stub handlers registered in the test function table
// (tests/w_t80_table.cpp) at addresses with no function. Expected values come from the listings: the callee sees a0 = child +
// the sign-extended i16 of the entry and a1 = the (masked) argument, sp = entry sp - 0x40 - 0x10 with the caller's s0..s5 and
// ra stored in the 0x40 byte frame; the result is 1 when any callee's whole 64-bit v0 is non-zero. Each case runs as a guest
// entry (the real call-in thunk) and as a C++ call.
#include "ga2gen.h"

#include "w_t114_support.h"

#include <cstdint>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t114;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kSelf = 0x00900400u, kChildBase = 0x00910000u, kVtBase = 0x00920000u,
                           kTable = 0x00930000u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kSaved[6] = {0x1111000000000010ull, 0x2222000000000020ull, 0x3333000000000030ull,
                                        0x4444000000000040ull, 0x5555000000000050ull, 0x6666000000000060ull};

        enum class Kind { C347, C360, C363 };
        uint32_t entryOffset(Kind k) { return k == Kind::C347 ? 0x10u : (k == Kind::C360 ? 0x08u : 0x20u); }
        uint32_t childAddress(unsigned slot) { return kChildBase + slot * 0x40u; }
        uint32_t entryAddress(Kind k) {
            switch (k) {
            case Kind::C347: return kAddr_Common_AnyChildVfn10_C00347;
            case Kind::C360: return kAddr_Common_AnyChildVfn08ByIndex_C00360;
            default: return kAddr_Common_AnyChildVfn20ByIndex_C00363;
            }
        }

        struct Slot
        {
            bool present = false;
            int16_t adjust = 0;
            unsigned stub = 0;
        };

        struct Expected
        {
            uint32_t child; // the object the call receives in a0 (low word): child + adjust
            unsigned stub;
        };

        struct Case
        {
            Kind kind = Kind::C347;
            Slot slots[16];
            uint32_t flag40 = 0, flag4c = 0;
            uint64_t arg = 0;     // C347: the whole a1
            int32_t index = 0;    // C360, C363: the index
            uint32_t word = 0;    // C360, C363: the table word at index
            std::vector<uint64_t> answers;
            std::function<void(unsigned, unsigned)> hook;
            std::vector<Expected> want;
            uint64_t wantArg = 0;
            int32_t wantResult = 0;
        };

        void runCase(const Case &c, bool guestEntry)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            StubScope stubs(scope.runtime);
            for (unsigned i = 0; i < 16; ++i)
            {
                w32(kSelf + i * 4u, c.slots[i].present ? childAddress(i) : 0u);
                if (!c.slots[i].present)
                    continue;
                const uint32_t vt = kVtBase + i * 0x40u;
                w32(childAddress(i), vt);
                w16(vt + entryOffset(c.kind), static_cast<uint16_t>(c.slots[i].adjust));
                w32(vt + entryOffset(c.kind) + 4u, stubAddress(c.slots[i].stub));
            }
            w32(kSelf + 0x40u, c.flag40);
            w32(kSelf + 0x4cu, c.flag4c);
            w32(kSelf + 0x48u, kTable);
            if (c.kind != Kind::C347)
                w32(kTable + (static_cast<uint32_t>(c.index) << 2), c.word);
            log().answers = c.answers;
            log().hook = c.hook;
            log().frameBase = kStack - 0x40u;
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            for (unsigned i = 0; i < 6; ++i)
                set(ctx, 16u + i, kSaved[i]);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            int32_t result = 0;
            if (guestEntry)
            {
                set(ctx, 4u, kSelf);
                set(ctx, 5u, c.kind == Kind::C347 ? c.arg : (0x5a5a5a5a00000000ull | static_cast<uint32_t>(c.index)));
                ctx.pc = entryAddress(c.kind);
                switch (c.kind)
                {
                case Kind::C347: ::ga2::abi::callin<&Common_AnyChildVfn10_C00347, 0u>(::ga2::g_arena, &ctx, &scope.runtime); break;
                case Kind::C360: ::ga2::abi::callin<&Common_AnyChildVfn08ByIndex_C00360, 0u>(::ga2::g_arena, &ctx, &scope.runtime); break;
                default: ::ga2::abi::callin<&Common_AnyChildVfn20ByIndex_C00363, 0u>(::ga2::g_arena, &ctx, &scope.runtime); break;
                }
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(c.wantResult)));
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u; // not the entry: a C++ call
                switch (c.kind)
                {
                case Kind::C347: result = Common_AnyChildVfn10_C00347(gptr<void>(kSelf), c.arg); break;
                case Kind::C360: result = Common_AnyChildVfn08ByIndex_C00360(gptr<void>(kSelf), c.index); break;
                default: result = Common_AnyChildVfn20ByIndex_C00363(gptr<void>(kSelf), c.index); break;
                }
            }
            GA2T_CHECK(result == c.wantResult);
            const auto &seen = log().calls;
            GA2T_CHECK(seen.size() == c.want.size());
            for (size_t i = 0; i < seen.size() && i < c.want.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == c.want[i].stub);
                GA2T_CHECK(static_cast<uint32_t>(seen[i].a0) == c.want[i].child);
                GA2T_CHECK(seen[i].a1 == c.wantArg);
                // the callee runs below the 0x40 byte frame and the 0x10 the call-out adds
                GA2T_CHECK(static_cast<uint32_t>(seen[i].sp) == kStack - 0x50u);
                for (unsigned r = 0; r < 6; ++r)
                    GA2T_CHECK(seen[i].frame[r] == kSaved[r]);
                GA2T_CHECK(seen[i].frame[6] == kReturn);
            }
            // the frame stays written, and the caller's sp, ra and callee-saved registers are its own again
            for (unsigned r = 0; r < 6; ++r)
                GA2T_CHECK(r64(kStack - 0x40u + r * 8u) == kSaved[r]);
            GA2T_CHECK(r64(kStack - 0x40u + 0x30u) == kReturn);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
            for (unsigned i = 0; i < 6; ++i)
                GA2T_CHECK(get(ctx, 16u + i) == kSaved[i]);
        }

        // The object: adjusts include negative and extreme i16 values.
        Case base(Kind kind)
        {
            Case c;
            c.kind = kind;
            const int16_t adjusts[16] = {0x10, -0x20, 0x7fff, -0x8000, 0, 8, -8, 0x100, -0x100, 0x30, -1, 1, 0x40, -0x40, 0x7ff0, -0x7ff0};
            for (unsigned i = 0; i < 16; ++i)
            {
                c.slots[i].present = true;
                c.slots[i].adjust = adjusts[i];
                c.slots[i].stub = i % 3u;
            }
            c.index = 0;
            return c;
        }

        void expectAll(Case &c)
        {
            c.want.clear();
            for (unsigned i = 0; i < 16; ++i)
                if (c.slots[i].present)
                    c.want.push_back({childAddress(i) + static_cast<uint32_t>(static_cast<int32_t>(c.slots[i].adjust)), c.slots[i].stub});
        }

        void both(const Case &c)
        {
            runCase(c, true);
            runCase(c, false);
        }

        // the cases of one kind; `argFor` builds the argument of the callee: C347 the whole a1 (masked when +0x4c is 0)
        void kindCases(Kind kind)
        {
            const bool byIndex = kind != Kind::C347;
            auto setArg = [&](Case &c, uint64_t whole, uint32_t word, bool masked) {
                if (byIndex)
                {
                    c.word = word;
                    const uint64_t extended = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
                    c.wantArg = masked ? (extended & 0xFFFFFFFFFF00FFFFull) : extended;
                }
                else
                {
                    c.arg = whole;
                    c.wantArg = masked ? (whole & 0xFFFFFFFFFF00FFFFull) : whole;
                }
            };
            // 1. the word +0x40 is non-zero: nothing is asked (any non-zero value, also with only the top bit set)
            for (const uint32_t flag : {1u, 0x80000000u, 0x00010000u})
            {
                Case c = base(kind);
                c.flag40 = flag;
                setArg(c, 0x1234567899AABBCCull, 0x00AA55AAu, true);
                c.answers = {1, 1, 1};
                c.wantResult = 0;
                both(c);
            }
            // 2. +0x4c zero: byte 2 of the argument is cleared, the upper word passes; nobody answers: 0
            {
                Case c = base(kind);
                setArg(c, 0x1234567899AABBCCull, 0x00AA55AAu, true);
                expectAll(c);
                c.wantResult = 0;
                both(c);
            }
            // 3. +0x4c non-zero (also a value with only high bits): the argument passes unchanged; one answer of 1 << 32 (a
            // zero low word, non-zero whole register) is enough
            for (const uint32_t flag4c : {1u, 0x80000000u})
            {
                Case c = base(kind);
                c.flag4c = flag4c;
                setArg(c, 0xFEDCBA9876FF0000ull | 0x1234u, 0xFF55AAEEu, false);
                expectAll(c);
                c.answers.assign(16, 0);
                c.answers[5] = 0x0000000100000000ull;
                c.wantResult = 1;
                both(c);
            }
            // 4. only the last child answers, with a negative low word; some slots are empty
            {
                Case c = base(kind);
                setArg(c, 0x00000000FFFFFFFFull, 0x80000001u, true);
                for (unsigned i : {0u, 3u, 4u, 9u})
                    c.slots[i].present = false;
                expectAll(c);
                c.answers.assign(12, 0);
                c.answers[11] = 0x80000000ull;
                c.wantResult = 1;
                both(c);
            }
            // 5. a single child in the last slot (slot 15) answers 0 (the whole register): result 0
            {
                Case c = base(kind);
                for (unsigned i = 0; i < 15; ++i)
                    c.slots[i].present = false;
                setArg(c, 0xFFFFFFFFFFFFFFFFull, 0x7FFFFFFFu, true);
                expectAll(c);
                c.wantResult = 0;
                both(c);
            }
            // 6. no child at all
            {
                Case c = base(kind);
                for (auto &s : c.slots)
                    s.present = false;
                setArg(c, 0, 0x1u, false);
                c.wantResult = 0;
                both(c);
            }
            // 7. a handler changes the slots after the first call: slot 1 becomes empty and slot 3 another object; the
            // listing reads each slot just before its call, so the later call goes to the new object
            {
                Case c = base(kind);
                setArg(c, 0x0123456789ABCDEFull, 0x00112233u, true);
                const uint32_t other = childAddress(20);
                c.hook = [&](unsigned, unsigned index) {
                    if (index != 0)
                        return;
                    w32(kSelf + 4u, 0u);
                    w32(kSelf + 12u, other);
                    w32(other, kVtBase + 20u * 0x40u);
                    w16(kVtBase + 20u * 0x40u + entryOffset(kind), 0xFFF8u);
                    w32(kVtBase + 20u * 0x40u + entryOffset(kind) + 4u, stubAddress(3));
                };
                c.want.clear();
                for (unsigned i = 0; i < 16; ++i)
                {
                    if (i == 1)
                        continue;
                    if (i == 3)
                        c.want.push_back({other - 8u, 3u});
                    else
                        c.want.push_back({childAddress(i) + static_cast<uint32_t>(static_cast<int32_t>(c.slots[i].adjust)), c.slots[i].stub});
                }
                c.answers.assign(15, 0);
                c.answers[2] = 0x2;
                c.wantResult = 1;
                both(c);
            }
            if (!byIndex)
                return;
            // 8. a zero table word gives 0 before anything is asked (also with a non-zero +0x40: nothing changes)
            for (const int32_t index : {0, 5, 0x40000002, -1})
            {
                Case c = base(kind);
                c.index = index;
                c.word = 0;
                c.answers = {1, 1, 1};
                c.wantResult = 0;
                both(c);
            }
            // 9. the index: shifted as 32 bits (0x40000002 -> byte offset 8), negative indexes reach below the table; the upper
            // half of the argument register is ignored (the guest entry loads garbage there)
            for (const int32_t index : {1, 5, 0x40000002, -1, -3})
            {
                Case c = base(kind);
                c.index = index;
                setArg(c, 0, 0x8055AABBu, true);
                expectAll(c);
                c.answers.assign(16, 0);
                c.answers[15] = 1;
                c.wantResult = 1;
                both(c);
            }
        }
    }

    int runW114Dispatch16Tests()
    {
        const int before = counters().failures;
        kindCases(Kind::C347);
        kindCases(Kind::C360);
        kindCases(Kind::C363);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114Dispatch16Tests);
}
GA2_END_DISC_NS
