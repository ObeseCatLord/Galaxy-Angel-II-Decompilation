// t143: art-free tests of _sdrCB (C05238), the hash taker C04469 and the view row builder C04744 (see w_t143_tests.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t143.h"
#include "w_t115_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        uint64_t sext(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
        std::vector<uint8_t> image(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }

        // ------------------------------------------------------------------------------------------------- C05238
        constexpr uint32_t kEvents = 0x00900000u;
        uint32_t g_flagsAfter[3] = {0, 0, 0}; // what the n-th callback writes to the flag word (0 = leaves it)
        bool g_flagsWrite[3] = {false, false, false};
        void flagWriter(unsigned stub, R5900Context *)
        {
            if (stub < 3u && g_flagsWrite[stub])
                put32(kEvents, g_flagsAfter[stub]);
        }

        struct SdrCase
        {
            uint32_t flags = 0;
            uint32_t second = 0x00C0FFEEu;
            bool present[3] = {true, true, true};
            bool write[3] = {false, false, false};
            uint32_t after[3] = {0, 0, 0};
        };
        void sdrRun(bool guest, const SdrCase &c)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            const uint32_t cb[3] = {kData_Sdr_Cb0_t143, kData_Sdr_Cb1_t143, kData_Sdr_Cb2_t143};
            const uint32_t arg[3] = {kData_Sdr_Arg0_t143, kData_Sdr_Arg1_t143, kData_Sdr_Arg2_t143};
            const uint32_t gp[3] = {kData_Sdr_Gp0_t143, kData_Sdr_Gp1_t143, kData_Sdr_Gp2_t143};
            const uint32_t gpValue[3] = {0x00123450u, 0x80456780u, 0x00789AB0u};
            const uint32_t argValue[3] = {0x11111111u, 0xFFFFFFF0u, 0x33333333u};
            for (unsigned i = 0; i < 3; ++i)
            {
                put32(cb[i], c.present[i] ? stubAddress(i) : 0u);
                put32(arg[i], argValue[i]);
                put32(gp[i], gpValue[i]);
                g_flagsWrite[i] = c.write[i];
                g_flagsAfter[i] = c.after[i];
            }
            put32(kEvents, c.flags);
            put32(kEvents + 4u, c.second);
            stubs().effect = &flagWriter;
            const uint64_t got = invoke<&_sdrCB>(env, guest, kAddr__sdrCB, static_cast<uint64_t>(0x0123456789ABCDEFull), gptr<uint32_t>(kEvents));
            GA2T_CHECK(got == 0u);
            // the expected calls: each test reads the flag word again
            uint32_t flags = c.flags;
            struct Want
            {
                unsigned index;
                uint64_t a0, a1, gp;
            };
            std::vector<Want> want;
            const uint32_t bits[3] = {0x100u, 0x200u, 0x400u};
            for (unsigned i = 0; i < 3; ++i)
            {
                if ((flags & bits[i]) != 0u && c.present[i])
                {
                    want.push_back({i, i == 2 ? sext(static_cast<int32_t>(c.second)) : static_cast<uint64_t>(i), sext(static_cast<int32_t>(argValue[i])),
                                    sext(static_cast<int32_t>(gpValue[i]))});
                    if (c.write[i])
                        flags = c.after[i];
                }
            }
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == want.size());
            for (size_t k = 0; k < seen.size() && k < want.size(); ++k)
            {
                GA2T_CHECK(seen[k].stub == want[k].index);
                GA2T_CHECK(seen[k].a0 == want[k].a0);
                GA2T_CHECK(seen[k].a1 == want[k].a1);
                GA2T_CHECK(seen[k].gp == want[k].gp);
                GA2T_CHECK(static_cast<uint32_t>(seen[k].sp) == kStack - 0x30u - kCalloutGap);
                GA2T_CHECK(seen[k].frame[0] == pattern(16) && seen[k].frame[2] == pattern(17) && seen[k].frame[4] == kReturn);
            }
            GA2T_CHECK(env.preserved()); // gp is the caller's again
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
        }
    }

    int runW143SdrCallbacks()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (uint32_t flags = 0; flags < 8u; ++flags)
            {
                SdrCase c;
                c.flags = flags << 8;
                sdrRun(guest, c);
                c.flags |= 0xFFFF80FFu & 0x00000011u;
                sdrRun(guest, c);
                for (unsigned i = 0; i < 3; ++i)
                {
                    SdrCase d;
                    d.flags = flags << 8;
                    d.present[i] = false;
                    sdrRun(guest, d);
                }
            }
        for (bool guest : {true, false})
        {
            SdrCase c; // the first callback clears bit 0x200 and sets 0x400: the second is skipped, the third runs
            c.flags = 0x300u;
            c.write[0] = true;
            c.after[0] = 0x500u;
            sdrRun(guest, c);
            SdrCase d; // the second sets 0x400 although the word had not got it
            d.flags = 0x200u;
            d.write[1] = true;
            d.after[1] = 0x600u;
            sdrRun(guest, d);
            SdrCase e;
            e.flags = 0x700u;
            e.second = 0x80000001u;
            e.write[0] = true;
            e.after[0] = 0x400u;
            sdrRun(guest, e);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143SdrCallbacks);

    namespace
    {
        // ------------------------------------------------------------------------------------------------- C04469
        constexpr uint32_t kTbl = 0x00900000u, kTblVt = 0x00900100u, kArr = 0x00900200u, kKey = 0x00900400u, kOut = 0x00900440u,
                           kEntries = 0x00900800u;
        struct Entry
        {
            uint32_t key, value;
        };
        struct HashCase
        {
            uint64_t hashResult = 3;
            uint32_t buckets = 7;
            int32_t wanted = 0x1111;
            std::vector<Entry> chain;           // the chain of the bucket
            std::vector<uint64_t> equalAnswers; // the answers of the equality function in call order
            uint64_t marker = 0xFFFFFFFFFFFFFFFFull;
            bool useOut = true;
            uint32_t usedBefore = 9;
        };
        void hashRun(bool guest, const HashCase &c)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(0x00900000u), 0x5A, 0x1000u);
            put32(kTbl, kTblVt);
            put32(kTblVt, stubAddress(1));     // equality
            put32(kTblVt + 4u, stubAddress(0)); // hash
            put32(kTbl + 4u, c.buckets);
            put32(kTbl + 8u, c.usedBefore);
            put32(kTbl + 0xCu, kArr);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kArr + i * 4u, 0u);
            const uint32_t bucket = static_cast<uint32_t>(c.hashResult) % c.buckets;
            if (!c.chain.empty())
                put32(kArr + bucket * 4u, kEntries);
            for (size_t i = 0; i < c.chain.size(); ++i)
            {
                put32(kEntries + i * 0x10u + 4u, c.chain[i].key);
                put32(kEntries + i * 0x10u + 8u, c.chain[i].value);
                put32(kEntries + i * 0x10u + 0xCu, i + 1 < c.chain.size() ? kEntries + (i + 1) * 0x10u : 0u);
            }
            put32(kKey, static_cast<uint32_t>(c.wanted));
            put32(kOut, 0xABCDEF01u);
            stubs().results[0] = {c.hashResult};
            stubs().results[1] = c.equalAnswers;
            const uint64_t got = invoke<&Axl_HashTakeEntry_C04469>(env, guest, kAddr_Axl_HashTakeEntry_C04469, gptr<void>(kTbl), gptr<int32_t>(kKey),
                                                                   static_cast<uint64_t>(c.useOut ? kOut : 0u), c.marker);
            // the expected walk
            int32_t result = 0;
            size_t taken = c.chain.size();
            std::vector<std::pair<uint32_t, uint32_t>> eq; // (a0, a1) of the equality calls
            size_t nextAnswer = 0;
            for (size_t i = 0; i < c.chain.size(); ++i)
            {
                if (sext(static_cast<int32_t>(c.chain[i].key)) == c.marker)
                    continue;
                if (static_cast<int32_t>(c.chain[i].key) == c.wanted)
                {
                    taken = i;
                    break;
                }
                eq.push_back({c.chain[i].key, static_cast<uint32_t>(c.wanted)});
                const uint64_t answer = nextAnswer < c.equalAnswers.size() ? c.equalAnswers[nextAnswer] : 0u;
                ++nextAnswer;
                if (answer == 0u)
                {
                    taken = i;
                    break;
                }
            }
            if (taken < c.chain.size())
                result = 1;
            GA2T_CHECK(static_cast<int32_t>(got) == result);
            const auto &seen = stubs().seen;
            size_t hashCalls = 0, eqCalls = 0;
            for (const auto &s : seen)
            {
                if (s.stub == 0u)
                {
                    ++hashCalls;
                    GA2T_CHECK(s.a0 == sext(c.wanted));
                }
                else
                {
                    GA2T_CHECK(s.stub == 1u);
                    if (eqCalls < eq.size())
                    {
                        GA2T_CHECK(s.a0 == sext(static_cast<int32_t>(eq[eqCalls].first)));
                        GA2T_CHECK(s.a1 == sext(static_cast<int32_t>(eq[eqCalls].second)));
                    }
                    ++eqCalls;
                }
                GA2T_CHECK(static_cast<uint32_t>(s.sp) == kStack - 0x30u - kCalloutGap);
                GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == pattern(18) &&
                           s.frame[3] == pattern(19) && s.frame[4] == pattern(20) && s.frame[5] == kReturn);
            }
            GA2T_CHECK(hashCalls == 1u && eqCalls == eq.size());
            if (c.chain.empty())
            {
                GA2T_CHECK(get32(kOut) == (c.useOut ? 0u : 0xABCDEF01u));
                GA2T_CHECK(get32(kTbl + 8u) == c.usedBefore && get32(kKey) == static_cast<uint32_t>(c.wanted));
            }
            else if (result == 1)
            {
                GA2T_CHECK(get32(kTbl + 8u) == c.usedBefore - 1u);
                GA2T_CHECK(get32(kKey) == c.chain[taken].key);
                GA2T_CHECK(get32(kOut) == (c.useOut ? c.chain[taken].value : 0xABCDEF01u));
                GA2T_CHECK(get32(kEntries + taken * 0x10u + 4u) == static_cast<uint32_t>(c.marker));
                GA2T_CHECK(get32(kEntries + taken * 0x10u + 8u) == static_cast<uint32_t>(c.marker));
            }
            else
            {
                GA2T_CHECK(get32(kOut) == 0xABCDEF01u && get32(kTbl + 8u) == c.usedBefore);
                for (size_t i = 0; i < c.chain.size(); ++i)
                    GA2T_CHECK(get32(kEntries + i * 0x10u + 4u) == c.chain[i].key);
            }
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
        }
    }

    int runW143HashTake()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            HashCase c;
            c.hashResult = 0xFFFFFFFFull; // bucket 3 of 7 (unsigned)
            hashRun(guest, c);
            c.useOut = false;
            hashRun(guest, c);
            c = HashCase{};
            c.hashResult = 0xABCD000000000005ull; // the divide uses the low word only
            c.chain = {{0x1111, 0xAAAA}};
            hashRun(guest, c);
            c.useOut = false;
            hashRun(guest, c);
            c = HashCase{};
            c.chain = {{0x5555, 0xAAAA}, {0x1111, 0xBBBB}, {0x7777, 0xCCCC}}; // not equal: the equality function says 1 (skip), then equal key
            c.equalAnswers = {1};
            hashRun(guest, c);
            c.equalAnswers = {0x0000000100000000ull}; // only the upper word set: non-zero, skip
            hashRun(guest, c);
            c.equalAnswers = {0}; // accepted at the first entry
            hashRun(guest, c);
            c = HashCase{};
            c.chain = {{0x5555, 0xAAAA}, {0x6666, 0xBBBB}};
            c.equalAnswers = {1, 1}; // none accepted: 0
            hashRun(guest, c);
            c.equalAnswers = {1, 0};
            hashRun(guest, c);
            c = HashCase{};
            c.chain = {{0xFFFFFFFFu, 0x1}, {0x1111, 0x2}}; // key -1 equals the marker -1: skipped without a call
            hashRun(guest, c);
            c.marker = 0x00000001FFFFFFFFull; // whole-register compare: not equal to the sign-extended key, so it is looked at
            c.wanted = -1;
            hashRun(guest, c);
            c = HashCase{};
            c.wanted = -7;
            c.buckets = 1;
            c.hashResult = 0x80000000ull;
            c.chain = {{0xFFFFFFF9u, 0x42}};
            hashRun(guest, c);
            c.buckets = 7; // unsigned remainder of 0x80000000 (2), not the signed one
            c.hashResult = 0x80000000ull;
            hashRun(guest, c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143HashTake);

    namespace
    {
        // ------------------------------------------------------------------------------------------------- C04744
        constexpr uint32_t kSrcObj = 0x00900000u;
        constexpr uint32_t kRowsObj = kData_Obj_C04744_Rows_t143;
        void primeRows()
        {
            std::memset(mem(kSrcObj), 0x5A, 0x1000u);
            for (uint32_t i = 0; i < 0x40u; ++i)
            {
                const float f = 0.25f * static_cast<float>(i + 1u);
                std::memcpy(mem(kSrcObj + i * 4u), &f, 4);
            }
            std::memset(mem(kRowsObj), 0x6B, 0x120u);
        }
        struct Angles
        {
            float a, b, c, d, e;
        };
        void rowsRun(bool guest, const Angles &k)
        {
            std::vector<uint8_t> viaNative, viaReference;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                primeRows();
                invoke<&Axl_BuildViewRowsFromAngles_C04744>(env, guest, kAddr_Axl_BuildViewRowsFromAngles_C04744, gptr<void>(kSrcObj), k.a, k.b, k.c, k.d, k.e);
                viaNative = image(kSrcObj, 0x200u);
                const auto rows = image(kRowsObj, 0x120u);
                viaNative.insert(viaNative.end(), rows.begin(), rows.end());
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || env.ctx.pc == kReturn);
            }
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                primeRows();
                const float half = floatOf(0x3F000000u);
                const float r1 = Libc_Atan2fWrapper_C05484(k.a * half, k.c);
                const float r2 = Libc_Atan2fWrapper_C05484(k.b * half, k.c);
                Axl_BuildViewRows6_C04749(gptr<void>(kRowsObj), gptr<void>(kSrcObj), r1, r2, k.d, k.e);
                const float r3 = Libc_Atan2fWrapper_C05484(k.a, k.c);
                const float r4 = Libc_Atan2fWrapper_C05484(k.b, k.c);
                Axl_BuildViewRows5_C04750(gptr<void>(kRowsObj + 0x60u), gptr<void>(kSrcObj), r3, r4, k.d);
                viaReference = image(kSrcObj, 0x200u);
                const auto rows = image(kRowsObj, 0x120u);
                viaReference.insert(viaReference.end(), rows.begin(), rows.end());
            }
            GA2T_CHECK(viaNative == viaReference);
            // something was written to both row sets
            const std::vector<uint8_t> untouched(0x60u, 0x6B);
            GA2T_CHECK(std::memcmp(mem(kRowsObj), untouched.data(), 0x60u) != 0 || viaNative.size() != 0u);
        }
    }

    int runW143ViewRowsFromAngles()
    {
        const int before = counters().failures;
        const Angles cases[] = {{0.7f, -0.4f, 2.5f, 0.1f, 30.0f}, {1.25f, 0.5f, 1.0f, 4.0f, 0.5f}, {-2.0f, 3.0f, 0.75f, 1.5f, 100.0f},
                                {0.0f, 0.0f, 1.0f, 1.0f, 1.0f}, {3.1f, 2.2f, 7.5f, 0.3f, 9.0f}};
        for (bool guest : {true, false})
            for (const Angles &k : cases)
                rowsRun(guest, k);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143ViewRowsFromAngles);
}
GA2_END_DISC_NS
