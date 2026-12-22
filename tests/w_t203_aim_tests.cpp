// t203: C06881, a unit's aim (shape vertex nearest to the leader, choice of the next target).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t203.h"
#include "w_t115_support.h"

#include <cstring>
#include <initializer_list>
#include <vector>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kLeader = 0x2fcu, kState = 0x5ecu, kModel = 0x970u, kFixed = 0xaccu, kChosen = 0x974u,
                           kMatrix = 0x710u, kPosition = 0x180u, kVertices = 0x980u, kPoint = 0xa80u, kRange = 0x260u,
                           kAlive = 0x364u, kHealth = 0x1d0u, kMarked = 0x368u, kOrder = 0x2f4u, kTable = 0x174u,
                           kIndex = 0x544u;
        constexpr uint32_t kCount = 9u;
#else
        constexpr uint32_t kLeader = 0x340u, kState = 0x648u, kModel = 0xa50u, kFixed = 0xc9cu, kChosen = 0xa54u,
                           kMatrix = 0x780u, kPosition = 0x190u, kVertices = 0xa60u, kPoint = 0xb60u, kRange = 0x2a0u,
                           kAlive = 0x3bcu, kHealth = 0x204u, kMarked = 0x3c4u, kOrder = 0x334u, kTable = 0x178u,
                           kIndex = 0x554u;
        constexpr uint32_t kCount = 8u;
