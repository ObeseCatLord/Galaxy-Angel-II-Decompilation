// t116: art-free tests of C01779 (CLODModel::vfn_3), C01486 (Cg start and flag clear) and C01814 (table entry release); see
// tests/w_t116_a_tests.cpp for the method.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "w_t115_support.h"
#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        struct Extra { uint64_t t0, t1, t2, t3; uint32_t slot0; bool called; };
        Extra g_extra;
        // replaces stub 0 for C01814: records t0..t3 and the callee's stack slot 0 besides what the shared stub records
        void extraHandler(uint8_t *rd, R5900Context *ctx, PS2Runtime *rt)
        {
            g_extra = {get(*ctx, 8u), get(*ctx, 9u), get(*ctx, 10u), get(*ctx, 11u), ::ga2::load<uint32_t>(static_cast<uint32_t>(get(*ctx, 29u))), true};
            stubHandler<0>(rd, ctx, rt);
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // the lui / lw sums of each listing (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
        constexpr uint32_t kPtr1779[5] = {0x2b0000u + 0x6640u, 0x2d0000u + 0x2b40u, 0x2c0000u - 0x7ec0u, 0x2e0000u + 0xbc0u, 0x2d0000u + 0x3bc0u};
        constexpr uint32_t kPtr1814[5] = {0x2b0000u + 0x68e0u, 0x2d0000u + 0x2de0u, 0x2c0000u - 0x7c20u, 0x2e0000u + 0xe60u, 0x2d0000u + 0x3e60u};
    }

    // ------------------------------------------------------------------------------------------------ C01779
    int runW116LodModel()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Ptr_C01779 == kPtr1779[GA2_DISC]);
        constexpr uint32_t kSelf = 0x00900000u, kPtr = 0x00910000u, kOwner = 0x00920000u, kSentinel = kOwner + 0x200u, kNode = kOwner + 0x300u,
                           kObject = 0x00930000u, kVt = 0x00931000u;
        for (bool guest : {true, false})
            for (uint32_t word : {0u, kObject})
                for (int16_t adjust : {static_cast<int16_t>(0x28), static_cast<int16_t>(-0x18)})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kData_Ptr_C01779, kPtr);
                    put32(kPtr + 4u, kOwner);
                    put32(kOwner + 0x28u + 4u, kSentinel); // the list at owner + 0x28: sentinel pointer at +4
                    put32(kSentinel, kNode);
                    put32(kSentinel + 4u, kNode);
                    put32(kNode, kSentinel);
                    put32(kNode + 4u, kSentinel);
                    put32(kNode + 8u, 0x7777u);
                    put32(kSelf + 4u, word);
                    put32(kObject + 0x1cu, kVt);
                    put16(kVt + 8u, static_cast<uint16_t>(adjust));
                    put32(kVt + 0xcu, stubAddress(0));
                    (void)invoke<&CLODModel_vfn_3>(env, guest, kAddr_CLODModel_vfn_3, gptr<void>(kSelf));
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(get32(kSelf + 4u) == 0u);
                    GA2T_CHECK(get32(kSentinel) == kNode && get32(kNode) == kSentinel && get32(kNode + 8u) == 0x7777u); // nothing matched
                    if (word == 0u)
                        GA2T_CHECK(seen.empty());
                    else
                    {
                        GA2T_CHECK(seen.size() == 1u);
                        if (seen.size() == 1u)
                        {
                            GA2T_CHECK(seen[0].a0 == sx(kObject + static_cast<uint32_t>(static_cast<int32_t>(adjust))) && seen[0].a1 == 3u);
                            GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
                            // C00426's frame: the key word at +0, s0 at +0x10, ra at +0x18 (below the original's 0x10 frame)
                            GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[0]) == word && seen[0].frame[2] == pattern(16) &&
                                       seen[0].frame[3] == kReturn);
                        }
                    }
                    GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116LodModel);

    // ------------------------------------------------------------------------------------------------ C01486
    int runW116StartCg()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCgWord = 0xb8u, kFlagWord = 0xa8u, kCallback = 0xb0u, kArgument = 0xb4u;
#else
        constexpr uint32_t kCgWord = 0x1a8u, kFlagWord = 0x198u, kCallback = 0x1a0u, kArgument = 0x1a4u;
