// t118 part F: C04763 (src/axl/w_t118_axl.cpp). The Axl object's three function pointers go to stubs; the state words come through
// the real Axl_CopySelectedWord_C04624 from the word table the test fills. The expected call sequence is a model of the listing's
// control flow written with explicit 64-bit registers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kWordBase = 0x007f8df0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kWordBase = 0x00516930u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kWordBase = 0x007faa70u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWordBase = 0x005251b0u;
#else
        constexpr uint32_t kWordBase = 0x00517db0u;
#endif
        // the selector words 6, 7, 8, 0xb, 9 of C04624's table
        constexpr uint32_t kSelectorOffsets[5] = {0x11cu, 0x120u, 0x124u, 0x130u, 0x128u};
        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    }

    int runW118SubmitChunks()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t out[5];
            uint64_t mode, count;
            uint32_t chunkWord;
            bool have3c, have40;
        };
        const uint32_t kBig = 0x80000010u; // sign-extended chunk word: a huge unsigned value
        const Case cases[] = {
            {{0, 0, 0, 0, 0}, 2, 0, 0x10, true, true},
            {{1, 0, 0, 0, 0}, 0x12, 0, 0x10, true, true},
            {{1, 1, 1, 1, 1}, 0x23, 0, 0x10, true, true},
            {{1, 1, 0, 0, 0}, 7, 0, 0x10, true, true},
            {{5, 1, 1, 1, 1}, 0x13, 0, 0x10, true, true},   // word 0 != 1: word 1 is not looked at
            {{1, 2, 1, 0, 1}, 0x100000002ull, 0, 0x10, true, true}, // mode compared as a whole register: not 2
            {{0xffffffffu, 1, 1, 1, 1}, 0x100000023ull, 0, 0x10, true, true},
            {{0, 0, 0, 0, 0}, 0, 5, 0x10, true, true},      // one chunk of 5 (count below the word)
            {{0, 0, 0, 0, 0}, 0, 0x10, 0x10, true, true},   // count equals the word
            {{0, 0, 0, 0, 0}, 0, 0x25, 0x10, true, true},   // 0x10, 0x10, 5
            {{1, 1, 0, 1, 0}, 0x13, 0x25, 0x10, true, true}, // + 2 after each round
            {{1, 1, 0, 1, 0}, 0x12, 0x25, 0x10, true, true}, // + 1
            {{1, 1, 0, 1, 0}, 0x23, 0x25, 0x10, true, true}, // + 2
            {{0, 0, 0, 0, 1}, 0x13, 0x11, 0x10, true, true},
            {{0, 0, 0, 0, 0}, 0x100000000ull, 0, 0, true, true}, // a whole-register count with a zero low word: one chunk of 0
            {{0, 0, 0, 0, 0}, 0, 0x10, kBig, true, true},    // the word is sign-extended: below the count unsigned? no, above
            {{0, 0, 0, 0, 0}, 0, 7, 0x10, false, true},     // no function at +0x3c: 0
            {{0, 0, 0, 0, 0}, 0, 7, 0x10, true, false},     // no function at +0x40: 0
            {{0, 0, 0, 0, 0}, 0, 7, 0x10, false, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t object = Axl_GetObjectPtr().addr;
                put32(object + 0x34u, stubAddress(0));
                put32(object + 0x3cu, c.have3c ? stubAddress(1) : 0u);
                put32(object + 0x40u, c.have40 ? stubAddress(2) : 0u);
                for (unsigned i = 0; i < 5u; ++i)
                    put32(kWordBase + kSelectorOffsets[i], c.out[i]);
                put32(kData_Word_7fd7f8_t118, c.chunkWord);
                stubs().results[0] = {0x1111ull};
                stubs().results[1] = {0x100000001ull, 0x20ull, 0x300ull, 0x4000ull, 0x50000ull, 0x600000ull, 0x7000000ull};
                stubs().results[2] = {0x80000000ull};
                // the model: the listing with explicit registers
                std::vector<uint64_t> chunks;
                uint64_t flags = 0, sum = 0;
                bool early = !c.have3c || !c.have40;
                uint32_t expect = 0;
                if (!early)
                {
                    const uint64_t w0 = sext(c.out[0]);
                    flags = w0 != 1u ? 1u : (sext(c.out[1]) == 1u ? 6u : 2u);
                    if (sext(c.out[2]) == 1u)
                        flags |= 0x800u;
                    if (sext(c.out[3]) == 1u)
                        flags |= 0x100u;
                    if (sext(c.out[4]) == 1u)
                        flags |= 0x80u;
                    if (c.mode == 2u || c.mode == 0x12u)
                        flags |= 0x200u;
                    else if (c.mode == 0x23u)
                        flags |= 0x1000u;
                    uint64_t s1 = c.count;
                    unsigned n = 0;
                    if (s1 != 0u)
                        for (;;)
                        {
                            uint64_t s0 = sext(c.chunkWord);
                            if (!(s0 < s1))
                                s0 = s1;
                            chunks.push_back(s0);
                            s1 = sext(static_cast<uint32_t>(s1) - static_cast<uint32_t>(s0));
                            sum = static_cast<uint32_t>(sum + static_cast<uint32_t>(stubs().results[1][n < 7 ? n : 6]));
                            ++n;
                            if (s1 == 0u)
                                break;
                            if (c.mode == 0x13u || c.mode == 0x23u)
                                s1 = sext(static_cast<uint32_t>(s1) + 2u);
                            else if (c.mode == 0x12u)
                                s1 = sext(static_cast<uint32_t>(s1) + 1u);
                            if (s1 == 0u)
                                break;
                            if (chunks.size() > 6u)
                                break; // keep the case list short: no case below needs more rounds
                        }
                    sum = static_cast<uint32_t>(sum + 0x80000000u);
                    expect = static_cast<uint32_t>(sum + 0x30u);
                }
                GA2T_CHECK(chunks.size() <= 6u);
                const uint64_t got = invoke<&Axl_SubmitChunks_C04763>(env, guest, kAddr_Axl_SubmitChunks_C04763, c.mode, c.count);
                GA2T_CHECK(got == sext(expect));
                const auto &seen = stubs().seen;
                const size_t want = early ? 0u : 2u + chunks.size();
                GA2T_CHECK(seen.size() == want);
                if (!early && seen.size() == want)
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == flags);
                    for (size_t i = 0; i < chunks.size(); ++i)
                        GA2T_CHECK(seen[1 + i].stub == 1u && seen[1 + i].a0 == chunks[i]);
                    GA2T_CHECK(seen.back().stub == 2u && seen.back().a0 == 0u);
                    for (const Seen &s : seen)
                    {
                        GA2T_CHECK(s.sp == kStack - 0x70u - kCalloutGap);
                        // the frame words below the callee's view: s0..s5 at 0x20..0x48
                        GA2T_CHECK(s.frame[4] == pattern(16u) && s.frame[5] == pattern(17u) && s.frame[6] == pattern(18u) && s.frame[7] == pattern(19u) &&
                                   s.frame[8] == pattern(20u) && s.frame[9] == pattern(21u));
                        // the five state words at +0..+0x10 (32 bit each)
                        GA2T_CHECK(static_cast<uint32_t>(s.frame[0]) == c.out[0] && static_cast<uint32_t>(s.frame[0] >> 32) == c.out[1] &&
                                   static_cast<uint32_t>(s.frame[1]) == c.out[2] && static_cast<uint32_t>(s.frame[1] >> 32) == c.out[3] &&
                                   static_cast<uint32_t>(s.frame[2]) == c.out[4]);
                    }
                }
                GA2T_CHECK(get64(kStack - 0x70u + 0x50u) == pattern(22u) && get64(kStack - 0x70u + 0x58u) == pattern(23u) &&
                           get64(kStack - 0x70u + 0x60u) == kReturn);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118SubmitChunks);
}
GA2_END_DISC_NS
