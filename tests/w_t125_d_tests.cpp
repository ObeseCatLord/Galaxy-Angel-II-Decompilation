// t125 part D: the camera / blend family around C02748: C02746 and C02747 (every disc), C02728 (mugen-1, eigou-1, eigou-2) and
// C07167 (zettai, mugen-2). Holder entries and vtables are built in synthetic guest memory, the vtable calls go to stubs, and the
// expected floats and vectors are written out from the listings with host single precision operations in the listing's order.
// The per-disc offsets below are read from each disc's listing, separately from the sources.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;
        constexpr uint32_t kMgr = 0x00930000u, kEntry = 0x00931000u, kObjA = 0x00932000u, kBlk2 = 0x00933000u, kVt = 0x00934000u,
                           kRec = 0x00935000u, kBlock = 0x00936000u, kSrc = 0x00937000u, kFloatPtr = 0x00938000u, kVecBlk = 0x00939000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kIdx = 0x544u, kObj = 0x624u, kBlk = 0x2fcu, kFlagW = 0x1d0u, kFlag = 0xad0u, kTbl = 0x174u, kSet = 0x44cu;
        constexpr uint32_t kFloatA = 0xae0u, kVec = 0x180u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdx = 0x5fcu, kObj = 0x764u, kBlk = 0x360u, kFlagW = 0x208u, kFlag = 0xda0u, kTbl = 0x178u, kSet = 0x4f4u;
        constexpr uint32_t kFloatA = 0xdb0u, kVec = 0x190u;
#else // mugen-1, eigou-2
        constexpr uint32_t kIdx = 0x554u, kObj = 0x684u, kBlk = 0x340u, kFlagW = 0x204u, kFlag = 0xca0u, kTbl = 0x178u, kSet = 0x454u;
        constexpr uint32_t kFloatA = 0xcb0u, kVec = 0x190u;
