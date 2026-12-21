// t150: art-free tests of C07190, C07148, C02802 (src/game/w_t150_small.cpp), C00356 (src/common/w_t150_slot.cpp), C00031, C00884
// (src/common/w_t150_common.cpp) and the six static delegates C06575, C06577, C06615, C06622, C06638, C06639
// (src/game/w_t150_delegates.cpp). Each case runs as a guest entry (call-in thunk, registers set) and as a C++ call; indirect callees
// are stubs in the test function table, the native callees (C06694, C01689, C07294, C00034, C00827) run for real on synthetic guest
// memory. Expected values are written from the instruction listings. g_env.ctx is restored on every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t150.h"
#include "w_t127_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint32_t L150(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
        uint64_t sxi(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        void put8(uint32_t addr, uint8_t v) { std::memcpy(mem(addr), &v, 1); }

        // Puts a guest word back at the end of a case.
        struct WordGuard
        {
            uint32_t address, old;
            explicit WordGuard(uint32_t a) : address(a), old(get32(a)) {}
            ~WordGuard() { put32(address, old); }
        };
    }

#if !GA2_DISC_IS(EIGOU_1) // C07190 does not exist on eigou-1
    // ------------------------------------------------------------------------------------------------ C07190
    namespace
    {
        void hexCase(int32_t ch, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            constexpr uint32_t kOut = 0x00900000u;
            put32(kOut, 0xa5a5a5a5u);
            const uint64_t got = invoke<&Game_ParseHexDigit_C07190>(env, guest, kAddr_Game_ParseHexDigit_C07190, ch, gptr<uint32_t>(kOut));
            int32_t value = -1; // the digit value from the character classes, not from the listing's subtractions
            if (ch >= '0' && ch <= '9')
                value = ch - '0';
            else if (ch >= 'a' && ch <= 'f')
                value = 10 + (ch - 'a');
            else if (ch >= 'A' && ch <= 'F')
                value = 10 + (ch - 'A');
            GA2T_CHECK(got == (value >= 0 ? 1u : 0u));
            GA2T_CHECK(get32(kOut) == (value >= 0 ? static_cast<uint32_t>(value) : 0xa5a5a5a5u));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW150HexDigit()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
        {
            for (int32_t ch = -300; ch < 400; ++ch)
                hexCase(ch, guest);
            for (int32_t ch : {0x7fffffff, static_cast<int32_t>(0x80000000u), 0x30 + 0x10000, 0x61 - 0x20000, static_cast<int32_t>(0xffffff30u)})
                hexCase(ch, guest);
        }
        // the upper half of a0 is ignored (addiu narrows it): a guest entry with garbage above the character
        for (uint64_t raw : {0x4b5a690000000039ull, 0xffffffff00000046ull, 0x1234567800000067ull, 0x4b5a690000000047ull})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            env.prepare();
            put32(0x00900000u, 0xa5a5a5a5u);
            set(env.ctx, 4u, raw);
            set(env.ctx, 5u, 0x00900000u);
            env.ctx.pc = kAddr_Game_ParseHexDigit_C07190;
            ::ga2::abi::callin<&Game_ParseHexDigit_C07190, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
            const uint32_t low = static_cast<uint32_t>(raw);
            const bool ok = low == 0x39u || low == 0x46u;
            GA2T_CHECK(get(env.ctx, 2u) == (ok ? 1u : 0u));
            GA2T_CHECK(get32(0x00900000u) == (low == 0x39u ? 9u : low == 0x46u ? 15u : 0xa5a5a5a5u));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150HexDigit);

#endif

    // ------------------------------------------------------------------------------------------------ C07148, C02802
    namespace
    {
        constexpr uint32_t kScript = 0x00900000u, kInner = 0x00900100u, kBlock = 0x00900200u;
        constexpr uint32_t kTable = 0x00910000u, kEntries = 0x00920000u;
        constexpr uint32_t kMarker = 0x5a5a5a5au;
        uint32_t entryOf(unsigned k) { return kEntries + 0x1000u * k; }

        struct EntryLayout
        {
            uint32_t tableOffset, count, guardA, guardB, clear;
        };

        struct LookupCase
        {
            int8_t byte;
            int32_t countWord; // the word the negative-byte path reads
            bool present;      // the table has an entry at the selected index
            uint32_t guardA;
            int32_t guardB;
        };

        void layout(const LookupCase &c, const EntryLayout &l, uint32_t tableObject, int32_t index)
        {
            put32(kScript, kInner);
            put32(kInner + 8u, kBlock);
            put8(kBlock + 2u, static_cast<uint8_t>(c.byte));
            put32(tableObject + l.count, static_cast<uint32_t>(c.countWord));
            for (int32_t i = -4; i < 40; ++i)
                put32(tableObject + l.tableOffset + 4u * static_cast<uint32_t>(i), 0u);
            // an entry for every index near the selected one; only the selected one satisfies the guards when present
            for (unsigned k = 0; k < 3u; ++k)
            {
                put32(entryOf(k) + l.guardA, 0u);
                put32(entryOf(k) + l.guardB, 0u);
                put32(entryOf(k) + l.clear, kMarker);
            }
            put32(tableObject + l.tableOffset + 4u * static_cast<uint32_t>(index - 1), entryOf(1)); // a neighbour that must stay
            put32(tableObject + l.tableOffset + 4u * static_cast<uint32_t>(index + 1), entryOf(2));
            put32(entryOf(1) + l.guardA, 1u);
            put32(entryOf(1) + l.guardB, 1u);
            put32(entryOf(2) + l.guardA, 1u);
            put32(entryOf(2) + l.guardB, 1u);
            if (c.present)
            {
                put32(tableObject + l.tableOffset + 4u * static_cast<uint32_t>(index), entryOf(0));
                put32(entryOf(0) + l.guardA, c.guardA);
                put32(entryOf(0) + l.guardB, static_cast<uint32_t>(c.guardB));
            }
        }

        void checkEntries(const LookupCase &c, const EntryLayout &l, bool cleared)
        {
            GA2T_CHECK(get32(entryOf(0) + l.clear) == (c.present && cleared ? 0u : kMarker));
            GA2T_CHECK(get32(entryOf(1) + l.clear) == kMarker && get32(entryOf(2) + l.clear) == kMarker);
            GA2T_CHECK(get32(entryOf(0) + l.guardA) == (c.present ? c.guardA : 0u));
            GA2T_CHECK(get32(entryOf(0) + l.guardB) == (c.present ? static_cast<uint32_t>(c.guardB) : 0u));
        }

        const LookupCase kCases[] = {
            {0, 7, true, 1u, 1},           // byte 0
            {5, 7, true, 0x80000000u, 0x7fffffff}, // positive index, guards at their edges
            {127, 7, true, 1u, 1},
            {5, 7, false, 1u, 1},          // no entry
            {5, 7, true, 0u, 1},           // first guard zero
            {5, 7, true, 1u, 0},           // second guard zero: not positive
            {5, 7, true, 1u, -1},
            {5, 7, true, 1u, static_cast<int32_t>(0x80000000u)},
            {-1, 3, true, 2u, 9},          // negative byte: the count word is the index (C07148: word +0x544; C02802: +count)
            {-128, 3, true, 2u, 9},
            {-1, 0, true, 2u, 9},          // count 0: C07148 looks up index 0, C02802 stops
            {-1, -2, true, 2u, 9},         // negative count: C07148 looks up index -2, C02802 stops
            {-1, 3, false, 2u, 9},
            {-1, 3, true, 0u, 9},
            {-1, 1, true, 0xffffffffu, 1},
            {-1, 0x20, true, 4u, 4},
        };
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    namespace
    {
        void lookup07148(const LookupCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            WordGuard keep(kData_Ptr_C07148_Table_t150);
            put32(kData_Ptr_C07148_Table_t150, kTable);
            const EntryLayout l{0x174u, 0x544u, 0x364u, 0x1D0u, 0x1F4u};
            const int32_t index = c.byte >= 0 ? c.byte : c.countWord;
            layout(c, l, kTable, index);
            const uint64_t got = invoke<&Game_ClearWord1F4OfLookedUpEntry_C07148>(env, guest, kAddr_Game_ClearWord1F4OfLookedUpEntry_C07148,
                                                                                  gptr<void>(kScript));
            GA2T_CHECK(got == 0u);
            // the listing: words +0x364 non-zero and +0x1d0 greater than zero (signed) clear +0x1f4
            checkEntries(c, l, c.guardA != 0u && c.guardB > 0);
            GA2T_CHECK(get32(kTable + l.count) == static_cast<uint32_t>(c.countWord));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW150ClearLookedUp07148()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Ptr_C07148_Table_t150 == L150(0x2D, -0x3594));
#else
        GA2T_CHECK(kData_Ptr_C07148_Table_t150 == L150(0x2D, -0x1A74));
#endif
        for (bool guest : {true, false})
            for (const LookupCase &c : kCases)
                lookup07148(c, guest);
        // a null table object word is not dereferenced for a byte index >= 0 ... but the lookup then reads the table at 0x174 + 4 * index
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150ClearLookedUp07148);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr EntryLayout kLayout02802{0x178u, 0x5FCu, 0x3ECu, 0x208u, 0x238u};
        constexpr uint32_t kPtrExpect = L150(0x2F, 0x7070);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr EntryLayout kLayout02802{0x178u, 0x554u, 0x3BCu, 0x204u, 0x22Cu};
        constexpr uint32_t kPtrExpect = L150(0x2F, -0x7044);
#else
        constexpr EntryLayout kLayout02802{0x178u, 0x554u, 0x3BCu, 0x204u, 0x22Cu};
        constexpr uint32_t kPtrExpect = L150(0x2F, -0x5F94);
#endif

        void lookup02802(const LookupCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            WordGuard keep(kData_Ptr_C02802_Table_t150);
            put32(kData_Ptr_C02802_Table_t150, kTable);
            const EntryLayout &l = kLayout02802;
            // the index of the lookup: the byte, or for a negative byte the count word (when it is positive)
            const int32_t index = c.byte >= 0 ? c.byte : c.countWord;
            const bool lookedUp = c.byte >= 0 || c.countWord > 0;
            layout(c, l, kTable, lookedUp ? index : 5);
            const uint64_t got = invoke<&Game_ClearWordOfLookedUpEntry_C02802>(env, guest, kAddr_Game_ClearWordOfLookedUpEntry_C02802,
                                                                              gptr<void>(kScript));
            GA2T_CHECK(got == 0u);
            // a skipped lookup (negative byte, count not positive) touches nothing; else guard words decide as in C07148
            checkEntries(c, l, lookedUp && c.guardA != 0u && c.guardB > 0);
            if (!lookedUp)
                GA2T_CHECK(get32(entryOf(0) + l.clear) == kMarker);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW150ClearLookedUp02802()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        GA2T_CHECK(kData_Ptr_C02802_Table_t150 == kPtrExpect);
        for (bool guest : {true, false})
            for (const LookupCase &c : kCases)
                lookup02802(c, guest);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150ClearLookedUp02802);
#endif

    // ------------------------------------------------------------------------------------------------ C00356
    namespace
    {
        constexpr uint32_t kHolder = 0x00900000u, kObjects = 0x00910000u, kVtables = 0x00920000u;
        constexpr uint32_t objectOf(unsigned k) { return kObjects + 0x100u * k; }
        constexpr uint32_t vtableOf(unsigned k) { return kVtables + 0x100u * k; }
        constexpr int16_t adjustOf(unsigned k) { return static_cast<int16_t>(0x20 * static_cast<int>(k) - 0x100); }
        unsigned g_replaceAt = 0;
        void replaceNext(unsigned, R5900Context *)
        {
            // the first call replaces the word of the next slot (read only after the call)
            if (g_replaceAt != 0u && stubs().seen.size() == 1u)
                put32(kHolder + 4u * g_replaceAt, objectOf(g_replaceAt + 8u));
        }

        void slotCase(uint32_t mask, uint32_t word40, unsigned replaceAt, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            for (unsigned k = 0; k < 32u; ++k)
            {
                put32(objectOf(k), vtableOf(k));
                put16(vtableOf(k) + 0x58u, static_cast<uint16_t>(adjustOf(k)));
                put32(vtableOf(k) + 0x5Cu, stubAddress(0u));
            }
            for (unsigned i = 0; i < 16u; ++i)
                put32(kHolder + 4u * i, ((mask >> i) & 1u) != 0u ? objectOf(i) : 0u);
            put32(kHolder + 0x40u, word40);
            g_replaceAt = replaceAt;
            stubs().effect = &replaceNext;
            (void)invoke<&Common_CallSlot58OfSixteenObjects_C00356>(env, guest, kAddr_Common_CallSlot58OfSixteenObjects_C00356,
                                                                   gptr<void>(kHolder));
            std::vector<uint32_t> want; // the objects called, in order, with their slot's adjustment
            if (word40 == 0u)
            {
                uint32_t words[16];
                for (unsigned i = 0; i < 16u; ++i)
                    words[i] = ((mask >> i) & 1u) != 0u ? objectOf(i) : 0u;
                for (unsigned i = 0; i < 16u; ++i)
                {
                    if (words[i] != 0u)
                    {
                        want.push_back(words[i]);
                        if (replaceAt != 0u && want.size() == 1u)
                            words[replaceAt] = objectOf(replaceAt + 8u);
                    }
                }
            }
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == want.size());
            for (size_t i = 0; i < want.size() && i < seen.size(); ++i)
            {
                const unsigned k = (want[i] - kObjects) / 0x100u;
                GA2T_CHECK(seen[i].a0 == sxi(static_cast<int32_t>(want[i]) + adjustOf(k)));
                GA2T_CHECK(seen[i].sp == kStack - 0x20u - kCalloutGap);
            }
            // the frame (0x20): s0 +0, s1 +8, s2 +0x10, ra +0x18
            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17));
            GA2T_CHECK(get64(kStack - 0x10u) == pattern(18) && get64(kStack - 0x8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
            g_replaceAt = 0;
        }
    }

    int runW150SlotCall()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
        {
            for (uint32_t mask : {0xffffu, 0x0000u, 0x5555u, 0xaaaau, 0x0001u, 0x8000u, 0x8421u})
                for (uint32_t word40 : {0u, 1u, 0x80000000u})
                    slotCase(mask, word40, 0u, guest);
            slotCase(0xffffu, 0u, 1u, guest);  // the first call replaces word 1, which is read after the call
            slotCase(0x0fffu, 0u, 12u, guest); // replaces word 12 (null before)
            slotCase(0x0005u, 0u, 1u, guest);  // replaces a null word 1 after the call of object 0
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150SlotCall);

    // ------------------------------------------------------------------------------------------------ C00031
    namespace
    {
        constexpr uint32_t kOwner = 0x00900000u, kChild = 0x00900400u, kOther = 0x00900800u, kHead = 0x00900c00u;
        const uint64_t kGarbage = 0x4b5a690000000000ull;

        struct LinkCase
        {
            uint64_t self, child;
            uint32_t ownerWord; // the child's word +0x10
        };

        void linkCase(const LinkCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            const uint32_t selfAddr = static_cast<uint32_t>(c.self);
            const uint32_t childAddr = c.child == 0u ? kOther : static_cast<uint32_t>(c.child); // a null child touches nothing: watch kOther
            for (uint32_t o = 0; o < 0x20u; o += 4u)
            {
                put32(selfAddr + o, 0x11110000u + o);
                put32(childAddr + o, 0x22220000u + o);
            }
            put32(selfAddr + 0x14u, kHead);
            put32(childAddr + 0x10u, c.ownerWord);
            const uint32_t before[16] = {get32(selfAddr), get32(selfAddr + 4), get32(selfAddr + 8), get32(selfAddr + 0xc), get32(selfAddr + 0x10),
                                         get32(selfAddr + 0x14), get32(selfAddr + 0x18), get32(selfAddr + 0x1c), get32(childAddr),
                                         get32(childAddr + 4), get32(childAddr + 8), get32(childAddr + 0xc), get32(childAddr + 0x10),
                                         get32(childAddr + 0x14), get32(childAddr + 0x18), get32(childAddr + 0x1c)};
            const uint64_t got = invoke<&Common_LinkChildToOwner_C00031>(env, guest, kAddr_Common_LinkChildToOwner_C00031, c.self, c.child);
            // the model: the owner word is the sign-extended register; whole-register compares
            const uint64_t owner = sx(c.ownerWord);
            uint32_t want[16];
            std::memcpy(want, before, sizeof want);
            uint64_t result = 1u;
            if (c.child == 0u)
                result = 1u;
            else if (owner != 0u && owner != c.self)
                result = 0u;
            else
            {
                want[3] = static_cast<uint32_t>(c.child);
                want[12] = selfAddr;
                if (owner != c.self)
                {
                    want[14] = before[5]; // child +0x18 = self +0x14
                    want[5] = static_cast<uint32_t>(c.child); // self +0x14 = child
                }
            }
            GA2T_CHECK(got == result);
            const uint32_t after[16] = {get32(selfAddr), get32(selfAddr + 4), get32(selfAddr + 8), get32(selfAddr + 0xc), get32(selfAddr + 0x10),
                                        get32(selfAddr + 0x14), get32(selfAddr + 0x18), get32(selfAddr + 0x1c), get32(childAddr),
                                        get32(childAddr + 4), get32(childAddr + 8), get32(childAddr + 0xc), get32(childAddr + 0x10),
                                        get32(childAddr + 0x14), get32(childAddr + 0x18), get32(childAddr + 0x1c)};
            for (unsigned i = 0; i < 16u; ++i)
                GA2T_CHECK(after[i] == want[i]);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW150LinkChild()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
        {
            const LinkCase cases[] = {
                {kOwner, 0u, 0u},                       // null child: 1, nothing written
                {kOwner, 0u, kOther},
                {kOwner, kChild, 0u},                   // no owner: linked at the head
                {kOwner, kChild, kOwner},               // owner is self: only the two words
                {kOwner, kChild, kOther},               // another owner: 0
                {kOwner, kChild, kHead},
                {kGarbage | kOwner, kChild, 0u},        // garbage above self: no owner, still linked (addresses are 32 bit)
                {kGarbage | kOwner, kChild, kOwner},    // the owner word never equals the whole register: 0
                {kOwner, kGarbage | kChild, 0u},        // non-zero child register with upper bits: linked, low word stored
                {kOwner, kGarbage | kChild, kOther},
                {0xffffffff00000000ull | kOwner, kChild, kOwner}, // sign-extended compare: word 0x00900000 vs 0xffffffff00900000
                {kOwner, 0x0000000100000000ull | kChild, 0u},
            };
            for (const LinkCase &c : cases)
                linkCase(c, guest);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150LinkChild);

    // ------------------------------------------------------------------------------------------------ C00884
    namespace
    {
        constexpr uint32_t kShot = 0x00900000u, kA = 0x00910000u, kB = 0x00911000u;

        // A slot object: null, a good one (type word 5 at +8, bit 8 of its word 0 clear), or bad ones.
        enum Slot { Null, Good, BadType, BadFlag, GoodHighFlag };
        void setSlot(uint32_t slot, uint32_t object, Slot s)
        {
            put32(slot, s == Null ? 0u : object);
            if (s == Null)
                return;
            put32(object + 8u, s == BadType ? 4u : 5u);
            put32(object, s == BadFlag ? 0x100u : s == GoodHighFlag ? 0xfffffe00u : 0x0u);
        }
        bool slotOk(Slot s) { return s == Null || s == Good || s == GoodHighFlag; }

        void shotCase(uint32_t flags, uint32_t floatBits, Slot a, Slot b, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kShot + 0x14u, flags);
            put32(kShot + 0x18u, floatBits);
            setSlot(kShot + 0x24u, kA, a);
            setSlot(kShot + 0x28u, kB, b);
            const uint64_t got = invoke<&CSpaceSoundSourceControlShot2_vfn_5>(env, guest, kAddr_CSpaceSoundSourceControlShot2_vfn_5,
                                                                              gptr<void>(kShot));
            // the model: bit 1 of the flags (arithmetic shift, then and 1) answers 1; a float that is not below zero answers 0
            const bool bit = ((static_cast<int32_t>(flags) >> 1) & 1) != 0;
            const float x = floatOf(floatBits);
            uint64_t want;
            if (bit)
                want = 1u;
            else if (!(x < 0.0f))
                want = 0u;
            else
                want = (slotOk(a) && slotOk(b)) ? 1u : 0u;
            GA2T_CHECK(got == want);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW150ShotVfn5()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (bool guest : {true, false})
            for (uint32_t flags : {0u, 1u, 2u, 3u, 4u, 0x80000002u, 0xfffffffdu, 0x7ffffffcu, 0xfffffffcu})
                for (uint32_t bits : {0xbf800000u /* -1.0 */, 0x3f800000u /* 1.0 */, 0u, 0x80000000u /* -0.0 */, 0xc2c80000u /* -100.0 */})
                    for (Slot a : {Null, Good, BadType, BadFlag, GoodHighFlag})
                        for (Slot b : {Null, Good, BadType, BadFlag})
                            shotCase(flags, bits, a, b, guest);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150ShotVfn5);

    // ------------------------------------------------------------------------------------------------ the static delegates
    namespace
    {
        // The listings' lui / addiu pairs: the record, and the function called for a negative index.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kRec[6] = {L150(0x2E, 0x4E80), L150(0x2E, 0x5028), L150(0x2E, 0x60C0), L150(0x2E, 0x6200), L150(0x2E, 0x6530), L150(0x2E, 0x6560)};
        constexpr uint32_t kFb[6] = {L150(0x1E, -0x58B8), L150(0x1E, -0x4220), L150(0x20, -0x19A8), L150(0x20, 0x198), L150(0x20, 0x4258), L150(0x20, 0x3D80)};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kRec[6] = {L150(0x30, 0x2550), L150(0x30, 0x26F8), L150(0x30, 0x3850), L150(0x30, 0x3990), L150(0x30, 0x3CC0), L150(0x30, 0x3CF0)};
        constexpr uint32_t kFb[6] = {L150(0x1F, 0x2DE8), L150(0x1F, 0x4480), L150(0x21, 0x7CA0), L150(0x22, -0x67C8), L150(0x22, -0x2678), L150(0x22, -0x2B50)};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRec[6] = {L150(0x2E, 0x6B20), L150(0x2E, 0x6CC8), L150(0x2E, 0x7D60), L150(0x2E, 0x7EA0), L150(0x2F, -0x7E30), L150(0x2F, -0x7E00)};
        constexpr uint32_t kFb[6] = {L150(0x1E, -0x3E10), L150(0x1E, -0x2778), L150(0x20, 0x100), L150(0x20, 0x1C40), L150(0x20, 0x5D00), L150(0x20, 0x5828)};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRec[6] = {L150(0x31, 0xCC8), L150(0x31, 0xE70), L150(0x31, 0x2098), L150(0x31, 0x21D8), L150(0x31, 0x2520), L150(0x31, 0x2550)};
        constexpr uint32_t kFb[6] = {L150(0x20, -0x2EE0), L150(0x20, -0x1848), L150(0x22, 0x4850), L150(0x22, 0x6438), L150(0x23, -0x59C0), L150(0x23, -0x5E98)};
#else
        constexpr uint32_t kRec[6] = {L150(0x30, 0x3980), L150(0x30, 0x3B28), L150(0x30, 0x4CD8), L150(0x30, 0x4E18), L150(0x30, 0x5150), L150(0x30, 0x5180)};
        constexpr uint32_t kFb[6] = {L150(0x1F, 0x39C8), L150(0x1F, 0x5060), L150(0x22, -0x7388), L150(0x22, -0x5758), L150(0x22, -0x1608), L150(0x22, -0x1AE0)};
#endif
        static_assert(kData_Rec_C06575_t150 == kRec[0] && kData_Rec_C06577_t150 == kRec[1] && kData_Rec_C06615_t150 == kRec[2]);
        static_assert(kData_Rec_C06622_t150 == kRec[3] && kData_Rec_C06638_t150 == kRec[4] && kData_Rec_C06639_t150 == kRec[5]);

        constexpr uint32_t kVt = 0x00920000u;
        constexpr uint64_t kResult = 0x8877665544332211ull;
        constexpr uint32_t kNativeFrame = 0x10u;

        struct DelegateCase
        {
            int16_t adjust;
            uint16_t index;
            uint16_t offset; // record +4: the vtable offset halfword
            uint32_t entryLow;
            uint32_t object;
        };
        uint32_t expectedA0(const DelegateCase &c)
        {
            if (static_cast<int16_t>(c.index) < 0)
                return c.object + static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
            return c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.entryLow & 0xffffu))) +
                   static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
        }

        enum class Where { T0, A0, A1 };

        template <auto Fn, Where W>
        void delegateCases(uint32_t entryAddress, uint32_t record, uint32_t fallback)
        {
            const DelegateCase cases[] = {
                {-0x20, 0xffffu, 0u, 0u, 0x00910000u}, // negative index: the fixed function, object + adjust
                {0x24, 0x8000u, 0u, 0u, 0x80910000u},  // the object is not dereferenced
                {0x24, 2u, 0x10u, 0x1234fff0u, 0x00910000u},
                {-4, 1u, 0x10u, 0xabcd0020u, 0x00910000u},
                {0, 3u, 0xfff0u, 0x00007ff0u, 0x00910100u},
                {0x7fff, 4u, 0x10u, 0x00008000u, 0x00910000u},
                {-0x8000, 0x7fffu, 0x20u, 0xffffffffu, 0x00910040u},
            };
            for (const bool guest : {true, false})
                for (const DelegateCase &c : cases)
                {
                    CtxScope scope;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    Bind fallbackStub(env.scope.runtime, fallback, &stubHandler<3>);
                    GA2T_CHECK(fallbackStub.registered);
                    env.prepare();
                    WordGuard g0(record), g1(record + 4u);
                    const bool direct = static_cast<int16_t>(c.index) < 0;
                    put16(record + 0u, static_cast<uint16_t>(c.adjust));
                    put16(record + 2u, c.index);
                    put16(record + 4u, c.offset);
                    if (!direct)
                    {
                        const uint32_t vtableWord = c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.offset)));
                        put32(vtableWord, kVt);
                        put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                    }
                    stubs().results[2] = {kResult};
                    stubs().results[3] = {kResult};
                    uint64_t got;
                    if constexpr (W == Where::T0)
                        got = invoke<Fn>(env, guest, entryAddress, 0x11u, 0x22u, 0x33u, 0x44u, gptr<void>(c.object));
                    else if constexpr (W == Where::A0)
                        got = invoke<Fn>(env, guest, entryAddress, gptr<void>(c.object));
                    else
                        got = invoke<Fn>(env, guest, entryAddress, 0x11u, gptr<void>(c.object));
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.stub == (direct ? 3u : 2u));
                        GA2T_CHECK(s.a0 == sx(expectedA0(c)));
                        GA2T_CHECK(s.sp == kStack - kNativeFrame - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == kReturn);
                    }
                    GA2T_CHECK(got == kResult);
                    GA2T_CHECK(get64(kStack - kNativeFrame) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        }
    }

    int runW150Delegates()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        delegateCases<&Game_CallStaticDelegate_C06575, Where::T0>(kAddr_Game_CallStaticDelegate_C06575, kRec[0], kFb[0]);
        delegateCases<&Game_CallStaticDelegate_C06577, Where::T0>(kAddr_Game_CallStaticDelegate_C06577, kRec[1], kFb[1]);
        delegateCases<&Game_CallStaticDelegate_C06615, Where::A0>(kAddr_Game_CallStaticDelegate_C06615, kRec[2], kFb[2]);
        delegateCases<&Game_CallStaticDelegate_C06622, Where::T0>(kAddr_Game_CallStaticDelegate_C06622, kRec[3], kFb[3]);
        delegateCases<&Game_CallStaticDelegate_C06638, Where::A1>(kAddr_Game_CallStaticDelegate_C06638, kRec[4], kFb[4]);
        delegateCases<&Game_CallStaticDelegate_C06639, Where::T0>(kAddr_Game_CallStaticDelegate_C06639, kRec[5], kFb[5]);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW150Delegates);
}
GA2_END_DISC_NS
