// t224: the per-frame updates of the effect model tasks (C02477, C02483, C02489) and the approach of a unit to its
// followed object (C02018). Offsets follow each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t197_support.h"
#include "ga2/bits.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace model224
    {
        using namespace t197test;

        constexpr uint32_t kSelf = 0x00600000u, kOwner = 0x00610000u, kModel = 0x00620000u, kInfo = 0x00621000u,
                           kNodes = 0x00622000u, kChunks = 0x00623000u, kFollowed = 0x00630000u, kHolder = 0x00640000u,
                           kVtable = 0x00640100u, kPartA = 0x00640200u, kPartB = 0x00640300u, kSelfVtable = 0x00640400u, kHeap = 0x00900000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kPosition = 0x180u, kMatrix = 0x710u, kSlot = 0x624u, kClear = 0x364u, kWordAt = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPosition = 0x190u, kMatrix = 0x870u, kSlot = 0x764u, kClear = 0x3ecu, kWordAt = 0x4f0u;
#else
        constexpr uint32_t kPosition = 0x190u, kMatrix = 0x780u, kSlot = 0x684u, kClear = 0x3bcu, kWordAt = 0x450u;
#endif

        // The record at self + 0x60; `bits` is the clump's word: bit 0 keeps the task, without it the task is queued.
        void seedModel(uint32_t word, uint32_t bits)
        {
            ::t36test::seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            put32(kData_Ptr_EffectOwner_t224, kOwner);
            put32(kOwner + 0x448u, 0u);
            put32(kOwner + 0x450u, 0u);
            put32(kOwner + 0x4f0u, 0u);
            put32(kOwner + kWordAt, word);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0x68u, kFollowed);
            put32(kModel + 4u, kInfo);
            put32(kModel + 8u, kNodes);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                put32(kModel + 0x10u + 4u * i, 0x11110000u + i);
                putF(kFollowed + kMatrix + 4u * i, static_cast<float>(i + 2u));
            }
            put32(kInfo, bits);
            putF(kInfo + 4u, 1.0f);
            put32(kInfo + 0x1cu, kChunks);
            putF(kFollowed + kPosition, 1000.0f);
            putF(kFollowed + kPosition + 4u, 2000.0f);
            putF(kFollowed + kPosition + 8u, 3000.0f);
            // the task is in a group of the handle table, so queueing it shows in the pending list; queueing also calls the
            // entry at +0x18 of its vtable (C00119), here stub 3
            put32(kSelf + 8u, kSelfVtable);
            putHalf(kSelfVtable + 0x18u, 0u);
            put32(kSelfVtable + 0x1cu, stubAddress(3));
            const uint32_t block = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(block));
            put32(kData_Word_C00090_HandleTable_t131, block);
            put32(kSelf + 0x30u, Common_LinkObjectIntoGroup_C00079(gptr<void>(block), gptr<void>(kSelf), 1u, 0u));
        }

        uint32_t pending() { return get32(get32(kData_Word_C00090_HandleTable_t131) + 0x1438u); }

        void checkSmall()
        {
            for (uint32_t i = 0; i < 16u; ++i)
            {
                float want = 0.0f;
                if (i == 0u || i == 5u || i == 10u)
                    want = ::ga2::floatFromBits(0x3a83126eu);
                if (i == 12u)
                    want = 1000.0f * ::ga2::floatFromBits(0x3a83126eu);
                if (i == 14u)
                    want = 3000.0f * ::ga2::floatFromBits(0x3a83126eu);
                if (i == 15u)
                    want = 1.0f;
                GA2T_CHECK(get32(kModel + 0x10u + 4u * i) == floatBitsOf(want));
            }
        }

        template <auto Fn>
        void attached(uint32_t entry)
        {
            for (const bool guest : {false, true})
                for (const uint32_t word : {0u, 7u})
                    for (const uint32_t bits : {2u, 3u})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        clearState();
                        fresh(env);
                        seedModel(word, bits);
                        put32(kSelf + 0x6cu, 0x55u);
                        (void)invoke<Fn>(env, guest, entry, gptr<void>(kSelf), 0.25f);
                        GA2T_CHECK(get32(kSelf + 0x6cu) == word);
                        if (word == 0u)
                            checkSmall();
                        else
                        {
                            // identity times the followed matrix, then the followed position over the last row
                            for (uint32_t i = 0; i < 16u; ++i)
                                if (i < 12u || i == 15u)
                                    GA2T_CHECK(get32(kModel + 0x10u + 4u * i) == floatBitsOf(static_cast<float>(i + 2u)));
                            GA2T_CHECK(getF(kModel + 0x40u) == 1000.0f && getF(kModel + 0x44u) == 2000.0f &&
                                       getF(kModel + 0x48u) == 3000.0f);
                        }
                        GA2T_CHECK(getF(kInfo + 4u) == 1.25f); // the update got dt
                        GA2T_CHECK(pending() == (bits == 2u ? 1u : 0u));
                        GA2T_CHECK(stubs().seen.size() == (bits == 2u ? 1u : 0u));
                        for (const Seen &s : stubs().seen)
                            GA2T_CHECK(s.stub == 3u && static_cast<uint32_t>(s.a0) == kSelf);
                        if (guest)
                            GA2T_CHECK(env.preserved());
                    }
        }

        void timed()
        {
            struct Case
            {
                float time, dt;
                uint32_t first; // the first word of the object the slot gives
                uint32_t calls;
            };
            const Case cases[] = {{0.0f, 0.25f, 5u, 0u}, {0.25f, 0.25f, 5u, 2u}, {1.0f, 0.25f, 0u, 1u}};
            for (const bool guest : {false, true})
                for (const uint32_t word : {0u, 7u})
                    for (const Case &k : cases)
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        clearState();
                        fresh(env);
                        seedModel(word, k.time == 0.0f ? 2u : 3u);
                        putF(kSelf + 0x6cu, k.time);
                        put32(kSelf + 0x70u, 0x55u);
                        put32(kFollowed + kSlot, kHolder);
                        put32(kHolder, kVtable);
                        putHalf(kVtable + 0x60u, 0xfff0u);
                        put32(kVtable + 0x64u, stubAddress(0));
                        put32(kPartA, k.first);
                        put32(kPartB, 7u);
                        put32(kFollowed + kClear, 0x99u);
                        stubs().reset();
                        stubs().results[0] = {kPartA, kPartB};
                        (void)invoke<&Game_UpdateTimedModel_C02489>(env, guest, kAddr_Game_UpdateTimedModel_C02489,
                                                                    gptr<void>(kSelf), k.dt);
                        GA2T_CHECK(getF(kSelf + 0x6cu) == k.time + k.dt);
                        uint32_t calls = 0u, queued = 0u; // the slot's virtual and the queueing one
                        for (const Seen &s : stubs().seen)
                        {
                            GA2T_CHECK(static_cast<uint32_t>(s.a0) == (s.stub == 3u ? kSelf : kHolder - 16u));
                            ++(s.stub == 3u ? queued : calls);
                        }
                        GA2T_CHECK(calls == k.calls && queued == (k.time == 0.0f ? 1u : 0u));
                        GA2T_CHECK(get32(kPartA) == k.first && get32(kPartB) == (k.calls == 2u ? 0u : 7u));
                        GA2T_CHECK(get32(kFollowed + kClear) == (k.calls == 2u ? 0u : 0x99u));
                        GA2T_CHECK(get32(kSelf + 0x70u) == word);
                        if (word == 0u)
                            checkSmall();
                        else
                        {
                            GA2T_CHECK(getF(kModel + 0x40u) == 1000.0f && getF(kModel + 0x48u) == 3000.0f);
                            GA2T_CHECK(getF(kModel + 0x10u) == 1.0f && getF(kModel + 0x24u) == 1.0f);
                        }
                        GA2T_CHECK(getF(kInfo + 4u) == 1.0f + k.dt);
                        GA2T_CHECK(pending() == (k.time == 0.0f ? 1u : 0u));
                    }
        }

        // ------------------------------------------------------------------------------------------ C02018
        constexpr uint32_t kShip = 0x00600000u, kLead = 0x00610000u, kGame = 0x00650000u, kTarget = 0x00660000u,
                           kRecord = 0x00670000u;

        enum class Way
        {
            None,
            Arrived,
            Step,
            Snap
        };

        void seedShip(Way way)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t check = 0x364u, count = 0x1d0u, table = 0x174u;
