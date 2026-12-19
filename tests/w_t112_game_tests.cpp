// t112: art-free tests of the game natives that call through a function pointer or a vtable slot: C01824, C01502, C02177, C03489
// and C01225 (src/game/w_t112_game.cpp). Each callee is a stub handler in the test function table (tests/w_t112_support.h). Every
// case runs as a guest entry (ctx.pc == entry, through the real call-in thunk, which also checks that ra and sp come back) and as a
// C++ call. Expected values come from the listings: what the callee sees (a0.. as the listing passes them), the words the listing
// stores in its frame (saved registers at the sp offsets of the prologue), the callee's whole v0 as the result, and the memory
// effects. The per-disc offsets are the ones the dossier lists for each disc.
#include "ga2gen.h"

#include "w_t112_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900400u;
        constexpr uint64_t kResult = 0x8877665544332211ull;

        // entry: the guest entry (registers already set); else a C++ call (pc is not the entry)
        template <auto Fn, class... Args>
        uint64_t enter(Fixture &f, bool guest, uint32_t entry, Args... args)
        {
            if (guest)
            {
                f.ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                return get(f.ctx, 2u);
            }
            f.ctx.pc = 0x00400100u;
            if constexpr (std::is_void_v<decltype(Fn(args...))>)
            {
                Fn(args...);
                return 0u;
            }
            else
            {
                return static_cast<uint64_t>(Fn(args...));
            }
        }
        void checkRestored(Fixture &f)
        {
            GA2T_CHECK(get(f.ctx, 29u) == kStack);
            GA2T_CHECK(get(f.ctx, 31u) == kReturn);
        }

        // ------------------------------------------------------------------------------------------------ C01824
        void caseCallback144(bool guest, bool handler, bool upper)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint64_t self = upper ? (0x0000005500000000ull | kObj) : kObj;
            put32(kObj + 0x144u, handler ? stubAddress(0) : 0u);
            put32(kObj + 0x148u, 0x8badf00du);
            g_stubs[0].fallback = kResult;
            set(f.ctx, 4u, self);
            const uint64_t ra1 = 0x1111000000000a01ull, ra2 = 0x2222000000000a02ull, ra3 = 0x3333000000000a03ull;
            const uint64_t rt0 = 0x4444000000000a04ull, rt1 = 0x55550a05ull, rt2 = 0x66660a06ull, rt3 = 0x77770a07ull;
            set(f.ctx, 5u, ra1); set(f.ctx, 6u, ra2); set(f.ctx, 7u, ra3); set(f.ctx, 8u, rt0);
            set(f.ctx, 9u, rt1); set(f.ctx, 10u, rt2); set(f.ctx, 11u, rt3);
            const uint64_t result = enter<&Game_CallCallbackAt144_C01824>(f, guest, kAddr_Game_CallCallbackAt144_C01824, self,
                                                                          ra1, ra2, ra3, rt0, rt1, rt2, rt3);
            // the 0x20 byte frame: the word at +0x148 at its base (the callee's stack slot 0), ra at +0x10
            GA2T_CHECK(ld64(kStack - 0x20u + 0x10u) == kReturn);
            if (handler)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    GA2T_CHECK(g_stubs[0].seen[0].a0 == self); // the whole register is passed on
                    // a1..t0 reach the callback unchanged, and its stack slot 0 holds the +0x148 word (a stack argument)
                    GA2T_CHECK(g_stubs[0].seen[0].a1 == ra1 && g_stubs[0].seen[0].a2 == ra2 && g_stubs[0].seen[0].a3 == ra3);
                    GA2T_CHECK(g_stubs[0].seen[0].t0 == rt0);
                    GA2T_CHECK(g_stubs[0].seen[0].stackWord == 0x8badf00du);
                    GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x20u);
                }
                GA2T_CHECK(get32(kStack - 0x20u) == 0x8badf00du);
                GA2T_CHECK(result == kResult);
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(get32(kStack - 0x20u) == 0u); // the word is stored only for a call
                GA2T_CHECK(result == self); // v0 = a0, all 64 bits
            }
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C01502
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kCb1502 = 0xb0u, kArg1502 = 0xb4u;
#else
        constexpr uint32_t kCb1502 = 0x1a0u, kArg1502 = 0x1a4u;
