// t112: art-free tests of _sceMpegDispatchMpegCallback (C05257, src/sdk/w_t112_sce.cpp) and Libc_fwalk (C05631, src/lib/w_t112_libc.cpp):
// the callbacks are stub handlers in the test function table (tests/w_t112_support.h). Every case runs as a guest entry (through the real
// call-in thunk) and as a C++ call. Expected values come from the listings: what the callee sees (registers, gp), the saved registers at
// the prologue's sp offsets, the order of the calls, the ORed result, and the memory the callee changes between the loop's reads.
#include "ga2gen.h"

#include "w_t112_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        template <auto Fn, class... Args>
        uint64_t enterS(Fixture &f, bool guest, uint32_t entry, Args... args)
        {
            if (guest)
            {
                f.ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
                return get(f.ctx, 2u);
            }
            f.ctx.pc = 0x00400100u;
            return static_cast<uint64_t>(Fn(args...));
        }
        void checkRestored(Fixture &f)
        {
            GA2T_CHECK(get(f.ctx, 29u) == kStack);
            GA2T_CHECK(get(f.ctx, 31u) == kReturn);
            GA2T_CHECK(get(f.ctx, 28u) == kJunk + 28u); // gp
        }

        // ------------------------------------------------------------------------------------------------ C05257
        constexpr uint32_t kMpeg = 0x00900400u, kTable = 0x00901100u, kId = 0x00902000u;
        constexpr uint64_t kResult = 0x8877665544332211ull;

        enum class Path { Call, NoMpeg, UpperBitsOnly, NoTable, NoCallback };

        void caseMpegCallback(bool guest, Path path, int32_t event)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint32_t entry = kTable + static_cast<uint32_t>(event) * 12u;
            put32(kId, static_cast<uint32_t>(event));
            put32(entry + 0xcu, path == Path::NoCallback ? 0u : stubAddress(0));
            put32(entry + 0x10u, 0x80000123u); // the argument word (sign-extended by lw)
            put32(entry + 0x14u, 0x80003210u); // the entry's gp
            uint64_t mpeg = kMpeg;
            put32(kMpeg + 0x40u, path == Path::NoTable ? 0u : kTable);
            if (path == Path::NoMpeg)
                mpeg = 0u;
            if (path == Path::UpperBitsOnly)
            {
                // a0 is tested as a whole register: a nonzero register with a zero low word is not null (it reads the word at 0x40)
                mpeg = 0x0000000100000000ull;
                put32(0x40u, kTable);
            }
            g_stubs[0].fallback = kResult;
            set(f.ctx, 4u, mpeg);
            set(f.ctx, 5u, kId);
            const uint64_t result = enterS<&_sceMpegDispatchMpegCallback>(f, guest, kAddr__sceMpegDispatchMpegCallback, mpeg, gptr<int32_t>(kId));
            // frame 0x20: s0 at +0, ra at +0x10
            GA2T_CHECK(ld64(kStack - 0x20u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x20u + 0x10u) == kReturn);
            if (path == Path::Call || path == Path::UpperBitsOnly)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    const Seen &s = g_stubs[0].seen[0];
                    GA2T_CHECK(s.a0 == mpeg);
                    GA2T_CHECK(s.a1 == kId);
                    GA2T_CHECK(s.a2 == sx(0x80000123u));
                    GA2T_CHECK(s.gp == sx(0x80003210u)); // the callee runs under the entry's gp
                    GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - 0x20u);
                }
                GA2T_CHECK(result == kResult);
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(result == 0u);
            }
            checkRestored(f);
        }

        // ------------------------------------------------------------------------------------------------ C05631
        constexpr uint32_t kReent = 0x00900400u, kGlue0 = kReent + 0x1d8u, kGlue1 = 0x00901000u, kGlue2 = 0x00902000u;
        constexpr uint32_t kRecords0 = 0x00910000u, kRecords1 = 0x00911000u, kRecords2 = 0x00912000u;

        enum class Hook { None, GrowCount, SkipSecondNode };
        const uint32_t kNode2Next = kGlue2;
        void hookGrowCount(R5900Context &, unsigned call)
        {
            if (call == 0u)
                put32(kGlue0 + 4u, 40u); // the count was read when the node was entered: more records are not visited
        }
        void hookSkipSecond(R5900Context &, unsigned call)
        {
            if (call == 3u) // the fourth call is the last record of the first node (four records): its next pointer is read afterwards
                put32(kGlue0, kNode2Next);
        }

        // node 0: counts[0] records, node 1: counts[1], node 2: counts[2]; flags: the flag halfword of record i (the same list for all)
        void caseFwalk(bool guest, const int32_t counts[3], const std::vector<uint16_t> &flags, Hook hook, bool wrapToZero)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint32_t glue[3] = {kGlue0, kGlue1, kGlue2};
            const uint32_t records[3] = {kRecords0, kRecords1, kRecords2};
            for (unsigned n = 0; n < 3u; ++n)
            {
                put32(glue[n], n < 2u ? glue[n + 1u] : 0u);
                put32(glue[n] + 4u, static_cast<uint32_t>(counts[n]));
                put32(glue[n] + 8u, records[n]);
                for (unsigned r = 0; r < 48u; ++r)
                    put16(records[n] + 0x58u * r + 0xcu, flags[(n * 8u + r) % flags.size()]);
            }
            g_stubs[0].results = {0x1ull, 0x1ull << 40, 0x1ull << 62, 0x3ull << 20, 0x1ull << 33, 0x1ull << 7, 0x1ull << 55, 0u, 0x1ull << 17,
                                  0x5ull, 0x1ull << 50, 0x1ull << 60, 0x1ull << 63, 0x1ull << 3, 0x1ull << 29, 0x1ull << 31};
            if (hook == Hook::GrowCount)
                g_stubs[0].hook = &hookGrowCount;
            if (hook == Hook::SkipSecondNode)
                g_stubs[0].hook = &hookSkipSecond;
            const uint32_t reent = wrapToZero ? 0xfffffe28u : kReent; // reent + 0x1d8 wraps to 0 (32 bit addiu)
            set(f.ctx, 4u, reent);
            set(f.ctx, 5u, stubAddress(0));
            const uint64_t result = enterS<&Libc_fwalk>(f, guest, kAddr_Libc_fwalk, gptr<void>(reent), stubAddress(0));
            // the model: the nodes in list order (the hook can skip node 1), the records with a flag halfword that is not 0
            std::vector<uint32_t> expectedCalls;
            uint64_t expectedResult = 0u;
            if (!wrapToZero)
            {
                unsigned callIndex = 0;
                const unsigned order[3] = {0u, hook == Hook::SkipSecondNode ? 2u : 1u, 2u};
                const unsigned nodes = hook == Hook::SkipSecondNode ? 2u : 3u;
                for (unsigned i = 0; i < nodes; ++i)
                {
                    const unsigned n = order[i];
                    for (int32_t r = 0; r < counts[n]; ++r)
                    {
                        if (flags[(n * 8u + static_cast<unsigned>(r)) % flags.size()] == 0u)
                            continue;
                        expectedCalls.push_back(records[n] + 0x58u * static_cast<uint32_t>(r));
                        expectedResult |= g_stubs[0].results[std::min<size_t>(callIndex++, g_stubs[0].results.size() - 1)];
                    }
                }
            }
            GA2T_CHECK(g_stubs[0].seen.size() == expectedCalls.size());
            for (size_t i = 0; i < expectedCalls.size() && i < g_stubs[0].seen.size(); ++i)
            {
                GA2T_CHECK(g_stubs[0].seen[i].a0 == expectedCalls[i]);
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[i].sp) < kStack - 0x30u);
            }
            GA2T_CHECK(result == expectedResult);
            // frame 0x30: s0..s4 at +0..+0x20, ra at +0x28
            for (unsigned i = 0; i < 5u; ++i)
                GA2T_CHECK(ld64(kStack - 0x30u + 8u * i) == kJunk + 16u + i);
            GA2T_CHECK(ld64(kStack - 0x30u + 0x28u) == kReturn);
            checkRestored(f);
        }
    }

    int runW112MpegCallback()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const int32_t event : {0, 1, 2, 5, -2})
                caseMpegCallback(guest, Path::Call, event);
            caseMpegCallback(guest, Path::NoMpeg, 1);
            caseMpegCallback(guest, Path::NoTable, 1);
            caseMpegCallback(guest, Path::NoCallback, 1);
            caseMpegCallback(guest, Path::UpperBitsOnly, 1);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112MpegCallback);

    int runW112Fwalk()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            const int32_t a[3] = {3, 0, 2}, b[3] = {4, 3, 5}, c[3] = {-1, 2, 0}, d[3] = {0, 0, 0}, e[3] = {1, 8, 0};
            const std::vector<uint16_t> mixed = {1u, 0u, 0x8000u, 0xffffu, 0u, 2u, 0u, 7u};
            caseFwalk(guest, a, mixed, Hook::None, false);
            caseFwalk(guest, b, mixed, Hook::None, false);
            caseFwalk(guest, c, mixed, Hook::None, false);
            caseFwalk(guest, d, mixed, Hook::None, false);
            caseFwalk(guest, e, mixed, Hook::None, false);
            caseFwalk(guest, b, {1u}, Hook::None, false);   // every record in use
            caseFwalk(guest, b, {0u}, Hook::None, false);   // none in use
            caseFwalk(guest, b, {1u}, Hook::GrowCount, false);
            caseFwalk(guest, b, {1u}, Hook::SkipSecondNode, false);
            caseFwalk(guest, a, mixed, Hook::None, true);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112Fwalk);
}
GA2_END_DISC_NS
