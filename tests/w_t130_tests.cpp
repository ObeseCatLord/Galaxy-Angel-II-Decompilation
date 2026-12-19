// t130: art-free tests of the delegate trampolines (C06151, C06281, C06592, C06314, C06559, C06560) and the small wrappers
// C01713, C00959, C05591 and C06010. Each case runs as a guest entry (call-in thunk, registers set, pc == entry) and as a C++
// call. Indirect calls go to stubs registered in the test function table (tests/w_t115_support.h). Expected values are built
// from the listings: a0 of the callee, sp below the native's 0x10 byte frame (ra at its base), the callee's whole v0 as result.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t130.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t L130(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
        // the listings' lui / addiu pairs (record, and the function called for a negative index)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kRec14 = L130(0x2E, -0x1338), kRec59 = L130(0x2E, 0x4D18), kRec60 = L130(0x2E, 0x4D20);
        constexpr uint32_t kFb14 = L130(0x16, -0x6C68), kFb59 = L130(0x1D, 0x5FF8), kFb60 = L130(0x1D, 0x5600);
        constexpr uint32_t kFlagWord = L130(0x2C, -0x3580);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kRec14 = L130(0x30, -0x4620), kRec59 = L130(0x30, 0x23E8), kRec60 = L130(0x30, 0x23F0);
        constexpr uint32_t kFb14 = L130(0x16, -0x858), kFb59 = L130(0x1F, -0x1DC8), kFb60 = L130(0x1F, -0x27C8);
        constexpr uint32_t kFlagWord = L130(0x2E, -0x7080);
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRec14 = L130(0x2E, 0x970), kRec59 = L130(0x2E, 0x69B8), kRec60 = L130(0x2E, 0x69C0);
        constexpr uint32_t kFb14 = L130(0x16, -0x51D0), kFb59 = L130(0x1D, 0x7AA0), kFb60 = L130(0x1D, 0x70A8);
        constexpr uint32_t kFlagWord = L130(0x2C, -0x1A80);
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRec14 = L130(0x31, -0x6270), kRec59 = L130(0x31, 0xB60), kRec60 = L130(0x31, 0xB68);
        constexpr uint32_t kFb14 = L130(0x16, 0x1828), kFb59 = L130(0x20, -0x7D18), kFb60 = L130(0x1F, 0x78E8);
        constexpr uint32_t kFlagWord = L130(0x2E, 0x7000);
#else
        constexpr uint32_t kRec14 = L130(0x30, -0x3208), kRec59 = L130(0x30, 0x3818), kRec60 = L130(0x30, 0x3820);
        constexpr uint32_t kFb14 = L130(0x16, 0x1D8), kFb59 = L130(0x1F, -0x11E8), kFb60 = L130(0x1F, -0x1BE8);
        constexpr uint32_t kFlagWord = L130(0x2E, -0x6000);