#endif
        void caseCallbackWordArg(bool guest, bool handler, bool upper, uint32_t argumentWord)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint64_t self = upper ? (0x0000007700000000ull | kObj) : kObj;
            const uint64_t a1 = 0xdeadbeef00000007ull;
            // the other family's offsets must not be read: a callback there would call the stub, its argument word would show
            constexpr uint32_t kOtherCb = 0xb0u + 0x1a0u - kCb1502, kOtherArg = 0xb4u + 0x1a4u - kArg1502;
            put32(kObj + kOtherCb, stubAddress(0));
            put32(kObj + kOtherArg, 0x12345678u);
            put32(kObj + kCb1502, handler ? stubAddress(0) : 0u);
            put32(kObj + kArg1502, argumentWord);
            g_stubs[0].fallback = kResult;
            set(f.ctx, 4u, self);
            set(f.ctx, 5u, a1);
            const uint64_t result = enter<&Game_CallCallbackWithWordArg_C01502>(f, guest, kAddr_Game_CallCallbackWithWordArg_C01502, self, a1);
            GA2T_CHECK(ld64(kStack - 0x10u) == kReturn);
            if (handler)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    GA2T_CHECK(g_stubs[0].seen[0].a0 == self);
                    GA2T_CHECK(g_stubs[0].seen[0].a1 == a1);
                    GA2T_CHECK(g_stubs[0].seen[0].a2 == sx(argumentWord)); // lw: sign-extended
                    GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u);
                }
                GA2T_CHECK(result == kResult);
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(result == self);
            }
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C02177
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kObject2177 = 0x624u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kObject2177 = 0x684u;
#else
        constexpr uint32_t kObject2177 = 0x764u;