#endif
        constexpr uint32_t F(float f) { return __builtin_bit_cast(uint32_t, f); }
        void putF(uint32_t addr, float f) { put32(addr, F(f)); }
        float fOf(uint32_t bits) { return __builtin_bit_cast(float, bits); }
        using Quad = std::array<uint32_t, 4>;
        Quad quadAt(uint32_t addr) { return Quad{get32(addr), get32(addr + 4u), get32(addr + 8u), get32(addr + 12u)}; }
        void putQuad(uint32_t addr, const Quad &q)
        {
            for (unsigned i = 0; i < 4u; ++i)
                put32(addr + 4u * i, q[i]);
        }
        Quad laneBits(__m128 v)
        {
            Quad q;
            std::memcpy(q.data(), &v, 16);
            return q;
        }
        Quad toQuad(__m128i v) { return laneBits(_mm_castsi128_ps(v)); }
        bool eq(const Quad &a, const Quad &b) { return a == b; }

        // The manager object: the holder index word (+kIdx) and the table of entries at +kTbl.
        void buildManager(int32_t index)
        {
            put32(kData_Ptr_Manager_2cca6c_t125, kMgr);
            put32(kMgr + kIdx, static_cast<uint32_t>(index));
            put32(kMgr + kTbl + static_cast<uint32_t>(index) * 4u, kEntry);
            put32(kMgr + kSet, 0x1234u);
        }
        // The entry's object (+kObj) with its vtable at kVt: slot `slot` (adjust, stub 0) and slot 0x78 (adjust, stub 1).
        void buildObject(uint32_t slot, int16_t adjust)
        {
            put32(kEntry + kObj, kObjA);
            put32(kObjA, kVt);
            put16(kVt + slot, static_cast<uint16_t>(adjust));
            put32(kVt + slot + 4u, stubAddress(0));
            put16(kVt + 0x78u, 0x10u);
            put32(kVt + 0x7cu, stubAddress(1));
            put32(kVt + 0x74u, 0xdeadbeefu); // decoys
            put32(kVt + slot + 8u, 0xdeadbeefu);
        }
        void prepareVu(Env &env)
        {
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.vu0_q = 1.0f;
            for (unsigned i = 4; i < 10; ++i)
                env.ctx.vu0_vf[i] = _mm_castsi128_ps(_mm_set1_epi32(0x0badf00d));
            env.ctx.vu0_acc = _mm_castsi128_ps(_mm_set1_epi32(0x0badbeef));
        }
    }

    // C02746: copies +0x160 to +0x180, +0x15c to +0x1b0, takes a float from the object's vtable slot 0xa8 record (* 1.8), scales the
    // quadword Game_CopyQuadFromObjectVfn_C02177 wrote at +0x190 by -10 (VU0) and clears a holder word when a block word is <= 0.
    int runW125SnapshotBlendStart()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (int32_t index : {5, -2, 0})
                for (uint32_t flagWord : {1u, 0u, 0xffffffffu, 0x80000000u, 0x7fffffffu, 0x80000001u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    prepareVu(env);
                    buildManager(index);
                    buildObject(0xa8u, 0x20);
                    put32(kEntry + kBlk, kBlk2);
                    put32(kBlk2 + kFlagW, flagWord);
                    put32(kEntry + kFlag, 0x77777777u);
                    put32(kRec + 0x20u, kBlock);
                    putF(kBlock + 0x24u, 2.5f);
                    putQuad(kSrc + 0x10u, {F(1.0f), F(-2.0f), F(3.5f), F(4.25f)});
                    putQuad(kSelf + 0x160u, {0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u});
                    put32(kSelf + 0x15cu, 0x7fa00001u);
                    putQuad(kSelf + 0x180u, {1u, 2u, 3u, 4u});
                    put32(kSelf + 0x1b4u, 0xaaaaaaaau);
                    stubs().results[0] = {kRec};
                    stubs().results[1] = {kSrc};
                    (void)invoke<&Game_SnapshotBlendStart_C02746>(env, guest, kAddr_Game_SnapshotBlendStart_C02746, gptr<void>(kSelf));
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == 2u);
                    if (seen.size() == 2u)
                    {
                        GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kObjA + 0x20u) && seen[0].a1 == sx(kObjA));
                        GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == pattern(18u) && seen[0].frame[3] == kReturn);
                        GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == sx(kObjA + 0x10u));
                    }
                    GA2T_CHECK(quadAt(kSelf + 0x180u) == (Quad{0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u}));
                    GA2T_CHECK(get32(kSelf + 0x1b0u) == 0x7fa00001u);
                    GA2T_CHECK(get32(kSelf + 0x1b4u) == F(2.5f * fOf(0x3fe66666u)));
                    const Quad scaled{F(-10.0f * 1.0f), F(-10.0f * -2.0f), F(-10.0f * 3.5f), F(-10.0f * 4.25f)};
                    GA2T_CHECK(quadAt(kSelf + 0x190u) == scaled);
                    const bool cleared = static_cast<int32_t>(flagWord) <= 0;
                    GA2T_CHECK(get32(kEntry + kFlag) == (cleared ? 0u : 0x77777777u));
                    // vf4 is the scaled quadword, vf5 holds -10.0 in x (mfc1 / qmtc2: sign extended word, then the old upper half of t9)
                    GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[4])) == scaled);
                    const Quad vf5{0xc1200000u, 0xffffffffu, 0x33333333u, 0x44444444u};
                    GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[5])) == vf5);
                    GA2T_CHECK(get(env.ctx, 25u) == sx(0xc1200000u) && high(env.ctx, 25u) == 0x4444444433333333ull);
                    GA2T_CHECK(env.preserved());
                    if (guest)
                        GA2T_CHECK(env.ctx.pc == kReturn);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125SnapshotBlendStart);

    namespace
    {
        float g_tAfter;
        bool g_changeT;
        void changeT(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_changeT)
                putF(kSelf + 0x1b8u, g_tAfter);
        }
    }

    // C02747: blends toward the holder entry by t = the float at +0x1b8 (read again after the vtable call).
    int runW125BlendCgStepToward()
    {
        const int before = counters().failures;
        struct Case
        {
            float t;
            bool change;
            float tAfter;
        };
        const Case cases[] = {{0.25f, false, 0.0f}, {0.5f, false, 0.0f}, {0.75f, false, 0.0f}, {1.0f, false, 0.0f}, {1.5f, false, 0.0f},
                              {-0.5f, false, 0.0f}, {0.75f, true, 1.25f}, {0.5f, true, -0.25f}, {0.25f, true, 2.0f},
                              {__builtin_bit_cast(float, 0x7fc00000u), false, 0.0f}, {-0.0f, false, 0.0f}};
        for (bool guest : {true, false})
            for (int32_t index : {3, -1})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    prepareVu(env);
                    g_changeT = c.change;
                    g_tAfter = c.tAfter;
                    stubs().effect = &changeT;
                    const uint64_t t9high = high(env.ctx, 25u);
                    buildManager(index);
                    buildObject(0x68u, -0x8);
                    put32(kEntry + kBlk, kVecBlk);
                    putF(kEntry + kFloatA, 2.0f);
                    putF(kEntry + kFloatA + 4u, -3.0f);
                    putQuad(kVecBlk + kVec, {F(5.0f), F(10.0f), F(15.0f), F(20.0f)});
                    putQuad(kSelf + 0x180u, {F(1.0f), F(2.0f), F(3.0f), F(4.0f)});
                    putF(kSelf + 0x1b0u, 6.0f);
                    putF(kSelf + 0x1b8u, c.t);
                    put32(kSelf + 0x150u, 0xaaaaaaaau);
                    put32(kSelf + 0x154u, 0xaaaaaaaau);
                    put32(kSelf + 0x15cu, 0xaaaaaaaau);
                    put32(kFloatPtr, 0xdeadbeefu);
                    stubs().results[0] = {kFloatPtr};
                    (void)invoke<&Game_BlendCgStepToward_C02747>(env, guest, kAddr_Game_BlendCgStepToward_C02747, gptr<void>(kSelf));
                    const auto &seen = stubs().seen;
                    const bool jump = 0.5f <= c.t; // c.le.s f20, f6
                    GA2T_CHECK(seen.size() == (jump ? 1u : 0u));
                    float t = c.t;
                    if (jump && seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(kObjA - 0x8u) && seen[0].a1 == sx(kObjA));
                        GA2T_CHECK(seen[0].f20 == F(0.5f)); // 0.5 is kept in f20 across the call
                        GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == pattern(18u) &&
                                   seen[0].frame[3] == kReturn && static_cast<uint32_t>(seen[0].frame[4]) == 0x3f000000u + 20u);
                        if (c.change)
                            t = c.tAfter;
                        // 1 - 2 * (t - 0.5), t read again after the call
                        const float half = t - 0.5f;
                        GA2T_CHECK(get32(kFloatPtr) == F(1.0f - (half + half)));
                    }
                    else
                        GA2T_CHECK(get32(kFloatPtr) == 0xdeadbeefu);
                    const float oneMinus = 1.0f - t;
                    const float tz = t * 0.0f;
                    GA2T_CHECK(get32(kSelf + 0x150u) == F(oneMinus * 2.0f + tz));
                    GA2T_CHECK(get32(kSelf + 0x15cu) == F(oneMinus * 6.0f + tz));
                    GA2T_CHECK(get32(kSelf + 0x154u) == F(oneMinus * -3.0f + tz));
                    const float from[3] = {1.0f, 2.0f, 3.0f}, to[3] = {5.0f, 10.0f, 15.0f};
                    Quad expect{};
                    for (unsigned l = 0; l < 3u; ++l)
                        expect[l] = F(from[l] + (to[l] - from[l]) * t);
                    expect[3] = F(4.0f); // w untouched (xyz only)
                    GA2T_CHECK(quadAt(kSelf + 0x160u) == expect);
                    GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[4])) == expect);
                    Quad vf6{F(t) , static_cast<uint32_t>(static_cast<int32_t>(F(t)) < 0 ? 0xffffffffu : 0u), static_cast<uint32_t>(t9high), static_cast<uint32_t>(t9high >> 32)};
                    GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[6])) == vf6);
                    const bool setWord = 1.0f <= t;
                    GA2T_CHECK(get32(kMgr + kSet) == (setWord ? 2u : 0x1234u));
                    GA2T_CHECK(env.preserved());
                    if (guest)
                        GA2T_CHECK(env.ctx.pc == kReturn);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW125BlendCgStepToward);

    // C02728 (mugen-1, eigou-1, eigou-2): the entry matrix times (0, -f, -2f, 0), plus the entry position.
    int runW125BuildEntryVectors()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return 0; // the function has no code on these discs