#endif
        static_assert(kData_Rec_2decc8_t130 == kRec14 && kData_Rec_2e4d18_t130 == kRec59 && kData_Rec_2e4d20_t130 == kRec60);
        static_assert(kData_Word_2bca80_t130 == kFlagWord && kAddr_Game_EmptyFn1542 == kFb14);

        constexpr uint32_t kSelf = 0x00900000u, kObj = 0x00910000u, kVt = 0x00920000u;
        constexpr uint64_t kResult = 0x8877665544332211ull;
        constexpr uint32_t kNativeFrame = 0x10u;

        // Replaces the function at `address` by the stub handler N for the scope.
        struct FallbackStub
        {
            PS2Runtime &runtime;
            uint32_t address;
            PS2Runtime::RecompiledFunction old;
            FallbackStub(PS2Runtime &rt, uint32_t a) : runtime(rt), address(a)
            {
                old = runtime.hasFunction(a) ? runtime.lookupFunction(a) : PS2Runtime::RecompiledFunction{};
                GA2T_CHECK(runtime.registerFunction(a, &stubHandler<3>));
            }
            ~FallbackStub() { runtime.registerFunction(address, old); }
        };

        // The common checks of a case that reached the stub `n` once: a0, sp below the native's frame, ra in the frame, result.
        void checkCall(const Env &env, bool guest, unsigned n, uint64_t a0, uint64_t got, uint64_t expectResult)
        {
            GA2T_CHECK(stubs().seen.size() == 1u);
            if (stubs().seen.size() == 1u)
            {
                const Seen &s = stubs().seen[0];
                GA2T_CHECK(s.stub == n);
                GA2T_CHECK(s.a0 == a0);
                GA2T_CHECK(s.sp == kStack - kNativeFrame - kCalloutGap);
                GA2T_CHECK(s.frame[0] == kReturn);
            }
            GA2T_CHECK(got == expectResult);
            GA2T_CHECK(get64(kStack - kNativeFrame) == kReturn);
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
        }
    }

    // ---------------------------------------------------------------------------------------------------- C06151
    int runW130CallbackDraw()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const uint32_t arg : {0x00001234u, 0x80001234u, 0xffffffffu, 0u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0x20u, stubAddress(1u));
                put32(kSelf + 0x24u, arg);
                stubs().results[1] = {kResult};
                const uint64_t got = invoke<&CCallbackDrawObj_vfn_2>(env, guest, kAddr_CCallbackDrawObj_vfn_2, gptr<void>(kSelf));
                checkCall(env, guest, 1u, sx(arg), got, kResult); // lw: the argument is sign-extended
                GA2T_CHECK(env.preserved());
            }
            // no callback: nothing is called, v0 is 0 (the delay slot clears it), the argument word is not read
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            put32(kSelf + 0x20u, 0u);
            put32(kSelf + 0x24u, 0x55u);
            const uint64_t got = invoke<&CCallbackDrawObj_vfn_2>(env, guest, kAddr_CCallbackDrawObj_vfn_2, gptr<void>(kSelf));
            GA2T_CHECK(got == 0u && stubs().seen.empty());
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130CallbackDraw);

    // ---------------------------------------------------------------------------------------------------- C06281, C06592
    namespace
    {
        struct DelegateCase
        {
            int16_t adjust;
            uint16_t index;     // +0x4e
            uint16_t word50lo;  // +0x50 halfword (vtable offset) when index >= 0
            uint32_t entryLow;  // low word of the vtable entry (halfword adjustment in its low 16 bits)
            uint32_t object;
        };

        // Lays out the delegate at `self` + 0x48 and, for index >= 0, the object's vtable; returns the expected a0 and the stub used.
        uint32_t expectedA0(const DelegateCase &c)
        {
            if (static_cast<int16_t>(c.index) < 0)
                return c.object + static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
            return c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.entryLow & 0xffffu))) +
                   static_cast<uint32_t>(static_cast<int32_t>(c.adjust));
        }

        template <auto Fn>
        void memberDelegateCases(uint32_t entryAddress)
        {
            const DelegateCase cases[] = {
                {-0x20, 0xffffu, 0u, 0u, 0x00910000u},     // index -1: the function word, adjust only
                {0x24, 0x8000u, 0u, 0u, 0x80910000u},      // index -32768: negative; the object word is not dereferenced
                {0x24, 2u, 0x10u, 0x1234fff0u, 0x00910000u}, // slot 2 (entry +8), entry adjust -16, vtable pointer at object + 0x10
                {-4, 1u, 0x10u, 0xabcd0020u, 0x00910000u},   // slot 1 (entry +0), entry adjust +0x20
                {0, 3u, 0xfff0u, 0x00007ff0u, 0x00910100u},  // slot 3, negative vtable offset (-16), large positive adjust
                {0x7fff, 4u, 0x10u, 0x00008000u, 0x00910000u}, // entry adjust -32768
            };
            for (const bool guest : {true, false})
                for (const DelegateCase &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    env.prepare();
                    const bool direct = static_cast<int16_t>(c.index) < 0;
                    put32(kSelf + 0x48u, c.object);
                    put16(kSelf + 0x4cu, static_cast<uint16_t>(c.adjust));
                    put16(kSelf + 0x4eu, c.index);
                    if (direct)
                        put32(kSelf + 0x50u, stubAddress(2u));
                    else
                    {
                        put32(kSelf + 0x50u, 0x7777u << 16 | c.word50lo);
                        const uint32_t vtableWord = c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.word50lo)));
                        put32(vtableWord, kVt);
                        put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                    }
                    stubs().results[2] = {kResult};
                    const uint64_t got = invoke<Fn>(env, guest, entryAddress, gptr<void>(kSelf));
                    checkCall(env, guest, 2u, sx(expectedA0(c)), got, kResult);
                    GA2T_CHECK(env.preserved());
                }
        }
    }

    int runW130MemberDelegates()
    {
        const int before = counters().failures;
        memberDelegateCases<&Game_CallMemberDelegate_C06281>(kAddr_Game_CallMemberDelegate_C06281);
        memberDelegateCases<&Game_CallMemberDelegate_C06592>(kAddr_Game_CallMemberDelegate_C06592);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130MemberDelegates);

    // ---------------------------------------------------------------------------------------------------- C06314, C06559, C06560
    namespace
    {
        template <auto Fn>
        void staticDelegateCases(uint32_t entryAddress, uint32_t record, uint32_t fallback)
        {
            const DelegateCase cases[] = {
                {-0x20, 0xffffu, 0u, 0u, 0x00910000u}, // negative index: the fixed function, object + adjust
                {0x24, 0x8000u, 0u, 0u, 0x80910000u},
                {0x24, 2u, 0x10u, 0x1234fff0u, 0x00910000u},
                {-4, 1u, 0x10u, 0xabcd0020u, 0x00910000u},
                {0, 3u, 0xfff0u, 0x00007ff0u, 0x00910100u},
                {0x7fff, 4u, 0x10u, 0x00008000u, 0x00910000u},
            };
            for (const bool guest : {true, false})
                for (const DelegateCase &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    FallbackStub fallbackStub(env.scope.runtime, fallback);
                    env.prepare();
                    const bool direct = static_cast<int16_t>(c.index) < 0;
                    put16(record + 0u, static_cast<uint16_t>(c.adjust));
                    put16(record + 2u, c.index);
                    put16(record + 4u, c.word50lo);
                    if (!direct)
                    {
                        const uint32_t vtableWord = c.object + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.word50lo)));
                        put32(vtableWord, kVt);
                        put64(kVt + 8u * c.index - 8u, (static_cast<uint64_t>(stubAddress(2u)) << 32) | c.entryLow);
                    }
                    stubs().results[2] = {kResult};
                    stubs().results[3] = {kResult};
                    // the object is the fifth integer argument (t0); a0-a3 are not used
                    const uint64_t got = invoke<Fn>(env, guest, entryAddress, 0x11u, 0x22u, 0x33u, 0x44u, gptr<void>(c.object));
                    checkCall(env, guest, direct ? 3u : 2u, sx(expectedA0(c)), got, kResult);
                    GA2T_CHECK(env.preserved());
                }
        }
    }

    int runW130StaticDelegates()
    {
        const int before = counters().failures;
        staticDelegateCases<&Game_CallStaticDelegate_C06314>(kAddr_Game_CallStaticDelegate_C06314, kRec14, kFb14);
        staticDelegateCases<&Game_CallStaticDelegate_C06559>(kAddr_Game_CallStaticDelegate_C06559, kRec59, kFb59);
        staticDelegateCases<&Game_CallStaticDelegate_C06560>(kAddr_Game_CallStaticDelegate_C06560, kRec60, kFb60);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130StaticDelegates);

    // ---------------------------------------------------------------------------------------------------- C01713
    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u;
