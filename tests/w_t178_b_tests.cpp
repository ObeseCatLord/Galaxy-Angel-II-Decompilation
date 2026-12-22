// t178: art-free tests of the record release, the object placement, the state step and the turning toward a target. The
// callees run for real on synthetic guest memory (virtual functions are stubs); expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t84.h"
#include "ga2/vu0.h"
#include "w_t178_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::t115test;

        struct CtxKeep178b
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxKeep178b() { ::ga2::g_env.ctx = old; }
        };
        void putF(uint32_t a, float f) { put32(a, floatBitsOf(f)); }
        float getF(uint32_t a) { return floatOf(get32(a)); }
        void identity178(uint32_t matrix)
        {
            std::memset(mem(matrix), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                putF(matrix + 0x14u * i, 1.0f);
        }
    }

    int runW178ReleaseRecords()
    {
        const int before = counters().failures;
        CtxKeep178b keep;
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x20000u, kName = 0x00930000u;
        constexpr uint32_t kOwnerHolder = 0x00900000u, kOwner = 0x00900100u, kHeader = 0x00900200u;
        constexpr uint32_t kObjects = 0x00940000u, kTables = 0x00941000u, kAnims = 0x00942000u, kAllocRecords = 0x00948000u;
        constexpr uint32_t kRenderHolder = 0x00950000u, kPool = 0x00960000u;
        // variant: 0 nothing, 1 everything, 2 sparse (entries 1 and 3, records 0 and 15, every third object)
        for (const bool guest : {true, false})
            for (const uint32_t variant : {0u, 1u, 2u})
                for (const uint32_t flags : {0u, 1u, 2u, 3u})
                {
                    std::vector<uint8_t> images[2];
                    std::vector<Seen> seen[2];
                    uint64_t results[2] = {};
                    for (int model = 0; model < 2; ++model)
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        seedHeap(kData_Heap_C00077, kBlock, kBlockSize);
                        put32(kName, 0u);
                        const auto alloc = [&](uint32_t bytes) {
                            const uint32_t p = C00022(gptr<void>(kData_Heap_C00077), bytes, 0x10u, gptr<const char>(kName),
                                                      gptr<const char>(kName), 1u).addr;
                            std::memset(mem(p), 0, bytes);
                            return p;
                        };
                        // the holder of C03690 names an owner with an empty tree
                        put32(kData_Ptr_2b6640_t122, kOwnerHolder);
                        put32(kOwnerHolder + 4u, kOwner);
                        put32(kOwner + 8u, kHeader);
                        put32(kHeader + 8u, kHeader);
                        put32(kHeader + 0xcu, kHeader);
                        // one node value in the render arrays shows that C03910 ran
                        put32(kData_Ptr_Holder_C03910, kRenderHolder);
                        put32(kData_Arr_Node_C03910, 0x00501230u);
                        for (uint32_t i = 0; i < 8u; ++i)
                            put32(kPool + 0x20u * i + 0x10u, i + 1u < 8u ? kPool + 0x20u * (i + 1u) : 0u);
                        put32(kData_Obj_NodePool_C00038 + 8u, kPool);
                        put32(kData_Obj_NodePool_C00038 + 0x10u, 8u);
                        put32(kData_Obj_NodePool_C00038 + 0x14u, 1u);

                        const uint32_t self = alloc(0x60u);
                        uint32_t entries[4] = {}, records[16] = {};
                        for (uint32_t i = 0; i < 4u; ++i)
                            if (variant == 1u || (variant == 2u && i % 2u == 1u))
                                put32(self + 4u + 4u * i, entries[i] = alloc(0x40u));
                        for (uint32_t i = 0; i < 16u; ++i)
                            if (variant == 1u || (variant == 2u && (i == 0u || i == 15u)))
                                put32(self + 0x18u + 4u * i, records[i] = alloc(0xc0u));
                        for (uint32_t i = 0; i < 16u; ++i)
                        {
                            if (records[i] == 0u)
                                continue;
                            for (uint32_t k = 0; k < 12u; ++k)
                            {
                                const uint32_t n = i * 12u + k;
                                const uint32_t object = kObjects + 0x10u * n, table = kTables + 0x10u * n;
                                const uint32_t anim = kAnims + 0x20u * n, record = kAllocRecords + 0x10u * n;
                                if (variant == 1u || k % 3u == 1u)
                                    put32(records[i] + 0x58u + 4u * k, object);
                                put32(object + 8u, table);
                                put16(table + 8u, static_cast<uint16_t>(static_cast<int16_t>(static_cast<int>(k % 5u) * 4 - 8)));
                                put32(table + 0xcu, stubAddress(0));
                                put32(records[i] + 0x88u + 4u * k, anim);
                                put32(anim + 0x10u, record);
                                put32(record, 0x00700000u + n);
                                put32(record + 8u, stubAddress(1));
                            }
                        }
                        // the virtual call of the first object replaces its animation: the new one is released
                        static uint32_t swapAt, swapTo;
                        swapAt = records[0] != 0u ? records[0] + 0x88u + 4u : 0u;
                        swapTo = kAnims + 0x20u * 1000u;
                        put32(swapTo + 0x10u, kAllocRecords);
                        stubs().effect = [](unsigned stub, R5900Context *ctx) {
                            if (stub == 0u && swapAt != 0u && get(*ctx, 6u) == kObjects + 0x10u)
                                put32(swapAt, swapTo);
                        };
                        env.prepare();
                        if (model == 0)
                        {
                            results[0] = invoke<&Game_ReleaseRenderRecords_C03916>(
                                env, guest, kAddr_Game_ReleaseRenderRecords_C03916, gptr<void>(self), flags);
                            GA2T_CHECK(!guest || env.preserved());
                            GA2T_CHECK(get(env.ctx, 29u) == kStack);
                            seen[0] = stubs().seen;
                            // what the walk must have called, in order
                            std::vector<std::vector<uint64_t>> want;
                            for (uint32_t i = 0; i < 16u; ++i)
                            {
                                if (records[i] == 0u)
                                    continue;
                                for (uint32_t k = 0; k < 12u; ++k)
                                {
                                    const uint32_t n = i * 12u + k;
                                    const uint32_t object = kObjects + 0x10u * n;
                                    if (variant == 1u || k % 3u == 1u)
                                        want.push_back({0u, object + static_cast<uint32_t>(static_cast<int>(k % 5u) * 4 - 8), 3u,
                                                        object});
                                    const uint32_t anim = (i == 0u && k == 1u) ? swapTo : kAnims + 0x20u * n;
                                    want.push_back({1u, (i == 0u && k == 1u) ? 0x00700000u : 0x00700000u + n, anim});
                                }
                            }
                            GA2T_CHECK(seen[0].size() == want.size());
                            for (size_t c = 0; c < want.size() && c < seen[0].size(); ++c)
                            {
                                const Seen &s = seen[0][c];
                                GA2T_CHECK(s.stub == want[c][0]);
                                GA2T_CHECK(static_cast<uint32_t>(s.a0) == want[c][1]);
                                GA2T_CHECK(static_cast<uint32_t>(s.a1) == want[c][2]);
                                GA2T_CHECK(want[c].size() < 4u || static_cast<uint32_t>(s.a2) == want[c][3]);
                            }
                            for (uint32_t i = 0; i < 4u; ++i)
                                GA2T_CHECK(entries[i] == 0u || get32(self + 4u + 4u * i) != entries[i]);
                            GA2T_CHECK(get32(kData_Arr_Node_C03910) == 0u);
                        }
                        else
                        {
                            // the same releases made directly, in the listing's order
                            for (uint32_t i = 0; i < 4u; ++i)
                                if (entries[i] != 0u)
                                {
                                    Game_RemoveTreeEntryAndMaybeFree_C03689(gptr<void>(entries[i]), 3u);
                                    put32(self + 4u + 4u * i, 0u);
                                }
                            for (uint32_t i = 0; i < 16u; ++i)
                                if (records[i] != 0u)
                                {
                                    (void)C00060(gptr<void>(records[i]));
                                    put32(self + 0x18u + 4u * i, 0u);
                                }
                            if (records[0] != 0u)
                                put32(records[0] + 0x88u + 4u, swapTo);
                            (void)Game_ReleaseRenderArrays_C03910();
                            results[1] = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                        }
                        images[model].assign(mem(kBlock), mem(kBlock) + kBlockSize);
                        images[model].insert(images[model].end(), mem(kData_Heap_C00077 - 0xa0u), mem(kData_Heap_C00077 + 0x60u));
                    }
                    GA2T_CHECK(results[0] == results[1]);
                    GA2T_CHECK(images[0] == images[1]);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178ReleaseRecords);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW178PlaceAndAim()
    {
        const int before = counters().failures;
        CtxKeep178b keep;
        constexpr uint32_t kSelf = 0x00900000u, kHolder = 0x00910000u, kFound = 0x00920000u, kSub = 0x00930000u;
        constexpr uint32_t kSubTable = 0x00931000u, kUpSource = 0x00932000u, kModel = 0x00940000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMatrix = 0x870u, kSubAt = 0x764u;
#else
        constexpr uint32_t kMatrix = 0x780u, kSubAt = 0x684u;
#endif
        for (const bool guest : {true, false})
            for (const int32_t index : {-1, 0, 3})
                for (const bool present : {true, false})
                    for (const int32_t steps : {0, -2, 1})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        put32(kData_Ptr_Holder_C02941, kHolder);
                        const uint32_t found = present ? kFound : 0u;
                        put32(kHolder + 0x178u + 4u * static_cast<uint32_t>(index < 0 ? 0 : index), found);
                        // the matrix (columns) and the position of the found object, or of low memory
                        const float m[4][4] = {{0.5f, 2.0f, 0.0f, 0.0f}, {0.0f, 0.25f, 3.0f, 0.0f},
                                               {4.0f, 0.0f, 0.5f, 0.0f}, {10.0f, 20.0f, 30.0f, 1.0f}};
                        for (uint32_t c = 0; c < 4u; ++c)
                            for (uint32_t r = 0; r < 4u; ++r)
                                putF(found + kMatrix + 0x10u * c + 4u * r, m[c][r]);
                        putF(found + 0x190u, 7.0f);
                        putF(found + 0x194u, -3.0f);
                        putF(found + 0x198u, 11.0f);
                        put32(found + kSubAt, kSub);
                        put32(kSub, kSubTable);
                        put16(kSubTable + 0x78u, static_cast<uint16_t>(0x20));
                        put32(kSubTable + 0x7cu, stubAddress(0));
                        stubs().results[0] = {kUpSource};
                        const float up[4] = {0.0f, 1.0f, 0.25f, 0.0f};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kUpSource + 0x10u + 4u * i, up[i]);

                        put32(kSelf + 0x160u, static_cast<uint32_t>(index));
                        putF(kSelf + 0xcu, 9.0f);
                        float offset[4] = {1.5f, -2.0f, 0.75f, 1.0f};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kSelf + 0x170u + 4u * i, offset[i]);
                        put32(kSelf + 0x1a0u, static_cast<uint32_t>(steps));
                        if (steps > 0)
                        {
                            // the last step: t = 0, so radius / yaw / pitch are the end values (2.5, 0, 0)
                            put64(kData_Dbl_AngleScale_C02940_t166, 0x400921fb54442d18ull);
                            put64(kData_Dbl_AngleDivisor_C02940_t166, 0x4066800000000000ull);
                            putF(kSelf + 0x180u, 100.0f);
                            putF(kSelf + 0x190u, 2.5f);
                            offset[0] = 2.5f;
                            offset[1] = 0.0f;
                            offset[2] = 0.0f;
                        }
                        const std::vector<uint8_t> untouched(mem(kSelf), mem(kSelf) + 0x200u);
                        env.prepare();
                        (void)invoke<&Game_PlaceAndAimAtObject_C02941>(env, guest, kAddr_Game_PlaceAndAimAtObject_C02941,
                                                                       gptr<void>(kSelf));
                        GA2T_CHECK(!guest || env.preserved());
                        GA2T_CHECK(get(env.ctx, 29u) == kStack);
                        if (index < 0)
                        {
                            GA2T_CHECK(std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x200u) == untouched);
                            GA2T_CHECK(stubs().seen.empty());
                            continue;
                        }
                        GA2T_CHECK(stubs().seen.size() == 1u &&
                                   static_cast<uint32_t>(stubs().seen[0].a0) == kSub + 0x20u);
                        const float base[3] = {present ? 7.0f : 0.0f, present ? -3.0f : 0.0f, present ? 11.0f : 0.0f};
                        GA2T_CHECK(getF(kSelf + 0x150u) == base[0] && getF(kSelf + 0x154u) == base[1] &&
                                   getF(kSelf + 0x158u) == base[2] && getF(kSelf + 0x15cu) == 1.0f);
                        float turned[4];
                        for (uint32_t r = 0; r < 4u; ++r)
                            turned[r] = m[0][r] * offset[0] + m[1][r] * offset[1] + m[2][r] * offset[2] + m[3][r] * offset[3];
                        for (uint32_t r = 0; r < 3u; ++r)
                            GA2T_CHECK(getF(kSelf + 4u * r) == base[r] + turned[r]);
                        GA2T_CHECK(getF(kSelf + 0xcu) == 9.0f);
                        GA2T_CHECK(get32(kSelf + 0x1a0u) == (steps > 0 ? 0u : static_cast<uint32_t>(steps)));
                        for (uint32_t r = 0; r < 4u; ++r)
                            GA2T_CHECK(getF(kStack - 0x50u + 4u * r) == turned[r]);
                        GA2T_CHECK(std::memcmp(mem(kStack - 0x40u), mem(kUpSource + 0x10u), 0x10u) == 0);
                        // the look-at matrix from the placed eye to the object's position, with that up vector
                        std::memcpy(mem(kModel), mem(kSelf), 0x10u);
                        std::vector<uint8_t> got(mem(kSelf + 0x20u), mem(kSelf + 0x60u));
                        env.prepare();
                        Common_LookAtMatrix_C00076(gptr<void>(kModel + 0x100u), gptr<const void>(kModel),
                                                   gptr<const void>(found + 0x190u), gptr<const void>(kUpSource + 0x10u));
                        GA2T_CHECK(got == std::vector<uint8_t>(mem(kModel + 0x100u), mem(kModel + 0x140u)));
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178PlaceAndAim);

    int runW178StateStep()
    {
        const int before = counters().failures;
        CtxKeep178b keep;
        constexpr uint32_t kSelf = 0x00900000u, kGame = 0x00910000u, kEntry = 0x00920000u, kLink = 0x00930000u;
        constexpr uint32_t kPart = 0x00940000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kA = 0x3ecu, kB = 0x208u, kLinkAt = 0x360u, kKind = 0x354u, kState = 0x14u, kPartAt = 0x764u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kA = 0x3bcu, kB = 0x204u, kLinkAt = 0x340u, kKind = 0x334u, kState = 0xau, kPartAt = 0x684u;
#endif
        struct Case
        {
            int32_t start;
            uint32_t kind;
            float distance;
            bool link;
            int32_t next;    // +0x18c afterwards
            int32_t written; // +0x190 afterwards; 100: not predicted
        };
        const Case cases[]{
            {0, 1u, 10.0f, false, 1, 0},    // C02722 accepts
            {1, 1u, 10.0f, false, 2, 1},    // C02724 accepts
            {2, 2u, 10.0f, true, 3, 2},     // C02731 accepts
            {2, 3u, 10.0f, true, 3, 2},
            {2, 1u, 10.0f, true, 0, 4},     // 2 and 3 refuse (kind), 4 accepts
            {3, 2u, 2400.0f, true, 4, 3},   // C02726 accepts
            {3, 2u, 2600.0f, true, 0, 4},   // too far for C02726
            {4, 1u, 10.0f, false, 0, 4},
            {7, 2u, 2400.0f, true, 4, 3},   // no call; 8 % 5 = 3
            {-7, 1u, 10.0f, false, 1, 0},   // -6 % 5 = -1 (no call), then 0, then state 0
            {-1, 1u, 10.0f, false, 1, 0},   // no call; 0 % 5
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                put32(kData_GamePtr_2cca6c, kGame);
                for (uint32_t o = 0x170u; o < 0x1c0u; o += 4u)
                    put32(kGame + o, kEntry);
                put32(kEntry + kA, 1u);
                put32(kEntry + kB, 1u);
                put32(kEntry + kKind, c.kind);
                put32(kEntry + kLinkAt, c.link ? kLink : 0u);
                put32(kEntry + 0x16cu, kState);
                put32(kEntry + kPartAt, kPart);
                putF(kPart + 0x30u, 2.0f);
                identity178(kEntry + 0x780u);
                identity178(kEntry + 0x870u);
                putF(kEntry + 0x190u, 5.0f);
                putF(kLink + 0x190u, 5.0f + c.distance);
                put32(kSelf + 0x188u, 0u);
                put32(kSelf + 0x18cu, static_cast<uint32_t>(c.start));
                putF(kSelf + 0x194u, 77.0f);
                put32(kStack - 0x40u + 0x10u, 0x12121212u);
                env.prepare();
                (void)invoke<&Game_StepUntilStateAccepts_C02720>(env, guest, kAddr_Game_StepUntilStateAccepts_C02720,
                                                                 gptr<void>(kSelf));
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                GA2T_CHECK(get32(kData_Word_Entry_C02720) == kEntry);
                GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x18cu)) == c.next);
                GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x190u)) == c.written);
                GA2T_CHECK(getF(kSelf + 0x194u) == 4.0f);
                GA2T_CHECK(get32(kStack - 0x40u + 0x10u) == 0x12121212u); // no random start state
            }
        // no entry: nothing
        for (const bool guest : {true, false})
        {
            Env env;
            if (!env.ok)
                break;
            put32(kData_GamePtr_2cca6c, kGame);
            put32(kSelf + 0x18cu, 2u);
            putF(kSelf + 0x194u, 77.0f);
            put32(kData_Word_Entry_C02720, 0x1234u);
            env.prepare();
            (void)invoke<&Game_StepUntilStateAccepts_C02720>(env, guest, kAddr_Game_StepUntilStateAccepts_C02720,
                                                             gptr<void>(kSelf));
            GA2T_CHECK(!guest || env.preserved());
            GA2T_CHECK(get32(kSelf + 0x18cu) == 2u && getF(kSelf + 0x194u) == 77.0f);
            GA2T_CHECK(get32(kData_Word_Entry_C02720) == 0x1234u);
        }
        // beyond 5000 the start state is drawn from the table (kind 2 or 3 and a distance above the limit)
        for (const bool guest : {true, false})
            for (const float distance : {5000.0f, 5010.0f, 6000.0f})
                for (uint32_t seed = 0; seed < 6u; ++seed)
                {
                    Env env;
                    if (!env.ok)
                        break;
                    put32(kData_GamePtr_2cca6c, kGame);
                    for (uint32_t o = 0x170u; o < 0x1c0u; o += 4u)
                        put32(kGame + o, kEntry);
                    put32(kEntry + kA, 1u);
                    put32(kEntry + kB, 1u);
                    put32(kEntry + kKind, 2u);
                    put32(kEntry + kLinkAt, kLink);
                    put32(kEntry + 0x16cu, kState);
                    put32(kEntry + kPartAt, kPart);
                    identity178(kEntry + 0x780u);
                    identity178(kEntry + 0x870u);
                    putF(kLink + 0x190u, distance);
                    put32(kSelf + 0x188u, 0u);
                    put32(kSelf + 0x18cu, 4u);
                    put32(kData_Tbl_States_C02720, 0u);
                    put32(kData_Tbl_States_C02720 + 4u, 1u);
                    put32(kData_Tbl_States_C02720 + 8u, 2u);
                    for (uint32_t i = 0; i < 521u; ++i)
                        put32(kData_RandomState + 4u * i, (seed * 0x9e3779b9u) ^ (i * 0x01000193u + 0x55u));
                    put32(kData_RandomIndex, 1u);
                    // C02719 draws one word itself (the random measured entry), then this function draws the state
                    const std::vector<uint8_t> rng(mem(kData_RandomState), mem(kData_RandomState + 521u * 4u));
                    (void)Common_RandomNext31();
                    const int32_t pick = static_cast<int32_t>(Common_RandomNext31()) % 3;
                    std::memcpy(mem(kData_RandomState), rng.data(), rng.size());
                    put32(kData_RandomIndex, 1u);
                    env.prepare();
                    (void)invoke<&Game_StepUntilStateAccepts_C02720>(env, guest, kAddr_Game_StepUntilStateAccepts_C02720,
                                                                     gptr<void>(kSelf));
                    GA2T_CHECK(!guest || env.preserved());
                    if (distance > 5000.0f)
                    {
                        GA2T_CHECK(get32(kStack - 0x40u + 0x14u) == 1u && get32(kStack - 0x40u + 0x18u) == 2u);
                        GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x18cu)) == pick + 1);
                        GA2T_CHECK(static_cast<int32_t>(get32(kSelf + 0x190u)) == pick);
                    }
                    else
                    {
                        GA2T_CHECK(get32(kSelf + 0x18cu) == 0u && get32(kSelf + 0x190u) == 4u);
                    }
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178StateStep);
#endif

    int runW178TurnTowardTarget()
    {
        const int before = counters().failures;
        CtxKeep178b keep;
        constexpr uint32_t kSelf = 0x00900000u, kOwner = 0x00910000u, kCandidate = 0x00920000u, kGame = 0x00930000u;
        constexpr uint32_t kModel = 0x00940000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kTargetPos = 0x180u, kOwnerDir = 0x190u, kCheck = 0x364u, kCount = 0x1d0u, kTable = 0x174u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kTargetPos = 0x190u, kOwnerDir = 0x1a0u, kCheck = 0x3bcu, kCount = 0x204u, kTable = 0x178u;
#else
        constexpr uint32_t kTargetPos = 0x190u, kOwnerDir = 0x1a0u, kCheck = 0x3ecu, kCount = 0x208u, kTable = 0x178u;
#endif
        const float rows[4][4] = {{1.0f, 0.5f, 0.0f, 0.0f}, {-0.5f, 2.0f, 0.25f, 0.0f},
                                  {0.0f, 0.75f, 1.5f, 0.0f}, {10.0f, -20.0f, 30.0f, 1.0f}};
        const float target[4] = {13.0f, -16.0f, 42.0f, 5.0f};
        const float ownerDir[4] = {0.0f, 3.0f, 4.0f, 0.0f};
        for (const bool guest : {true, false})
            for (const bool hasTarget : {true, false})
                for (const float dt : {0.25f, 8.0f}) // limited, and far enough
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    put32(kData_GamePtr_2cca6c, kGame);
                    put32(kSelf + 0x54u, kOwner);
                    put32(kSelf + 0x48u, hasTarget ? 4u : 0u);
                    put32(kSelf + 0x64u, kCandidate);
                    put32(kCandidate + kCheck, 1u);
                    put32(kCandidate + kCount, 1u);
                    put32(kCandidate + 0x168u, 3u);
                    put32(kGame + kTable + 4u * 3u, kCandidate);
#if GA2_FAMILY_IS(A)
                    put32(kCandidate + 0x168u, 3u);
                    put32(kGame + 0x54cu, 0u);
                    // C02026's predicate reads the record the index names: a range-10 record is allowed
                    put32(kGame + kTable + 4u * 10u, kCandidate);
                    put32(kCandidate + 0x168u, 10u);
#else
                    put32(kGame + (GA2_FAMILY_IS(C) ? 0x76cu : 0x6a8u), 1u);
#endif
                    for (uint32_t r = 0; r < 4u; ++r)
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kSelf + 0x70u + 0x10u * r + 4u * i, rows[r][i]);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF(kCandidate + kTargetPos + 4u * i, target[i]);
                        putF(kOwner + kOwnerDir + 4u * i, ownerDir[i]);
                    }
                    putF(kData_F32_Turn_C02025, 0.5f);
                    env.prepare();
                    GA2T_CHECK((C02026(gptr<void>(kSelf)).addr != 0u) == hasTarget);

                    // the expected rotation: C00067 from row +0x90 toward the direction, then the rows as columns times it
                    float toward[4];
                    if (hasTarget)
                    {
                        float d[3];
                        for (uint32_t i = 0; i < 3u; ++i)
                            d[i] = target[i] - rows[3][i];
                        const float squared = (d[0] * d[0] + d[1] * d[1]) + d[2] * d[2];
                        const float inverse = 1.0f / std::sqrt(squared);
                        for (uint32_t i = 0; i < 3u; ++i)
                            toward[i] = d[i] * inverse;
                        toward[3] = 0.0f;
                    }
                    else
                        std::memcpy(toward, ownerDir, sizeof toward);
                    identity178(kModel);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF(kModel + 0x40u + 4u * i, rows[2][i]);
                        putF(kModel + 0x50u + 4u * i, toward[i]);
                    }
                    env.prepare();
                    const int32_t limited = Common_BuildAlignRotation_C00067(
                        gptr<float>(kModel), gptr<float>(kModel + 0x40u), gptr<float>(kModel + 0x50u), 0.5f * dt);
                    GA2T_CHECK(limited == (dt < 1.0f ? 1 : 0));
                    float m[4][4];
                    std::memcpy(m, mem(kModel), sizeof m);

                    env.prepare();
                    env.ctx.f[12] = dt;
                    (void)invoke<&Game_TurnTowardTarget_C02025>(env, guest, kAddr_Game_TurnTowardTarget_C02025,
                                                                gptr<void>(kSelf), dt);
                    GA2T_CHECK(!guest || env.preserved());
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    for (uint32_t r = 0; r < 3u; ++r)
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            const float want = m[0][i] * rows[r][0] + m[1][i] * rows[r][1] + m[2][i] * rows[r][2] +
                                               m[3][i] * rows[r][3];
                            GA2T_CHECK(getF(kSelf + 0x70u + 0x10u * r + 4u * i) == want);
                        }
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(getF(kSelf + 0xa0u + 4u * i) == rows[3][i]); // the position row is kept
                    const uint32_t matrix = kStack - 0x100u + (hasTarget ? 0x10u : 0x70u);
                    GA2T_CHECK(std::memcmp(mem(matrix), m, sizeof m) == 0);
                    GA2T_CHECK(std::memcmp(mem(kStack - 0x100u + (hasTarget ? 0x60u : 0xc0u)), mem(kSelf + 0xa0u), 0x10u) == 0);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178TurnTowardTarget);
}
GA2_END_DISC_NS
