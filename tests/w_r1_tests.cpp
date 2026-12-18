// Recheck slice r1: tests for the code that the first dossier chunk of C02353 did not show. The function entered at the
// loop tail (bgezl a2 / blezl a3's count) searches downward from the index for the first record with a positive count at
// +0x8c, so the paths that matter are the skipped records, the exhausted index and the 64-bit index register.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuardR1
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuardR1()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };

        constexpr uint32_t kRoot = 0x00160000u, kTable = 0x00161000u, kRecords = 0x00164000u, kMatrices = 0x00168000u;
        constexpr uint32_t kOut = 0x00170100u;
        constexpr int kEntries = 5;
        constexpr int kBefore = 8; // the record behind table[-1]

        void w32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t r32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wf(uint32_t a, float f) { uint32_t v; std::memcpy(&v, &f, 4); w32(a, v); }
        uint32_t fb(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }

        uint64_t reg64(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }

        // Record e: count word, matrix pointer, vector. The matrix is the identity whose fourth row is the translation
        // (10(e+1), 20(e+1), 30(e+1), 1) and the vector is (1+e, 2+e, 3+e, 1), so the result is (1+e+10(e+1), ..., 1).
        void build(const uint32_t (&counts)[kEntries])
        {
            installArena();
            w32(kRoot + 4u, kTable);
            for (const int e : {0, 1, 2, 3, 4, kBefore})
            {
                const uint32_t rec = kRecords + 0x200u * static_cast<uint32_t>(e);
                const uint32_t mat = kMatrices + 0x100u * static_cast<uint32_t>(e);
                w32(e < kEntries ? kTable + 4u * static_cast<uint32_t>(e) : kTable - 4u, rec); // the extra record is table[-1]
                w32(rec + 0x8cu, e < kEntries ? counts[e] : 3u);
                w32(rec + 8u, mat);
                const float rows[4][4] = {{1, 0, 0, 0},
                                          {0, 1, 0, 0},
                                          {0, 0, 1, 0},
                                          {10.0f * (e + 1), 20.0f * (e + 1), 30.0f * (e + 1), 1}};
                for (int r = 0; r < 4; ++r)
                    for (int l = 0; l < 4; ++l)
                        wf(mat + 0x90u + 0x10u * static_cast<uint32_t>(r) + 4u * static_cast<uint32_t>(l), rows[r][l]);
                wf(rec + 0xd0u, 1.0f + e);
                wf(rec + 0xd4u, 2.0f + e);
                wf(rec + 0xd8u, 3.0f + e);
                wf(rec + 0xdcu, 1.0f);
            }
            std::memset(mem(kOut - 0x20u), 0xee, 0x60);
        }

        bool outputIs(int e)
        {
            return r32(kOut) == fb(1.0f + e + 10.0f * (e + 1)) && r32(kOut + 4u) == fb(2.0f + e + 20.0f * (e + 1)) &&
                   r32(kOut + 8u) == fb(3.0f + e + 30.0f * (e + 1)) && r32(kOut + 12u) == fb(1.0f);
        }

        bool outputUntouched()
        {
            for (uint32_t i = 0; i < 0x60u; ++i)
                if (*mem(kOut - 0x20u + i) != 0xee)
                    return false;
            return true;
        }

        bool outputOnly(int e)
        {
            if (!outputIs(e))
                return false;
            for (uint32_t i = 0; i < 0x20u; ++i)
                if (*mem(kOut - 0x20u + i) != 0xee)
                    return false;
            for (uint32_t i = 0x30u; i < 0x60u; ++i)
                if (*mem(kOut - 0x20u + i) != 0xee)
                    return false;
            return true;
        }

        constexpr uint32_t kRa = 0x001fffc0u;
    }

    // C02353: the C++ call (no context) over the descending search.
    int runR1TransformCollisionSearch()
    {
        CtxGuardR1 guard;
        const int before = counters().failures;
        // 0 and 5 live, 2 negative, 3 zero, 4 largest positive
        const uint32_t live[kEntries] = {5u, 7u, 0x80000000u, 0u, 0x7fffffffu};
        struct Case { int32_t index; int entry; int64_t result; };
        const Case cases[] = {
            {4, 4, 4},   // the first record is live: no skipping
            {3, 1, 1},   // 3 (zero) and 2 (INT_MIN) are skipped, 1 is live
            {2, 1, 1},   // one skip
            {1, 1, 1},
            {0, 0, 0},
            {-1, -1, -1},
            {INT32_MIN, -1, -1},
        };
        for (const Case &c : cases)
        {
            build(live);
            ::ga2::g_env.ctx = nullptr;
            const uint64_t got = Game_TransformCollisionToRescache_C02353(gptr<void>(kRoot), gptr<void>(kOut), c.index);
            GA2T_CHECK(got == static_cast<uint64_t>(c.result));
            GA2T_CHECK(c.entry < 0 ? outputUntouched() : outputOnly(c.entry));
        }
        // no live record: the index runs below zero and returns -1 with nothing written
        const uint32_t dead[kEntries] = {0u, 0x80000000u, 0u, 0xffffffffu, 0u};
        for (int32_t idx : {4, 3, 2, 1, 0})
        {
            build(dead);
            ::ga2::g_env.ctx = nullptr;
            GA2T_CHECK(Game_TransformCollisionToRescache_C02353(gptr<void>(kRoot), gptr<void>(kOut), idx) == UINT64_MAX);
            GA2T_CHECK(outputUntouched());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runR1TransformCollisionSearch);

    // C02353 entered from guest code: the whole 64-bit index register decides (bgezl on a2), its low word picks the
    // record (sll/addu), an untouched index is returned whole and a decremented one is sign-extended (addiu).
    int runR1TransformCollisionGuest()
    {
        CtxGuardR1 guard;
        const int before = counters().failures;
        const uint32_t live[kEntries] = {5u, 7u, 0x80000000u, 0u, 0x7fffffffu};
        struct Case
        {
            uint64_t index;
            int entry;         // -1: nothing found
            uint64_t result;   // v0
            uint64_t finalA2;  // a2 when the routine returns
        };
        const Case cases[] = {
            {4, 4, 4, 4},
            {3, 1, 1, 1},
            {0, 0, 0, 0},
            {0x0000000100000004ull, 4, 0x0000000100000004ull, 0x0000000100000004ull},   // low word 4, live at once
            {0x0000000100000001ull, 1, 0x0000000100000001ull, 0x0000000100000001ull},
            {0x0000000100000003ull, 1, 1, 1},                                           // two skips: addiu canonicalises
            {0x00000000ffffffffull, kBefore, 0x00000000ffffffffull, 0x00000000ffffffffull}, // positive, low word -1: table[-1]
            {0x00000001ffffffffull, kBefore, 0x00000001ffffffffull, 0x00000001ffffffffull},
            {0x8000000000000001ull, -1, UINT64_MAX, 0x8000000000000001ull},             // negative register, low word 1
            {0xffffffffffffffffull, -1, UINT64_MAX, 0xffffffffffffffffull},
            {0x8000000000000000ull, -1, UINT64_MAX, 0x8000000000000000ull},
        };
        for (const Case &c : cases)
        {
            build(live);
            R5900Context &ctx = installContext();
            ctx.pc = kAddr_Game_TransformCollisionToRescache_C02353;
            ctx.in_delay_slot = true;
            ::ga2::abi::setScalarReg(ctx.r[31], kRa);
            ::ga2::abi::setScalarReg(ctx.r[4], kRoot);
            ::ga2::abi::setScalarReg(ctx.r[5], kOut);
            ::ga2::abi::setScalarReg(ctx.r[6], c.index);
            const uint64_t got = Game_TransformCollisionToRescache_C02353(gptr<void>(kRoot), gptr<void>(kOut), 0);
            GA2T_CHECK(got == c.result);
            GA2T_CHECK(reg64(ctx, 2) == c.result);
            GA2T_CHECK(reg64(ctx, 6) == c.finalA2);
            GA2T_CHECK(ctx.pc == kRa && !ctx.in_delay_slot);
            GA2T_CHECK(c.entry < 0 ? outputUntouched() : outputOnly(c.entry));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runR1TransformCollisionGuest);
}
GA2_END_DISC_NS