#else
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x14u, kObject = 0x764u, kMatrix = 0x870u;
        GA2T_CHECK(kData_Ptr_C02728_t125 == 0x2F0000u + 0x7B88u);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kState = 0xau, kObject = 0x684u, kMatrix = 0x780u;
        GA2T_CHECK(kData_Ptr_C02728_t125 == 0x2F0000u - 0x6528u);
#else
        constexpr uint32_t kState = 0xau, kObject = 0x684u, kMatrix = 0x780u;
        GA2T_CHECK(kData_Ptr_C02728_t125 == 0x2F0000u - 0x5478u);
#endif
        constexpr uint32_t kOut = 0x00950000u;
        struct Case
        {
            bool present;
            uint32_t state;
            float f;
        };
        const Case cases[] = {{false, 0, 0.0f}, {true, kState, 3.0f}, {true, kState, -1.5f}, {true, kState - 1u, 2.0f}, {true, kState + 1u, 0.25f},
                              {true, 0xau + 0x14u - kState, 1.0f}, {true, kState, 0.0f}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                prepareVu(env);
                put32(kData_Ptr_C02728_t125, c.present ? kEntry : 0u);
                put32(kEntry + 0x16cu, c.state);
                put32(kEntry + kObject, kObjA);
                putF(kObjA + 0x30u, c.f);        // the direct form
                put32(kObjA, kVt);                // the vtable form (slot 0xa8 -> stub 0 -> record -> block -> float)
                put16(kVt + 0xa8u, 0x18u);
                put32(kVt + 0xacu, stubAddress(0));
                put32(kRec + 0x20u, kBlock);
                putF(kBlock + 0x24u, c.f);
                const Quad rows[4] = {{F(1.0f), F(2.0f), F(3.0f), F(4.0f)}, {F(0.5f), F(-1.5f), F(2.5f), F(8.0f)},
                                      {F(-3.0f), F(0.25f), F(7.0f), F(-2.0f)}, {F(10.0f), F(20.0f), F(30.0f), F(40.0f)}};
                for (unsigned r = 0; r < 4u; ++r)
                    putQuad(kEntry + kMatrix + 0x10u * r, rows[r]);
                const Quad pos{F(100.0f), F(-200.0f), F(300.0f), F(0.5f)};
                putQuad(kEntry + 0x190u, pos);
                for (uint32_t off = 0; off < 0x200u; off += 4u)
                    put32(kOut + off, 0xcccc0000u + off);
                stubs().results[0] = {kRec};
                (void)invoke<&Game_BuildEntryVectors_C02728>(env, guest, kAddr_Game_BuildEntryVectors_C02728, gptr<void>(kOut));
                const auto &seen = stubs().seen;
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) && get64(kStack - 0x10u) == kReturn); // 0x50, 0x58, 0x60 of 0x70
                if (!c.present)
                {
                    GA2T_CHECK(seen.empty());
                    for (uint32_t off = 0; off < 0x200u; off += 4u)
                        GA2T_CHECK(get32(kOut + off) == 0xcccc0000u + off);
                    continue;
                }
                const bool direct = c.state == kState;
                GA2T_CHECK(seen.size() == (direct ? 0u : 1u));
                if (!direct && seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kObjA + 0x18u) && seen[0].a1 == sx(kObjA));
                    GA2T_CHECK(seen[0].sp == kStack - 0x70u - kCalloutGap);
                }
                const float n = -c.f;
                const float v[4] = {0.0f, n, n + n, 0.0f};
                Quad sum{}, product{};
                for (unsigned l = 0; l < 4u; ++l)
                {
                    float acc = fOf(rows[0][l]) * v[0];
                    acc = acc + fOf(rows[1][l]) * v[1];
                    acc = acc + fOf(rows[2][l]) * v[2];
                    const float result = acc + fOf(rows[3][l]) * v[3];
                    product[l] = F(result);
                    sum[l] = F(result + fOf(pos[l]));
                }
                GA2T_CHECK(quadAt(kOut) == sum);
                GA2T_CHECK(get32(kOut + 0x1b0u) == rows[1][0] && get32(kOut + 0x1b4u) == rows[1][1] && get32(kOut + 0x1b8u) == rows[1][2]);
                GA2T_CHECK(get32(kOut + 0x1bcu) == 0u);
                GA2T_CHECK(quadAt(kOut + 0x1c0u) == pos);
                for (uint32_t off = 0x10u; off < 0x1b0u; off += 4u)
                    GA2T_CHECK(get32(kOut + off) == 0xcccc0000u + off); // nothing else of the object is written
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[4])) == sum);
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[5])) == pos);
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[6])) == rows[2] && toQuad(_mm_castps_si128(env.ctx.vu0_vf[7])) == rows[3]);
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[8])) == (Quad{0u, F(n), F(n + n), 0u}));
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_vf[9])) == product);
                GA2T_CHECK(toQuad(_mm_castps_si128(env.ctx.vu0_acc)) == (Quad{F(fOf(rows[0][0]) * v[0] + fOf(rows[1][0]) * v[1] + fOf(rows[2][0]) * v[2]),
                                                                              F(fOf(rows[0][1]) * v[0] + fOf(rows[1][1]) * v[1] + fOf(rows[2][1]) * v[2]),
                                                                              F(fOf(rows[0][2]) * v[0] + fOf(rows[1][2]) * v[1] + fOf(rows[2][2]) * v[2]),
                                                                              F(fOf(rows[0][3]) * v[0] + fOf(rows[1][3]) * v[1] + fOf(rows[2][3]) * v[2])}));
                GA2T_CHECK(toQuad(env.ctx.r[25]) == pos); // lq t9
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
#endif
    }
    GA2T_REGISTER(runW125BuildEntryVectors);

    // C07167 (zettai, mugen-2): places the object from the holder entry of the word +0x160 (null entries are not guarded).
    int runW125PlaceFromHolderEntry()
    {
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        return 0; // the function has no code on these discs
#else
        const int before = counters().failures;
        struct Case
        {
            int32_t index;
            bool nullEntry;
        };
        const Case cases[] = {{4, false}, {0, false}, {0x7fffffff, true}, {-1, false}, {INT32_MIN, false}, {2, true}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                prepareVu(env);
                put32(kData_Ptr_Manager_2cca6c_t125, kMgr);
                const uint32_t entryAddress = c.nullEntry ? 0u : kEntry;
                if (c.index >= 0)
                    put32(kMgr + 0x174u + static_cast<uint32_t>(c.index) * 4u, entryAddress);
                put32(kSelf + 0x160u, static_cast<uint32_t>(c.index));
                // the entry (or the low memory the null entry reads): floats at +0x180, the matrix at +0x710, the object at +0x624
                const uint32_t base = entryAddress;
                putQuad(base + 0x180u, {F(10.0f), F(-20.0f), F(30.0f), F(1.0f)});
                const Quad rows[4] = {{F(1.0f), F(0.0f), F(0.0f), F(0.0f)}, {F(0.0f), F(2.0f), F(0.0f), F(0.0f)},
                                      {F(0.0f), F(0.0f), F(4.0f), F(0.0f)}, {F(0.5f), F(0.25f), F(0.125f), F(1.0f)}};
                for (unsigned r = 0; r < 4u; ++r)
                    putQuad(base + 0x710u + 0x10u * r, rows[r]);
                put32(base + 0x624u, kObjA);
                put32(kObjA, kVt);
                put16(kVt + 0x78u, 0x10u);
                put32(kVt + 0x7cu, stubAddress(0));
                putQuad(kSrc + 0x10u, {F(0.0f), F(1.0f), F(0.0f), F(0.0f)});
                putQuad(kSelf + 0x170u, {F(1.5f), F(-2.0f), F(3.0f), F(1.0f)});
                putQuad(kSelf + 0x20u, {0xabababu, 0xabababu, 0xabababu, 0xabababu});
                for (uint32_t off = 0; off < 0x20u; off += 4u)
                    put32(kSelf + off, 0xeeeeee00u + off);
                put32(kSelf + 0x150u, 0xaaaaaaaau);
                put32(kSelf + 0x154u, 0xaaaaaaaau);
                put32(kSelf + 0x158u, 0xaaaaaaaau);
                put32(kSelf + 0x15cu, 0xaaaaaaaau);
                stubs().results[0] = {kSrc};
                (void)invoke<&Game_PlaceFromHolderEntry_C07167>(env, guest, kAddr_Game_PlaceFromHolderEntry_C07167, gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) && get64(kStack - 0x10u) == pattern(18u) &&
                           get64(kStack - 0x08u) == kReturn); // sd s0 0x20, s1 0x28, s2 0x30, ra 0x38 of 0x40
                if (c.index < 0)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(kSelf + 0x150u) == 0xaaaaaaaau && get32(kSelf) == 0xeeeeee00u);
                    GA2T_CHECK(env.preserved());
                    continue;
                }
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                    GA2T_CHECK(seen[0].a0 == sx(kObjA + 0x10u));
                // the floats +0x150.. : the entry's +0x180 floats, zero for a null entry; 1.0 at +0x15c
                if (c.nullEntry)
                    GA2T_CHECK(get32(kSelf + 0x150u) == 0u && get32(kSelf + 0x154u) == 0u && get32(kSelf + 0x158u) == 0u);
                else
                    GA2T_CHECK(get32(kSelf + 0x150u) == F(10.0f) && get32(kSelf + 0x154u) == F(-20.0f) && get32(kSelf + 0x158u) == F(30.0f));
                GA2T_CHECK(get32(kSelf + 0x15cu) == F(1.0f));
                // position = (+0x150..) + matrix * (1.5, -2, 3, 1): x = 1.5*1 + 0.5, y = -2*2 + 0.25, z = 3*4 + 0.125
                const float px = c.nullEntry ? 0.0f : 10.0f, py = c.nullEntry ? 0.0f : -20.0f, pz = c.nullEntry ? 0.0f : 30.0f;
                float ax = 1.5f * 1.0f;
                ax = ax + -2.0f * 0.0f;
                ax = ax + 3.0f * 0.0f;
                ax = ax + 1.0f * 0.5f;
                float ay = 1.5f * 0.0f;
                ay = ay + -2.0f * 2.0f;
                ay = ay + 3.0f * 0.0f;
                ay = ay + 1.0f * 0.25f;
                float az = 1.5f * 0.0f;
                az = az + -2.0f * 0.0f;
                az = az + 3.0f * 4.0f;
                az = az + 1.0f * 0.125f;
                GA2T_CHECK(get32(kSelf + 0u) == F(px + ax) && get32(kSelf + 4u) == F(py + ay) && get32(kSelf + 8u) == F(pz + az));
                GA2T_CHECK(get32(kSelf + 0xcu) == 0xeeeeee0cu); // w untouched
                // the look-at matrix: Common_LookAtMatrix_C00076 on the same arguments (eye = self, target = entry + 0x180 or 0x180, up =
                // the quadword the vtable copy wrote at frame + 0x10, which is still in the dead stack, here (0, 1, 0, 0))
                std::array<uint32_t, 16> actual{}, model{};
                for (unsigned i = 0; i < 16u; ++i)
                    actual[i] = get32(kSelf + 0x20u + 4u * i);
                GA2T_CHECK(quadAt(kStack - 0x30u) == (Quad{F(0.0f), F(1.0f), F(0.0f), F(0.0f)}));
                for (unsigned i = 0; i < 16u; ++i)
                    put32(kSelf + 0x20u + 4u * i, 0xabababu);
                {
                    ::ga2::GuestFrame frame(0x40u);
                    Common_LookAtMatrix_C00076(gptr<void>(kSelf + 0x20u), gptr<const void>(kSelf),
                                               gptr<const void>(c.nullEntry ? 0x180u : kEntry + 0x180u), gptr<const void>(kStack - 0x30u));
                }
                for (unsigned i = 0; i < 16u; ++i)
                    model[i] = get32(kSelf + 0x20u + 4u * i);
                GA2T_CHECK(actual == model);
                bool changed = false;
                for (unsigned i = 0; i < 16u; ++i)
                    changed = changed || actual[i] != 0xabababu;
                GA2T_CHECK(changed);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
#endif
    }
    GA2T_REGISTER(runW125PlaceFromHolderEntry);
}
GA2_END_DISC_NS
