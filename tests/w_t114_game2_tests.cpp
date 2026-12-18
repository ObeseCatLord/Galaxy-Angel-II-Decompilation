// t114: art-free tests of the game natives C02176 (a vtable call returning a pointer, copied as a quadword), C01731 (two native
// callees on the children of the game object) and C03476 (the keyed slot search forwarding to Game_SetBit4OfWord0AndTimer).
// Expected values come from the instruction listings; the per-disc offsets are the listings' numbers, written out here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "w_t114_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t114;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFirst = 0x660u, kSecond = 0x828u, kChildOffset = 0x624u, kTimerOff = 0x98u, kSlots = 4u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFirst = 0xB00u, kSecond = 0xCE0u, kChildOffset = 0x684u, kTimerOff = 0xA4u, kSlots = 4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFirst = 0x660u, kSecond = 0x828u, kChildOffset = 0x624u, kTimerOff = 0x98u, kSlots = 4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFirst = 0xC6Cu, kSecond = 0xECCu, kChildOffset = 0x764u, kTimerOff = 0xA4u, kSlots = 6u;
#else
        constexpr uint32_t kFirst = 0xB00u, kSecond = 0xCE0u, kChildOffset = 0x684u, kTimerOff = 0xA4u, kSlots = 4u;
#endif
        constexpr uint32_t kStack = 0x01fc0000u, kSelf = 0x00900000u;
        constexpr uint64_t kReturn = 0x0000000000401230ull;
        constexpr uint64_t kSaved[2] = {0x1111000000000010ull, 0x2222000000000020ull};

        // ------------------------------------------------------------------------------------------- C02176
        void quadOnce(bool guestEntry, uint32_t adjust, uint64_t answer, uint32_t out)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            StubScope stubs(scope.runtime);
            constexpr uint32_t child = 0x00910000u, vt = 0x00920000u, source = 0x00940000u;
            w32(kSelf + kChildOffset, child);
            w32(child, vt);
            w16(vt + 0x78u, static_cast<uint16_t>(adjust));
            w32(vt + 0x7Cu, stubAddress(0));
            for (unsigned i = 0; i < 0x30; ++i)
                *mem(source - 0x10u + i) = static_cast<uint8_t>(0x40 + i); // the quadword at `source` is bytes 0x50..0x5f
            for (unsigned i = 0; i < 0x30; ++i)
                *mem((out & ~15u) - 0x10u + i) = 0xEE;
            log().answers = {answer};
            log().frameBase = kStack - 0x10u;
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kSaved[0]);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            if (guestEntry)
            {
                set(ctx, 4u, kSelf);
                set(ctx, 5u, out);
                ctx.pc = kAddr_Game_CopyQuadFromChildVfn78_C02176;
                ::ga2::abi::callin<&Game_CopyQuadFromChildVfn78_C02176, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                ctx.pc = 0x00400100u;
                Game_CopyQuadFromChildVfn78_C02176(gptr<void>(kSelf), gptr<void>(out));
            }
            GA2T_CHECK(log().calls.size() == 1u);
            if (!log().calls.empty())
            {
                const auto &c = log().calls[0];
                GA2T_CHECK(static_cast<uint32_t>(c.a0) == child + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(adjust))));
                GA2T_CHECK(static_cast<uint32_t>(c.sp) == kStack - 0x20u);
                GA2T_CHECK(c.frame[0] == kSaved[0] && c.frame[1] == kReturn);
            }
            // the quadword at (pointer & ~15) lands at (out & ~15); the bytes around stay
            const uint32_t from = static_cast<uint32_t>(answer) & ~15u, to = out & ~15u;
            for (unsigned i = 0; i < 16; ++i)
                GA2T_CHECK(*mem(to + i) == *mem(from + i));
            if (from != to)
            {
                bool changed = false;
                for (unsigned i = 0; i < 16; ++i)
                    changed |= *mem(to + i) != 0xEE;
                GA2T_CHECK(changed);
            }
            for (unsigned i = 1; i <= 0x10; ++i)
            {
                GA2T_CHECK(*mem(to - i) == 0xEE);
                GA2T_CHECK(*mem(to + 15 + i) == 0xEE);
            }
            GA2T_CHECK(r64(kStack - 0x10u) == kSaved[0] && r64(kStack - 8u) == kReturn);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kSaved[0]);
        }

        // ------------------------------------------------------------------------------------------- C01731
        void sceneOnce()
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            constexpr uint32_t root = 0x00900000u, childA = 0x00910000u, childB = 0x00911000u, nodeA = 0x00920000u,
                               nodeB = 0x00920200u, object = 0x00930000u, manager = 0x00940000u;
            w32(kData_Ptr_2cca6c_t114, root);
            w32(root + kFirst, childA);
            w32(root + kSecond, childB);
            // the manager word of Game_C06836 (+0x458) and of Game_SetCgVisibleIfModeMatches (+0x460, +0x500)
            for (const uint32_t offset : {0x458u, 0x460u, 0x500u})
                w32(root + offset, manager);
            // first callee: the list at +0x10 of childA (selector word +0x188 zero: +0x6c = 6, +0x7c = 1 on every node)
            w32(childA + 0x10u, nodeA);
            w32(nodeA, nodeB);
            w32(nodeB, 0u);
            std::memset(mem(nodeA + 4u), 0x5A, 0x100);
            std::memset(mem(nodeB + 4u), 0x5A, 0x100);
            // second callee: hides the object at +0x160 of childB (bit 29 of the word +0x10 of a kind 3 object)
            w32(childB + 0x160u, object);
            w32(childB + 0x16Cu, 0x77u);
            w32(object + 8u, 3u);
            w32(object + 0x10u, 0xFFFFFFFFu);
            const uint32_t c8 = r32(childB + 0x16Cu);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.pc = 0x00400100u;
            Game_InitSceneChildren_C01731();
            GA2T_CHECK(r32(nodeA + 0x6Cu) == 6u && r32(nodeA + 0x7Cu) == 1u);
            GA2T_CHECK(r32(nodeB + 0x6Cu) == 6u && r32(nodeB + 0x7Cu) == 1u);
            GA2T_CHECK(r32(nodeA + 0x68u) == 0x5A5A5A5Au && r32(nodeB + 0x80u) == 0x5A5A5A5Au); // nothing else of the nodes
            GA2T_CHECK(r32(object + 0x10u) == 0xDFFFFFFFu);                              // the force argument hides it
            GA2T_CHECK(r32(childB + 0x16Cu) == c8 && r32(object + 8u) == 3u);
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
        }
    }

    int runW114QuadAndScene()
    {
        const int before = counters().failures;
        // the pointer: aligned, unaligned, with upper bits (the whole v0 is a 64-bit register, its low word the address)
        for (const bool guest : {true, false})
        {
            quadOnce(guest, 0x0010u, 0x00940010ull, 0x00950000u);
            quadOnce(guest, 0xFFF0u, 0x00940017ull, 0x0095000Fu);
            quadOnce(guest, 0x7FFFu, 0x1234567800940000ull, 0x00950020u);
            quadOnce(guest, 0x8000u, 0x0094001Full, 0x00950024u);
            quadOnce(guest, 0x0000u, 0xFFFFFFFF00940010ull, 0x00950010u);
            sceneOnce();
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114QuadAndScene);

    // ------------------------------------------------------------------------------------------------ C03476
    namespace
    {
        constexpr uint32_t kObj = 0x00910000u, kKid = 0x00920000u;
        uint32_t objAt(unsigned i) { return kObj + i * 0x40u; }
        uint32_t kidAt(unsigned i) { return kKid + i * 0x200u; }

        struct ForwardCase
        {
            int64_t key;
            int64_t on, fast;
            int ids[6];          // word +8 of the object in slot i (the slot is empty when present[i] is false)
            bool present[6];
            bool hasKid[6];
            uint32_t kidWord0 = 0;
            uint32_t kidTimer = 0;
            int expectKid = -1;  // the child that must be changed (or -1)
        };

        void forwardOnce(const ForwardCase &c)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            for (unsigned i = 0; i < 6; ++i)
            {
                w32(kSelf + 0x50u + i * 8u, c.present[i] ? objAt(i) : 0u);
                if (!c.present[i])
                    continue;
                w32(objAt(i) + 8u, static_cast<uint32_t>(c.ids[i]));
                w32(objAt(i) + 0x10u, c.hasKid[i] ? kidAt(i) : 0u);
                if (c.hasKid[i])
                {
                    w32(kidAt(i), c.kidWord0);
                    w32(kidAt(i) + kTimerOff, c.kidTimer);
                }
            }
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.pc = 0x00400100u;
            Game_ForwardBit4ToSlotChild_C03476(gptr<void>(kSelf), c.key, c.on, c.fast);
            for (unsigned i = 0; i < 6; ++i)
            {
                if (!c.present[i] || !c.hasKid[i])
                    continue;
                const bool changed = static_cast<int>(i) == c.expectKid;
                uint32_t word0 = c.kidWord0, timer = c.kidTimer;
                if (changed)
                {
                    // Game_SetBit4OfWord0AndTimer (tested with C03317): bit 4 is the "on" bit; a change sets or clears it, and a fast
                    // set stores the fresh float 0x3D088888
                    const bool bit = (c.kidWord0 & 0x10u) != 0u, wantOn = c.on != 0;
                    if (bit != wantOn)
                    {
                        word0 = wantOn ? (c.kidWord0 | 0x10u) : (c.kidWord0 & ~0x10u);
                        if (wantOn && c.fast != 0)
                            timer = 0x3D088888u;
                        else if (wantOn)
                        {
                            // the slow set: a negative float or one above 0x3D088888 is reset to 0.0f
                            float now, limit;
                            const uint32_t limitBits = 0x3D088888u;
                            std::memcpy(&now, &timer, 4);
                            std::memcpy(&limit, &limitBits, 4);
                            if (now < 0.0f || limit < now)
                                timer = 0u;
                        }
                    }
                }
                GA2T_CHECK(r32(kidAt(i)) == word0);
                GA2T_CHECK(r32(kidAt(i) + kTimerOff) == timer);
            }
            GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
        }

        ForwardCase blank()
        {
            ForwardCase c{};
            for (unsigned i = 0; i < 6; ++i)
            {
                c.present[i] = true;
                c.hasKid[i] = true;
                c.ids[i] = static_cast<int>(10 + i);
            }
            c.key = 12;
            c.on = 1;
            c.fast = 1;
            return c;
        }
    }

    int runW114ForwardBit4()
    {
        const int before = counters().failures;
        // the object of slot 2 matches: only its child changes (bit set + fresh timer)
        {
            ForwardCase c = blank();
            c.expectKid = 2;
            forwardOnce(c);
            c.on = 0; c.kidWord0 = 0xFFu; c.kidTimer = 0x12345678u; // clearing the bit: the timer word is left alone
            forwardOnce(c);
            c.on = 1; c.fast = 0; c.kidWord0 = 0u; c.kidTimer = 0x3F800000u; // slow set: 1.0f is above the limit -> 0.0f
            c.expectKid = 2;
            forwardOnce(c);
        }
        // the whole register is compared: upper bits of key do not match a 32-bit id; 0xFFFFFFFF ids match -1 only
        {
            ForwardCase c = blank();
            c.key = 0x100000000ll + 12; c.expectKid = -1; forwardOnce(c);
            c = blank(); c.key = static_cast<int64_t>(0xFFFFFFFFll); c.ids[1] = -1; c.expectKid = -1; forwardOnce(c);
            c = blank(); c.key = -1; c.ids[1] = -1; c.expectKid = 1; forwardOnce(c);
            c = blank(); c.key = static_cast<int64_t>(0x80000000ll); c.ids[3] = static_cast<int>(0x80000000u); c.expectKid = -1; forwardOnce(c);
            c = blank(); c.key = INT64_MIN; c.expectKid = -1; forwardOnce(c);
        }
        // first match wins, even when it has no child; empty slots are skipped; no match changes nothing
        {
            ForwardCase c = blank();
            c.ids[0] = 12; c.expectKid = 0; forwardOnce(c);
            c = blank(); c.ids[0] = 12; c.hasKid[0] = false; c.expectKid = -1; forwardOnce(c);
            c = blank(); c.present[2] = false; c.ids[3] = 12; c.expectKid = 3; forwardOnce(c);
            c = blank(); c.key = 99; c.expectKid = -1; forwardOnce(c);
            c = blank(); c.ids[0] = 3; c.key = 3; c.present[0] = false; c.expectKid = -1; forwardOnce(c);
        }
        // the number of slots searched: 4 (6 on eigou-1)
        {
            ForwardCase c = blank();
            for (unsigned i = 0; i < 6; ++i)
                c.ids[i] = 50 + static_cast<int>(i);
            c.key = 50 + 4; c.expectKid = kSlots > 4u ? 4 : -1; forwardOnce(c);
            c.key = 50 + 5; c.expectKid = kSlots > 5u ? 5 : -1; forwardOnce(c);
            c.key = 50 + 3; c.expectKid = 3; forwardOnce(c);
        }
        // on and fast are whole registers: a non-zero value with a zero low word counts as set
        {
            ForwardCase c = blank();
            c.on = 0x100000000ll; c.fast = 0x200000000ll; c.expectKid = 2; forwardOnce(c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW114ForwardBit4);
}
GA2_END_DISC_NS