#else
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
#endif
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            all.insert(all.end(), mem(0u), mem(0u) + 0x1000u);
            return all;
        }
    }

    int runW130FlagWrapper()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (int variant = 0; variant < 3; ++variant)
            {
                // 0: the guard word allows flag 2 and the current word lacks it (result 1, words change); 1: the guard word lacks
                // it (result 0, nothing written); 2: the current word already has it (result 0)
                uint32_t guard = 2u | 0x10000u, current = 0x40000u;
                if (variant == 1)
                    guard = 0x10000u;
                if (variant == 2)
                    current = 2u | 0x40000u;
                const bool pass = variant == 0;
                std::vector<uint8_t> viaWrapper, viaReference;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kSelf + kGuard, guard);
                    put32(kSelf + kCurrent, current);
                    const auto start = image();
                    const uint64_t got = invoke<&Game_SetFlag2AndRunHandlers_C01713>(env, guest, kAddr_Game_SetFlag2AndRunHandlers_C01713,
                                                                                    gptr<void>(kSelf));
                    viaWrapper = image();
                    GA2T_CHECK(got == (pass ? 1u : 0u));
                    GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(pass ? viaWrapper != start : viaWrapper == start);
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    put32(kSelf + kGuard, guard);
                    put32(kSelf + kCurrent, current);
                    GA2T_CHECK(Game_SetFlagAndRunHandlers_C01664(gptr<void>(kSelf), 2u) == (pass ? 1u : 0u));
                    viaReference = image();
                }
                GA2T_CHECK(viaWrapper == viaReference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130FlagWrapper);

    // ---------------------------------------------------------------------------------------------------- C00959
    int runW130ClearFlagAndReset()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            put32(kFlagWord, 0x55u);
            put32(kData_Word_C00950_Set31_t111, 0u);
            put32(kData_Word_C00950_One_t111, 0u);
            const uint64_t got = invoke<&Common_ClearFlagAndResetRecordTables_C00959>(
                env, guest, kAddr_Common_ClearFlagAndResetRecordTables_C00959);
            GA2T_CHECK(got == 1u);
            GA2T_CHECK(get32(kFlagWord) == 0u);
            GA2T_CHECK(get32(kData_Word_C00950_Set31_t111) == 0x31u && get32(kData_Word_C00950_One_t111) == 1u); // the reset ran
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130ClearFlagAndReset);

    // ---------------------------------------------------------------------------------------------------- C05591
    int runW130EnterExceptionInfo()
    {
        const int before = counters().failures;
        constexpr uint32_t kWord = 0x00930000u, kObject = 0x00940000u;
        struct Case
        {
            uint64_t counter;
            uint64_t expectCounter;
        };
        const Case cases[] = {{0u, 1u}, {0xffffffffull, 0x100000000ull}, {0x7fffffffffffffffull, 0x8000000000000000ull},
                              {0xffffffffffffffffull, 0u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Word_EhInfoFn_t111, stubAddress(0u));
                stubs().results[0] = {static_cast<uint64_t>(kWord - 8u)}; // __get_eh_info adds 8: the word's address
                put32(kWord, kObject);
                put32(kObject + 0x14u, 7u);
                put32(kObject + 0x18u, 0x1357u);
                put64(kObject + 0x20u, c.counter);
                const uint64_t got = invoke<&Libc_EnterExceptionInfo_C05591>(env, guest, kAddr_Libc_EnterExceptionInfo_C05591);
                GA2T_CHECK(got == sx(kObject));
                GA2T_CHECK(get32(kObject + 0x14u) == 1u && get32(kObject + 0x18u) == 0x1357u);
                GA2T_CHECK(get64(kObject + 0x20u) == c.expectCounter);
                GA2T_CHECK(stubs().seen.size() == 1u);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130EnterExceptionInfo);

    // ---------------------------------------------------------------------------------------------------- C06010
    namespace
    {
        void startOnce(int64_t id, bool enabled, bool guest, int32_t want, int mode)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            env.ctx.cop0_status = enabled ? 0x00010001u : 0x00000001u;
            const uint32_t statusBefore = env.ctx.cop0_status;
            const uint32_t entry = 0xC0u; // the record of id 0xC05: (id >> 10) << 6; +8 the low ten bits, +0xC the mode word
            put32(entry + 8u, 5u);
            put32(entry + 0xCu, mode == 3 ? 1u : 0u);
            put32(kData_Word_2d358c_t106, mode == 2 ? 0xC05u : 0x77777777u);
            const uint64_t got = invoke<&StartTimerCounter>(env, guest, kAddr_StartTimerCounter, id);
            GA2T_CHECK(static_cast<int32_t>(got) == want);
            GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(want)));
            GA2T_CHECK(env.ctx.cop0_status == statusBefore); // interrupts as they were
            GA2T_CHECK(get32(entry + 8u) == 5u && get32(entry + 0xCu) == (mode == 3 ? 1u : 0u)); // nothing started
            GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
        }
    }

    int runW130StartTimerCounter()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const bool enabled : {true, false})
            {
                startOnce(0xC06, enabled, guest, static_cast<int32_t>(0x80008002u), 0);                              // wrong low ten bits
                startOnce(static_cast<int64_t>(0xFFFFFFFF00000C05ull), enabled, guest, static_cast<int32_t>(0x80008002u), 0); // negative id
                startOnce(0xC05, enabled, guest, static_cast<int32_t>(0x80000010u), 2);                              // the current id
                startOnce(0xC05, enabled, guest, 1, 3);                                                              // already running
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW130StartTimerCounter);
}
GA2_END_DISC_NS
