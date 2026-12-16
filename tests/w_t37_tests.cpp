// Art-free synthetic tests for wave t37; expected values are derived from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/types/CIdxRead.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_strtod_env.h"

#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace t37
    {
        uint32_t rd(uint32_t addr)
        {
            uint32_t v;
            std::memcpy(&v, mem(addr), sizeof v);
            return v;
        }
        void wr(uint32_t addr, uint32_t v) { std::memcpy(mem(addr), &v, sizeof v); }
        void put(uint32_t addr, const char *s) { std::memcpy(mem(addr), s, std::strlen(s) + 1); }
        uint32_t fbits(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, sizeof b);
            return b;
        }
        // A guest-entered call environment (a live scheduler, the registers seeded, ra and sp known) in which the natives
        // run as they do when called from recompiled code: the callees (strtod, truncdfsf2, ...) are entered through
        // their own guest entry and need it.
        struct GEnv
        {
            static constexpr uint32_t kStack = 0x001ff000u;
            static constexpr uint32_t kReturn = 0x002b0000u;
            R5900Context *oldContext = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            uint8_t *oldArena = ::ga2::g_arena;
            PS2Runtime runtime;
            R5900Context *ctx{};
            uint64_t seeded[32]{};
            GEnv()
            {
                installArena();
                ctx = &installContext();
                runtime.eeScheduler().reset(::ga2::g_arena, *ctx);
                runtime.eeScheduler().bindMainContextForSyscall(*ctx, ::ga2::g_arena);
                ::ga2::g_env.runtime = &runtime;
                for (unsigned i = 1; i < 32; ++i)
                {
                    seeded[i] = 0x1234000000000000ull + i;
                    ctx->r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull + i), static_cast<int64_t>(seeded[i]));
                }
                enter(0u);
            }
            ~GEnv()
            {
                ::ga2::g_env.ctx = oldContext;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_arena = oldArena;
            }
            void set(unsigned r, uint64_t v)
            {
                seeded[r] = v;
                ::ga2::abi::setScalarReg(ctx->r[r], v);
            }
            uint64_t reg(unsigned r) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[r])); }
            uint64_t upper(unsigned r) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx->r[r], 8))); }
            void enter(uint32_t pc)
            {
                ctx->pc = pc;
                ctx->branch_pc = 0x00dec0deu;
                ctx->in_delay_slot = true;
                set(29u, kStack);
                set(31u, kReturn);
            }
            // after a call: back at the return address with the frame popped and the callee-saved registers intact
            bool returned(uint32_t jrSite) const
            {
                if (ctx->pc != kReturn || ctx->branch_pc != jrSite || ctx->in_delay_slot || reg(29u) != kStack || reg(31u) != kReturn)
                    return false;
                for (unsigned r = 16; r <= 23; ++r)
                    if (reg(r) != seeded[r] || upper(r) != 0xabc0000000000000ull + r)
                        return false;
                return reg(30u) == seeded[30] && upper(30u) == 0xabc0000000000000ull + 30u;
            }
        };
        uint64_t reg(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        void setReg(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
    }

    // CIdxRead layout: +4 flags, +8 section, +0xc data. Data: +8 sections (12 bytes), +0xc keys (20 bytes),
    // +0x10 section count, +0x14 key count. Key: +4 id, +0xc value.
    int runWT37CidxTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c10000u, data = 0x00c10100u, secs = 0x00c10200u, keys = 0x00c10300u,
                           text = 0x00c10800u;
        wr(self + 0x4, 3u);
        wr(self + 0x8, 0u);
        wr(self + 0xc, data);
        wr(data + 0x8, secs);
        wr(data + 0xc, keys);
        wr(data + 0x10, 2u);
        wr(data + 0x14, 4u);
        wr(secs + 0x08, 1u);  // section 0 starts at key 1
        wr(secs + 0x14, 3u);  // section 1 starts at key 3
        // keys: 0 id 7, 1 id 5, 2 id 9, 3 id 5
        const int ids[] = {7, 5, 9, 5};
        const char *vals[] = {"-0", "0", "-0", "-0"};
        // The found value is the strtod/truncdfsf2 result of the key's text ("0" gives zero, whatever the program's static
        // number tables hold), the default otherwise; the texts are all "0", so the keys are told apart by presence.
        const gptr<::ga2::types::CIdxRead> obj(self);
        wr(kData_ReentVar, 0x00900000u);
        GEnv f;
        wr(kData_ReentVar, 0x00900000u);
        for (uint32_t i = 0; i != 4u; ++i)
        {
            wr(keys + i * 0x14u + 4u, static_cast<uint32_t>(ids[i]));
            wr(keys + i * 0x14u + 0xcu, text + i * 0x20u);
            put(text + i * 0x20u, "0");
        }
        wr(self + 4, 3u);
        wr(self + 8, 0u);
        wr(self + 0xc, data);
        wr(data + 8, secs);
        wr(data + 0xc, keys);
        wr(data + 0x10, 2u);
        wr(data + 0x14, 4u);
        wr(secs + 0x08, 1u);
        wr(secs + 0x14, 3u);
        f.enter(kAddr_Libc_strtod);
        const uint64_t zero = Libc_strtod(gptr<const char>(text + 0x20u), gptr<uint32_t>(0));
        f.enter(kAddr_Libgcc_truncdfsf2);
        const uint32_t zeroBits = fbits(Libgcc_truncdfsf2(zero));
        GA2T_CHECK(zeroBits != fbits(3.0f) && zeroBits != fbits(2.0f) && zeroBits != fbits(4.5f));
        const auto fromIdx = [&](int64_t id, float def) {
            f.enter(kAddr_CIdxRead_GetFloatFromIdx_C00244);
            const uint32_t r = fbits(CIdxRead_GetFloatFromIdx_C00244(obj, id, def));
            GA2T_CHECK(f.returned(kAddr_CIdxRead_GetFloatFromIdx_C00244 + 0xd8u));
            return r;
        };
        // keys: 0 id 7 (before the first section), 1 id 5, 2 id 9 (section 0), 3 id 5 (section 1)
        GA2T_CHECK(fromIdx(5, 3.0f) == zeroBits);
        GA2T_CHECK(fromIdx(9, 3.0f) == zeroBits);
        GA2T_CHECK(fromIdx(7, 3.0f) == fbits(3.0f)); // key 0 is outside section 0
        GA2T_CHECK(fromIdx(0x100000005ll, 3.0f) == fbits(3.0f)); // whole register compare
        GA2T_CHECK(fromIdx(-1, 4.5f) == fbits(4.5f));
        wr(self + 0x8, 1u); // last section: keys [3, keyCount)
        GA2T_CHECK(fromIdx(5, 3.0f) == zeroBits);
        GA2T_CHECK(fromIdx(9, 3.0f) == fbits(3.0f));
        wr(keys + 3u * 0x14u + 4u, 6u);
        GA2T_CHECK(fromIdx(5, 3.0f) == fbits(3.0f));
        GA2T_CHECK(fromIdx(6, 3.0f) == zeroBits);
        wr(self + 0x4, 1u); // no section selected
        GA2T_CHECK(fromIdx(6, 3.0f) == fbits(3.0f));
        wr(self + 0x4, 3u);
        wr(self + 0x8, 0u);
        GA2T_CHECK(fromIdx(5, 2.0f) == zeroBits); // section 0 ends at secs[1].firstKey = 3
        GA2T_CHECK(fromIdx(6, 2.0f) == fbits(2.0f));
        wr(secs + 0x14, 1u);
        GA2T_CHECK(fromIdx(5, 2.0f) == fbits(2.0f)); // first == end

        // C00038: free list at +8, used list at +0xc, count +0x10, high-water mark +0x14.
        constexpr uint32_t pool = 0x00c11000u, n0 = 0x00c11100u, n1 = 0x00c11200u;
        wr(pool + 0x8, n0);
        wr(n0 + 0x10, n1);
        wr(n1 + 0x10, 0u);
        wr(pool + 0xc, 0x1234u);
        wr(pool + 0x10, 2u);
        wr(pool + 0x14, 5u);
        GA2T_CHECK(Common_PoolPushNode_C00038(gptr<void>(pool), 0xa1u, 0xa2u, 0xa3u, 0xa4u) == 1u);
        GA2T_CHECK(rd(pool + 0x8) == n1 && rd(pool + 0xc) == n0 && rd(pool + 0x10) == 3u && rd(pool + 0x14) == 5u);
        GA2T_CHECK(rd(n0) == 0xa3u && rd(n0 + 4) == 0xa1u && rd(n0 + 8) == 0xa2u && rd(n0 + 0xc) == 0xa4u);
        GA2T_CHECK(rd(n0 + 0x10) == 0x1234u);
        wr(pool + 0x14, 3u);
        GA2T_CHECK(Common_PoolPushNode_C00038(gptr<void>(pool), 1u, 2u, 3u, 4u) == 1u);
        GA2T_CHECK(rd(pool + 0x8) == 0u && rd(pool + 0xc) == n1 && rd(pool + 0x10) == 4u && rd(pool + 0x14) == 4u);
        GA2T_CHECK(rd(n1 + 0x10) == n0 && rd(n1) == 3u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37CidxTests);

    int runWT37CtxTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        R5900Context &c = installContext();
        constexpr uint32_t pool = 0x00c11000u, n0 = 0x00c11100u, ra = 0x00123450u;
        wr(pool + 0x8, n0);
        wr(n0 + 0x10, 0u);
        wr(pool + 0xc, 0u);
        wr(pool + 0x10, 7u);
        wr(pool + 0x14, 7u);
        c.pc = kAddr_Common_PoolPushNode_C00038;
        setReg(c, 4, pool);
        setReg(c, 5, 1u);
        setReg(c, 6, 2u);
        setReg(c, 7, 3u);
        setReg(c, 8, 4u);
        setReg(c, 29, 0x00200000u);
        setReg(c, 31, ra);
        GA2T_CHECK(Common_PoolPushNode_C00038(gptr<void>(pool), 1u, 2u, 3u, 4u) == 1u);
        GA2T_CHECK(c.pc == ra && c.branch_pc == kAddr_Common_PoolPushNode_C00038 + 0xb4u);
        GA2T_CHECK(reg(c, 2) == 1u && reg(c, 3) == 1u && reg(c, 4) == pool + 0xcu && reg(c, 5) == 8u &&
                   reg(c, 6) == n0);
        GA2T_CHECK(reg(c, 29) == 0x00200000u && reg(c, 31) == ra && rd(pool + 0x14) == 8u);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37CtxTests);

    int runWT37FloatsTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c10000u, data = 0x00c10100u, secs = 0x00c10200u, keys = 0x00c10300u,
                           text = 0x00c10800u, out = 0x00c10c00u, keyName = 0x00c10900u;
        wr(self + 0x4, 3u);
        wr(self + 0x8, 0u);
        wr(self + 0xc, data);
        wr(data + 0x8, secs);
        wr(data + 0xc, keys);
        wr(data + 0x10, 1u);
        wr(data + 0x14, 1u);
        wr(secs + 0x08, 0u);
        put(keyName, "k");
        wr(keys + 0x0, 0x6bu); // hash of "k": h = h * 0x25 + byte
        wr(keys + 0x8, keyName);
        wr(keys + 0xc, text);
        const gptr<::ga2::types::CIdxRead> obj(self);
        const gptr<const char> key(keyName);
        GEnv f;
        wr(kData_ReentVar, 0x00900000u);
        wr(self + 4, 3u);
        wr(self + 8, 0u);
        wr(self + 0xc, data);
        wr(data + 8, secs);
        wr(data + 0xc, keys);
        wr(data + 0x10, 1u);
        wr(data + 0x14, 1u);
        wr(secs + 0x08, 0u);
        put(keyName, "k");
        wr(keys + 0x0, 0x6bu);
        wr(keys + 0x8, keyName);
        wr(keys + 0xc, text);
        f.enter(kAddr_Libc_strtod);
        put(0x00c10b00u, "0");
        const uint64_t zero = Libc_strtod(gptr<const char>(0x00c10b00u), gptr<uint32_t>(0));
        f.enter(kAddr_Libgcc_truncdfsf2);
        const uint32_t zeroBits = fbits(Libgcc_truncdfsf2(zero));
        GA2T_CHECK(zeroBits != fbits(8.0f) && zeroBits != 0x55555555u);
        put(text, "0,0,0,0");
        const auto list = [&](int64_t count, gptr<const char> k) {
            f.enter(kAddr_CIdxRead_GetFloatsFromKey_C00266);
            const int32_t r = CIdxRead_GetFloatsFromKey_C00266(obj, k, gptr<float>(out), count);
            GA2T_CHECK(f.returned(kAddr_CIdxRead_GetFloatsFromKey_C00266 + 0xc8u));
            return r;
        };
        const auto outBits = [&](unsigned i) { uint32_t b; std::memcpy(&b, mem(out + 4u * i), 4); return b; };
        std::memset(mem(out), 0x55, 32);
        GA2T_CHECK(list(8, key) == 4);
        GA2T_CHECK(outBits(0) == zeroBits && outBits(1) == zeroBits && outBits(2) == zeroBits && outBits(3) == zeroBits);
        GA2T_CHECK(outBits(4) == 0x55555555u);
        std::memset(mem(out), 0x55, 32);
        GA2T_CHECK(list(2, key) == 2);
        GA2T_CHECK(outBits(0) == zeroBits && outBits(1) == zeroBits && outBits(2) == 0x55555555u);
        GA2T_CHECK(list(0, key) == 0);
        GA2T_CHECK(list(-5, key) == 0);
        // 0x100000000 is positive as a whole register but zero in the low word
        GA2T_CHECK(list(0x100000000ll, key) == 4);
        GA2T_CHECK(list(0x1ffffffffll, key) == 4);
        put(text, "0");
        GA2T_CHECK(list(3, key) == 1);
        put(text, "0,");
        GA2T_CHECK(list(3, key) == 1); // text ends after the comma
        put(text, "0,x");
        GA2T_CHECK(list(3, key) == 1); // the second item has no number
        put(text, "x");
        GA2T_CHECK(list(3, key) == 0); // no progress
        put(keyName + 0x10, "zz");
        GA2T_CHECK(list(3, gptr<const char>(keyName + 0x10)) == 0);
        const auto fromKey = [&](gptr<const char> k, float def) {
            f.enter(kAddr_CIdxRead_GetFloatFromKey_C00267);
            f.ctx->f[20] = 20.5f;
            const uint32_t r = fbits(CIdxRead_GetFloatFromKey_C00267(obj, k, def));
            GA2T_CHECK(f.returned(kAddr_CIdxRead_GetFloatFromKey_C00267 + 0x44u) && f.ctx->f[20] == 20.5f); // f20 is restored
            return r;
        };
        put(text, "0");
        GA2T_CHECK(fromKey(key, 8.0f) == zeroBits);
        put(text, "x"); // no end check: the text is parsed as it is
        GA2T_CHECK(fromKey(key, 8.0f) == zeroBits);
        GA2T_CHECK(fromKey(gptr<const char>(keyName + 0x10), 8.0f) == fbits(8.0f));

        // Real numbers: with the number tables and a Bigint free list in the reentrancy struct strtod parses the text
        // itself, both entered as the guest function and from plain C++ (pc at no entry). The expected value is the
        // host's strtod narrowed to float toward zero.
        strtodenv::seedTables();
        strtodenv::seedFreeLists(0x00900000u, 0x00910000u);
        for (const char *numeric : {"1.5", "-0.25", "3e2", "  42", "abc", "", "1e999", "0.1", "2.718281828459045235",
                                    "-1e-50", "16777217"})
        {
            put(text, numeric);
            // the PS2 truncates when narrowing (__truncdfsf2), so the host's nearest float is stepped toward zero
            const double exact = std::strtod(numeric, nullptr);
            float want = static_cast<float>(exact);
            if (std::fabs(static_cast<double>(want)) > std::fabs(exact))
                want = std::nextafter(want, 0.0f);
            GA2T_CHECK(fromKey(key, 8.0f) == fbits(want));
            f.enter(0u);
            const R5900Context before = *f.ctx;
            const uint32_t readable = fbits(CIdxRead_GetFloatFromKey_C00267(obj, key, 8.0f));
            GA2T_CHECK(readable == fbits(want));
            GA2T_CHECK(std::memcmp(before.r, f.ctx->r, sizeof before.r) == 0 && f.ctx->pc == before.pc &&
                       f.ctx->branch_pc == before.branch_pc);
        }
        GA2T_CHECK(fromKey(gptr<const char>(keyName + 0x10), 8.0f) == fbits(8.0f)); // no value: the default
        put(text, "1.5,-2.25,3e1,x");
        const auto listNumeric = [&](int64_t count, bool readable) {
            if (readable)
                f.enter(0u);
            else
                f.enter(kAddr_CIdxRead_GetFloatsFromKey_C00266);
            std::memset(mem(out), 0x55, 32);
            const int32_t r = CIdxRead_GetFloatsFromKey_C00266(obj, key, gptr<float>(out), count);
            GA2T_CHECK(readable || f.returned(kAddr_CIdxRead_GetFloatsFromKey_C00266 + 0xc8u));
            return r;
        };
        for (bool readable : {false, true})
        {
            GA2T_CHECK(listNumeric(8, readable) == 3);
            GA2T_CHECK(outBits(0) == fbits(1.5f) && outBits(1) == fbits(-2.25f) && outBits(2) == fbits(30.0f));
            GA2T_CHECK(outBits(3) == 0x55555555u);
            GA2T_CHECK(listNumeric(2, readable) == 2 && outBits(2) == 0x55555555u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37FloatsTests);

    int runWT37PoolTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        constexpr uint32_t pool = 0x00c11000u, n0 = 0x00c11100u, n1 = 0x00c11200u;
        for (uint32_t off = 0; off != 0x20u; off += 4u)
            wr(pool + off, 0xdeadbeefu);
        Common_PoolInit_C00036(gptr<void>(pool), 0x55u, 0u); // quotient (0 + 0x66) / 0x67 = 0: no expansion
        GA2T_CHECK(rd(pool) == 0x55u);
        for (uint32_t off = 4u; off != 0x20u; off += 4u)
            GA2T_CHECK(rd(pool + off) == 0u);
        wr(pool + 0x18, 0u);
        // C00037
        wr(pool + 0x8, n0);
        wr(n0 + 0x10, n1);
        wr(n1 + 0x10, 0u);
        wr(pool + 0xc, 0x77u);
        wr(pool + 0x10, 0u);
        wr(pool + 0x14, 0u);
        GA2T_CHECK(Common_PoolPushNodeIfNonzero_C00037(gptr<void>(pool), 1u, 0, 3u) == 1u);
        GA2T_CHECK(rd(pool + 0x8) == n0 && rd(pool + 0x10) == 0u); // nothing happened
        GA2T_CHECK(Common_PoolPushNodeIfNonzero_C00037(gptr<void>(pool), 1u, 0x100000000ll, 3u) == 1u); // nonzero register
        GA2T_CHECK(rd(pool + 0x8) == n1 && rd(pool + 0xc) == n0 && rd(pool + 0x10) == 1u && rd(pool + 0x14) == 1u);
        GA2T_CHECK(rd(n0) == 1u && rd(n0 + 4) == 0u && rd(n0 + 8) == 0u && rd(n0 + 0xc) == 3u && rd(n0 + 0x10) == 0x77u);
        GA2T_CHECK(Common_PoolPushNodeIfNonzero_C00037(gptr<void>(pool), 5u, -2, 6u) == 1u);
        GA2T_CHECK(rd(pool + 0x8) == 0u && rd(pool + 0xc) == n1 && rd(pool + 0x10) == 2u && rd(pool + 0x14) == 2u);
        GA2T_CHECK(rd(n1) == 5u && rd(n1 + 8) == 0xfffffffeu && rd(n1 + 0xc) == 6u && rd(n1 + 0x10) == n0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37PoolTests);
    int runWT37SmallTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        // C00158: sixteen 0x84-byte records cleared at +0 (byte) and +0x80 (word); the bytes between stay.
        for (uint32_t i = 0; i != 0x10u; ++i)
        {
            const uint32_t rec = kData_Obj_C00158_records + i * 0x84u;
            std::memset(mem(rec), 0x5a, 0x84);
        }
        Common_InitRecords_C00158();
        for (uint32_t i = 0; i != 0x10u; ++i)
        {
            const uint32_t rec = kData_Obj_C00158_records + i * 0x84u;
            GA2T_CHECK(*mem(rec) == 0u && rd(rec + 0x80) == 0u);
            GA2T_CHECK(*mem(rec + 1) == 0x5au && *mem(rec + 0x7f) == 0x5au);
        }
        GA2T_CHECK(*mem(kData_Obj_C00158_records + 0x10u * 0x84u) == 0u); // arena zero: the 17th record is untouched

        // C00671
        constexpr uint32_t obj = 0x00c10000u, inner = obj + 8u, child = 0x00c10400u;
        wr(inner + 0x94, child);
        wr(child + 8, 0x12345678u);
        const uint32_t states[] = {0u, 1u, 3u, 0xffffffffu, 2u};
        for (const uint32_t st : states)
        {
            wr(inner + 0x9c, st);
            GA2T_CHECK(Common_GetEmbeddedWord8_C00671(gptr<void>(obj)) == (st == 2u ? 0x12345678u : 0u));
        }
        wr(inner + 0x9c, 2u);
        GA2T_CHECK(Common_GetEmbeddedWord8_C00671(gptr<void>(obj)) == 0x12345678u);

        // C00680 with an empty slot does nothing
        wr(kData_Word_C00680_slot, 0u);
        wr(kData_Word_C00680_slot + 4u, 0x99u);
        Common_ReleaseGlobalRecord_C00680();
        GA2T_CHECK(rd(kData_Word_C00680_slot) == 0u && rd(kData_Word_C00680_slot + 4u) == 0x99u);

        // guest-entered C00671: v1 = 2, a0 = 1 when the state is 1, v0 = 0, the return transfers to ra
        R5900Context &c = installContext();
        wr(inner + 0x9c, 1u);
        c.pc = kAddr_Common_GetEmbeddedWord8_C00671;
        setReg(c, 4, obj);
        setReg(c, 29, 0x00200000u);
        setReg(c, 31, 0x00123450u);
        GA2T_CHECK(Common_GetEmbeddedWord8_C00671(gptr<void>(obj)) == 0u);
        GA2T_CHECK(c.pc == 0x00123450u && c.branch_pc == kAddr_Common_GetEmbeddedWord8_C00671 + 0x70u);
        GA2T_CHECK(reg(c, 2) == 0u && reg(c, 3) == 2u && reg(c, 4) == 1u && reg(c, 29) == 0x00200000u);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37SmallTests);
    int runWT37MiscTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        constexpr uint32_t obj = 0x00c10000u, list = 0x00c10100u, arr = 0x00c10200u, e0 = 0x00c10300u, e1 = 0x00c10400u,
                           e2 = 0x00c10500u, e3 = 0x00c10600u;
        const gptr<void> none(0);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, 0u).addr == 0u);
        wr(obj + 8, 3u);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, obj).addr == 0u); // wrong kind
        wr(obj + 8, 4u);
        wr(obj + 0x28, list);
        wr(obj + 0x2c, arr);
        wr(list + 0x14, 5u);
        wr(arr + 0, 0u);  // null entry
        wr(arr + 4, e0);  // negative +0x34
        wr(arr + 8, e1);  // flag missing
        wr(arr + 12, e2); // match
        wr(arr + 16, e3); // beyond the count (also a match)
        wr(e0 + 0x34, 0xffffffffu);
        wr(e0 + 0x10, 0x1000000u);
        wr(e1 + 0x34, 0u);
        wr(e1 + 0x10, 0xfeffffffu);
        wr(e2 + 0x34, 0x7fffffffu);
        wr(e2 + 0x10, 0x1000001u);
        wr(e3 + 0x34, 0u);
        wr(e3 + 0x10, 0x1000000u);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, obj).addr == e2);
        wr(list + 0x14, 3u);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, obj).addr == 0u); // the match is past the count
        wr(list + 0x14, 0u);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, obj).addr == 0u);
        wr(list + 0x14, 4u);
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, obj).addr == e2);
        // a pointer with zero low word but non-zero upper word is not null; address 0 holds zeros: kind 0 != 4
        GA2T_CHECK(Common_FindFlaggedEntry_C00588(7u, 0x100000000ull).addr == 0u);
        (void)none;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37MiscTests);
    int runWT37SortedTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        constexpr uint32_t pool = kData_FixedPool_2b6690, head = 0x00c20000u, blk1 = 0x00c21000u, blk2 = 0x00c22000u,
                           blk3 = 0x00c23000u, tmpl = 0x00c24003u, cnt = 0x00c25000u, o1 = 0x00c26000u, o2 = 0x00c26100u;
        auto reset = [&] {
            installArena();
            wr(pool + 0xc, 3u);
            wr(pool + 0x10, blk1);
            wr(blk1, blk2);
            wr(blk2, blk3);
            wr(blk3, 0u);
            wr(head, head);
            wr(head + 4, head);
            for (uint32_t i = 0; i != 0x80u; ++i)
                *mem(tmpl + i) = static_cast<uint8_t>(i * 7u + 1u);
            wr(tmpl + 0xcu, 5u);
            wr(tmpl + 0x10u, 0xabcdef55u);
            wr(tmpl + 0x28u, cnt);
            wr(cnt, 10u);
        };
        reset();
        const gptr<void> h(head), t(tmpl);
        // C00544: first record key 5, flag zero
        GA2T_CHECK(Common_NewSortedRecord_C00544(h, t, 0u).addr == blk1);
        GA2T_CHECK(rd(pool + 0xc) == 2u && rd(pool + 0x10) == blk2);
        GA2T_CHECK(rd(blk1) == head && rd(blk1 + 4) == head && rd(head) == blk1 && rd(head + 4) == blk1);
        GA2T_CHECK(rd(blk1 + 0x10) == ((0xabcdef55u & 0xf0u) | 0x40000000u) && rd(blk1 + 0x14) == 0u);
        GA2T_CHECK(rd(blk1 + 0xc) == 5u && rd(cnt) == 11u);
        GA2T_CHECK(rd(blk1 + 0x6c) == 0u && rd(blk1 + 0x70) == 0u && rd(blk1 + 0x74) == 0u);
        bool same = true;
        for (uint32_t i = 0; i != 0x80u; ++i)
        {
            const bool cleared = i < 8u || (i >= 0x10u && i < 0x18u) || (i >= 0x6cu && i < 0x78u);
            if (!cleared && *mem(blk1 + i) != *mem(tmpl + i))
                same = false;
        }
        GA2T_CHECK(same);
        // second record key 3 goes in front of the first, flag non-zero (upper bits only)
        wr(tmpl + 0xcu, 3u);
        GA2T_CHECK(Common_NewSortedRecord_C00544(h, t, 0x100000000ull).addr == blk2);
        GA2T_CHECK(rd(blk2 + 0x10) == ((0xabcdef55u & 0xf0u) | 0x60000000u));
        GA2T_CHECK(rd(head) == blk2 && rd(blk2) == blk1 && rd(blk2 + 4) == head && rd(blk1 + 4) == blk2 && rd(head + 4) == blk1);
        // third record key 9 goes to the end
        wr(tmpl + 0xcu, 9u);
        GA2T_CHECK(Common_NewSortedRecord_C00544(h, t, 1u).addr == blk3);
        GA2T_CHECK(rd(blk3) == head && rd(blk3 + 4) == blk1 && rd(blk1) == blk3 && rd(head + 4) == blk3);
        GA2T_CHECK(rd(cnt) == 13u);
        // the pool is empty now
        GA2T_CHECK(Common_NewSortedRecord_C00544(h, t, 1u).addr == 0u && rd(cnt) == 13u);

        // C00543: references on the three objects at +0x28, +0x2c, +0x30 (null skipped), equal keys go after
        reset();
        wr(tmpl + 0x28u, o1);
        wr(tmpl + 0x2cu, 0u);
        wr(tmpl + 0x30u, o2);
        wr(o1 + 0x18, 1u);
        wr(o2 + 0x18, 7u);
        GA2T_CHECK(Common_NewSortedRecordRefs_C00543(h, t, 0u).addr == blk1);
        GA2T_CHECK(rd(o1 + 0x18) == 2u && rd(o2 + 0x18) == 8u && rd(cnt) == 10u);
        GA2T_CHECK(Common_NewSortedRecordRefs_C00543(h, t, 1u).addr == blk2);
        GA2T_CHECK(rd(head) == blk1 && rd(blk1) == blk2 && rd(blk2) == head && rd(blk2 + 4) == blk1 && rd(head + 4) == blk2);
        GA2T_CHECK(rd(blk2 + 0x10) == ((0xabcdef55u & 0xf0u) | 0x60000000u) && rd(o1 + 0x18) == 3u);
        wr(tmpl + 0xcu, 2u);
        GA2T_CHECK(Common_NewSortedRecordRefs_C00543(h, t, 0u).addr == blk3);
        GA2T_CHECK(rd(head) == blk3 && rd(blk3) == blk1 && rd(blk3 + 4) == head && rd(blk1 + 4) == blk3);
        GA2T_CHECK(Common_NewSortedRecordRefs_C00543(h, t, 0u).addr == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37SortedTests);
    int runWT37LzssTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        constexpr uint32_t st = 0x00c30000u, src = 0x00c32000u, out = 0x00c34000u;
        std::vector<uint8_t> data;
        Rng rng(7);
        for (int i = 0; i != 700; ++i)
        {
            const uint32_t r = rng.below(10);
            if (r < 4u && data.size() > 20u)
            {
                const size_t from = data.size() - 1u - rng.below(16u), n = 3u + rng.below(14u);
                for (size_t k = 0; k != n; ++k)
                    data.push_back(data[from + k % (data.size() - from)]);
            }
            else
                data.push_back(static_cast<uint8_t>(rng.below(5u) * 31u));
        }
        std::vector<uint8_t> payload = encodeLzss(data);
        for (auto &b : payload)
            b ^= 0x72;
        auto init = [&](uint32_t limit) {
            installArena();
            std::memcpy(mem(src), payload.data(), payload.size());
            wr(st + 0xc, 0xffffffffu);
            wr(st + 0x10, 0xfeeu);
            wr(st + 0x20, src);
            wr(st + 0x24, static_cast<uint32_t>(payload.size()));
            wr(st + 0x28, limit);
        };
        const int chunks[] = {1, 2, 3, 5, 7, 11, 40, 100};
        for (int round = 0; round != 8; ++round)
        {
            init(static_cast<uint32_t>(data.size()));
            std::vector<uint8_t> got;
            int total = 0;
            const int step = chunks[round];
            for (int guard = 0; guard != 5000 && total < static_cast<int>(data.size()); ++guard)
            {
                const int n = Arz_StreamDecode_C00201(gptr<void>(st), out, step);
                for (int k = 0; k != n; ++k)
                    got.push_back(*mem(out + static_cast<uint32_t>(k)));
                total += n;
                if (n == 0)
                    break;
            }
            GA2T_CHECK(got == data);
            GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), out, step) == 0); // output limit reached
        }
        // output limit shorter than the data
        init(100u);
        GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), out, 0x100000000ll + 1000) == 100);
        GA2T_CHECK(std::memcmp(mem(out), data.data(), 100) == 0);
        GA2T_CHECK(rd(st + 0x1c) == 100u);
        // dst 0 discards but advances the state the same way
        init(static_cast<uint32_t>(data.size()));
        GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), 0, 50) == 50);
        GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), out, 20) == 20);
        GA2T_CHECK(std::memcmp(mem(out), data.data() + 50, 20) == 0);
        // count <= 0
        GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), out, 0) == 0);
        GA2T_CHECK(Arz_StreamDecode_C00201(gptr<void>(st), out, -3) == 0);
        // truncated source: only the bytes the source holds decode
        init(static_cast<uint32_t>(data.size()));
        wr(st + 0x24, 30u);
        const int got30 = Arz_StreamDecode_C00201(gptr<void>(st), out, 1000);
        GA2T_CHECK(got30 > 0 && got30 < 700 && std::memcmp(mem(out), data.data(), static_cast<size_t>(got30)) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37LzssTests);
    int runWT37PathTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t dst = 0x00c40000u, src = 0x00c41000u;
        put(kData_Str_C00170_prefix, "cdrom0:"); // seven characters and the NUL
        auto run = [&](const char *in, int64_t cap) {
            std::memset(mem(dst), 0x55, 0x80);
            put(src, in);
            return Common_BuildDevicePath_C00170(gptr<char>(dst), gptr<const char>(src), cap);
        };
        auto str = [&] { return std::string(reinterpret_cast<const char *>(mem(dst))); };
        GA2T_CHECK(run("cdrom0:/game/a.txt;1", 64) == 21 && str() == "cdrom0:\\GAME\\A.TXT;1");
        GA2T_CHECK(run("game/a.txt", 64) == 21 && str() == "cdrom0:\\GAME\\A.TXT;1");
        GA2T_CHECK(run("/game", 64) == 15 && str() == "cdrom0:\\GAME;1");
        GA2T_CHECK(run("\\game", 64) == 15 && str() == "cdrom0:\\GAME;1");
        GA2T_CHECK(run("cdrom0:", 64) == 10 && str() == "cdrom0:;1");
        GA2T_CHECK(run("a", 64) == 12 && str() == "cdrom0:\\A;1");
        // a two-byte Shift-JIS character is copied as it is
        GA2T_CHECK(run("x\x83\x61y", 64) == 15);
        GA2T_CHECK(*mem(dst + 8) == 'X' && *mem(dst + 9) == 0x83 && *mem(dst + 10) == 0x61 && *mem(dst + 11) == 'Y');
        // capacity
        GA2T_CHECK(run("game", 8) == -1);                 // SLTIU s3,9 with a source that lacks the prefix
        GA2T_CHECK(run("cdrom0:x", 7) == -1);             // SLTIU s3,8
        GA2T_CHECK(run("cdrom0:x", 8) == -1);             // s2 + 2 < cap fails on the first character
        GA2T_CHECK(run("cdrom0:x", 11) == 11 && str() == "cdrom0:X;1" ); // exactly s2 + 3 <= cap
        GA2T_CHECK(run("cdrom0:x", 10) == -1);
        GA2T_CHECK(run("game", 0x100000000ll + 3) == 15);
        GA2T_CHECK(run("game", -1) == -1);                // 0xffff... is not below 9 unsigned, but no character fits
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37PathTests);
    int runWT37DirTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t tbl = 0x00c50000u, names = 0x00c51000u, out = 0x00c52000u, path = 0x00c53000u;
        auto entry = [&](uint32_t i, uint32_t kind, const char *name, uint32_t count, uint32_t first) {
            put(names + i * 0x10u, name);
            wr(tbl + i * 0x18u + 0, kind);
            wr(tbl + i * 0x18u + 4, names + i * 0x10u);
            wr(tbl + i * 0x18u + 8, count);
            wr(tbl + i * 0x18u + 0xc, first);
        };
        entry(0, 1, "A", 2, 2);
        entry(1, 0, "B", 0, 0);
        entry(2, 1, "X", 1, 4);
        entry(3, 0, "Y", 0, 0);
        entry(4, 0, "Q", 0, 0);
        wr(kData_PathTableBase, tbl);
        wr(kData_PathTableCount, 2u);
        auto run = [&](const char *p) {
            wr(out, 0xdeadbeefu);
            wr(out + 4, 0xdeadbeefu);
            put(path, p);
            return Common_FindPathDirectory_C00180(gptr<uint32_t>(out), gptr<const char>(path));
        };
        GA2T_CHECK(run("A") == 1u && rd(out) == tbl + 2u * 0x18u && rd(out + 4) == 2u);
        GA2T_CHECK(run("A/X") == 1u && rd(out) == tbl + 4u * 0x18u && rd(out + 4) == 1u);
        GA2T_CHECK(run("B") == 0u && rd(out) == 0xdeadbeefu);  // a file
        GA2T_CHECK(run("Z") == 0u && run("0") == 0u);         // above and below every name
        GA2T_CHECK(run("A/Y") == 0u);                           // a file as the last component
        GA2T_CHECK(run("A/Q") == 0u && run("A/XX") == 0u && run("AB") == 0u);
        GA2T_CHECK(run("B/X") == 0u && rd(out) == 0xdeadbeefu);  // an inner file
        wr(kData_PathTableBase, 0u);
        GA2T_CHECK(run("A") == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37DirTests);
    int runWT37TextTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t obj = 0x00c60000u, buf = 0x00c61000u, txt = 0x00c62000u;
        wr(obj + 0xc, 8u);   // width
        wr(obj + 0x14, buf); // buffer
        wr(obj + 0x1c, 3u);  // rows in the ring
        std::memset(mem(buf), 0x55, 0x40);
        auto add = [&](const char *s) { put(txt, s); Common_AppendTextToRows_C00290(gptr<void>(obj), gptr<const char>(txt)); };
        auto row = [&](int r) { return std::string(reinterpret_cast<const char *>(mem(buf + 8u * static_cast<uint32_t>(r))), 8); };
        add("ab");
        GA2T_CHECK(rd(obj + 0x24) == 1u && rd(obj + 0x2c) == 2u && row(0).substr(0, 3) == std::string("ab\0", 3));
        add("cdefghijk"); // fills row 0 (no NUL) and continues on row 1
        GA2T_CHECK(row(0) == "abcdefgh" && row(1).substr(0, 4) == std::string("ijk\0", 4));
        GA2T_CHECK(rd(obj + 0x24) == 2u && rd(obj + 0x2c) == 3u);
        add("xy\nz"); // the line end consumes one character; z starts row 2
        GA2T_CHECK(row(1).substr(0, 6) == std::string("ijkxy\0", 6) && row(2).substr(0, 2) == std::string("z\0", 2));
        GA2T_CHECK(rd(obj + 0x24) == 3u && rd(obj + 0x2c) == 1u && rd(obj + 0x20) == 0u);
        add("q\r"); // continues row 2, then the cursor goes home
        GA2T_CHECK(row(2).substr(0, 3) == std::string("zq\0", 3) && rd(obj + 0x2c) == 0u);
        wr(obj + 0x28, 5u);
        add("r"); // the ring is full: a new row replaces row 0 and the ring scrolls
        GA2T_CHECK(row(0).substr(0, 2) == std::string("r\0", 2) && rd(obj + 0x20) == 1u && rd(obj + 0x28) == 4u);
        GA2T_CHECK(rd(obj + 0x24) == 3u && rd(obj + 0x2c) == 1u);
        // a Shift-JIS pair is not split: five columns left, the pair fits; with one column left it moves on
        wr(obj + 0x2c, 0u);
        add("\x83\x41");
        GA2T_CHECK(*mem(buf + 8u * 1u) == 0x83 && *mem(buf + 8u * 1u + 1u) == 0x41 && rd(obj + 0x2c) == 2u);
        add("123456");  // fills the rest of the row (6 columns), cursor home at the end of a full row
        GA2T_CHECK(row(1) == std::string("\x83\x41" "123456", 8) && rd(obj + 0x2c) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37TextTests);
    int runWT37ColourTests()
    {
        using namespace t37;
        installArena();
        installContext();
        const int before = counters().failures;
        constexpr uint32_t recs = 0x00c70000u, table = 0x00c71000u;
        auto setEntry = [&](uint32_t i, uint8_t r, uint8_t g, uint8_t b, uint8_t a, uint32_t weight, uint32_t group) {
            const uint32_t e = table + i * 16u;
            *mem(e) = r;
            *mem(e + 1) = g;
            *mem(e + 2) = b;
            *mem(e + 3) = a;
            wr(e + 4, weight);
            wr(e + 0xc, group);
        };
        wr(kData_Word_C00978_table, table);
        wr(kData_Word_C00978_count, 4u);
        setEntry(0, 10, 20, 30, 40, 2, 1);
        setEntry(1, 0, 0, 0, 0, 5, 7); // another group
        setEntry(2, 12, 20, 33, 255, 1, 1);
        setEntry(3, 1, 2, 3, 4, 9, 2);
        const uint32_t rec1 = recs + 0xa0u;
        auto prime = [&] {
            std::memset(mem(rec1), 0xcc, 0xa0);
            for (uint32_t i = 0; i != 4u; ++i)
            {
                *mem(rec1 + i) = 255;
                *mem(rec1 + 4u + i) = 255;
            }
        };
        prime();
        Common_ColourStats_C00978(gptr<void>(recs), 1);
        // sums over weights 2 and 1; averages divide by 3 (unsigned)
        GA2T_CHECK(rd(rec1 + 8) == 32u / 3u && rd(rec1 + 0xc) == 60u / 3u && rd(rec1 + 0x10) == 93u / 3u);
        GA2T_CHECK(rd(rec1 + 0x14) == (80u + 255u) / 3u && rd(rec1 + 0x18) == 3u);
        // lowest and highest set bits per channel: R 10..12, G 20, B 30..33, A 40..255
        const uint8_t lowest[4] = {10, 20, 30, 40}, highest[4] = {12, 20, 33, 255};
        for (uint32_t i = 0; i != 4u; ++i)
            GA2T_CHECK(*mem(rec1 + 4u + i) == lowest[i] && *mem(rec1 + i) == highest[i]);
        GA2T_CHECK(*mem(rec1 + 0x20 + 1) == ((1u << 2) | (1u << 4)));
        GA2T_CHECK(*mem(rec1 + 0x80 + 31) == 0x80u && *mem(rec1 + 0x80 + 5) == 1u);
        // a value 0 sets bit 0 of its bitmap, so the lowest bit is 0
        setEntry(1, 0, 0, 0, 0, 5, 7);
        setEntry(3, 0, 20, 33, 7, 1, 1);
        prime();
        Common_ColourStats_C00978(gptr<void>(recs), 1);
        GA2T_CHECK(*mem(rec1 + 4) == 0u && *mem(rec1 + 0) == 12u && rd(rec1 + 0x18) == 4u);
        // an empty group sets the flag and leaves the sums at zero
        std::memset(mem(recs + 9u * 0xa0u), 0xcc, 0xa0);
        Common_ColourStats_C00978(gptr<void>(recs), 9);
        const uint32_t rec9 = recs + 9u * 0xa0u;
        GA2T_CHECK(rd(rec9 + 0x1c) == 1u && rd(rec9 + 0x18) == 0u && rd(rec9 + 8) == 0u && rd(rec9 + 0x14) == 0u);
        GA2T_CHECK(*mem(rec9 + 0x20) == 0u && *mem(rec9 + 0x9f) == 0u && *mem(rec9) == 0xccu);
        // the group id is compared as a whole 64-bit register
        prime();
        Common_ColourStats_C00978(gptr<void>(recs), 0x100000001ll);
        GA2T_CHECK(rd(rec1 + 0x18) == 0u);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37ColourTests);
    int runWT37MotionTests()
    {
        using namespace t37;
        installArena();
        const int before = counters().failures;
        constexpr uint32_t set = 0x00c80000u, ent = 0x00c80100u, txt = 0x00c80400u, rec = 0x00c81000u, ply = 0x00c82000u,
                           words = 0x00c83000u, nameBuf = 0x00c84000u;
        auto setup = [&](uint32_t flags1) {
            installArena();
            put(kData_Str_C04493_default, "dflt");
            put(set + 4, "SET");
            wr(set + 0x24, ent);
            wr(set + 0x28, 3u);
            wr(set + 0x34, txt);
            wr(set + 0x38, 0x100u);
            put(txt, "idle");
            put(txt + 5, "walk");
            put(txt + 10, "dflt");
            auto entry = [&](uint32_t i, uint32_t nameIdx, uint32_t flags, uint16_t h8, uint16_t ha, uint32_t w) {
                const uint32_t e = ent + i * 0x14u;
                wr(e, nameIdx);
                wr(e + 4, flags);
                *reinterpret_cast<uint16_t *>(mem(e + 8)) = h8;
                *reinterpret_cast<uint16_t *>(mem(e + 0xa)) = ha;
                wr(e + 0xc, w);
            };
            entry(0, 0, 1, 3, 4, 0x77);
            entry(1, 5, flags1, 2, 5, 0x88);
            entry(2, 10, 1, 1, 2, 0x99);
            wr(ply + 4, rec);
            wr(ply + 8, 0x40u);
            wr(ply + 0x18, 0x100u);
            wr(ply + 0x30, 0u);
            for (uint32_t i = 0; i != 5u; ++i)
                wr(words + 4u * i, 0x11u * (i + 1u));
        };
        auto start = [&](uint64_t name, int64_t count) {
            return Common_StartMotionEntry_C04493(gptr<void>(ply), gptr<void>(set), name, count, gptr<void>(words));
        };
        setup(0);
        put(nameBuf, "walk");
        GA2T_CHECK(start(nameBuf, 3) == 1u);
        GA2T_CHECK(rd(rec) == 0u && rd(rec + 0x24) == set && std::strcmp(reinterpret_cast<const char *>(mem(rec + 4)), "SET") == 0);
        GA2T_CHECK(*reinterpret_cast<uint16_t *>(mem(rec + 0x28)) == 0u && rd(rec + 0x2c) == 0xffffffffu);
        GA2T_CHECK(*reinterpret_cast<uint16_t *>(mem(rec + 0x2a)) == 2u);
        GA2T_CHECK(rd(ply + 0x14) == rec && rd(ply + 0x10) == rec && rd(ply + 0xc) == rec + 0x38u && rd(ply + 0x18) == rec + 0x38u);
        GA2T_CHECK(rd(ply + 0x1c) == rec && rd(ply + 0x20) == 0x88u && rd(ply + 0x30) == 1u);
        GA2T_CHECK(rd(rec + 0x30) == 0x33u); // three words, all to the same address
        setup(0);
        put(nameBuf, "walk");
        GA2T_CHECK(start(nameBuf, 10) == 1u && rd(rec + 0x30) == 0x55u); // limited by the entry's halfword 5
        setup(0);
        GA2T_CHECK(start(0, 0) == 1u && rd(ply + 0x20) == 0x88u && rd(rec + 0x30) == 0u); // first entry without flag bit 0
        GA2T_CHECK(rd(ply + 0x10) == rec && rd(ply + 0x14) == rec);
        setup(1);
        GA2T_CHECK(start(0, -4) == 1u && rd(ply + 0x20) == 0x99u && rd(rec + 0x30) == 0u); // falls back to the default name
        setup(1);
        put(nameBuf, "zzz");
        GA2T_CHECK(start(nameBuf, 3) == 0u && rd(ply + 0x30) == 0u);
        GA2T_CHECK(start(0x100000000ull, 3) == 0u && rd(ply + 0x30) == 0u); // not null as a whole register: looked up by name
        wr(set + 0x28, 0u);
        GA2T_CHECK(start(0, 3) == 0u && rd(ply + 0x30) == 0u);
        GA2T_CHECK(start(nameBuf, 3) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37MotionTests);
    int runWT37IdxTests()
    {
        using namespace t37;
        installArena();
        setReg(installContext(), 29, 0x00ff0000u);
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c90000u, data = 0x00c90100u, text = 0x00c91000u;
        // The allocations need a live heap, which the art-free tests do not have; a text without sections and keys asks
        // for zero bytes twice (C00022 and C00023 answer a zero request with 0 without touching the heap).
        const char *const texts[] = {"; comment\r\n\r\n// more\n", "", "\n\n", "=\n"};
        for (const uint32_t flags : {0u, 4u})
        {
            for (const char *t : texts)
            {
                installArena();
                put(text, t);
                wr(self + 4, flags);
                wr(self + 0xc, data);
                wr(data + 8, 0x1234u);
                wr(data + 0xc, 0x5678u);
                wr(data + 0x10, 99u);
                wr(data + 0x14, 99u);
                Common_ParseIdxText_C00233(gptr<::ga2::types::CIdxRead>(self), gptr<char>(text));
                GA2T_CHECK(rd(data + 8) == 0u && rd(data + 0xc) == 0u && rd(data + 0x10) == 0u && rd(data + 0x14) == 0u);
                GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(text)), t) == 0);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT37IdxTests);
} // namespace tests
GA2_END_DISC_NS
