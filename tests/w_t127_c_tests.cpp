// t127 (part C): art-free test of Libc___srefill_C05651 (src/lib/w_t127_srefill.cpp). The stream, reent and allocator state are built
// in synthetic guest memory; the natives Libc___sinit_C05624, Libc_fflush, Libc_FreeChunk, Libc_SetupStreamBuffer_C05634 and
// Libc_fwalk run for real; the stream's read function (stub 0) and fwalk's callback (stub 1, bound at the program's code address) are
// stubs. Each case runs as a guest entry and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t127.h"
#include "w_t127_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint32_t kS = 0x00940000u, kR = 0x00941000u, kBuf = 0x00942000u;
        // the newlib allocator state (the listing numbers of the free routine C05627): top pointer at +8, trim threshold at +0x408
        constexpr uint32_t kAllocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState = kAllocator[GA2_DISC];
        constexpr uint32_t kTop = 0x00700000u, kChunkA = kTop - 0x100u;
        // the callback address the listing passes to fwalk (lui / addiu), per disc
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kCallback = 0x270000u - 0x7f58u;
        constexpr uint32_t kImpure = 0x2d0000u + 0x20a0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kCallback = 0x280000u + 0x3cb0u;
        constexpr uint32_t kImpure = 0x2f0000u - 0x1960u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCallback = 0x270000u - 0x64a8u;
        constexpr uint32_t kImpure = 0x2d0000u + 0x3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCallback = 0x290000u + 0xa30u;
        constexpr uint32_t kImpure = 0x300000u - 0x3860u;
#else
        constexpr uint32_t kCallback = 0x280000u + 0x4d20u;
        constexpr uint32_t kImpure = 0x2f0000u - 0x8a0u;