#endif
        constexpr uint32_t kObject = 0x00900000u, kCg = 0x00910000u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        struct Case
        {
            uint64_t self;
            uint32_t flags;
            uint32_t cgFlags;
            bool callback;
            bool cgObject;
        };
        const Case cases[] = {
            {kObject, 0xfffffffeu, 0x20000100u, true, true},   // bit 0 clear: nothing, v0 = 0
            {kObject, 0x00000000u, 0x20000100u, true, true},
            {kObject, 0xffffffffu, 0x20000100u, true, true},   // started, flag cleared, callback with a1 = 5
            {0x0000000700000000ull | kObject, 0x00000001u, 0x20000100u, true, true}, // the whole register reaches the callback
            {kObject, 0x00000011u, 0x20000100u, false, true},  // no callback: v0 is the register
            {kObject, 0x00000001u, 0x00000100u, true, true},   // Cg_Start declines (bit 29 clear)
            {kObject, 0x00000001u, 0x20000102u, true, true},   // Cg_Start declines (bit 1 set)
            {kObject, 0x00000001u, 0x20000100u, true, false},  // no Cg object
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t object = static_cast<uint32_t>(c.self);
                put32(object + 0x48u, 0x00920000u);
                put32(object + kCgWord, c.cgObject ? kCg : 0u);
                put32(object + kFlagWord, c.flags);
                put32(object + kCallback, c.callback ? stubAddress(0) : 0u);
                put32(object + kArgument, 0x80000007u);
                put32(kCg + 8u, 0u);
                put32(kCg + 0x10u, c.cgFlags);
                put32(kCg + 0x38u, 0x00123456u);
                put32(kCg + 0x70u, 0x77u);
                put32(kCg + 0x74u, 0x3f800000u);
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&Game_StartCgAndClearFlag_C01486>(env, guest, kAddr_Game_StartCgAndClearFlag_C01486, c.self);
                const bool set = (c.flags & 1u) != 0u;
                const auto &seen = stubs().seen;
                // Cg_Start(0.0, ., ., 2): needs bit 29 set and bit 1 clear; sets bit 1 (other bits 0 and 2 cleared)
                const bool started = set && c.cgObject && (c.cgFlags & 0x20000000u) != 0u && (c.cgFlags & 2u) == 0u;
                GA2T_CHECK(get32(kCg + 0x10u) == (started ? ((c.cgFlags & 0xfffffffau) | 2u) : c.cgFlags));
                GA2T_CHECK(get32(kCg + 0x38u) == (started ? 0xff123456u : 0x00123456u));
                GA2T_CHECK(get32(kCg + 0x70u) == (started ? 0u : 0x77u) && get32(kCg + 0x74u) == (started ? 0u : 0x3f800000u));
                GA2T_CHECK(get32(object + kFlagWord) == (set ? (c.flags & 0xfffffffeu) : c.flags));
                if (!set)
                {
                    GA2T_CHECK(got == 0u && seen.empty());
                }
                else if (!c.callback)
                {
                    GA2T_CHECK(got == c.self && seen.empty());
                }
                else
                {
                    GA2T_CHECK(got == kResult && seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == c.self && seen[0].a1 == 5u && seen[0].a2 == sx(0x80000007u));
                        GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == kReturn && seen[0].frame[2] == pattern(16) && seen[0].frame[3] == kReturn);
                    }
                }
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116StartCg);

    // ------------------------------------------------------------------------------------------------ C01814
    int runW116ReleaseEntry()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Ptr_C01814 == kPtr1814[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotBase = 0xd0u, kSlotFlags = 0u, kSlotId = 8u, kSlotFloat = 0xcu;
#else
        constexpr uint32_t kSlotBase = 0xa0u, kSlotFlags = 8u, kSlotId = 0x10u, kSlotFloat = 0x14u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kManager = 0x00920000u, kRecord = 0x00940000u;
        constexpr uint32_t kSlot = kManager + kSlotBase + 2u * 0x48u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        struct Case
        {
            uint64_t self;
            int32_t index;
            uint32_t a, record, id, counter;
            uint32_t slotId;  // the id the slot holds
            uint64_t result;
            uint32_t newCounter;
            int kind;         // 0 first word zero, 1 record zero, 2 full
        };
        const Case cases[] = {
            {kSelf, 0, 0u, kRecord, 0x102u, 0x00000a05u, 0x102u, 0u, 0u, 0},
            {kSelf, 2, 1u, 0u, 0x102u, 0x00000a05u, 0x102u, sx(kSelf + 0xcu), 0u, 1},
            {kSelf, 0, 1u, kRecord, 0x102u, 0x00000a05u, 0x102u, 0xbu, 0x00000b05u, 2},
            {kSelf, 3, 1u, kRecord, 0u, 0xffffff12u, 0x102u, 0x1000000u, 0x00000112u, 2},       // no id; the generation wraps to 1
            {0x0000000300000000ull | kSelf, -1, 7u, kRecord, 0x102u, 0x00000000u, 0x103u, 1u, 0x00000100u, 2}, // slot holds another id
            {kSelf, 2, 1u, kRecord, 0x102u, 0x12345678u, 0x102u, 0x123457u, 0x12345778u, 2},
            {kSelf, 2, 1u, kRecord, 0x4u, 0x00ffffffu, 0x102u, 0x10000u, 0x010000ffu, 2},       // slot number 4: ignored
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t self = static_cast<uint32_t>(c.self);
                const uint32_t e = self + 0x38u * static_cast<uint32_t>(c.index);
                put32(kData_Ptr_C01814, kManager);
                g_extra = Extra{};
                GA2T_CHECK(env.scope.runtime.registerFunction(stubAddress(0), &extraHandler));
                put32(kSlot + kSlotFlags, 1u);
                put32(kSlot + kSlotId, c.slotId);
                put32(kSlot + kSlotFloat, 0x3f800000u);
                put32(self + 0x144u, stubAddress(0));
                put32(self + 0x148u, 0xcafe0148u);
                put32(e + 0x10u, c.record);
                put32(e + 0x14u, c.a);
                put32(e + 0x18u, 0x18181818u);
                put32(e + 0x1cu, c.counter);
                put32(e + 0x2cu, c.id);
                put32(e + 0x20u, 0x80000030u);
                if (c.kind == 2)
                {
                    put32(c.record + 8u, 0x80000008u);
                    put32(c.record + 0x14u, 0x80000014u);
                    put32(c.record + 0x18u, 0x80000018u);
                    put32(c.record + 0x1cu, 0x8000001cu);
#if GA2_DISC_IS(EIGOU_1)
                    *mem(c.record + 0x1eu) = 0xdeu;
#endif
                    *mem(c.record + 0xcu) = 0x9cu;
                }
                stubs().results[0] = {kResult};
                stubs().peekAddress = e + 0x10u;
                const uint64_t got = invoke<&Game_ReleaseTableEntry_C01814>(env, guest, kAddr_Game_ReleaseTableEntry_C01814, c.self, c.index);
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == c.result);
                if (c.kind != 2)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(e + 0x10u) == c.record && get32(e + 0x14u) == c.a && get32(e + 0x18u) == 0x18181818u &&
                               get32(e + 0x1cu) == c.counter && get32(e + 0x2cu) == c.id);
                    GA2T_CHECK(get32(kSlot + kSlotFlags) == 1u);
                }
                else
                {
                    GA2T_CHECK(get32(e + 0x10u) == 0u && get32(e + 0x14u) == 0u && get32(e + 0x18u) == 0u && get32(e + 0x2cu) == 0u);
                    GA2T_CHECK(get32(e + 0x1cu) == c.newCounter);
                    const bool activated = c.id == 0x102u && c.slotId == 0x102u;
                    GA2T_CHECK(get32(kSlot + kSlotFlags) == (activated ? 3u : 1u));
                    GA2T_CHECK(get32(kSlot + kSlotFloat) == (activated ? 0x3e000000u : 0x3f800000u));
                    GA2T_CHECK(seen.size() == 1u);
                    if (seen.size() == 1u)
                    {
                        // C01824 runs after the activation and before the words are cleared; it gets only a0 = self
                        GA2T_CHECK(seen[0].a0 == c.self && seen[0].peek == c.record);
                        GA2T_CHECK(seen[0].a1 == 3u && seen[0].a2 == sx(c.counter) && seen[0].a3 == sx(0x80000030u));
                        GA2T_CHECK(g_extra.called && g_extra.t0 == sx(0x80000008u) && g_extra.slot0 == 0xcafe0148u);
#if GA2_DISC_IS(EIGOU_1)
                        GA2T_CHECK(g_extra.t1 == 0xdeu && g_extra.t2 == sx(0x80000014u) && g_extra.t3 == sx(0x80000018u));
#else
                        GA2T_CHECK(g_extra.t1 == 0x9cu && g_extra.t2 == sx(0x80000018u) && g_extra.t3 == sx(0x8000001cu));
#endif
                        GA2T_CHECK(seen[0].sp == kStack - 0x70u - 2u * kCalloutGap); // the ninth argument takes one more 16-byte slot
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[2]) == 0xcafe0148u && seen[0].frame[4] == kReturn);
                        for (unsigned n = 0; n < 4u; ++n)
                            GA2T_CHECK(seen[0].frame[6u + n] == pattern(16u + n));
                    }
                }
                for (unsigned n = 0; n < 8u; ++n)
                    GA2T_CHECK(get64(kStack - 0x50u + 8u * n) == pattern(16u + n));
                GA2T_CHECK(get64(kStack - 0x50u + 0x40u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116ReleaseEntry);
}
GA2_END_DISC_NS