#elif GA2_FAMILY_IS(C)
            constexpr uint32_t check = 0x3ecu, count = 0x208u, table = 0x178u;
#else
            constexpr uint32_t check = 0x3bcu, count = 0x204u, table = 0x178u;
#endif
            ::t36test::seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            put32(kData_GamePtr_2cca6c, kGame);
            put32(kShip + 0x48u, 4u); // the followed object is at +0x64
            put32(kShip + 0x54u, kLead);
            put32(kShip + 0x64u, way == Way::None ? 0u : kTarget);
            put32(kTarget + check, 1u);
            put32(kTarget + count, 1u);
            put32(kTarget + 0x168u, 20u);
            put32(kGame + table + 20u * 4u, kRecord);
            put32(kRecord + check, 1u);
#if GA2_FAMILY_IS(A)
            put32(kRecord + 0x168u, 20u);
#else
            put32(kLead + 0x174u, 2u);
            put32(kRecord + 0x174u, 5u);
#if GA2_FAMILY_IS(C)
            put32(kGame + 0x76cu + (2u * 3u + 5u) * 4u, 1u);
#else
            put32(kGame + 0x6a8u + (2u * 3u + 5u) * 4u, 1u);
#endif
#endif
            // the radius: the float the radius function takes for this state
            const float radius = way == Way::Arrived ? 10.0f : 0.5f;
