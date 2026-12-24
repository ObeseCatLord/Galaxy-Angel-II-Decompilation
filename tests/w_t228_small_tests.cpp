// t228: the small common helpers, the twelve-pair destructor, the counter drawer and the model release. Each native is
// compared over all guest memory with a model that does the listing's stores and calls; the expected values are written
// out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t228.h"
#include "ga2/fpu.h"
#include "w_t157_support.h"
#include "w_t213_support.h"

#include <cmath>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228s
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;

        void clear() { std::memset(mem(kBase), 0, kBaseSize); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ------------------------------------------------------------------------------------------------- C00816
        void releaseFinishedCases()
        {
            constexpr uint32_t kMgr = kBase, kEntries = kBase + 0x1000u;
            const auto entry = [](uint32_t i) { return kEntries + 0x40u * i; };
            const uint32_t states[5] = {0u, 0u, 5u, 5u, 2u}, flags[5] = {0u, 8u, 8u, 0x108u, 8u};
            for (uint32_t shift = 0; shift < 5u; ++shift)
                same(
                    [&] {
                        clear();
                        put32(kData_Ptr_VoiceMgr_t228, kMgr);
                        for (uint32_t i = 0; i < 24u; ++i)
                        {
                            const uint32_t k = (i + shift) % 5u;
                            put32(kMgr + 8u + 4u * i, k == 0u ? 0u : entry(i));
                            put32(entry(i), flags[k]);
                            put32(entry(i) + 8u, states[k]);
                        }
                        put32(kMgr + 8u + 4u * 24u, entry(30u)); // one past the last slot is left alone
                        put32(entry(30u), 8u);
                        put32(entry(30u) + 8u, 2u);
                    },
                    [](Env &env) {
                        (void)invoke<&Game_ReleaseFinishedVoices_C00816>(env, true,
                                                                         kAddr_Game_ReleaseFinishedVoices_C00816);
                    },
                    [&] {
                        for (uint32_t i = 0; i < 24u; ++i)
                        {
                            const uint32_t k = (i + shift) % 5u;
                            if (k != 3u && k != 4u)
                                continue;
                            put32(entry(i), flags[k] | 0x11u);
                            put32(kMgr + 8u + 4u * i, 0u);
                        }
                    });
        }

        // ------------------------------------------------------------------------------------------------- C00765
        void quatCases()
        {
            constexpr uint32_t kQuat = kBase, kAxis = kBase + 0x100u, kAngle = kBase + 0x200u;
            const float cases[][4] = {{0.36f, -0.48f, 0.48f, 0.5f}, {2e-4f, 0.0f, 0.0f, 0.5f}, {1e-5f, 0.0f, 0.0f, 0.5f},
                                      {0.0f, 0.0f, 0.0f, 1.0f},     {0.6f, 0.0f, 0.0f, 1.0f},  {0.0f, 0.6f, 0.0f, -1.0f},
                                      {0.0f, 0.0f, 0.6f, 2.0f},     {0.6f, 0.0f, 0.0f, -2.0f}, {0.0f, -0.8f, 0.0f, -0.6f}};
            for (const auto &q : cases)
                same(
                    [&] {
                        clear();
                        const double epsilon = 1e-8;
                        uint64_t bits;
                        std::memcpy(&bits, &epsilon, 8u);
                        put64(kData_Dbl_AxisEpsilon_t228, bits);
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kQuat + 4u * i, q[i]);
                        std::memset(mem(kAxis), 0xc3, 0x10u);
                        std::memset(mem(kAngle), 0xc3, 0x8u);
                    },
                    [](Env &env) {
                        (void)invoke<&Common_QuatToAxisAngle_C00765>(env, true, kAddr_Common_QuatToAxisAngle_C00765,
                                                                     gptr<float>(kQuat), gptr<float>(kAxis),
                                                                     gptr<float>(kAngle));
                    },
                    [&] {
                        const float sum = (q[0] * q[0] + q[1] * q[1]) + q[2] * q[2];
                        if (static_cast<double>(sum) <= 1e-8)
                        {
                            put3(kAxis, 1.0f, 0.0f, 0.0f);
                            put32(kAngle, 0u);
                            return;
                        }
                        const float inverse = ::ga2::fdivS(1.0f, std::sqrt(sum));
                        put3(kAxis, q[0] * inverse, q[1] * inverse, q[2] * inverse);
                        if (q[3] <= -1.0f || 1.0f <= q[3])
                            put32(kAngle, 0u);
                        else
                        {
                            const float half = Libc_acosf_C05483(q[3]);
                            putF(kAngle, half + half);
                        }
                    });
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------- C06769
        void eventCases()
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kFirst = 0x40u, kSecond = 0x80u;
#else
            constexpr uint32_t kFirst = 0x20u, kSecond = 0x40u;
#endif
            struct Case
            {
                uint32_t mode, flags, left;
                int32_t result;
            };
            const Case cases[] = {
                {0u, kFirst | kSecond | 1u, kSecond | 1u, 0x27}, {0u, kFirst, 0u, 0x27},
                {0u, kSecond | 0x100u, 0x100u, 0x25},            {1u, kFirst | kSecond, kFirst, -1},
                {0u, 0x101u, 0x101u, -1},                        {1u, kFirst, kFirst, -1},
                {0x80000000u, kSecond, 0u, -1}};
            for (const Case &k : cases)
                same(
                    [&] {
                        clear();
                        put32(kBase, k.mode);
                        put32(kBase + 4u, k.flags);
                    },
                    [&](Env &env) {
                        const uint64_t result = invoke<&Game_TakePendingEvent_C06769>(
                            env, true, kAddr_Game_TakePendingEvent_C06769, gptr<void>(kBase));
                        GA2T_CHECK(static_cast<int32_t>(result) == k.result);
                    },
                    [&] { put32(kBase + 4u, k.left); });
        }