#endif
        constexpr uint32_t kGame = 0x00600000u, kUnit = 0x00610000u, kRecords = 0x00700000u, kModelObject = 0x00630000u,
                           kLink = 0x00640000u, kVtable = 0x00650000u, kGroupIndex = 5u;

        constexpr uint32_t record(uint32_t index) { return kRecords + 0x2000u * index; }
        void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
        void vector(uint32_t at, float x, float y, float z, float w)
        {
            putF(at, x);
            putF(at + 4u, y);
            putF(at + 8u, z);
            putF(at + 12u, w);
        }
        bool vectorIs(uint32_t at, float x, float y, float z, float w)
        {
            return get32(at) == floatBitsOf(x) && get32(at + 4u) == floatBitsOf(y) && get32(at + 8u) == floatBitsOf(z) &&
                   get32(at + 12u) == floatBitsOf(w);
        }
        void add(uint32_t index) { put32(kGame + kTable + 4u * index, record(index)); }

        // The game, the unit and its group record (table index 5), with the group's sequence word `sequence` and leader
        // `leader`.
        void seed(int32_t sequence, uint32_t leader)
        {
            clearArena();
            stubs().reset();
            put32(kData_Ptr_Game_t203, kGame);
            put32(kGame + kIndex, kGroupIndex);
            add(kGroupIndex);
            const uint32_t group = record(kGroupIndex);
            put32(group + kState, static_cast<uint32_t>(sequence));
            put32(group + kLeader, leader);
            put32(kUnit + kLeader, group);
            put32(kUnit + kModel, kModelObject);
            put32(kModelObject + 0x44u, kModelObject + 0x1000u);
            put32(kModelObject + 0x1000u, kModelObject + 0x2000u); // entry 0: index 0 of the object list, which is empty
            put32(kModelObject + 0x24u, kModelObject + 0x3000u);
            std::memset(mem(kUnit + kPoint), 0xaa, 0x10u);
            put32(kUnit + kOrder, 0x55u);
#if GA2_FAMILY_IS(A)
            put32(kUnit + 0x650u + 0x14u, kLink);
            put32(kLink + 0x90u, 0x12345678u);
            put32(kLink + 0x8cu, 0x9abcdef0u);
            put32(kUnit + 0x168u, 200u); // in no range: every table record outside range 10 is allowed
#else
            put32(kUnit + 8u, kVtable);
            put16(kVtable + 0x38u, static_cast<uint16_t>(-8));
            put32(kVtable + 0x3cu, stubAddress(0));
            put32(kGame + 0x6a8u, 1u); // flag word of records whose word +0x174 is 0
            put32(kGame + 0x6acu, 0u);
#endif
        }
        void call(Env &env, bool guest)
        {
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ::ga2::g_env.ctx = &env.ctx;
            stubs().reset();
            (void)invoke<&Game_UpdateUnitAim_C06881>(env, guest, kAddr_Game_UpdateUnitAim_C06881, gptr<void>(kUnit), 0.5f);
            GA2T_CHECK(!guest || env.preserved());
        }
        // what every path ends with
        void checkTail()
        {
#if GA2_FAMILY_IS(A)
            GA2T_CHECK(get32(kUnit + 0x1ccu) == 0x12345678u && get32(kUnit + 0x1d0u) == 0x9abcdef0u);
            GA2T_CHECK(stubs().seen.empty());
#else
            GA2T_CHECK(stubs().seen.size() == 1u &&
                       static_cast<uint32_t>(stubs().seen[0].a0) == kUnit - 8u);
            GA2T_CHECK(get32(kUnit + 0x1ccu) == 0u && get32(kUnit + 0x1d0u) == 0u);
#endif
        }

        void shapeCases(Env &env)
        {
            struct Case
            {
                float x[9];
                uint32_t want;
                float wantX;
            };
            const Case cases[] = {
                {{1, 2, 3, 4, 5, 6, 7, 8, 9}, kCount - 1u, static_cast<float>(kCount)},
                {{1, 2, 3, 50, 5, 6, 7, 8, 9}, 3u, 50.0f},
                {{1, 2, 50, 4, 5, 50, 7, 8, 9}, 5u, 50.0f},                  // a tie goes to the later vertex
                {{90, 2, 3, 4, 5, 6, 7, 8, 9}, 0u, 90.0f},
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed(6, kUnit);
                    const uint32_t group = record(kGroupIndex);
                    for (uint32_t i = 0; i < 4u; ++i)
                        putF(kUnit + kMatrix + 0x14u * i, 1.0f);
                    vector(group + kPosition, 100.0f, 0.0f, 0.0f, 7.0f);
                    for (uint32_t i = 0; i < 9u; ++i)
                        vector(kUnit + kVertices + 0x10u * i, k.x[i], 0.0f, 0.0f, 1.0f);
#if GA2_FAMILY_IS(B)
                    putF(kUnit + kVertices + 0x80u, 99.0f); // a ninth vertex is not looked at
#endif
                    put32(kUnit + kChosen, 2u);
                    call(env, guest);
                    GA2T_CHECK(get32(kUnit + kChosen) == k.want);
                    GA2T_CHECK(vectorIs(kUnit + kPoint, k.wantX, 0.0f, 0.0f, 1.0f));
                    GA2T_CHECK(get32(kUnit + kOrder) == 0x55u);
                    checkTail();
                }
            // the choice is fixed: the stored vertex is turned and moved
            for (const bool guest : {false, true})
            {
                seed(0, kUnit);
                const uint32_t group = record(kGroupIndex);
                put32(group + kFixed, 1u);
                vector(kUnit + kMatrix, 2.0f, 0.0f, 0.0f, 0.0f);
                vector(kUnit + kMatrix + 0x10u, 0.0f, 3.0f, 0.0f, 0.0f);
                vector(kUnit + kMatrix + 0x20u, 0.0f, 0.0f, 4.0f, 0.0f);
                vector(kUnit + kMatrix + 0x30u, 10.0f, 20.0f, 30.0f, 1.0f);
                vector(kUnit + kPosition, 1.0f, 2.0f, 3.0f, 0.5f);
                vector(kUnit + kVertices + 0x20u, 5.0f, 6.0f, 7.0f, 1.0f);
                put32(kUnit + kChosen, 2u);
                call(env, guest);
                GA2T_CHECK(get32(kUnit + kChosen) == 2u);
                GA2T_CHECK(vectorIs(kUnit + kPoint, 21.0f, 40.0f, 61.0f, 1.5f));
                checkTail();
            }
            // the leader of a group whose sequence is 7 or more, and a follower below 7: nothing
            struct Idle
            {
                int32_t sequence;
                uint32_t leader, owner;
            };
            for (const Idle &k : {Idle{7, kUnit, record(kGroupIndex)}, Idle{0x7fffffff, kUnit, record(kGroupIndex)},
                                  Idle{6, 0u, record(kGroupIndex)}, Idle{-1, 0u, record(kGroupIndex)},
                                  Idle{7, 0u, record(9u)}})
            {
                seed(k.sequence, k.leader);
                put32(kUnit + kLeader, k.owner);
                add(1u);
                put32(record(1u) + kAlive, 1u);
                put32(record(1u) + kHealth, 1u);
                put32(record(1u) + 0x168u, 1u);
                call(env, false);
                GA2T_CHECK(get32(kUnit + kOrder) == 0x55u && get32(kUnit + kLeader) == k.owner);
                GA2T_CHECK(get32(kUnit + kPoint) == 0xaaaaaaaau);
                checkTail();
            }
        }

        struct Other
        {
            uint32_t index;
            float x, y, z;
            bool marked;
            uint32_t alive;
            int32_t health;
            bool allowed;
        };
        void place(const Other &o)
        {
            add(o.index);
            const uint32_t at = record(o.index);
            vector(at + kPosition, o.x, o.y, o.z, 3.0f);
            put32(at + kMarked, o.marked ? 1u : 0u);
            put32(at + kAlive, o.alive);
            put32(at + kHealth, static_cast<uint32_t>(o.health));
#if GA2_FAMILY_IS(A)
            put32(at + 0x168u, o.allowed ? 1u : 20u);
#else
            put32(at + 0x174u, o.allowed ? 0u : 1u);
#endif
        }

        void searchCases(Env &env)
        {
            constexpr int32_t kNone = -1;
            struct Case
            {
                float range;
                std::vector<Other> others;
                int32_t want;
                int32_t count = 79;
            };
            const Case cases[] = {
                {0.0f, {{1, 1000, 0, 0, false, 1, 1, true}}, 1},
                {0.0f, {{1, 30, 0, 0, false, 1, 1, true}, {2, 20, 0, 0, false, 1, 1, true}, {3, 40, 0, 0, false, 1, 1, true}},
                 2},
                {0.0f, {{1, 5, 0, 0, true, 1, 1, true}, {2, 90, 0, 0, false, 1, 1, true}}, 2}, // unmarked first
                // a marked unit no nearer than the marked one so far counts as an unmarked one, which goes first
                {0.0f, {{1, 50, 0, 0, true, 1, 1, true}, {2, 40, 0, 0, true, 1, 1, true}, {3, 60, 0, 0, true, 1, 1, true}},
                 3},
                {0.0f, {{1, 50, 0, 0, true, 1, 1, true}, {2, 40, 0, 0, true, 1, 1, true}}, 2},
                {10.0f, {{1, 9, 0, 0, false, 1, 1, true}}, 1},
                {-10.0f, {{1, 9, 0, 0, true, 1, 1, true}}, 1},                    // the range is squared
                {10.0f, {{1, 3, 3, 9, false, 1, 1, true}}, kNone},               // 99 is not below 100 - 1
                {10.0f, {{1, 3, 3, 9, true, 1, 1, true}}, kNone},
                {10.0f, {{1, 3, 3, 9, false, 1, 1, true}, {2, 8, 0, 0, true, 1, 1, true}}, 2},
                {0.0f, {{1, 5, 0, 0, true, 1, 1, true}, {2, 7, 0, 0, true, 1, 1, true}}, 2},
                {0.0f, {{1, 1, 0, 0, false, 0, 1, true}}, kNone},
                {0.0f, {{1, 1, 0, 0, false, 1, 0, true}}, kNone},
                {0.0f, {{1, 1, 0, 0, false, 1, -5, true}}, kNone},
                {0.0f, {{1, 1, 0, 0, false, 1, 1, false}, {2, 9, 0, 0, false, 1, 1, true}}, 2},
                {0.0f, {{kGroupIndex, 1, 0, 0, false, 1, 1, true}, {7, 9, 0, 0, false, 1, 1, true}}, 7},
                {0.0f, {{0, 9, 0, 0, false, 1, 1, true}}, 0},
                {0.0f, {{79, 9, 0, 0, false, 1, 1, true}}, 79},
#if GA2_FAMILY_IS(B)
                {0.0f, {{10, 9, 0, 0, false, 1, 1, true}, {11, 1, 0, 0, false, 1, 1, true}}, 10, 10},
                {0.0f, {{0, 9, 0, 0, false, 1, 1, true}}, 0, 0},
                {0.0f, {{0, 9, 0, 0, false, 1, 1, true}}, kNone, -1},
#else
                {0.0f, {{80, 1, 0, 0, false, 1, 1, true}}, kNone},
#endif
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed(7, 0u);
#if GA2_FAMILY_IS(B)
                    put32(kGame + 0x2b8u, static_cast<uint32_t>(k.count));
#endif
                    putF(kUnit + kRange, k.range);
                    vector(kUnit + kPosition, 0.0f, 0.0f, 0.0f, 9.0f);
                    for (const Other &o : k.others)
                        place(o);
                    if (k.others[0].index != kGroupIndex)
                        vector(record(kGroupIndex) + kPosition, 0.0f, 0.0f, 0.0f, 0.0f);
                    call(env, guest);
                    const uint32_t owner = k.want == kNone ? record(kGroupIndex)
                                                           : record(static_cast<uint32_t>(k.want));
                    GA2T_CHECK(get32(kUnit + kLeader) == owner);
                    GA2T_CHECK(get32(kUnit + kOrder) == (k.want == kNone ? 0x55u : 2u));
                    checkTail();
                }
        }
    }

    int runW203Aim()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                shapeCases(env);
                searchCases(env);
#if GA2_FAMILY_IS(B)
                // no group: only the virtual call
                for (const int32_t index : {0, -1, static_cast<int32_t>(0x80000000u)})
                {
                    seed(7, 0u);
                    put32(kGame + kIndex, static_cast<uint32_t>(index));
                    call(env, false);
                    GA2T_CHECK(get32(kUnit + kOrder) == 0x55u);
                    checkTail();
                }
                seed(7, 0u); // the table has nothing at the index
                put32(kGame + kIndex, 6u);
                call(env, false);
                GA2T_CHECK(get32(kUnit + kOrder) == 0x55u);
                checkTail();
#endif
            }
        }
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW203Aim);
}
GA2_END_DISC_NS
#endif
