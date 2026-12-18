// Art-free tests of the wave t96 natives (compiled once per disc): the path entry fields C00183, the CIdxRead area release wrapper
// C00246 and float read C00269, the VU0 wrap C00756, the forwarder C00772, the sound source setter C00877, the int map lookup C02532,
// the eigou-1 stream seek C02932 and the sound routines C04395 / C04404. Expected values are worked out from the instruction
// listings (dossiers) with different arithmetic from the natives; callees run for real where their effects are the oracle.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t96.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        uint32_t fb96(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf96(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        void putStr96(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
        std::vector<uint8_t> snap96(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        // The lui / immediate pair of a listing.
        constexpr uint32_t L(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
    } // namespace

    // The lui / addiu arithmetic of the listings against the generated addresses (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runWT96Addresses()
    {
        const int before = counters().failures;
        const unsigned d = GA2_DISC;
        const uint32_t table[]{L(0x2D, -0x1CF0), L(0x2F, -0x56F0), L(0x2D, -0x1F0), L(0x30, -0x75F0), L(0x2F, -0x4630)};
        const uint32_t str1[]{L(0x2E, 0x7F88), L(0x30, 0x5718), L(0x2F, -0x63D8), L(0x31, 0x3F80), L(0x30, 0x6BA8)};
        const uint32_t str2[]{L(0x2E, 0x7FB8), L(0x30, 0x5748), L(0x2F, -0x63A8), L(0x31, 0x3FB0), L(0x30, 0x6BD8)};
        const uint32_t flag[]{L(0x2D, -0x1BF0), L(0x2F, -0x55F0), L(0x2D, -0xF0), L(0x30, -0x74F0), L(0x2F, -0x4530)};
        const uint32_t hook1[]{L(0x2D, -0x1BF8), L(0x2F, -0x55F8), L(0x2D, -0xF8), L(0x30, -0x74F8), L(0x2F, -0x4538)};
        const uint32_t hook2[]{L(0x2D, -0x1BF4), L(0x2F, -0x55F4), L(0x2D, -0xF4), L(0x30, -0x74F4), L(0x2F, -0x4534)};
        const uint32_t msg1[]{L(0x2F, -0x7A90), L(0x30, 0x5D00), L(0x2F, -0x5DF0), L(0x31, 0x4568), L(0x30, 0x7190)};
        const uint32_t msg2[]{L(0x2F, -0x7A48), L(0x30, 0x5D48), L(0x2F, -0x5DA8), L(0x31, 0x45B0), L(0x30, 0x71D8)};
        const uint32_t consts[]{L(0x2E, -0x42F0), L(0x30, -0x7AE0), L(0x2E, -0x2770), L(0x30, 0x67A0), L(0x30, -0x69E0)};
        GA2T_CHECK(kData_Table_2ce310_t96 == table[d]);
        GA2T_CHECK(kData_Str_2e7f88_t96 == str1[d] && kData_Str_2e7fb8_t96 == str2[d]);
        GA2T_CHECK(kData_Word_2ce410_t96 == flag[d] && kData_Word_2ce408_t96 == hook1[d] && kData_Word_2ce40c_t96 == hook2[d]);
        GA2T_CHECK(kData_Str_2e8570_t96 == msg1[d] && kData_Str_2e85b8_t96 == msg2[d]);
        GA2T_CHECK(kData_Consts_2dbd10_t96 == consts[d]);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Ptr_2f7070_t96 == L(0x2F, 0x7070));
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96Addresses);

    // ------------------------------------------------------------------------------------------------------------- C00183
    int runWT96PathEntryFields()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t table = 0x00c10000u, names = 0x00c11000u, path = 0x00c12000u, out = 0x00c13000u;
        put32(kData_PathTableCount, 2u);
        put32(kData_PathTableBase, table);
        putStr96(names, "boot");
        putStr96(names + 0x10, "zz");
        const auto entry = [&](uint32_t i, uint32_t name, uint32_t w8, uint32_t wc, uint32_t w10, uint32_t w14) {
            const uint32_t a = table + 24u * i;
            put32(a, 2u);
            put32(a + 4, name);
            put32(a + 8, w8);
            put32(a + 0xc, wc);
            put32(a + 0x10, w10);
            put32(a + 0x14, w14);
        };
        entry(0, names, 0x80000008u, 0x1111000cu, 0x22220010u, 0x33330014u);
        entry(1, names + 0x10, 0x00000009u, 0xaaaa000cu, 0xbbbb0010u, 0xcccc0014u);
        const auto run = [&](const char *p, uint32_t first, uint32_t second) {
            putStr96(path, p);
            return Common_GetPathEntryFields_C00183(gptr<const char>(path), gptr<uint32_t>(first), gptr<uint32_t>(second));
        };
        // found: the words +0xc and +0x10 go to the two outputs, the word +8 is the result
        put32(out, 0x5a5a5a5au);
        put32(out + 4, 0x5a5a5a5au);
        put32(out + 8, 0x5a5a5a5au);
        GA2T_CHECK(run("boot", out, out + 4) == 0x80000008u);
        GA2T_CHECK(get32(out) == 0x1111000cu && get32(out + 4) == 0x22220010u && get32(out + 8) == 0x5a5a5a5au);
        GA2T_CHECK(run("zz", out + 4, out) == 0x00000009u);
        GA2T_CHECK(get32(out + 4) == 0xaaaa000cu && get32(out) == 0xbbbb0010u);
        // not found: 0, nothing written
        put32(out, 0x12345678u);
        put32(out + 4, 0x9abcdef0u);
        GA2T_CHECK(run("none", out, out + 4) == 0u);
        GA2T_CHECK(get32(out) == 0x12345678u && get32(out + 4) == 0x9abcdef0u);
        // both outputs the same word: the second store wins
        GA2T_CHECK(run("boot", out, out) == 0x80000008u);
        GA2T_CHECK(get32(out) == 0x22220010u);
        // the word +8 is loaded after both stores: an output on it changes the result (second output = entry + 8 gets +0x10)
        entry(0, names, 0x80000008u, 0x1111000cu, 0x22220010u, 0x33330014u);
        GA2T_CHECK(run("boot", out, table + 8u) == 0x22220010u);
        GA2T_CHECK(get32(out) == 0x1111000cu && get32(table + 8u) == 0x22220010u);
        // the first output on the entry's +0x10 word: the second load sees the store (+0xc value goes to +0x10, then is copied)
        entry(0, names, 0x80000008u, 0x1111000cu, 0x22220010u, 0x33330014u);
        GA2T_CHECK(run("boot", table + 0x10u, out) == 0x80000008u);
        GA2T_CHECK(get32(out) == 0x1111000cu && get32(table + 0x10u) == 0x1111000cu);
        // an empty table
        put32(kData_PathTableBase, 0u);
        put32(out, 0x77777777u);
        GA2T_CHECK(run("boot", out, out + 4) == 0u && get32(out) == 0x77777777u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96PathEntryFields);

    // ------------------------------------------------------------------------------------------------------------- C00246
    int runWT96ReleaseThreeAndMaybeFree()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kFilled = 0x00c20000u;
        for (const uint64_t flags : {0ull, 1ull, 2ull, 3ull, 0x80000001ull, 0xfffffffeull, 0x100000000ull, 0x100000001ull, 0xffffffffffffffffull})
            for (unsigned mask = 0; mask < 2; ++mask)
            {
                const auto build = [&](uint32_t &self) {
                    env.reseed();
                    self = allocate57(0x40u).addr;
                    std::memset(mem(self), 0x33, 0x40);
                    uint32_t b[3] = {0, 0, 0};
                    if (mask)
                        for (unsigned k = 0; k < 3; ++k)
                            b[k] = allocate57(0x40u + 0x30u * k).addr;
                    put32(self + 4, b[0]);
                    put32(self + 8, b[1]);
                    put32(self + 0xc, b[2]);
                };
                (void)kFilled;
                uint32_t self = 0;
                build(self);
                Common_ReleaseThreeBuffersAndMaybeFree_C00246(gptr<void>(self), flags);
                const std::vector<uint8_t> got = heapImage57();
                // the oracle: the callees run by hand
                uint32_t self2 = 0;
                build(self2);
                GA2T_CHECK(self2 == self);
                Common_ReleaseThreeBuffers_C00249(gptr<void>(self2));
                if ((flags & 1u) != 0u)
                    (void)C00060(gptr<void>(self2));
                GA2T_CHECK(got == heapImage57());
                if ((flags & 1u) == 0u)
                {
                    GA2T_CHECK(get32(self + 4) == 0u && get32(self) == 0x33333333u && get32(self + 0x10) == 0x33333333u);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96ReleaseThreeAndMaybeFree);

    // ------------------------------------------------------------------------------------------------------------- C00269
    namespace
    {
        // The double to float conversion of the program truncates toward zero.
        uint32_t truncBits96(double d)
        {
            float f = static_cast<float>(d);
            if (std::fabs(static_cast<double>(f)) > std::fabs(d))
                f = std::nextafterf(f, 0.0f);
            return fb96(f);
        }
    } // namespace

    int runWT96GetFloatFromEnumEntry()
    {
        const int before = counters().failures;
        Env57 env;
        strtodenv::seedTables();
        strtodenv::seedDivisionTables();
        constexpr uint32_t reent = 0x00900000u, pool = 0x00910000u;
        strtodenv::seedFreeLists(reent, pool);
        put32(kData_ReentVar, reent);
        constexpr uint32_t self = 0x00c80000u, data = 0x00c81000u, secs = 0x00c81100u, keys = 0x00c81200u, text = 0x00c82000u;
        constexpr uint32_t outId = 0x00c83000u, outKey = 0x00c83010u, emptyText = 0x00c83100u;
        put32(kData_EmptyStringVar, emptyText);
        putStr96(emptyText, "");
        const char *values[] = {"1.5", "-0.25", "0.1", "abc", "", "3e2", "16777217", nullptr, "7", "2.718281828459045235", "-1e-50"};
        constexpr uint32_t count = 11, section1First = 8;
        put32(data + 8, secs);
        put32(data + 0xc, keys);
        put32(data + 0x10, 2u);
        put32(data + 0x14, count);
        put32(secs + 0x8, 0u);
        put32(secs + 0xc + 0x8, section1First);
        for (uint32_t i = 0; i < count; ++i)
        {
            put32(keys + 0x14 * i + 4, 0x100u + i); // id
            put32(keys + 0x14 * i + 8, text + 0x100 * i); // key text
            putStr96(text + 0x100 * i, ("k" + std::to_string(i)).c_str());
            if (values[i])
            {
                putStr96(text + 0x100 * i + 0x40, values[i]);
                put32(keys + 0x14 * i + 0xc, text + 0x100 * i + 0x40);
            }
            else
                put32(keys + 0x14 * i + 0xc, 0u);
        }
        put32(self + 4, 2u);
        const uint32_t defs[] = {fb96(8.0f), 0x7fc00001u, 0x00000001u, 0x80000000u};
        for (uint32_t section = 0; section < 2; ++section)
        {
            put32(self + 8, section);
            put32(self + 0xc, data);
            const uint32_t first = section ? section1First : 0u;
            const uint32_t end = section ? count : section1First;
            for (uint32_t index = 0; index < end - first + 2u; ++index)
                for (const uint32_t defBits : defs)
                    for (int nulls = 0; nulls < 2; ++nulls)
                    {
                        put32(outId, 0xabababab);
                        put32(outKey, 0xcdcdcdcd);
                        const uint32_t key = first + index;
                        const R5900Context beforeCtx = env.ctx;
                        const float got = CIdxRead_GetFloatFromEnumEntry_C00269(
                            gptr<::ga2::types::CIdxRead>(self), static_cast<int32_t>(index), gptr<int32_t>(nulls ? 0u : outId),
                            gptr<gptr<const char>>(nulls ? 0u : outKey), bf96(defBits));
                        uint32_t want;
                        if (key < end && values[key])
                            want = truncBits96(std::strtod(values[key], nullptr));
                        else
                            want = defBits;
                        GA2T_CHECK(fb96(got) == want);
                        if (nulls)
                        {
                            GA2T_CHECK(get32(outId) == 0xabababab && get32(outKey) == 0xcdcdcdcd);
                        }
                        else if (key < end)
                        {
                            GA2T_CHECK(get32(outId) == 0x100u + key && get32(outKey) == text + 0x100 * key);
                        }
                        else
                        {
                            GA2T_CHECK(get32(outId) == 0xffffffffu && get32(outKey) == emptyText);
                        }
                        GA2T_CHECK(get(env.ctx, 29u) == get(beforeCtx, 29u));
                    }
        }
        // no section selected: nothing is read, the default comes back and the outputs stay
        put32(self + 4, 1u);
        put32(outId, 0xabababab);
        GA2T_CHECK(fb96(CIdxRead_GetFloatFromEnumEntry_C00269(gptr<::ga2::types::CIdxRead>(self), 0, gptr<int32_t>(outId), gptr<gptr<const char>>(outKey),
                                                              4.5f)) == fb96(4.5f));
        GA2T_CHECK(get32(outId) == 0xabababab);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96GetFloatFromEnumEntry);

    // ------------------------------------------------------------------------------------------------------------- C00756
    int runWT96WrapVector()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t vec = 0x00c30000u;
        struct Consts
        {
            float x, y, z, w;
        };
        const Consts sets[] = {{0.5f, 3.14159274f, 0.159154937f, 6.28318548f}, {0.0f, 0.0f, 1.0f, 1.0f}, {0.25f, -1.5f, 3.0f, 0.125f},
                               {-0.5f, 100.0f, 0.001f, -2.0f}};
        Rng rng(756);
        for (const Consts &c : sets)
            for (int iter = 0; iter < 60; ++iter)
            {
                env.reseed();
                const float cv[4] = {c.x, c.y, c.z, c.w};
                std::memcpy(mem(kData_Consts_2dbd10_t96), cv, 16);
                float v[4];
                for (float &lane : v)
                    lane = static_cast<float>(static_cast<int32_t>(rng.below(40001)) - 20000) / 64.0f;
                if (iter == 0)
                    v[0] = 3.0e9f, v[1] = -3.0e9f, v[2] = 2147483520.0f; // the conversion saturates
                std::memcpy(mem(vec), v, 16);
                const float oldW6 = bf96(0x61626364u), oldW7 = bf96(0x71727374u);
                env.ctx.vu0_vf[6] = _mm_set_ps(oldW6, 6.0f, 6.0f, 6.0f);
                env.ctx.vu0_vf[7] = _mm_set_ps(oldW7, 7.0f, 7.0f, 7.0f);
                Common_WrapVectorXYZ_C00756(gptr<void>(vec));
                float want[4], t[4], f[4];
                for (int k = 0; k < 3; ++k)
                {
                    const float s1 = v[k] + c.y;
                    const float s2 = s1 * c.z;
                    t[k] = s2 + c.x;
                    int32_t i;
                    if (t[k] >= 2147483648.0f)
                        i = 0x7fffffff;
                    else if (t[k] < -2147483648.0f)
                        i = static_cast<int32_t>(0x80000000u);
                    else
                        i = static_cast<int32_t>(t[k]);
                    const float fi = static_cast<float>(i);
                    const float r1 = fi - c.x;
                    f[k] = r1 * c.w;
                    want[k] = v[k] - f[k];
                }
                want[3] = v[3];
                for (int k = 0; k < 4; ++k)
                    GA2T_CHECK(get32(vec + 4 * k) == fb96(want[k]));
                float lanes[4];
                const auto lane = [&](unsigned n, unsigned k) {
                    _mm_storeu_ps(lanes, env.ctx.vu0_vf[n]);
                    return fb96(lanes[k]);
                };
                for (int k = 0; k < 4; ++k)
                {
                    GA2T_CHECK(lane(4, k) == fb96(cv[k]));
                    GA2T_CHECK(lane(5, k) == fb96(want[k]));
                }
                for (int k = 0; k < 3; ++k)
                {
                    GA2T_CHECK(lane(7, k) == fb96(t[k]));
                    GA2T_CHECK(lane(6, k) == fb96(f[k]));
                }
                GA2T_CHECK(lane(6, 3) == 0x61626364u && lane(7, 3) == 0x71727374u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96WrapVector);

    // ------------------------------------------------------------------------------------------------------------- C00772
    int runWT96ForwardIdentity()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t self = 0x00c40000u;
        std::memset(mem(self), 0xee, 0x100);
        const std::vector<uint8_t> original = snap96(self, 0x100);
        Common_ForwardInitIdentityMatrix_C00772(gptr<void>(self));
        // the identity in the first four quadwords, seven cleared words at +0x80 .. +0x98, the rest untouched
        for (uint32_t r = 0; r < 4; ++r)
            for (uint32_t k = 0; k < 4; ++k)
                GA2T_CHECK(get32(self + 0x10 * r + 4 * k) == (r == k ? 0x3f800000u : 0u));
        for (uint32_t o = 0x40; o < 0x80; o += 4)
            GA2T_CHECK(get32(self + o) == 0xeeeeeeeeu);
        for (uint32_t o = 0x80; o <= 0x98; o += 4)
            GA2T_CHECK(get32(self + o) == 0u);
        for (uint32_t o = 0x9c; o < 0x100; o += 4)
            GA2T_CHECK(get32(self + o) == 0xeeeeeeeeu);
        (void)original;
        GA2T_CHECK(get(env.ctx, 29u) == kStack57);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96ForwardIdentity);

    // ------------------------------------------------------------------------------------------------------------- C00877
    int runWT96SoundSourceSetter()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t self = 0x00c50000u;
        const uint32_t bits[5] = {0x3f800000u, 0xc0490fdbu, 0x7fc00001u, 0x00000001u, 0x80000000u}; // 1.0, -pi, a NaN, a denormal, -0
        const uint32_t flagWords[] = {0x00000000u, 0x00000001u, 0xfffffffeu, 0x5a5a5a5au, 0xffffffffu};
        const uint64_t flags[] = {0ull, 1ull, 2ull, 0x100000000ull, 0xffffffff00000000ull, 0x8000000000000000ull};
        for (const uint32_t word : flagWords)
            for (const uint64_t flag : flags)
            {
                std::memset(mem(self), 0xee, 0x100);
                put32(self + 0x14, word);
                CSpaceSoundSourceControlKeep2_vfn_7(gptr<void>(self), flag, bf96(bits[0]), bf96(bits[1]), bf96(bits[2]), bf96(bits[3]),
                                                    bf96(bits[4]));
                std::vector<uint32_t> want(0x100 / 4, 0xeeeeeeeeu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                for (uint32_t k = 0; k < 4; ++k)
                {
                    want[(0xA0 + 4 * k) / 4] = bits[k];
                    want[(0x70 + 4 * k) / 4] = bits[k];
                }
#else
                for (uint32_t k = 0; k < 5; ++k)
                {
                    want[(0xB0 + 4 * k) / 4] = bits[k];
                    want[(0x70 + 4 * k) / 4] = bits[k];
                }
#endif
                want[0x14 / 4] = flag != 0u ? (word | 1u) : (word & ~1u);
                for (uint32_t o = 0; o < 0x100; o += 4)
                    GA2T_CHECK(get32(self + o) == want[o / 4]);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96SoundSourceSetter);

    // ------------------------------------------------------------------------------------------------------------- C02532
    int runWT96LookupIntMapValue()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t self = 0x00c60000u, header = 0x00c61000u, nodes = 0x00c62000u;
        const auto node = [&](uint32_t i) { return nodes + 0x20u * i; };
        const auto setNode = [&](uint32_t i, int32_t key, uint32_t value, uint32_t left, uint32_t right) {
            put32(node(i) + 8, left);
            put32(node(i) + 0xc, right);
            put32(node(i) + 0x10, static_cast<uint32_t>(key));
            put32(node(i) + 0x14, value);
        };
        // keys: 10 (root), 5, -7 (left of 5), 20, 0x7fffffff (right of 20)
        setNode(0, 10, 0xa0a0a010u, node(1), node(3));
        setNode(1, 5, 0x80000005u, node(2), 0);
        setNode(2, -7, 0x0000f007u, 0, 0);
        setNode(3, 20, 0u, 0, node(4));
        setNode(4, 0x7fffffff, 0x12345678u, 0, 0);
        std::memset(mem(self), 0xdd, 0x200);
        put32(self + 0x160, 0u);
        put32(self + 0x164, header);
        put32(header + 4, node(0));
        const std::vector<uint8_t> selfImage = snap96(self, 0x200);
        struct Case
        {
            int32_t key;
            uint32_t want;
        };
        const Case cases[] = {{10, 0xa0a0a010u}, {5, 0x80000005u}, {-7, 0x0000f007u}, {20, 0u}, {0x7fffffff, 0x12345678u},
                              {11, 0u},          {-8, 0u},         {6, 0u},           {21, 0u},    {static_cast<int32_t>(0x80000000u), 0u}};
        for (const Case &c : cases)
        {
            const uint32_t got = Game_LookupIntMapValue_C02532(gptr<void>(self), c.key);
            GA2T_CHECK(got == c.want);
            GA2T_CHECK(snap96(self, 0x200) == selfImage);
            GA2T_CHECK(get(env.ctx, 29u) == kStack57);
        }
        // an empty tree finds nothing
        put32(header + 4, 0u);
        GA2T_CHECK(Game_LookupIntMapValue_C02532(gptr<void>(self), 10) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96LookupIntMapValue);

    // ------------------------------------------------------------------------------------------------------------- C02932
#if GA2_DISC_IS(EIGOU_1)
    int runWT96SeekStreamIfByteIsGameWord()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c70000u, inner = 0x00c71000u, block = 0x00c72000u, game = 0x00c73000u;
        const int8_t bytes[] = {-128, -1, 0, 1, 2, 126, 127};
        // the word the byte is compared with: the sign extended byte itself (equal), or a word that differs in one place
        for (const int8_t byte0 : bytes)
            for (int variant = 0; variant < 4; ++variant)
            {
                installArena();
                put32(kData_Ptr_2f7070_t96, game);
                uint32_t gameWord = static_cast<uint32_t>(static_cast<int32_t>(byte0));
                if (variant == 1)
                    gameWord += 1u;
                if (variant == 2)
                    gameWord = static_cast<uint32_t>(static_cast<uint8_t>(byte0)); // equal only for the non negative bytes
                if (variant == 3)
                    gameWord ^= 0x80000000u;
                put32(game + 0x5f8, gameWord);
                put32(self, inner);
                put32(inner + 4, 0x00900000u);
                put32(inner + 8, block);
                put32(inner + 0x10, 0x77u);
                mem(block)[2] = static_cast<uint8_t>(byte0);
                put32(block + 4, 0xfffffff0u); // table word 0: a negative offset
                const uint32_t result = Game_SeekStreamIfByteIsGameWord_C02932(gptr<void>(self));
                GA2T_CHECK(result == 0u);
                const bool equal = static_cast<int32_t>(byte0) == static_cast<int32_t>(gameWord);
                if (equal)
                {
                    GA2T_CHECK(get32(inner + 0x10) == 0u && get32(inner + 8) == 0x00900000u - 0x10u);
                }
                else
                {
                    GA2T_CHECK(get32(inner + 0x10) == 0x77u && get32(inner + 8) == block);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96SeekStreamIfByteIsGameWord);
#endif
    // ------------------------------------------------------------------------------------------------------------- sound diagnostics
    namespace
    {
        R5900Context &begin96()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            return c;
        }
        constexpr uint32_t kFormatTables96[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter96 = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit96 = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        std::vector<uint32_t> g_chars96;

        // The output callback of the formatter: records the character (a2) and returns 1.
        void captureEmit96(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars96.push_back(static_cast<uint32_t>(::t36test::get(*ctx, 6u)) & 0xffu);
            ::t36test::set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(::t36test::get(*ctx, 31u));
        }

        // The formatter's dispatch table of the t80 / t87 tests: the conversions the messages use.
        void seedFormatTable96()
        {
            const uint32_t base = kFormatTables96[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                ::t36test::put32(base + index * 4u, kFormatter96 + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    ::t36test::put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter96 + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        std::vector<uint32_t> expectChars(const std::vector<std::string> &messages)
        {
            std::vector<uint32_t> chars;
            for (const std::string &m : messages)
            {
                for (const char ch : m)
                    chars.push_back(static_cast<uint8_t>(ch));
                chars.push_back(0u);
            }
            return chars;
        }

        // Runs `body` with the formatter's output captured; `messages` are written to the given format string addresses first.
        template <typename Body>
        void withDiagnostics(Body body)
        {
            R5900Context &ctx = begin96();
            ::t36test::RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            auto &runtime = scope.runtime;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter96), oldEmit = previous(kEmit96), oldProbe = previous(kFormatter96 + 0x59cu);
            GA2T_CHECK(runtime.registerFunction(kFormatter96 + 0x59cu, &captureEmit96));
            GA2T_CHECK(runtime.registerFunction(kFormatter96, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit96, &captureEmit96));
            g_chars96.clear();
            seedFormatTable96();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ::t36test::set(ctx, reg, 0x4b5a690000000000ull + reg);
            ::t36test::set(ctx, 29u, 0x01fc0000u);
            ::t36test::set(ctx, 31u, 0x00401230u);
            ctx.pc = 0x00400100u; // not an entry: C++ calls
            std::memset(mem(0x01fc0000u - 0x400u), 0xa5, 0x800);
            body(ctx);
            GA2T_CHECK(::t36test::get(ctx, 29u) == 0x01fc0000u);
            GA2T_CHECK(runtime.registerFunction(kFormatter96, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit96, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter96 + 0x59cu, oldProbe));
        }
        void putString(uint32_t address, const char *text) { std::memcpy(mem(address), text, std::strlen(text) + 1u); }
    } // namespace
    // ------------------------------------------------------------------------------------------------------------- C04395
    int runWT96GetChannelSPUAddress()
    {
        const int before = counters().failures;
        const uint64_t channels[] = {0ull, 1ull, 2ull, 0x2full, 0x30ull, 0x31ull, 0xffull, 0xffffffffull, 0x100000000ull, 0x100000005ull,
                                     0xffffffff00000001ull, 0xffffffffffffffffull, 0x8000000000000000ull};
        for (const uint64_t channel : channels)
            withDiagnostics([&](R5900Context &) {
                putString(kData_Str_2e7f88_t96, "first msg");
                putString(kData_Str_2e7fb8_t96, "channel %d bad");
                for (uint32_t i = 0; i < 0x30; ++i)
                    put32(kData_Table_2ce310_t96 + 4 * i, i == 3 ? 0x80000001u : 0x00100000u + 0x40u * i);
                const uint32_t result = Common_SoundGetChannelSPUAddress_C04395(channel);
                if (channel < 0x30u)
                {
                    GA2T_CHECK(result == (channel == 3 ? 0x80000001u : 0x00100000u + 0x40u * static_cast<uint32_t>(channel)));
                    GA2T_CHECK(g_chars96.empty());
                }
                else
                {
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(g_chars96 == expectChars({"first msg", "channel " + std::to_string(static_cast<int32_t>(channel)) + " bad"}));
                }
            });
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96GetChannelSPUAddress);

    // ------------------------------------------------------------------------------------------------------------- C04404
    int runWT96SetMemHooks()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t flag;
            uint32_t allocate, release;
        };
        const Case cases[] = {{0u, 0x00123450u, 0x00678900u}, {0u, 0xffffffffu, 0x80000000u}, {0u, 0u, 0u}, {1u, 0x1111u, 0x2222u},
                              {0x80000000u, 0x3333u, 0x4444u}, {0x100u, 0xa5a5a5a5u, 0x5a5a5a5au}};
        for (const Case &c : cases)
            withDiagnostics([&](R5900Context &) {
                putString(kData_Str_2e8570_t96, "hooks bang");
                putString(kData_Str_2e85b8_t96, "allocated memory");
                put32(kData_Word_2ce410_t96, c.flag);
                put32(kData_Word_2ce408_t96, 0xdeadbeefu);
                put32(kData_Word_2ce40c_t96, 0xcafef00du);
                const int32_t result = Common_SoundSetMemHooks_C04404(c.allocate, c.release);
                if (c.flag == 0u)
                {
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(get32(kData_Word_2ce408_t96) == c.allocate && get32(kData_Word_2ce40c_t96) == c.release);
                    GA2T_CHECK(g_chars96.empty());
                }
                else
                {
                    GA2T_CHECK(result == -1);
                    GA2T_CHECK(get32(kData_Word_2ce408_t96) == 0xdeadbeefu && get32(kData_Word_2ce40c_t96) == 0xcafef00du);
                    GA2T_CHECK(g_chars96 == expectChars({"hooks bang", "allocated memory"}));
                }
                GA2T_CHECK(get32(kData_Word_2ce410_t96) == c.flag);
            });
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT96SetMemHooks);
} // namespace tests
GA2_END_DISC_NS