#endif
        void caseCopyQuad(bool guest, int16_t adjustment, uint64_t pointer, uint32_t out)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t kSelf = kObj, kInner = 0x00901000u, kTable = 0x00902000u, kSource = 0x00A00000u, kDest = 0x00B00000u;
            put32(kSelf + kObject2177, kInner);
            put32(kInner, kTable);
            put16(kTable + 0x78u, static_cast<uint16_t>(adjustment));
            put32(kTable + 0x7cu, stubAddress(0));
            for (uint32_t i = 0; i < 0x80u; ++i)
                *mem(kSource + i) = static_cast<uint8_t>(i * 7u + 3u);
            for (uint32_t i = 0; i < 0x60u; ++i)
                *mem(kDest + i) = 0xEEu;
            g_stubs[0].fallback = pointer;
            set(f.ctx, 4u, kSelf);
            set(f.ctx, 5u, out);
            enter<&Game_CopyQuadFromObjectVfn_C02177>(f, guest, kAddr_Game_CopyQuadFromObjectVfn_C02177, gptr<void>(kSelf), gptr<void>(out));
            GA2T_CHECK(g_stubs[0].seen.size() == 1u);
            if (g_stubs[0].seen.size() == 1u)
            {
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].a0) == kInner + static_cast<uint32_t>(static_cast<int32_t>(adjustment)));
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u);
            }
            // lq / sq: both addresses lose their low four bits; the pointer is a 32 bit value (addiu) + 0x10
            const uint32_t from = (static_cast<uint32_t>(pointer) + 0x10u) & ~0xfu, to = out & ~0xfu;
            for (uint32_t i = 0; i < 0x60u; ++i)
            {
                const uint32_t address = kDest + i;
                const bool inQuad = address >= to && address < to + 16u;
                const uint8_t expected = inQuad ? static_cast<uint8_t>((from - kSource + (address - to)) * 7u + 3u) : 0xEEu;
                GA2T_CHECK(*mem(address) == expected);
            }
            // frame 0x10: s0 at +0, ra at +8
            GA2T_CHECK(ld64(kStack - 0x10u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x10u + 8u) == kReturn);
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C03489
        constexpr uint32_t kSlot0 = kObj + 0x4cu;
        uint32_t objectOf(unsigned k) { return 0x00910000u + 0x400u * k; }
        uint32_t tableOf(unsigned k) { return 0x00920000u + 0x100u * k; }
        int16_t queryAdjustment(unsigned k) { return static_cast<int16_t>((k & 1u) ? -0x30 - static_cast<int>(k) : 0x20 + static_cast<int>(k)); }
        int16_t destroyAdjustment(unsigned k) { return static_cast<int16_t>((k & 2u) ? -0x40 - static_cast<int>(k) : 0x10 + static_cast<int>(k)); }
        void hookClearSlot5(R5900Context &, unsigned call)
        {
            if (call == 3u)
                put32(kSlot0 + 4u * 5u, 0u); // the callee released the slot itself: the listing re-reads it
        }

        // slots: bitmask of the slots that hold an object (slot k holds objectOf(k)); results: the query results in slot order
        void caseReleaseSlots(bool guest, uint32_t slots, const std::vector<uint64_t> &results, bool clearSlot5InQuery)
        {
            Fixture f(2);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            put32(kSlot0 - 4u, 0xA5A5A5A5u);
            put32(kSlot0 + 4u * 16u, 0x5A5A5A5Au);
            for (unsigned k = 0; k < 16u; ++k)
            {
                if ((slots & (1u << k)) == 0u)
                    continue;
                put32(kSlot0 + 4u * k, objectOf(k));
                put32(objectOf(k) + 0x18u, tableOf(k));
                put16(tableOf(k) + 0x18u, static_cast<uint16_t>(queryAdjustment(k)));
                put32(tableOf(k) + 0x1cu, stubAddress(0));
                put16(tableOf(k) + 0x08u, static_cast<uint16_t>(destroyAdjustment(k)));
                put32(tableOf(k) + 0x0cu, stubAddress(1));
            }
            g_stubs[0].results = results;
            g_stubs[1].fallback = 0x1111ull;
            if (clearSlot5InQuery)
                g_stubs[0].hook = &hookClearSlot5;
            set(f.ctx, 4u, kObj);
            enter<&Game_ReleaseFinishedSlots16_C03489>(f, guest, kAddr_Game_ReleaseFinishedSlots16_C03489, gptr<void>(kObj));
            // the model: slots in order; a query result of 0 (all 64 bits) releases the object unless its slot was emptied by the callee
            unsigned query = 0, destroyed = 0;
            for (unsigned k = 0; k < 16u; ++k)
            {
                const uint32_t after = get32(kSlot0 + 4u * k);
                if ((slots & (1u << k)) == 0u)
                {
                    GA2T_CHECK(after == 0u);
                    continue;
                }
                GA2T_CHECK(g_stubs[0].seen.size() > query);
                if (g_stubs[0].seen.size() <= query)
                    return;
                const Seen &q = g_stubs[0].seen[query];
                GA2T_CHECK(q.a0 == static_cast<uint64_t>(static_cast<uint32_t>(objectOf(k) + static_cast<uint32_t>(static_cast<int32_t>(queryAdjustment(k))))));
                GA2T_CHECK(q.f12 == 0u); // mtc1 zero, f12
                const bool release = results[query] == 0u;
                ++query;
                if (!release)
                {
                    GA2T_CHECK(after == objectOf(k));
                    continue;
                }
                GA2T_CHECK(after == 0u);
                if (clearSlot5InQuery && k == 5u)
                    continue; // emptied by the callee: no destructor call
                GA2T_CHECK(g_stubs[1].seen.size() > destroyed);
                if (g_stubs[1].seen.size() <= destroyed)
                    return;
                const Seen &d = g_stubs[1].seen[destroyed];
                GA2T_CHECK(d.a0 == static_cast<uint64_t>(static_cast<uint32_t>(objectOf(k) + static_cast<uint32_t>(static_cast<int32_t>(destroyAdjustment(k))))));
                GA2T_CHECK(d.a1 == 3u);
                ++destroyed;
            }
            GA2T_CHECK(g_stubs[0].seen.size() == query);
            GA2T_CHECK(g_stubs[1].seen.size() == destroyed);
            GA2T_CHECK(get32(kSlot0 - 4u) == 0xA5A5A5A5u);
            GA2T_CHECK(get32(kSlot0 + 4u * 16u) == 0x5A5A5A5Au); // only sixteen slots
            // frame 0x20: s0 +0, s1 +8, ra +0x10
            GA2T_CHECK(ld64(kStack - 0x20u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x20u + 8u) == kJunk + 17u);
            GA2T_CHECK(ld64(kStack - 0x20u + 0x10u) == kReturn);
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C01225
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kCount1225 = 6u;
        constexpr uint32_t kSlots1225 = 0x30u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t kCount1225 = 3u;
        constexpr uint32_t kSlots1225 = 0x2cu;
#else
        constexpr uint64_t kCount1225 = 4u;
        constexpr uint32_t kSlots1225 = 0x2cu;
#endif
        void caseSlotMethod(bool guest, uint64_t index)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint64_t a1 = 0xabcd000000001234ull, a3 = 0x1357900000000fedull;
            for (unsigned k = 0; k < 8u; ++k)
            {
                put32(kObj + kSlots1225 + 4u * k, objectOf(k));
                put32(objectOf(k) + 0x10u, tableOf(k));
                put16(tableOf(k) + 0x20u, static_cast<uint16_t>(k & 1u ? -0x18 - static_cast<int>(k) : 0x28 + static_cast<int>(k)));
                put32(tableOf(k) + 0x24u, stubAddress(0));
            }
            g_stubs[0].fallback = kResult;
            set(f.ctx, 4u, kObj);
            set(f.ctx, 5u, a1);
            set(f.ctx, 6u, index);
            set(f.ctx, 7u, a3);
            const uint64_t result = enter<&Game_CallSlotObjectMethod_C01225>(f, guest, kAddr_Game_CallSlotObjectMethod_C01225, gptr<void>(kObj), a1, index, a3);
            GA2T_CHECK(ld64(kStack - 0x10u) == kReturn);
            if (index < kCount1225)
            {
                const unsigned k = static_cast<unsigned>(index);
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    const Seen &s = g_stubs[0].seen[0];
                    const int16_t adjustment = static_cast<int16_t>(k & 1u ? -0x18 - static_cast<int>(k) : 0x28 + static_cast<int>(k));
                    GA2T_CHECK(s.a0 == static_cast<uint64_t>(objectOf(k) + static_cast<uint32_t>(static_cast<int32_t>(adjustment))));
                    GA2T_CHECK(s.a1 == a1);
                    GA2T_CHECK(s.a2 == a3); // the fourth argument becomes the third
                    GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - 0x10u);
                }
                GA2T_CHECK(result == kResult);
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(result == 0u); // sltiu result
            }
            checkRestored(f);
        }
    }

    int runW112Callbacks()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            // C01824: a handler or none, a canonical a0 or one with upper bits
            for (const bool handler : {true, false})
                for (const bool upper : {false, true})
                    caseCallback144(guest, handler, upper);
            // C01502
            for (const bool handler : {true, false})
                for (const bool upper : {false, true})
                    for (const uint32_t word : {0x80000005u, 0x7ffffff0u, 0u})
                        caseCallbackWordArg(guest, handler, upper, word);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112Callbacks);

    int runW112CopyQuad()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            caseCopyQuad(guest, 0x10, 0x00A00005u, 0x00B00007u);
            caseCopyQuad(guest, -0x20, 0x00A0002fu, 0x00B0001fu);
            caseCopyQuad(guest, -1, 0x00A00000u, 0x00B00020u);
            caseCopyQuad(guest, 0x7ffe, 0x1234000000A00014ull, 0x00B0000fu); // the upper half of the callee's v0 is ignored
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112CopyQuad);

    int runW112ReleaseSlots()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            // objects in slots 0, 2, 3, 5, 9, 15: kept, released, kept (upper word set), released (slot emptied by the callee), kept
            // (bit 63), released
            caseReleaseSlots(guest, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 9) | (1u << 15),
                             {7u, 0u, 1ull << 32, 0u, 1ull << 63, 0u}, true);
            caseReleaseSlots(guest, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 9) | (1u << 15),
                             {7u, 0u, 1ull << 32, 0u, 1ull << 63, 0u}, false);
            caseReleaseSlots(guest, 0u, {}, false);
            caseReleaseSlots(guest, 0xffffu, std::vector<uint64_t>(16u, 1u), false);
            caseReleaseSlots(guest, 0xffffu, std::vector<uint64_t>(16u, 0u), false);
            caseReleaseSlots(guest, 0x8001u, {0u, 0u}, false);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112ReleaseSlots);

    int runW112SlotMethod()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (uint64_t index = 0; index < kCount1225 + 2u; ++index)
                caseSlotMethod(guest, index);
            // the whole register is compared: these are not small indexes
            for (const uint64_t index : {0x100000000ull, 0x100000001ull, 0xffffffffffffffffull, 0x80000000ull, 0xffffffffull})
                caseSlotMethod(guest, index);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112SlotMethod);
}
GA2_END_DISC_NS
