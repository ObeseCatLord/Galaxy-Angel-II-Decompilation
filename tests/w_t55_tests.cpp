// Art-free tests of the wave t55 native (Game_UpdateEntryObjects_C01346, compiled once per disc). The function is run from a
// prepared state and compared with a model transcribed from that disc's instruction listing (register by register, so its shape
// differs from the native's). The callees' documented effects: Cg_SetBit30 sets or clears bit 30 of the word +0x10 of an object,
// Common_ReplaceReference_C00617 stores the value at +0x28 of an object whose word +8 is zero and adds one to the word +0x18
// of the value, Cg_SetTime stores the time at +0x30 of a kind 4 object (clamped to its duration) and sets bit 11 of its flags,
// Game_RemapEntryState gives 2 for the state word 3, Game_TestBit100 reads a bit of the bit set at +0x100 and
// Game_GetIndexedWord a word of the table at +0. (None of them uses the manager word +0, so it is not observable here.)
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t13.h"
#include "ga2/data_addr_wave_t55.h"
#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00100000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kObjs = 0x00840000u;    // the slot objects, 0x100 apart (k = the word index of the slot)
        constexpr uint32_t kTimeObj = 0x00848000u; // the kind 4 object of the word +4
        constexpr uint32_t kTimeDesc = 0x00848100u;
        constexpr uint32_t kEntries = 0x00850000u; // the entry objects, 0x10000 apart
        constexpr uint32_t kVals = 0x008E0000u;    // the referenced values, 0x100 apart (counter word +0x18)
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        int32_t R16(uint32_t a) { int16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, int32_t v) { const int16_t h = static_cast<int16_t>(v); std::memcpy(mem(a), &h, 2); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }
        uint32_t entryObj(uint32_t e) { return kEntries + 0x10000u * e; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        // The documented effects of the callees.
        void bit30(uint32_t o, bool on)
        {
            if (o == 0)
                return;
            W32(o + 0x10, on ? (R32(o + 0x10) | 0x40000000u) : (R32(o + 0x10) & 0xBFFFFFFFu));
        }
        void repl(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }

        struct Rng
        {
            uint32_t s;
            uint32_t next()
            {
                s = s * 1664525u + 1013904223u;
                return s >> 8;
            }
            uint32_t pick(uint32_t n) { return next() % n; }
        };

        // The numbers of the listings.
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kState = 0xCFC;       // the entry number E
        constexpr uint32_t kRemapState = 0xA98;  // the state word of entry E (0x30 bytes apart): Game_RemapEntryState
        constexpr uint32_t kObjectWord = 0xA8C;  // the object word of entry E, same stride
        constexpr uint32_t kTableCount = 5;
        constexpr uint32_t kTableAddr = kData_Tbl5_C01346;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kState = GA2_DISC_IS(EIGOU_2) ? 0xE3C : 0xE38;
        constexpr uint32_t kRemapState = GA2_DISC_IS(EIGOU_2) ? 0xBD8 : 0xBD4;
        constexpr uint32_t kObjectWord = (GA2_DISC_IS(EIGOU_2) ? 0xC : 8) + 0xBC0;
        constexpr uint32_t kTableCount = 6;
        constexpr uint32_t kTableAddr = kData_Tbl6B_C01346;
#else
        constexpr uint32_t kState = 0x10A4;
        constexpr uint32_t kRemapState = 0xE40;
        constexpr uint32_t kObjectWord = 4 + 0xE30;
        constexpr uint32_t kTableCount = 6;
        constexpr uint32_t kTableAddr = kData_Tbl6C_C01346;
#endif
        // the flags of the entry object are at (object + this) + 0x100 ...
        constexpr uint32_t kFlagsBase =
#if GA2_FAMILY_IS(C)
            0x5B60;
#else
            0x5B20;
#endif
        // the two halfwords (count, extra) of the entry object
        constexpr uint32_t kHalves =
#if GA2_FAMILY_IS(C)
            0x5C80;
#else
            0x5C40;
#endif
        // the word of the replaced references' table
        constexpr uint32_t kReplaceAt =
#if GA2_FAMILY_IS(A)
            0x118;
#elif GA2_FAMILY_IS(B)
            0x1A0;
#else
            0x168;
#endif

        struct Case
        {
            int32_t entry;         // E
            bool active;           // the state word of E is 3
            bool timeObject;       // the word +4 is set
            int32_t jump;          // the second argument
            int32_t cursor;        // the cursor word
            int32_t count, extra;  // the two halfwords
            uint32_t flagWord;
            bool second;           // family B: bit 11 of the entry's bit set
            uint32_t seed;
            uint32_t recordMode;   // family C: how the record table is filled
        };

        // The state of one case. Every slot word of the owner is its own object; the entry objects hold the bit set, the table words
        // and the halfwords; the tables of the program are written at their addresses.
        void setup(const Case &c)
        {
            std::memset(mem(kRegion), 0, kRegionSize);
            Rng r{c.seed};
            for (uint32_t k = 0; k < 0x80; ++k)
            {
                W32(obj(k) + 0x10, (r.next() ^ (r.next() << 24)) & 0x7FFFFFFFu);
                W32(val(k) + 0x18, 5u + k);
            }
            for (uint32_t w = 8; w < 0x200; w += 4)
                W32(kSelf + w, obj(w / 4));
            for (uint32_t k = 1; k < 8; ++k)
                W32(kSelf + kReplaceAt + 4 * k, val(k));
            W32(kSelf + 0, 0x1234u);
            W32(kSelf + 4, c.timeObject ? kTimeObj : 0u);
            W32(kTimeObj + 8, 4);
            W32(kTimeObj + 0x28, kTimeDesc);
            W16(kTimeDesc + 0xE, 0x7FFF);
            W32(kSelf + kState, static_cast<uint32_t>(c.entry));
            W32(kSelf + kState + 4, static_cast<uint32_t>(c.cursor));
            W32(kSelf + kState + (GA2_FAMILY_IS(C) ? 0x10u : 0xCu), c.flagWord);
            static const uint32_t others[] = {0, 1, 2, 4, 5, 0x80000000u, 0xFFFFFFFFu};
            for (uint32_t e = 0; e < 7; ++e)
            {
                W32(kSelf + kObjectWord + 0x30 * e, entryObj(e));
                W32(kSelf + kRemapState + 0x30 * e, e == static_cast<uint32_t>(c.entry) ? (c.active ? 3u : others[r.pick(7)]) : 3u);
                const uint32_t fb = entryObj(e) + kFlagsBase;
                for (uint32_t i = 0; i < 0x80; i += 4)
                    W32(fb + i, 0);
                W32(fb + 0x100, (r.next() ^ (r.next() << 24)) | (c.second ? 0x800u : 0u));
                if (!c.second)
                    W32(fb + 0x100, R32(fb + 0x100) & ~0x800u);
                W32(fb + 0x104, r.next() ^ (r.next() << 24));
                W16(entryObj(e) + kHalves, c.count);
                W16(entryObj(e) + kHalves + 2, c.extra);
            }
            // the table words and the word values they select
#if GA2_FAMILY_IS(A)
            static const int32_t thresholdWords[] = {-20, -10, -1, 0, 3, 5, 99, 100, 500, 1000, 5000};
#else
            static const int32_t smallWords[] = {-1, 0, 1, 2, 3, 4, 5, 6};
#endif
            static const int32_t thresholds[5] = {-10, 5, 100, 1000, 4000};
            for (uint32_t j = 0; j < 5; ++j)
                W32(kData_ThresholdTable5_2decf0 + 4 * j, static_cast<uint32_t>(thresholds[j]));
            for (uint32_t i = 0; i < kTableCount; ++i)
            {
                const uint32_t t = 1 + r.pick(24);
                W32(kTableAddr + 4 * i, t);
                for (uint32_t e = 0; e < 7; ++e)
                {
                    const uint32_t fb = entryObj(e) + kFlagsBase;
#if GA2_FAMILY_IS(A)
                    W32(fb + 4 * (t + 4), static_cast<uint32_t>(thresholdWords[r.pick(11)]));
#else
                    W32(fb + 4 * (t - 1), static_cast<uint32_t>(smallWords[r.pick(8)]));
#endif
                }
            }
#if GA2_FAMILY_IS(C)
            for (uint32_t e = 0; e < 7; ++e)
                for (uint32_t n = 0; n < 0x30; ++n)
                {
                    const uint32_t rec = entryObj(e) + 0x5DA0u + 0x124u * n;
                    static const int32_t sixes[] = {-1, 0, 5, -1, 3};
                    static const int32_t fours[] = {-1, 0, 1, 2, 7, 0, -4};
                    int32_t six = sixes[r.pick(5)], four = fours[r.pick(7)];
                    if (c.recordMode == 1) // all in use and (0 or less): the search runs to the end
                    {
                        six = 5;
                        four = r.pick(2) ? 0 : -3;
                    }
                    else if (c.recordMode == 2) // none in use
                    {
                        six = -1;
                    }
                    else if (c.recordMode == 3 && n == 40) // first match late
                    {
                        six = 1;
                        four = 2;
                    }
                    else if (c.recordMode == 3)
                    {
                        six = (n % 3 == 0) ? -1 : 2;
                        four = 0;
                    }
                    W16(rec + 6, six);
                    W16(rec + 4, four);
                }
#endif
        }

        // ------------------------------------------------------------------------------------------------ the models
                uint32_t slotWord(uint32_t offset) { return R32(kSelf + offset); }

        // The second half the families share: the clamp of the cursor and the limits (the halfwords are read from the entry's object).
        // Returns the registers s3 (64 bit, from a halfword), s4 (32 bit) as the listing keeps them; writes the words.
        struct Limits
        {
            uint64_t s3;
            int32_t s4;
            int32_t s5;
        };

#if !GA2_FAMILY_IS(C)
        Limits clampA(const Case &c, uint32_t base24, uint32_t objOffset, uint32_t cursorWord)
        {
            // lw v1, state; v0 = v1 * 3 << 4; v0 += (the list base); a0 = *(v0 + objOffset); lh s3 / lh a1
            const uint32_t v1 = R32(kSelf + kState);
            const uint32_t a0 = R32(kSelf + base24 + ((v1 * 3u) << 4) + objOffset);
            const int64_t s3 = static_cast<int16_t>(R16(a0 + kHalves));
            const int32_t a1 = static_cast<int16_t>(R16(a0 + kHalves + 2));
            const int32_t v1b = static_cast<int32_t>(static_cast<uint32_t>(s3) * 4u) + a1;
            int32_t v0 = v1b - 5;
            const int32_t s4 = v1b - 4;
            const int32_t a1b = v0;
            const bool a0lt = static_cast<int32_t>(R32(kSelf + cursorWord)) < v0;
            if (a0lt)
                v0 = static_cast<int32_t>(R32(kSelf + cursorWord));
            W32(kSelf + cursorWord + 4, static_cast<uint32_t>(s4));
            if (v0 < 0)
                v0 = 0;
            W32(kSelf + cursorWord, static_cast<uint32_t>(v0));
            if (c.jump != 0)
                W32(kSelf + cursorWord, static_cast<uint32_t>(a1b));
            return {static_cast<uint64_t>(s3), s4, 0};
        }
#endif

        void runModel(const Case &c)
        {
            if (R32(kSelf + 4) == 0)
                return;
            const auto remapIsTwo = [&] { return R32(kSelf + kRemapState + 0x30u * R32(kSelf + kState)) == 3u; };
            const auto timeAndFlags = [&](uint32_t firstSlot, uint32_t lastSlot, uint32_t flagWordOffset) {
                // lwc1 / cvt.s.w / mul.s with 0x3c888888; the Cg_SetTime of the object word +4
                const float t = static_cast<float>(static_cast<int32_t>(R32(kSelf + kState))) * ::ga2::floatFromBits(0x3C888888u);
                uint32_t bits;
                std::memcpy(&bits, &t, 4);
                W32(R32(kSelf + 4) + 0x30, bits);
                W32(R32(kSelf + 4) + 0x10, R32(R32(kSelf + 4) + 0x10) | 0x800u);
                const uint32_t a2 = R32(kSelf + flagWordOffset);
                bit30(slotWord(firstSlot), a2 < 1u);
                bit30(slotWord(firstSlot + 4), a2 < 1u);
                bit30(slotWord(lastSlot), a2 != 0u);
            };
#if GA2_FAMILY_IS(A)
            // zettai 0x151108 / mugen-2 0x1519b8
            if (remapIsTwo())
            {
                const uint32_t s6 = R32(kSelf + 0xC + ((R32(kSelf + kState) * 3u) << 4) + 0xA80) + 0x5B20u;
                for (uint32_t i = 0; i < 5; ++i)
                {
                    const uint32_t a1 = R32(kTableAddr + 4 * i);
                    const uint32_t s3 = (R32(s6 + 0x100 + (((a1 + 4) >> 5) << 2)) >> ((a1 + 4) & 31)) & 1u;
                    const int32_t word = static_cast<int32_t>(R32(s6 + ((a1 + 4) << 2)));
                    uint32_t s0 = 5;
                    for (uint32_t j = 0; j < 5; ++j)
                        if (word < static_cast<int32_t>(R32(kData_ThresholdTable5_2decf0 + 4 * j)))
                        {
                            s0 = j;
                            break;
                        }
                    bit30(R32(kSelf + 8 + 4 * i), s3 != 0);
                    if (s0 == 0)
                    {
                        bit30(R32(kSelf + 0xC + 0x10 + 4 * i), false);
                    }
                    else
                    {
                        repl(R32(kSelf + 0xC + 0x10 + 4 * i), R32(kSelf + 0xC + s0 * 4 + 0x10C));
                        bit30(R32(kSelf + 0xC + 0x10 + 4 * i), s3 != 0);
                    }
                    bit30(R32(kSelf + 0x30 + 4 * i), s3 != 0);
                }
            }
            else
            {
                for (uint32_t i = 0; i < 5; ++i)
                {
                    bit30(R32(kSelf + 8 + 4 * i), false);
                    bit30(R32(kSelf + 0x1C + 4 * i), false);
                    bit30(R32(kSelf + 0x30 + 4 * i), false);
                }
            }
            Limits lim{0, 0, 0};
            if (remapIsTwo())
            {
                lim = clampA(c, 0xC, 0xA80, 0xD00);
            }
            else
            {
                W32(kSelf + 0xD04, 0);
                W32(kSelf + 0xD00, 0xFFFFFFFFu);
                W32(kSelf + 0xD08, 0);
            }
            for (uint32_t s2 = 0; s2 < 10; ++s2)
                bit30(R32(kSelf + 0x44 + 4 * s2), s2 < lim.s3);
            for (int32_t s2 = 0; s2 < 0x29; ++s2)
                bit30(R32(kSelf + 0xC + 0x60 + 4 * static_cast<uint32_t>(s2)), s2 < lim.s4);
            timeAndFlags(0x110, 0x118, 0xD08);
#else
            // families B and C
            const uint32_t listBase =
#if GA2_FAMILY_IS(C)
                4;
#elif GA2_DISC_IS(EIGOU_2)
                0xC;
#else
                8;
#endif
            const uint32_t entryAddr = R32(kSelf + listBase + ((R32(kSelf + kState) * 3u) << 4) + (kObjectWord - listBase));
            const uint32_t fp = entryAddr + kFlagsBase;
            uint32_t p28 = 8, p2c = 0x38, p6 = 0x20, p5 = 0x50;
#if GA2_FAMILY_IS(B)
            if (((R32(fp + 0x100) >> 11) & 1u) != 0)
            {
                p28 = 0x68;
                p2c = 0x98;
                p6 = 0x80;
                p5 = 0xB0;
            }
            // the 24 objects, three rounds of eight (s0 = list + 4 + 8 r, s2 = self + 0xb4 + 8 r)
            {
                uint32_t s0 = kSelf + 8 + 4;
                uint32_t s2 = kSelf + 0xB4;
                for (int round = 0; round < 3; ++round)
                {
                    bit30(R32(s0), false);
                    bit30(R32(s2 - 0x90), false);
                    bit30(R32(s0 + 0x30), false);
                    bit30(R32(s2 - 0x60), false);
                    bit30(R32(s0 + 0x60), false);
                    bit30(R32(s2 - 0x30), false);
                    bit30(R32(s0 + 0x90), false);
                    bit30(R32(s2), false);
                    s0 += 8;
                    s2 += 8;
                }
            }
#endif
            constexpr uint32_t kReplaceWords = kReplaceAt; // the word table the replaced references come from
            if (remapIsTwo())
            {
                for (uint32_t i = 0; i < 6; ++i)
                {
                    const uint32_t t = R32(kTableAddr + 4 * i);
                    const uint32_t bit = (R32(fp + 0x100 + (((t + 5) >> 5) << 2)) >> ((t + 5) & 31)) & 1u;
                    const int32_t word = static_cast<int32_t>(R32(fp + ((t - 1) << 2)));
                    const int32_t s2 = word + (word < 3 ? 1 : 0);
                    bit30(R32(kSelf + p28 + 4 * i), bit != 0);
                    if (s2 != 0)
                    {
                        bit30(R32(kSelf + p5 + 4 * i), bit != 0);
                        repl(R32(kSelf + p6 + 4 * i), R32(kSelf + kReplaceWords + (static_cast<uint32_t>(s2) << 2)));
                        bit30(R32(kSelf + p6 + 4 * i), bit != 0);
                    }
                    else
                    {
                        bit30(R32(kSelf + p5 + 4 * i), false);
                        bit30(R32(kSelf + p6 + 4 * i), false);
                    }
                    bit30(R32(kSelf + p5 + 4 * i), bit != 0);
                    bit30(R32(kSelf + p2c + 4 * i), bit != 0);
                }
            }
            else
            {
                for (uint32_t k = 0; k < 6; ++k)
                {
                    bit30(R32(kSelf + p28 + 4 * k), false);
                    bit30(R32(kSelf + p6 + 4 * k), false);
                    bit30(R32(kSelf + p2c + 4 * k), false);
                    bit30(R32(kSelf + p5 + 4 * k), false);
                }
            }
#if GA2_FAMILY_IS(B)
            Limits lim{0, 0, 0};
            if (remapIsTwo())
            {
                lim = clampA(c, listBase, 0xBC0, kState + 4);
            }
            else
            {
                W32(kSelf + kState + 8, 0);
                W32(kSelf + kState + 4, 0xFFFFFFFFu);
                W32(kSelf + kState + 0xC, 0);
            }
            // the first nine objects from self + 0xc8, then 37 from self + 0xec
            for (uint32_t s2 = 0; s2 < 9; ++s2)
            {
#if GA2_DISC_IS(EIGOU_2)
                const uint32_t v0 = s2 + 7;
                const bool on = (v0 < static_cast<uint64_t>(lim.s3)) && v0 < 9u;
#else
                const bool on = s2 < lim.s3;
#endif
                bit30(R32(kSelf + 0xC8 + 4 * s2), on);
            }
            for (int32_t s2 = 0; s2 < 0x25; ++s2)
            {
#if GA2_DISC_IS(EIGOU_2)
                const bool on = (s2 + 0x1C) < lim.s4;
#else
                const bool on = s2 < lim.s4;
#endif
                bit30(R32(kSelf + 0xEC + 4 * static_cast<uint32_t>(s2)), on);
            }
            timeAndFlags(0x180, 0x188, kState + 0xC);
#else
            // eigou-1
            int32_t s5 = 0;
            int32_t s3 = 0;
            uint64_t s4w = 0;
            if (remapIsTwo())
            {
                const uint32_t a0 = R32(kSelf + 4 + ((R32(kSelf + kState) * 3u) << 4) + 0xE30);
                s4w = static_cast<uint64_t>(static_cast<int64_t>(R16(a0 + 0x5C80)));
                const int32_t a2 = R16(a0 + 0x5C82);
                uint32_t rec = a0 + 0x5DA0;
                int32_t found = 0;
                for (int32_t a1 = 0; a1 < 0x30; ++a1, rec += 0x124)
                {
                    if (R16(rec + 6) == -1)
                        continue;
                    const int32_t v0 = R16(rec + 4);
                    if (v0 == 1)
                    {
                        found = 0;
                        break;
                    }
                    if (!(v0 < 2))
                    {
                        found = a1 + 1;
                        break;
                    }
                }
                s5 = found;
                const int32_t v1 = static_cast<int32_t>(static_cast<uint32_t>(s4w) * 4u) + a2;
                int32_t v0 = v1 - 5;
                s3 = v1 - 4;
                const int32_t a1 = static_cast<int32_t>(R32(kSelf + 0x10A8));
                const int32_t save = v0;
                W32(kSelf + 0x10AC, static_cast<uint32_t>(s5));
                if (a1 < v0)
                    v0 = a1;
                W32(kSelf + 0x10B0, static_cast<uint32_t>(s3));
                if (v0 < 0)
                    v0 = 0;
                W32(kSelf + 0x10A8, static_cast<uint32_t>(v0));
                if (c.jump != 0)
                    W32(kSelf + 0x10A8, static_cast<uint32_t>(save));
            }
            else
            {
                W32(kSelf + 0x10AC, 0);
                W32(kSelf + 0x10A8, 0xFFFFFFFFu);
                W32(kSelf + 0x10B0, 0);
                W32(kSelf + 0x10B4, 0);
            }
            for (uint32_t s2 = 0; s2 < 11; ++s2)
                bit30(R32(kSelf + 8 + 0x60 + 4 * s2), s2 < s4w);
            for (int32_t s2 = 0; s2 < 0x2D; ++s2)
            {
                bool on = false;
                if (!(s2 < s5))
                    on = s2 < s3;
                bit30(R32(kSelf + 4 + 0x90 + 4 * static_cast<uint32_t>(s2)), on);
            }
            timeAndFlags(0x148, 0x150, 0x10B4);
#endif
#endif
        }

        int runOne(const Case &c, int *changedOut)
        {
            setup(c);
            const auto before = snap();
            runModel(c);
            const auto expected = snap();
            restore(before);
            Game_UpdateEntryObjects_C01346(gptr<void>(kSelf), c.jump);
            const auto got = snap();
            int changed = 0;
            for (size_t i = 0; i < before.size(); ++i)
                changed += before[i] != expected[i];
            if (changedOut)
                *changedOut = changed;
            if (got != expected)
            {
                for (size_t i = 0; i < got.size(); ++i)
                    if (got[i] != expected[i])
                    {
                        std::fprintf(stderr, "t55 mismatch at 0x%08x: expected %02x got %02x (entry %d active %d jump %d cursor %d count %d extra %d flagWord %x second %d seed %u mode %u)\n",
                                     static_cast<unsigned>(kRegion + i), expected[i], got[i], c.entry, c.active, c.jump, c.cursor, c.count, c.extra,
                                     c.flagWord, c.second, c.seed, c.recordMode);
                        break;
                    }
            }
            return got == expected ? 1 : 0;
        }

        void testUpdate()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));

            // nothing happens while the word +4 is zero
            {
                Case c{2, true, false, 1, 3, 4, 5, 0, true, 7, 0};
                int changed = 0;
                GA2T_CHECK(runOne(c, &changed) == 1);
                // the state words and the cursor stay as set up: the model changes nothing, so the memory is equal
                GA2T_CHECK(changed == 0);
            }

            static const int32_t cursors[] = {-7, 0, 4, 50};
            static const int32_t pairs[][2] = {{0, 0}, {3, 2}, {5, -1}, {-2, 3}, {8, 10}, {2, 40}, {-1, -1}, {12, 7}, {1, 3}, {9, -30}};
            uint32_t n = 0;
            int changed = 0;
            for (int32_t entry : {0, 2, 5})
                for (int active = 0; active < 2; ++active)
                    for (int jump = 0; jump < 2; ++jump)
                        for (int32_t cursor : cursors)
                            for (const auto &p : pairs)
                            {
                                ++n;
                                for (uint32_t mode = 0; mode < (GA2_FAMILY_IS(C) ? 4u : 1u); ++mode)
                                {
                                    const Case c{entry, active != 0, true, jump != 0 ? ((n & 1) != 0 ? 1 : -5) : 0, cursor, p[0], p[1],
                                                 (n % 3 == 0) ? 0u : 0x40000000u + n, (n & 1) != 0, 0x1000u + n * 7u + mode, mode};
                                    GA2T_CHECK(runOne(c, &changed) == 1);
                                    GA2T_CHECK(changed > 10);
                                }
                            }
            // a state word of another bit pattern in the upper bits would not be 3; a zero flag word and a nonzero one
            for (uint32_t fw : {0u, 1u, 0x80000000u})
            {
                const Case c{3, true, true, 0, 1, 9, 3, fw, true, 99u + fw, 3};
                GA2T_CHECK(runOne(c, &changed) == 1);
            }
        }
    } // namespace

    int runWt55()
    {
        installArena();
        const int before = counters().failures;
        auto *oldCtx = ::ga2::g_env.ctx;
        auto *oldRdram = ::ga2::g_env.rdram;
        testUpdate();
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt55);
} // namespace tests
GA2_END_DISC_NS
