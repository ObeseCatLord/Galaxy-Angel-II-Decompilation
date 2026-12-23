// t125 part E: Libc_fclose (C05618). The stream, reent and newlib allocator state are built in synthetic guest memory; the real
// natives Libc___sinit_C05624, Libc_fflush and Libc_FreeChunk run; the stream's close function is a stub. Freed chunks sit directly
// below the top chunk, so each free merges into the top (top pointer and size word are the observable result).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kS = 0x00940000u, kR = 0x00941000u;
        // the newlib allocator state (the listing numbers of the free routine C05627): top pointer at +8, trim threshold at +0x408
        constexpr uint32_t kAllocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState = kAllocator[GA2_DISC];
        constexpr uint32_t kTop = 0x00700000u, kChunkA = kTop - 0x100u, kChunkB = kChunkA - 0x100u, kChunkC = kChunkB - 0x100u;

        void seedHeap()
        {
            for (uint32_t chunk : {kChunkA, kChunkB, kChunkC})
                put32(chunk + 4u, 0x101u); // size 0x100, previous chunk in use
            put32(kTop + 4u, 0x1001u);
            put32(kState + 8u, kTop);
            put32(kState + 0x408u, 0x00100000u);
            put32(kState + 0x40cu, 0u);
        }
    }

    int runW125Fclose()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t fp;       // 0: the stream at kS
            uint32_t flags;    // the halfword at +0xc
            bool reentSet;     // the word at +0x54 is preset
            bool sinitDone;    // the word +0x38 of the reent
            bool closeFn;      // a close function (stub 0)
            uint64_t closeResult;
            uint32_t buffer;   // +0x10: 0 or chunk A
            uint32_t ext;      // +0x30: 0, chunk B or the embedded buffer
            uint32_t second;   // +0x44
            uint64_t expect;
            int freed;         // chunks freed: 0..3 (A, B, C in that order)
        };
        const Case cases[] = {
            {0, 0, true, true, false, 0, 0, 0, 0, 0, 0},
            {kS, 0, false, true, false, 0, 0, 0, 0, 0, 0},                                           // reent set from the global
            {kS, 0, true, false, false, 0, 0, 0, 0, 0, 0},                                           // sinit runs, flags 0 -> 0
            {kS, 0x84, true, true, true, 0, kChunkA + 8u, kChunkB + 8u, kChunkC + 8u, 0, 3},         // all three freed, close 0
            {kS, 0x84, true, true, true, 5, kChunkA + 8u, kChunkB + 8u, kChunkC + 8u, 0, 3},         // close positive
            {kS, 0x84, true, true, true, 0xffffffff00000000ull, kChunkA + 8u, kChunkB + 8u, 0, static_cast<uint64_t>(-1), 2}, // negative
            {kS, 0x84, true, true, true, 0x100000000ull, kChunkA + 8u, 0, 0, 0, 1},                  // low word zero but positive
            {kS, 0x04, true, true, true, 0, kChunkB + 8u, kS + 0x40u, kChunkA + 8u, 0, 1},           // no bit 7: buffer kept; the embedded buffer is not freed; second freed
            {0x100000000ull, 0, false, true, false, 0, 0, 0, 0, 0, 0},                               // the whole register is not zero: the stream at address 0
            {kS, 0x08, true, true, false, 0, 0, kS + 0x40u, 0, 0, 0},                                 // bit 3 with no buffer: fflush returns 0
            {kS, 0x8000, true, true, false, 0, 0, 0, 0, 0, 0},                                       // negative halfword flags
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                seedHeap();
                put32(kData_Ptr_Reent_2d20a0_t125, kR);
                put32(kR + 0x38u, c.sinitDone ? 1u : 0u);
                const bool low = c.fp == 0x100000000ull;
                const uint32_t stream = c.fp == 0u ? kS : (low ? 0u : kS);
                const uint64_t fp = c.fp == 0u ? 0u : (low ? 0x100000000ull : c.fp);
                put32(stream + 0x54u, c.reentSet ? kR : 0u);
                put16(stream + 0xcu, static_cast<uint16_t>(c.flags));
                put32(stream + 0x10u, c.buffer);
                put32(stream + 0x1cu, 0x80000005u);
                put32(stream + 0x2cu, c.closeFn ? stubAddress(0) : 0u);
                put32(stream + 0x30u, c.ext);
                put32(stream + 0x44u, c.second);
                stubs().results[0] = {c.closeResult};
                const uint64_t got = invoke<&Libc_fclose>(env, guest, kAddr_Libc_fclose, fp);
                GA2T_CHECK(got == c.expect);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == ((c.closeFn && c.fp != 0u && c.flags != 0u) ? 1u : 0u));
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(0x80000005u));
                    GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == kReturn);
                }
                if (c.fp == 0u)
                {
                    // nothing happens for a zero register: the stream is untouched
                    GA2T_CHECK(get32(stream + 0x54u) == kR && get16(stream + 0xcu) == c.flags);
                    GA2T_CHECK(get32(kState + 8u) == kTop);
                }
                else
                {
                    GA2T_CHECK(get32(stream + 0x54u) == kR); // set from the global when it was zero
                    GA2T_CHECK(get32(kR + 0x38u) == 1u);     // sinit ran when it had not
                    if (c.flags != 0u)
                    {
                        GA2T_CHECK(get16(stream + 0xcu) == 0u);
                        GA2T_CHECK(get32(stream + 0x30u) == 0u);
                        GA2T_CHECK(get32(stream + 0x44u) == 0u);
                    }
                    else
                    {
                        GA2T_CHECK(get32(stream + 0x30u) == c.ext && get32(stream + 0x44u) == c.second);
                    }
                }
                // the merged top: each freed chunk becomes the top, 0x100 bigger
                const uint32_t tops[] = {kTop, kChunkA, kChunkB, kChunkC};
                GA2T_CHECK(get32(kState + 8u) == tops[c.freed]);
                if (c.freed > 0)
                    GA2T_CHECK(get32(tops[c.freed] + 4u) == 0x1001u + 0x100u * static_cast<uint32_t>(c.freed));
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125Fclose);
}
GA2_END_DISC_NS