#endif

        // ------------------------------------------------------------------------------------------------- C05535
        void copyRegisterCases()
        {
            constexpr uint32_t kFrom = kBase, kTo = kBase + 0x800u, kSource = kBase + 0x1000u,
                               kDestination = kBase + 0x2000u;
            for (const auto &[reg, size] : {std::pair<int32_t, uint32_t>{5, 8u}, {17, 16u}, {0, 4u}, {31, 0u}})
                same(
                    [&, reg = reg, size = size] {
                        clear();
                        for (const uint32_t state : {kFrom, kTo})
                        {
                            put32(state, state == kFrom ? kSource : kDestination);
                            *mem(state + 0x3fcu + static_cast<uint32_t>(reg)) = 1u;
                            put32(state + 0x20u + 8u * static_cast<uint32_t>(reg), state == kFrom ? 0x40u : 0x80u);
                        }
                        *mem(kData_Table_RegisterSizes_t228 + static_cast<uint32_t>(reg)) = static_cast<uint8_t>(size);
                        for (uint32_t i = 0; i < 0x40u; ++i)
                        {
                            *mem(kSource + 0x40u + i) = static_cast<uint8_t>(0x30u + i);
                            *mem(kDestination + 0x80u + i) = 0xeeu;
                        }
                    },
                    [&, reg = reg](Env &env) {
                        const uint64_t result = invoke<&Libgcc_CopyRegister_C05535>(
                            env, true, kAddr_Libgcc_CopyRegister_C05535, reg, gptr<void>(kFrom), gptr<void>(kTo));
                        GA2T_CHECK(static_cast<uint32_t>(result) == kDestination + 0x80u);
                    },
                    [&, size = size] { std::memcpy(mem(kDestination + 0x80u), mem(kSource + 0x40u), size); });
        }

        // ------------------------------------------------------------------------------------------------- C03920
        void deleteTwelveCases()
        {
            constexpr uint32_t kChildren = kBase, kVtable = kBase + 0x1000u, kAnims = kBase + 0x2000u,
                               kRecords = kBase + 0x3000u;
            const auto child = [](uint32_t i) { return kChildren + 0x40u * i; };
            const auto anim = [](uint32_t i) { return kAnims + 0x40u * i; };
            for (const uint64_t flags : {uint64_t{0}, uint64_t{1}, uint64_t{2}, uint64_t{0x100000001ull}})
            {
                uint32_t self = 0u;
                same(
                    [&] {
                        clear();
                        self = (flags & 1u) != 0u ? t181test::heapTake(0x100u) : kSelf;
                        std::memset(mem(self), 0, 0x100u);
                        put16(kVtable + 8u, 0x10u);
                        put32(kVtable + 0xcu, stubAddress(0));
                        for (uint32_t i = 0; i < 12u; ++i)
                        {
                            put32(self + 0x58u + 4u * i, i % 3u == 0u ? 0u : child(i));
                            put32(child(i) + 8u, kVtable);
                            put32(self + 0x88u + 4u * i, anim(i));
                            put32(anim(i) + 0x10u, kRecords + 0x10u * i);
                            put32(kRecords + 0x10u * i, 0x5000u + i);
                            put32(kRecords + 0x10u * i + 8u, stubAddress(1));
                        }
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DeleteTwelveAnimPairs_C03920>(
                            env, true, kAddr_Game_DeleteTwelveAnimPairs_C03920, gptr<void>(self), flags);
                        const auto &seen = stubs().seen;
                        GA2T_CHECK(seen.size() == 20u);
                        if (seen.size() != 20u)
                            return;
                        // pair 0 has no child, so its animation goes first
                        GA2T_CHECK(seen[0].stub == 1u && seen[0].a0 == 0x5000u &&
                                   static_cast<uint32_t>(seen[0].a1) == anim(0u) && seen[0].a3 == 0x204u);
                        GA2T_CHECK(seen[1].stub == 0u && static_cast<uint32_t>(seen[1].a0) == child(1u) + 0x10u &&
                                   seen[1].a1 == 3u && static_cast<uint32_t>(seen[1].a2) == child(1u));
                        GA2T_CHECK(seen[2].stub == 1u && seen[2].a0 == 0x5001u);
                    },
                    [&] {
                        for (uint32_t i = 0; i < 12u; ++i)
                        {
                            if (i % 3u != 0u)
                                ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(stubAddress(0), child(i) + 0x10u, 3u,
                                                                                 child(i));
                            (void)AxlAnimDestroy(sx(anim(i)));
                        }
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                    });
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kNumberAt = 0x12cu, kClumpsAt = 0x734u;
#else
        constexpr uint32_t kNumberAt = 0xf8u, kClumpsAt = 0x670u;
#endif
        // ------------------------------------------------------------------------------------------------- C01329
        void counterCases()
        {
            constexpr uint32_t kSprite = kBase, kTextures = kBase + 0x1000u;
            for (const uint32_t number : {0xffffffffu, 0u, 7u, 1234u})
                same(
                    [&] {
                        clear();
                        put32(kSelf + kNumberAt, number);
                        for (uint32_t i = 0; i < 12u; ++i)
                        {
                            texture(kTextures + 0x80u * i, 8u + 4u * i, 12u + 2u * i);
                            put32(kSelf + 0x14u + 4u * i, kTextures + 0x80u * i);
                        }
                        *mem(kSprite + 0x13u) = 0x99u;
                        putF(kSprite + 0x18u, 70.5f);
                        putF(kSprite + 0x1cu, 300.25f);
                    },
                    [](Env &env) {
                        (void)invoke<&Game_DrawCounterOnSprite_C01329>(env, true,
                                                                       kAddr_Game_DrawCounterOnSprite_C01329,
                                                                       gptr<void>(kSelf), 1u, 2u, 3u,
                                                                       gptr<void>(kSprite));
                    },
                    [&] {
                        if (number != 0xffffffffu)
                            Game_DrawNumber_C01315(gptr<void>(kSelf + 0x14u), 1, static_cast<int64_t>(number), 1, 0,
                                                   300.25f, 70.5f, 15.0f, 1.0f, ::ga2::fdivS(153.0f, 255.0f));
                    });
        }

        // ------------------------------------------------------------------------------------------------- C03119
        void releaseModelCases()
        {
            constexpr uint32_t kOwnerList = kBase, kList = kBase + 0x100u, kSentinel = kBase + 0x200u,
                               kObject = kBase + 0x300u, kVtable = kBase + 0x400u, kRecord = kBase + 0x500u,
                               kClump = kBase + 0x800u, kPoolA = kBase + 0x2000u, kPoolB = kBase + 0x3000u,
                               kTables = kBase + 0x4000u, kNull = 0x0badc0deu;
            struct Case
            {
                bool object, pool;
                uint32_t handle, unit;
            };
            const Case cases[] = {{true, true, 0x100u, 1u},   {false, true, kNull, 15u}, {true, false, 0x101u, 0u},
                                  {true, true, kNull, 16u},   {false, false, kNull, 2u}};
            for (const Case &k : cases)
                same(
                    [&] {
                        clear();
                        put32(kData_Ptr_GameObject_t228, kGame);
                        put32(kData_Ptr_GameManager_t228, kOwnerList);
                        put32(kOwnerList + 4u, kList);
                        put32(kList + 0x28u + 4u, kSentinel);
                        put32(kSentinel, kSentinel);
                        put32(kSentinel + 4u, kSentinel);
                        put32(kData_Word_NullHandle_t228, kNull);
                        put32(kData_Ptr_RaHandlePool_t228, k.pool ? kTables : 0u);
                        put32(kSelf + 0x60u, k.object ? kObject : 0u);
                        put32(kSelf + 0x64u, kClump);
                        put32(kSelf + 0x68u, kRecord);
                        put32(kSelf + 0x104u, k.handle);
                        put32(kObject + 0x1cu, kVtable);
                        put16(kVtable + 8u, 0x10u);
                        put32(kVtable + 0xcu, stubAddress(0));
                        put32(kRecord + 0x170u, k.unit);
                        put32(kGame + 0xb80u, 0xffffffffu);
                        AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt), kPoolA, 0x400, 0x100);
                        AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt + 0x18u), kPoolB, 0x400, 0x100);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseModelRecord_C03119>(env, true, kAddr_Game_ReleaseModelRecord_C03119,
                                                                      gptr<void>(kSelf));
                        GA2T_CHECK(stubs().seen.size() == (k.object ? 1u : 0u));
                        if (k.object && !stubs().seen.empty())
                            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kObject + 0x10u &&
                                       stubs().seen[0].a1 == 3u &&
                                       static_cast<uint32_t>(stubs().seen[0].a2) == kObject);
                        GA2T_CHECK(get32(kSelf + 0x104u) == kNull);
                    },
                    [&] {
                        Common_RemoveWordFromList28_C00429(gptr<void>(kList), k.object ? kObject : 0u);
                        if (k.object)
                            ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(stubAddress(0), kObject + 0x10u, 3u,
                                                                             kObject);
                        if (k.handle != kNull)
                        {
                            uint32_t pool = kTables;
                            if (!k.pool)
                            {
                                pool = C00059(0x144cu).addr;
                                Common_InitRaHandleTables_C00077(gptr<void>(pool));
                                put32(kData_Ptr_RaHandlePool_t228, pool);
                            }
                            Common_QueueTreeOfHandle_C00102(sx(pool), k.handle);
                            put32(kSelf + 0x104u, kNull);
                        }
                        Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumpsAt), gptr<void>(kClump));
#if GA2_DISC_IS(EIGOU_1)
                        if (k.unit >= 1u && k.unit <= 15u)
                            put32(kGame + 0xb80u, 0xffffffffu & ~(1u << k.unit));
#endif
                    });
        }
#endif
    }

    int runW228Small()
    {
        const int before = ::ga2test::counters().failures;
        w228s::releaseFinishedCases();
        w228s::quatCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2)
        w228s::eventCases();
#endif
        w228s::copyRegisterCases();
        w228s::deleteTwelveCases();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        w228s::counterCases();
        w228s::releaseModelCases();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Small);
}
GA2_END_DISC_NS