#if GA2_FAMILY_IS(A)
            putF(kTarget + 0x680u, radius); // range base 10 (word +0x168 is 20)
#elif GA2_DISC_IS(EIGOU_1)
            put32(kTarget + 0x16cu, 0x14u);
            putF(kTarget + 0x7c0u, radius);
#else
            put32(kTarget + 0x16cu, 0xau);
            putF(kTarget + 0x6e0u, radius);
#endif
            putF(kShip + 0xbcu, 1.0f);
            putF(kTarget + kPosition + 8u, 4.0f);
            putF(kTarget + kPosition + 12u, 9.0f);
            for (uint32_t i = 0xf8u; i <= 0x104u; i += 4u)
                putF(kShip + i, 3.0f);
            putF(kData_Float_ApproachSpeed_t224, way == Way::Snap ? 32.0f : 4.0f);
            const uint32_t steer[]{kData_Float_SteerLowest_t224,  kData_Float_SteerHighest_t224,
                                   kData_Float_SteerRate_t224,    kData_Float_SteerSpeedUp_t224,
                                   kData_Float_SteerBrake_t224,   kData_Float_SteerTurn_t224};
            for (uint32_t i = 0; i < 6u; ++i)
                putF(steer[i], 1.0f + 0.25f * static_cast<float>(i));
        }

        // the listing's steps for the distance of 4 along z, speed * 0.5 * dt with dt 0.5
        void model(Env &env, Way way)
        {
            const gptr<void> self(kShip);
            if (way == Way::None)
            {
                Game_RerollOffsetsFromRow_C02024(self);
                return;
            }
            if (way == Way::Arrived)
            {
                for (const uint32_t at : {0xfcu, 0xf8u, 0x100u, 0x104u})
                    put32(kShip + at, 0u);
                set(env.ctx, 4u, kShip);
                set(env.ctx, 31u, kAddr_Game_ApproachFollowed_C02018 + 0xa0u);
                C02022(self);
                put32(kShip + 0x48u, 6u);
                return;
            }
            if (way == Way::Snap)
                std::memcpy(mem(kShip + 0xb0u), mem(kTarget + kPosition), 16);
            else
                putF(kShip + 0xb8u, 1.0f); // a quarter of the way
            Game_SteerToPoint_C02036(self, gptr<float>(kShip + 0xb0u), 0.5f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.25f);
            Game_TurnBasisTowards_C02038(self, gptr<float>(kShip + 0xc0u), 0.5f, 2.25f * floatOf(0x3f999999u));
        }

        void approach()
        {
            for (const bool guest : {false, true})
                for (const Way way : {Way::None, Way::Arrived, Way::Step, Way::Snap})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    same(
                        env, [&] { seedShip(way); },
                        [&] {
                            (void)invoke<&Game_ApproachFollowed_C02018>(env, guest, kAddr_Game_ApproachFollowed_C02018,
                                                                        gptr<void>(kShip), 0.5f);
                        },
                        [&] { model(env, way); }, __LINE__);
                }
        }
    }

    int runW224Model()
    {
        using namespace model224;
        const int before = ::ga2test::counters().failures;
        attached<&Game_UpdateAttachedModel_C02477>(kAddr_Game_UpdateAttachedModel_C02477);
        attached<&Game_UpdateAttachedModel_C02483>(kAddr_Game_UpdateAttachedModel_C02483);
        timed();
        approach();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Model);
} // namespace tests
GA2_END_DISC_NS