#endif
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    int runW127Srefill()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        GA2T_CHECK(kData_Ptr_C05651_Impure_t127 == kImpure);
        struct Case
        {
            uint64_t fp;       // the whole register (low word kS)
            uint32_t flags;    // halfword +0xc
            bool reentSet;     // the word +0x54 is preset
            bool sinitDone;    // the reent's word +0x38
            uint32_t buffer;   // +0x10
            uint32_t ext;      // +0x30
            uint32_t w3c;      // +0x3c
            uint64_t read;     // the read function's result (stub 0)
            bool glue;         // one stream in the reent's glue list (fwalk calls the callback once)
            int expect;        // 0 or -1
            uint32_t flagsEnd;
            uint32_t w4;       // word +4 at the end
            uint32_t w0;       // word +0 at the end
            bool reads;        // the read function was called
            int freed;         // 0 or 1 (chunk A)
        };
        const uint64_t kNeg5 = 0xfffffffffffffffbull;
        const Case cases[] = {
            {kS, 0x20, true, true, kBuf, 0, 0, 7, false, -1, 0x20, 0, kBuf, false, 0},       // bit 5: -1, the count is cleared
            {kS, 0x00, true, true, kBuf, 0, 0, 7, false, -1, 0x00, 0, kBuf, false, 0},       // neither bit 2 nor bit 4
            {kS, 0x10, true, true, kBuf, 0, 0, 7, false, 0, 0x14, 7, kBuf, true, 0},                // read 7 bytes
            {kS, 0x10, true, true, kBuf, 0, 0, 0, false, -1, 0x34, 0, kBuf, true, 0},               // end of file: bit 5
            {kS, 0x10, true, true, kBuf, 0, 0, kNeg5, false, -1, 0x54, 0, kBuf, true, 0},           // error: bit 6, count 0
            {kS, 0x10, true, true, kBuf, 0, 0, 0x100000000ull, false, 0, 0x14, 0, kBuf, true, 0},   // the whole v0 is positive, the word is 0
            {kS, 0x10, true, true, kBuf, 0, 0, 0xffffffff00000005ull, false, -1, 0x54, 0, kBuf, true, 0}, // the whole v0 is negative
            {kS, 0x2010, true, true, kBuf, 0, 0, 3, false, 0, 0x14, 3, kBuf, true, 0},              // bit 13 is cleared after the read
            {0xabcd000000000000ull | kS, 0x10, true, true, kBuf, 0, 0, 9, false, 0, 0x14, 9, kBuf, true, 0}, // only the low word addresses the stream
            {kS, 0x18, true, true, kBuf, 0, 0, 3, false, 0, 0x14, 3, kBuf, true, 0},                // bit 3: fflush (nothing pending), bit 3 cleared
            {kS, 0x1a, true, true, 0, 0, 0, 4, true, 0, 0x16, 4, kS + 0x43u, true, 0},              // bit 3 without a buffer: fflush answers 0, the embedded buffer is set up
            {kS, 0x04, true, true, kBuf, 0, 0, 5, false, 0, 0x04, 5, kBuf, true, 0},                // ungetc state without the +0x30 buffer
            {kS, 0x04, true, true, kBuf, kS + 0x40u, 5, 5, false, 0, 0x04, 5, 0x00943008u, false, 0}, // embedded buffer kept, count +0x3c, cursor +0x38
            {kS, 0x04, true, true, kBuf, kS + 0x40u, 0, 6, false, 0, 0x04, 6, kBuf, true, 0},       // +0x3c zero: the read goes on
            {kS, 0x04, true, true, kBuf, kChunkA + 8u, 3, 5, false, 0, 0x04, 3, 0x00943008u, false, 1}, // +0x30 freed with Libc_FreeChunk
            {kS, 0x12, true, true, 0, 0, 0, 4, true, 0, 0x16, 4, kS + 0x43u, true, 0},              // no buffer: the embedded one is set up; fwalk runs the callback
            {kS, 0x10, false, true, kBuf, 0, 0, 7, false, 0, 0x14, 7, kBuf, true, 0},               // the reent word is set from the global
            {kS, 0x10, true, false, kBuf, 0, 0, 7, false, 0, 0x14, 7, kBuf, true, 0},               // sinit runs
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                Bind callback(env.scope.runtime, kCallback, &stubHandler<1>);
                GA2T_CHECK(callback.registered);
                put32(kState + 8u, kTop);
                put32(kState + 0x408u, 0x00100000u);
                put32(kState + 0x40cu, 0u);
                put32(kChunkA + 4u, 0x101u);
                put32(kTop + 4u, 0x1001u);
                put32(kData_Ptr_C05651_Impure_t127, kR);
                put32(kR + 0x38u, c.sinitDone ? 1u : 0u);
                // the glue list node inside the reent: next, count, the record
                put32(kR + 0x1d8u, 0u);
                put32(kR + 0x1d8u + 4u, c.glue ? 1u : 0u);
                put32(kR + 0x1d8u + 8u, kS);
                put32(kS + 0x54u, c.reentSet ? kR : 0u);
                put16(kS + 0xcu, static_cast<uint16_t>(c.flags));
                put32(kS + 4u, 0x11111111u);
                put32(kS + 0x10u, c.buffer);
                put32(kS + 0x14u, 0x100u);
                put32(kS + 0x1cu, 0x80000005u);
                put32(kS + 0x20u, stubAddress(0));
                put32(kS + 0x24u, 0u);
                put32(kS + 0x30u, c.ext);
                put32(kS + 0x38u, 0x00943008u);
                put32(kS + 0x3cu, c.w3c);
                put32(kS + 8u, 0x77u);
                put32(kS + 0x18u, 0x78u);
                put32(kS + 0, kBuf); // the write cursor of a stream with nothing pending (fflush)
                stubs().results[0] = {c.read};
                const uint64_t got = invoke<&Libc___srefill_C05651>(env, guest, kAddr_Libc___srefill_C05651, c.fp);
                const auto &seen = stubs().seen;
                GA2T_CHECK(got == (c.expect < 0 ? ~0ull : 0ull));
                GA2T_CHECK(get16(kS + 0xcu) == c.flagsEnd);
                GA2T_CHECK(get32(kS + 4u) == c.w4 && get32(kS + 0u) == c.w0);
                GA2T_CHECK(get32(kS + 0x54u) == kR && get32(kR + 0x38u) != 0u);
                if (c.flags == 0x18 && c.buffer != 0u)
                    GA2T_CHECK(get32(kS + 8u) == 0u && get32(kS + 0x18u) == 0u);
                if ((c.flags & 4u) != 0u && c.ext != 0u)
                    GA2T_CHECK(get32(kS + 0x30u) == 0u);
                GA2T_CHECK(get32(kState + 8u) == (c.freed != 0 ? kChunkA : kTop));
                // stub 0 is the read function (cookie, buffer, size sign-extended); stub 1 the callback fwalk visits
                unsigned reads = 0u, callbacks = 0u;
                for (const Seen &s : seen)
                {
                    if (s.stub == 0u)
                    {
                        ++reads;
                        const uint32_t buffer = c.buffer != 0u ? c.buffer : kS + 0x43u;
                        const uint32_t size = c.buffer != 0u ? 0x100u : 1u;
                        GA2T_CHECK(s.a0 == sx(0x80000005u) && s.a1 == sx(buffer) && s.a2 == size);
                        GA2T_CHECK(static_cast<uint32_t>(s.sp) == kStack - 0x10u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == kReturn);
                    }
                    else if (s.stub == 1u)
                    {
                        ++callbacks;
                        GA2T_CHECK(s.a0 == kS);
                    }
                }
                GA2T_CHECK(reads == (c.reads ? 1u : 0u) && callbacks == (c.glue ? 1u : 0u));
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 0x8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127Srefill);
}
GA2_END_DISC_NS
