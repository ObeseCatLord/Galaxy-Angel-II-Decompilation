// t135: art-free tests of the lib natives __si_type_info::vfn_3 (C05581) and __class_type_info::vfn_4 (C05585).
// Each case runs as a guest entry and as a C++ call; the stubs of tests/w_t115_support.h stand for the jalr targets (the registers
// t0..t3 a stub sees are recorded by an effect hook). Expected values are written out from the instruction listings; 
#include "ga2gen.h"

#include "w_t129_support.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;
    using ::t129test::CtxGuard;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kOther = 0x00900100u, kThird = 0x00900200u, kBase = 0x00910000u, kBaseVt = 0x00920000u,
                           kText = 0x00930000u, kResult = 0x00940000u;
        constexpr uint64_t kAnswer = 0x8877665544332211ull;

        void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        // a slot holding a pointer to a string
        void slot(uint32_t at, uint32_t textAddress) { put32(at, textAddress); }

        // The registers t0..t3 a stub sees.
        std::vector<std::array<uint64_t, 4>> &tRegs()
        {
            static std::vector<std::array<uint64_t, 4>> v;
            return v;
        }
        void recordT(unsigned, R5900Context *ctx) { tRegs().push_back({get(*ctx, 8u), get(*ctx, 9u), get(*ctx, 10u), get(*ctx, 11u)}); }

        // ================================================================ C05581
        struct SiCase
        {
            uint64_t a1 = 3;
            uint64_t a2 = 0x1122334455667788ull;
            uint64_t t0 = 0x10, t2 = 0x10, t1 = kOther, a3 = kThird;
            bool selfMatchesT1 = false, selfMatchesA3 = false;
            int16_t adjust = -0x28;
        };

        void siCase(const SiCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            tRegs().clear();
            stubs().effect = &recordT;
            putText(kText, "alpha");
            putText(kText + 0x20u, "beta");
            slot(kSelf, kText);
            slot(kOther, c.selfMatchesT1 ? kText : kText + 0x20u);
            slot(kThird, c.selfMatchesA3 ? kText : kText + 0x20u);
            put32(kSelf + 8u, kBase);
            put32(kBase + 4u, kBaseVt);
            put16(kBaseVt + 0x18u, static_cast<uint16_t>(c.adjust));
            put32(kBaseVt + 0x1Cu, stubAddress(0));
            stubs().results[0] = {kAnswer};
            for (unsigned i = 0; i < 4u; ++i)
                put32(kResult + 4u * i, 0xCAFE0000u + i);
            const uint64_t got = invoke<&__si_type_info_vfn_3>(env, guest, kAddr___si_type_info_vfn_3, uint64_t{kSelf}, static_cast<int64_t>(c.a1), c.a2,
                                                                c.a3, c.t0, c.t1, c.t2, uint64_t{kResult});
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const auto &seen = stubs().seen;
            const uint32_t a2w = static_cast<uint32_t>(c.a2), t0w = static_cast<uint32_t>(c.t0);
            const bool sameOffsets = c.t0 == c.t2;
            if (sameOffsets && c.selfMatchesT1)
            {
                GA2T_CHECK(got == 0u && seen.empty());
                GA2T_CHECK(get32(kResult + 8u) == a2w && get32(kResult) == 0xCAFE0000u && get32(kResult + 4u) == 0xCAFE0001u && get32(kResult + 12u) == 0xCAFE0003u);
            }
            else if (c.selfMatchesA3)
            {
                GA2T_CHECK(got == 0u && seen.empty());
                GA2T_CHECK(get32(kResult + 4u) == a2w && get32(kResult) == t0w && get32(kResult + 8u) == 0xCAFE0002u);
                const int64_t a1 = static_cast<int64_t>(c.a1);
                uint32_t word = 0xCAFE0003u;
                if (a1 >= 0)
                {
                    const int64_t difference = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(c.t2) - static_cast<uint32_t>(c.t0)));
                    word = (difference == a1) ? 6u : 1u;
                }
                else if (a1 == -2)
                    word = 1u;
                GA2T_CHECK(get32(kResult + 12u) == word);
            }
            else
            {
                GA2T_CHECK(got == kAnswer);
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kBase + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                    GA2T_CHECK(seen[0].a1 == c.a1 && seen[0].a2 == c.a2 && seen[0].a3 == c.a3);
                    GA2T_CHECK(seen[0].sp == kStack - 0x50u - kCalloutGap);
                    for (unsigned i = 0; i < 8u; ++i)
                        GA2T_CHECK(seen[0].frame[i] == pattern(16 + i));
                    GA2T_CHECK(seen[0].frame[8] == kReturn);
                }
                GA2T_CHECK(tRegs().size() == 1u && tRegs()[0][0] == c.t0 && tRegs()[0][1] == c.t1 && tRegs()[0][2] == c.t2 && tRegs()[0][3] == kResult);
                for (unsigned i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(kResult + 4u * i) == 0xCAFE0000u + i);
            }
            GA2T_CHECK(env.preserved());
            stubs().effect = nullptr;
        }
    }

    int runW135SiTypeInfo()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            SiCase c;
            // equal offsets and self matches the slot t1: the result's word +8
            c.selfMatchesT1 = true;
            siCase(c, guest);
            c.selfMatchesA3 = true; // t1 wins when the offsets are equal
            siCase(c, guest);
            // different offsets: t1 is not asked; self matching a3 fills the result
            c = SiCase{};
            c.t0 = 0x10; c.t2 = 0x30; c.selfMatchesT1 = true; c.selfMatchesA3 = true;
            for (const uint64_t a1 : {uint64_t{0x20}, uint64_t{0x21}, uint64_t{0}, uint64_t{0x100000020ull}, ~uint64_t{1} /* -2 */,
                                       ~uint64_t{0} /* -1 */, ~uint64_t{2}, uint64_t{0x8000000000000000ull}})
            {
                c.a1 = a1;
                siCase(c, guest);
            }
            // equal offsets, t1 does not match, a3 does
            c = SiCase{};
            c.selfMatchesA3 = true;
            c.a1 = 0;
            siCase(c, guest);
            // the upper halves of the offsets differ: not equal, so only a3 is asked
            c = SiCase{};
            c.t0 = 0x1000000010ull; c.t2 = 0x10; c.selfMatchesT1 = true; c.selfMatchesA3 = true;
            c.a1 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0x10u - 0x10u)));
            siCase(c, guest);
            // nothing matches: the base class is asked with every register
            c = SiCase{};
            siCase(c, guest);
            c.t0 = 5; c.t2 = 9; c.adjust = 0x1230; c.a1 = ~uint64_t{4};
            siCase(c, guest);
            c.adjust = 0;
            siCase(c, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135SiTypeInfo);

    // ==================================================================== C05585
    namespace
    {
        constexpr uint32_t kObject = 0x00900000u, kArray = 0x00910000u, kArray2 = 0x00911000u, kTypes = 0x00920000u, kVts = 0x00930000u,
                           kName = 0x00940000u, kOtherSlot = 0x00950000u, kPointers = 0x00960000u;
        bool g_swapArray = false;

        struct ClassCase
        {
            std::vector<uint32_t> flags;     // the entries' flags words (entry i: type object i)
            std::vector<uint64_t> answers;   // the stub's answers in call order
            int64_t a1 = 7;
            uint64_t a2 = kOtherSlot, a3 = 0, t0 = 0x55;
            bool rootMatches = false;        // C05571(a2, object): the slot at a2 holds the same text as the object's
            bool swapArray = false;          // the first call replaces the array word by a second array with flags2
            std::vector<uint32_t> flags2;
        };
        int16_t adjustOf(size_t i) { return static_cast<int16_t>(0x10 * static_cast<int>(i) - 0x30); }

        void classCase(const ClassCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            putText(kName, "gamma");
            putText(kName + 0x20u, "delta");
            slot(kObject, kName);
            slot(kOtherSlot, c.rootMatches ? kName : kName + 0x20u);
            put32(kObject + 8u, kArray);
            put32(kObject + 0xCu, static_cast<uint32_t>(c.flags.size()));
            for (size_t i = 0; i < c.flags.size(); ++i)
            {
                const uint32_t type = kTypes + 0x100u * static_cast<uint32_t>(i), vt = kVts + 0x40u * static_cast<uint32_t>(i);
                put32(kArray + 8u * static_cast<uint32_t>(i), type);
                put32(kArray + 8u * static_cast<uint32_t>(i) + 4u, c.flags[i]);
                put32(kArray2 + 8u * static_cast<uint32_t>(i), type);
                put32(kArray2 + 8u * static_cast<uint32_t>(i) + 4u, i < c.flags2.size() ? c.flags2[i] : 0u);
                put32(type + 4u, vt);
                put16(vt + 0x20u, static_cast<uint16_t>(adjustOf(i)));
                put32(vt + 0x24u, stubAddress(0));
                // the word the displacement of a bit-29 entry points at (offset = 8 + 0x10 * i from a3)
                put32(kPointers + 8u + 0x10u * static_cast<uint32_t>(i), 0x70000000u + static_cast<uint32_t>(i));
            }
            g_swapArray = c.swapArray;
            stubs().effect = [](unsigned, R5900Context *) {
                if (g_swapArray)
                    put32(kObject + 8u, kArray2);
            };
            stubs().results[0] = c.answers;
            const uint64_t got = invoke<&__class_type_info_vfn_4>(env, guest, kAddr___class_type_info_vfn_4, uint64_t{kObject}, c.a1, c.a2, c.a3,
                                                                   c.t0);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            // the listing's walk, written out
            struct Want
            {
                uint64_t a0, a1, a2, a3, t0;
            };
            std::vector<Want> want;
            uint64_t result = 1;
            bool swapped = false;
            if (c.a3 == c.t0 && c.rootMatches)
                result = 6;
            else
            {
                for (size_t i = c.flags.size(); i-- > 0;)
                {
                    const uint32_t f = swapped ? (i < c.flags2.size() ? c.flags2[i] : 0u) : c.flags[i];
                    const uint32_t bit29 = (f >> 29) & 1u;
                    if ((f >> 30) != 1u || (bit29 != 0u && c.a1 == -3))
                        continue;
                    const int32_t displacement = static_cast<int32_t>(f << 3) >> 3;
                    uint64_t pointer = 0;
                    if (c.a3 != 0)
                    {
                        const uint32_t sum = static_cast<uint32_t>(c.a3) + static_cast<uint32_t>(displacement);
                        pointer = bit29 != 0u ? sx(get32(sum)) : sx(sum);
                    }
                    want.push_back({sx(kTypes + 0x100u * static_cast<uint32_t>(i) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(i)))),
                                    static_cast<uint64_t>(c.a1), c.a2, pointer, c.t0});
                    const uint64_t answer = want.size() <= c.answers.size() ? c.answers[want.size() - 1u] : 0u;
                    if (c.swapArray)
                        swapped = true;
                    if (!(static_cast<int64_t>(answer) < 4))
                    {
                        const uint32_t again = swapped ? (i < c.flags2.size() ? c.flags2[i] : 0u) : c.flags[i];
                        result = answer | ((again >> 29) & 1u);
                        break;
                    }
                }
            }
            GA2T_CHECK(got == result);
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == want.size());
            for (size_t i = 0; i < seen.size() && i < want.size(); ++i)
            {
                GA2T_CHECK(seen[i].a0 == want[i].a0 && seen[i].a1 == want[i].a1 && seen[i].a2 == want[i].a2 && seen[i].a3 == want[i].a3);
                GA2T_CHECK(seen[i].sp == kStack - 0x50u - kCalloutGap);
                GA2T_CHECK(seen[i].frame[0] == pattern(16) && seen[i].frame[1] == pattern(17) && seen[i].frame[7] == pattern(23));
                GA2T_CHECK(seen[i].frame[8] == pattern(30) && seen[i].frame[9] == kReturn);
            }
            GA2T_CHECK(env.preserved());
            stubs().effect = nullptr;
        }
    }

    int runW135ClassTypeInfo()
    {
        const int before = counters().failures;
        constexpr uint32_t k01 = 0x40000000u, k01b = 0x60000000u, k00 = 0u, k10 = 0x80000000u, k11 = 0xC0000000u;
        for (const bool guest : {true, false})
        {
            ClassCase c;
            // a3 == t0 and C05571 true: 6 without calls; a3 != t0 (or the slot differs): the walk
            c.flags = {k01 | 8u};
            c.a3 = 0x40; c.t0 = 0x40; c.rootMatches = true;
            classCase(c, guest);
            c.t0 = 0x41;
            classCase(c, guest); // not equal registers: no 6
            c.t0 = 0x40; c.rootMatches = false;
            classCase(c, guest);
            c.a3 = 0x1000000040ull; c.t0 = 0x40; c.rootMatches = true; // upper halves differ: not equal
            classCase(c, guest);
            // no entries: 1
            c = ClassCase{};
            classCase(c, guest);
            // entries whose top bits are not 01 are skipped (00, 10, 11): 1 and no call
            c.flags = {k00 | 8u, k10 | 8u, k11 | 8u, 0x20000008u};
            classCase(c, guest);
            // the walk is from the last entry to the first; answers below 4 go on (also negative as 64 bit), 4 and more stop
            c.flags = {k01 | 8u, k01 | 0x18u, k00, k01 | 0x38u};
            c.answers = {3, 0xFFFFFFFFFFFFFFFFull, 2};
            classCase(c, guest);
            c.answers = {3, 4};
            classCase(c, guest);
            c.answers = {0x100000000ull}; // above 4 as a 64 bit value: stops at once
            classCase(c, guest);
            c.answers = {0xFFFFFFFF80000000ull, 0x80000000ull}; // negative continues; 0x80000000 is positive: stops
            classCase(c, guest);
            // bit 29: the result gets it OR-ed; with a1 == -3 such entries are skipped
            c.flags = {k01 | 8u, k01b | 8u};
            c.answers = {5};
            classCase(c, guest);
            c.a1 = -3;
            classCase(c, guest);
            c.answers = {7};
            classCase(c, guest);
            // the pointer argument: a3 + displacement (sign-extended 29 bits), the word at that address with bit 29, a3 == 0 passes 0
            c.a1 = 7; c.a3 = kPointers; c.t0 = 1;
            c.flags = {k01 | 8u, k01b | 0x18u, k01 | 0x1FFFFFF0u, k01 | 0x10000000u};
            c.answers = {1, 1, 1, 1};
            classCase(c, guest);
            c.a3 = 0x7FFFFFF0u; // the sum wraps into a sign-extended pointer
            c.flags = {k01 | 0x20u, k01 | 0x1FFFFFFFu};
            classCase(c, guest);
            // the answer ends the walk with the array word read again: the replacement array decides bit 29
            c = ClassCase{};
            c.flags = {k01 | 8u, k01 | 8u};
            c.answers = {6};
            c.swapArray = true;
            c.flags2 = {k01 | 8u, k01b | 8u};
            classCase(c, guest);
            c.answers = {2, 4};
            classCase(c, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135ClassTypeInfo);
}
GA2_END_DISC_NS
