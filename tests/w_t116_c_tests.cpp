// t116: art-free tests of C05288 (_sceMpegError) and C05619 (fflush); see tests/w_t116_a_tests.cpp for the method. The print path
// of C05288 is checked against a spy standing in for the diagnostic formatter (as tests/w_t91_diag_tests.cpp does).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t91.h"
#include "w_t115_support.h"

#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kEie = 0x10000u;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // the lui / lw sums of the fflush listing
        constexpr uint32_t kPtr5619[5] = {0x2d0000u + 0x20a0u, 0x2f0000u - 0x1960u, 0x2d0000u + 0x3ba0u, 0x300000u - 0x3860u, 0x2f0000u - 0x8a0u};
        constexpr uint32_t kMpegFormats[5] = {0x2ee6e0u, 0x30be80u, 0x2f0380u, 0x31a6f0u, 0x30d310u};

        struct Spy
        {
            bool called = false;
            uint64_t a0 = 0, a3 = 0, t0 = 0;
            uint64_t slot[7]{};
            uint64_t sp = 0;
        };
        Spy g_spy;
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_spy.called = true;
            g_spy.a0 = get(*ctx, 4u);
            g_spy.a3 = get(*ctx, 7u);
            g_spy.t0 = get(*ctx, 8u);
            g_spy.sp = get(*ctx, 29u);
            for (unsigned i = 0; i < 7u; ++i)
                g_spy.slot[i] = static_cast<uint64_t>(get32(static_cast<uint32_t>(g_spy.t0) + i * 8u)) |
                                (static_cast<uint64_t>(get32(static_cast<uint32_t>(g_spy.t0) + i * 8u + 4u)) << 32u);
            set(*ctx, 2u, kSpyResult);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        struct Binding
        {
            PS2Runtime &runtime;
            uint32_t address;
            PS2Runtime::RecompiledFunction old;
            Binding(PS2Runtime &rt, uint32_t a, PS2Runtime::RecompiledFunction fn)
                : runtime(rt), address(a), old(rt.hasFunction(a) ? rt.lookupFunction(a) : PS2Runtime::RecompiledFunction{})
            {
                GA2T_CHECK(runtime.registerFunction(address, fn));
            }
            ~Binding() { runtime.registerFunction(address, old); }
        };
    }

    // ------------------------------------------------------------------------------------------------ C05288
    int runW116MpegError()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Str_2ee6e0_t91 == kMpegFormats[GA2_DISC]);
        constexpr uint32_t kMpeg = 0x00900000u, kOwner = 0x00910000u, kTable = 0x00911000u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        struct Case
        {
            uint64_t mpeg;
            uint32_t ownerWord; // the word +0x868 (of the object at the low word of mpeg)
            uint32_t flagWord;  // the word +0xc
            bool dispatch;
        };
        const Case cases[] = {
            {kMpeg, kOwner, 1u, true},
            {kMpeg, kOwner, 0xfffffff0u, true},
            {kMpeg, 0u, 1u, false},                                   // no owner
            {kMpeg, kOwner, 0u, false},                               // word +0xc zero
            {0ull, kOwner, 1u, false},                                // the whole register is zero: print (the words at address 0 are set)
            {0x0000000100000000ull, kOwner, 1u, true},                // nonzero register with a zero low word: the object is at address 0
        };
        const uint64_t message = 0xfedc000012345678ull;
        const uint64_t rest[6] = {0x0badc0de0badc0deull, 0x1111222233334444ull, 0x5555666677778888ull, 0x99aabbccddeeff00ull,
                                  0x0123456789abcdefull, 0xfedcba9876543210ull};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                env.ctx.cop0_status &= ~kEie;
                Binding spy(env.scope.runtime, kAddr_Libc_DiagnosticFormatter_C05841, &spyFormatter);
                g_spy = Spy{};
                const uint32_t object = static_cast<uint32_t>(c.mpeg);
                put32(object + 0x868u, c.ownerWord);
                put32(object + 0xcu, c.flagWord);
                // the owner's callback table: entry 0 (the event number in the frame is 0) holds the callback, its argument and gp
                put32(kOwner + 0x40u, kTable);
                put32(kTable + 0xcu, stubAddress(0));
                put32(kTable + 0x10u, 0x90000001u);
                put32(kTable + 0x14u, 0x00123450u);
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&_sceMpegError>(env, guest, kAddr__sceMpegError, c.mpeg, message, rest[0], rest[1], rest[2],
                                                            rest[3], rest[4], rest[5]);
                const auto &seen = stubs().seen;
                GA2T_CHECK(get64(kStack - 0x20u + 0x10u) == kReturn);
                if (c.dispatch)
                {
                    GA2T_CHECK(!g_spy.called && got == kResult && seen.size() == 1u);
                    GA2T_CHECK(get32(kStack - 0x20u) == 0u && get32(kStack - 0x20u + 4u) == static_cast<uint32_t>(message));
                    if (seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(c.ownerWord) && seen[0].a1 == kStack - 0x20u && seen[0].a2 == sx(0x90000001u));
                        GA2T_CHECK(seen[0].gp == 0x00123450u);
                        GA2T_CHECK(seen[0].sp == kStack - 0x40u - kCalloutGap);
                    }
                }
                else
                {
                    GA2T_CHECK(seen.empty() && g_spy.called && got == kSpyResult);
                    GA2T_CHECK(get32(kStack - 0x20u) == 0u && get32(kStack - 0x20u + 4u) == 0u); // the frame words are not written
                    // C05285 -> C05848: the format in a3, the argument list message, a2..t3 (the a1 of the call is gone)
                    GA2T_CHECK(g_spy.a3 == sx(kMpegFormats[GA2_DISC]) && g_spy.slot[0] == message);
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(g_spy.slot[i + 1u] == rest[i]);
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116MpegError);

    // ------------------------------------------------------------------------------------------------ C05619
    int runW116Fflush()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Ptr_C05619 == kPtr5619[GA2_DISC]);
        constexpr uint32_t kStream = 0x00900000u, kDefault = 0x00910000u, kOwn = 0x00912000u, kBuffer = 0x00920000u;
        constexpr uint64_t kNeg = 0xffffffffffffffffull;
        struct Case
        {
            uint64_t fp;
            uint16_t flags;
            uint32_t reentWord;  // the stream's word +0x54
            uint32_t ownInit;    // the word +0x38 of that reent
            uint32_t base;       // +0x10
            uint32_t pending;    // cursor - base
            std::vector<uint64_t> results;
            uint64_t expected;
            uint32_t calls;
        };
        const Case cases[] = {
            {kStream, 0x0004u, 0u, 5u, kBuffer, 0u, {}, 0u, 0u},                                  // bit 3 clear
            {kStream, 0x0008u, 0u, 5u, 0u, 4u, {}, 8u, 0u},                                       // no buffer: v0 = flags & 8
            {kStream, 0x8018u, kOwn, 5u, 0u, 4u, {}, 8u, 0u},                                     // lh negative; v0 = 8 (the masked flags)
            {kStream, 0x0008u, 0u, 5u, kBuffer, 0u, {}, 0u, 0u},                                  // nothing pending
            {kStream, 0x0008u, 0u, 5u, kBuffer, 0xfffffff0u, {}, 0u, 0u},                         // negative pending
            {kStream, 0x0008u, 0u, 5u, kBuffer, 10u, {10u}, 0u, 1u},
            {0x0000000700000000ull | kStream, 0x0108u, kOwn, 5u, kBuffer, 10u, {4u, 6u}, 0u, 2u},
            {kStream, 0x000bu, 0u, 5u, kBuffer, 10u, {3u, 3u, 3u, 3u}, 0u, 4u},                   // flags & 3 != 0: word +8 = 0
            {kStream, 0x0008u, 0u, 5u, kBuffer, 10u, {4u, 0u}, kNeg, 2u},                         // second write returns 0
            {kStream, 0x8008u, 0u, 5u, kBuffer, 10u, {kNeg}, kNeg, 1u},
            {kStream, 0x0008u, 0u, 5u, kBuffer, 10u, {0xfffffffffffffff0ull}, kNeg, 1u},
            {kStream, 0x0008u, 0u, 5u, kBuffer, 10u, {0x0000000100000003ull, 7u}, 0u, 2u},        // a positive whole register: the low word counts
            {kStream, 0x0008u, 0u, 5u, kBuffer, 10u, {0x00000001fffffffcull, 14u}, 0u, 2u},       // low word -4: the cursor goes back
            {kStream, 0x0008u, kOwn, 0u, kBuffer, 6u, {6u}, 0u, 1u},                               // the reent is initialised first
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t stream = static_cast<uint32_t>(c.fp);
                put32(kData_Ptr_C05619, kDefault);
                put32(kDefault + 0x38u, 5u);
                put32(kOwn + 0x38u, c.ownInit);
                put32(stream + 0x54u, c.reentWord);
                put16(stream + 0xcu, c.flags);
                put32(stream + 0x10u, c.base);
                put32(stream, c.base + c.pending);
                put32(stream + 0x14u, 0x400u);
                put32(stream + 8u, 0x99u);
                put32(stream + 0x1cu, 0x80001234u);
                put32(stream + 0x24u, stubAddress(0));
                stubs().results[0] = c.results;
                const uint64_t got = invoke<&Libc_fflush>(env, guest, kAddr_Libc_fflush, c.fp);
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == c.expected);
                GA2T_CHECK(get32(stream + 0x54u) == (c.reentWord != 0u ? c.reentWord : kDefault));
                if (c.ownInit == 0u && c.reentWord == kOwn)
                    GA2T_CHECK(get32(kOwn + 0x38u) == 1u && get32(kOwn + 0x1dcu) == 3u); // __sinit ran
                else
                    GA2T_CHECK(get32(kOwn + 0x38u) == c.ownInit);
                const bool flushed = (c.flags & 8u) != 0u && c.base != 0u;
                if (!flushed)
                {
                    GA2T_CHECK(seen.empty() && get32(stream) == c.base + c.pending && get32(stream + 8u) == 0x99u);
                }
                else
                {
                    GA2T_CHECK(get32(stream) == c.base);
                    GA2T_CHECK(get32(stream + 8u) == ((c.flags & 3u) == 0u ? 0x400u : 0u));
                    const int32_t pending = static_cast<int32_t>(c.pending);
                    if (pending <= 0)
                        GA2T_CHECK(seen.empty());
                    else
                    {
                        GA2T_CHECK(seen.size() == c.calls);
                        uint32_t at = c.base;
                        int32_t left = pending;
                        for (std::size_t i = 0; i < seen.size() && i < c.results.size(); ++i)
                        {
                            GA2T_CHECK(seen[i].a0 == sx(0x80001234u) && seen[i].a1 == at && seen[i].a2 == sx(static_cast<uint32_t>(left)));
                            GA2T_CHECK(seen[i].sp == kStack - 0x20u - kCalloutGap);
                            GA2T_CHECK(seen[i].frame[0] == pattern(16) && seen[i].frame[1] == pattern(17) && seen[i].frame[2] == pattern(18) &&
                                       seen[i].frame[3] == kReturn);
                            at += static_cast<uint32_t>(c.results[i]);
                            left = static_cast<int32_t>(static_cast<uint32_t>(left) - static_cast<uint32_t>(c.results[i]));
                        }
                    }
                    const bool failed = c.expected == kNeg;
                    GA2T_CHECK(get16(stream + 0xcu) == (failed ? (c.flags | 0x40u) : c.flags));
                }
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                           get64(kStack - 0x10u) == pattern(18) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }

        // fflush(NULL): Libc_fwalk(default reent, fflush) after the frame is popped; two glue nodes with flushable records
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            Binding self(env.scope.runtime, kAddr_Libc_fflush, &stubHandler<1>);
            constexpr uint32_t kNode1 = kDefault + 0x1d8u, kNode2 = 0x00913000u, kRecords1 = 0x00914000u, kRecords2 = 0x00915000u;
            put32(kData_Ptr_C05619, kDefault);
            put32(kNode1, kNode2);
            put32(kNode1 + 4u, 2u);
            put32(kNode1 + 8u, kRecords1);
            put32(kNode2, 0u);
            put32(kNode2 + 4u, 1u);
            put32(kNode2 + 8u, kRecords2);
            put16(kRecords1 + 0xcu, 1u);
            put16(kRecords1 + 0x58u + 0xcu, 0u); // closed: skipped
            put16(kRecords2 + 0xcu, 0x8000u);
            stubs().results[1] = {1u, 0x10000000000ull};
            const uint64_t got = invoke<&Libc_fflush>(env, guest, kAddr_Libc_fflush, uint64_t{0});
            const auto &seen = stubs().seen;
            GA2T_CHECK(got == (1u | 0x10000000000ull));
            GA2T_CHECK(seen.size() == 2u);
            if (seen.size() == 2u)
            {
                GA2T_CHECK(seen[0].stub == 1u && seen[0].a0 == kRecords1 && seen[1].a0 == kRecords2);
                GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
            }
            // fflush's frame was popped before the tail call: fwalk's 0x30 frame (s0 .. s4, ra at +0x28) overlays it
            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                       get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == pattern(20) && get64(kStack - 8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116Fflush);
}
GA2_END_DISC_NS
