// t195 tests: the static-initializer leaf, the point flip, the queue drop and the panel-slot retire.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kSnap195 = 0x01f00000u;

        // Runs `native` and then `model` from the same seeded state; memory below the stack must come out the same.
        template <class Seed, class Native, class Model>
        void sameAsModel195(Env &env, Seed seed, Native native, Model model, int line)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
            seed();
            native();
            const std::vector<uint8_t> got(mem(0), mem(0) + kSnap195);
            GA2T_CHECK(env.preserved());
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            stubs().reset();
            env.prepare();
            seed();
            model();
            if (std::memcmp(got.data(), mem(0), kSnap195) != 0)
            {
                size_t i = 0;
                while (got[i] == mem(0)[i])
                    ++i;
                std::fprintf(stderr, "t195 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], mem(0)[i]);
                GA2T_CHECK(false);
            }
            else
                GA2T_CHECK(true);
        }

        // ------------------------------------------------------------------------------------------ C02314
        void staticCases(Env &env)
        {
            struct Case
            {
                uint64_t initialize, priority;
                bool clears;
            };
            const Case cases[] = {{1u, 0xffffu, true},          {0u, 0xffffu, false}, {1u, 0xfffeu, false},
                                  {1u, 0x1ffffu, false},        {0x100000001ull, 0xffffu, false},
                                  {1u, 0xffffffffffffull, false}};
            for (const Case &k : cases)
            {
                clearArena();
                env.prepare();
                put32(kData_Word_StaticInit_t195, 0x5a5a5a5au);
                Game_StaticInit_C02314(k.initialize, k.priority);
                GA2T_CHECK(get32(kData_Word_StaticInit_t195) == (k.clears ? 0u : 0x5a5a5a5au));
                GA2T_CHECK(env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C00584
        constexpr uint32_t kSelf = 0x00600000u, kRecord = 0x00601000u, kPacket = 0x00c00000u, kChunk = 0x00dc0000u,
                           kRenderer = 0x00630000u, kFirst = 0x00620000u, kSecond = 0x00624000u;

        void seedDraw195(int32_t kind, uint32_t flags, uint32_t type, int32_t maximum, uint8_t index)
        {
            put32(kData_Obj_PointTables_t190 + 0x30u + 4u * static_cast<uint32_t>(kind), 2u);
            put32(kData_Obj_PointTables_t190 + 0x10u + 4u * static_cast<uint32_t>(kind), 4u);
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (const uint32_t o : {0x1cu, 0x20u, 0x24u, 0x30u, 0x34u, 0x74u})
                put32(kRenderer + o, stubAddress(0));
            put32(kSelf + 8u, type);
            put32(kSelf + 0x10u, flags);
            put32(kSelf + 0x28u, kRecord);
            put32(kRecord + 4u, static_cast<uint32_t>(kind));
            put32(kRecord + 8u, 0x77u);
            put32(kRecord + 0xcu, static_cast<uint32_t>(maximum));
            put32(kRecord + 0x10u, kFirst);
            put32(kRecord + 0x14u, kSecond);
            *mem(kRecord + 0x18u) = 0x55u;
            *mem(kRecord + 0x19u) = index;
            for (uint32_t i = 0; i < 4u; ++i)
            {
                putF(kRecord + 0x1cu + 12u * i, 1.5f + static_cast<float>(i));
                putF(kRecord + 0x1cu + 12u * i + 4u, -2.0f * static_cast<float>(i));
                put32(kRecord + 0x1cu + 12u * i + 8u, 0xff804020u + i);
            }
        }

        void flipCases(Env &env)
        {
            struct Case
            {
                bool object;
                uint32_t type, flags;
                int32_t maximum;
                int64_t count;
                uint8_t index;
                int32_t kind;
                int32_t limit;
                uint8_t next;
            };
            const Case cases[] = {
                {false, 2u, 0x10000u, 4, 3, 0u, 0, 0, 0},   {true, 1u, 0x10000u, 4, 3, 0u, 0, 0, 0},
                {true, 2u, 0xfffeffffu, 4, 3, 0u, 0, 0, 0}, {true, 2u, 0x10000u, 4, 3, 0u, 1, 3, 1},
                {true, 2u, 0x90011u, 2, 4, 1u, 0, 2, 0},    {true, 2u, 0x10000u, 3, 3, 0xffu, 2, 3, 0},
                {true, 2u, 0x10000u, 4, -1, 0u, 0, -1, 1},  {true, 2u, 0x10000u, 4, 0x100000000ll, 2u, 0, 4, 1},
                {true, 2u, 0x10000u, -5, -2, 0xfeu, 0, -5, 1},
            };
            for (const Case &k : cases)
            {
                const bool runs = k.object && k.type == 2u && (k.flags & 0x10000u) != 0u;
                sameAsModel195(
                    env, [&] { seedDraw195(k.kind, k.flags, k.type, k.maximum, k.index); },
                    [&] { Common_FlipAndDrawPoints_C00584(0x1234u, k.object ? kSelf : 0u, k.count); },
                    [&] {
                        if (!runs)
                            return;
                        put32(kSelf + 0x10u, k.flags & ~0x10000u);
                        put32(kRecord + 8u, static_cast<uint32_t>(k.limit));
                        *mem(kRecord + 0x18u) = k.next;
                        (void)Common_DrawColorPoints_C00523(gptr<void>(k.next != 0u ? kSecond : kFirst), k.kind,
                                                            gptr<void>(kRecord + 0x1cu), k.limit);
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------ C02959
        constexpr uint32_t kOwner = 0x00600000u, kTree = 0x00601000u, kManager = 0x00640000u, kHolder = 0x00650000u,
                           kEntries = 0x00651000u, kEntry = 0x00652000u, kBank = 0x00653000u, kSource = 0x00654000u,
                           kHandles = 0x00660000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u, kIndex = 0x4f0u;
#else
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u, kIndex = 0x450u;
#endif

        void seedScene195(bool tree, bool entry)
        {
            put32(kOwner + 4u, tree ? kTree : 0u);
            put32(kTree + 0x30u, 0x1234u);
            put32(kData_Word_C00090_HandleTable_t131, kHandles);
            put32(kData_Ptr_ObjMgr_t195, kManager);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kHolder + 0xcu, kEntries);
            put32(kManager + kGuard, 0x20u);
            put32(kManager + kCurrent, 0x20u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kManager + 0x448u, 3u);
#else
            put32(kManager + kIndex, 3u);
#endif
            put32(kEntries + 3u * 4u, entry ? kEntry : 0u);
            put32(kData_Ptr_2badf0_t119, kBank);
            put32(kData_KeyedEntryTablePtr, kBank);
            put32(kBank + 4u, kSource);
        }

        void dropCases(Env &env)
        {
            for (const bool tree : {false, true})
                for (const bool entry : {false, true})
                {
                    clearArena();
                    env.prepare();
                    seedScene195(tree, entry);
                    Game_DropQueueAndSetBankSource_C02959(gptr<void>(kOwner));
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(get32(kOwner + 4u) == 0u);
                    GA2T_CHECK((get32(kManager + kCurrent) & 0x20u) == (tree ? 0u : 0x20u));
                    GA2T_CHECK(get32(kSource + 0x20u) == (tree && entry ? kEntry + 0x20u : 0u));
                }
            // With the manager's guard clear and no entry nothing later reaches the word, so the tree walk's handle stays
            // at the bottom of the frames (0x20, 0x10, 0x30).
            clearArena();
            env.prepare();
            seedScene195(true, false);
            put32(kManager + kGuard, 0u);
            Game_DropQueueAndSetBankSource_C02959(gptr<void>(kOwner));
            GA2T_CHECK(get32(kStack - 0x60u) == 0x1234u);
        }

        // ------------------------------------------------------------------------------------------ C03421
        constexpr uint32_t kSlots = 0x00600000u, kRecords = 0x00610000u, kNodes = 0x00620000u, kLinks = 0x00621000u;

        void retireCases(Env &env)
        {
            struct Case
            {
                bool incoming, outgoing, parts;
                uint64_t bits;
                uint32_t index;
            };
            const Case cases[] = {{false, true, true, 1u, 0u},           {true, false, false, 1u, 1u},
                                  {true, false, true, 0u, 2u},           {true, true, true, 1u, 3u},
                                  {true, true, true, 0u, 0u},            {true, true, false, 0x100000000ull, 1u},
                                  {true, false, false, 0x100000000ull, 2u}};
            for (const Case &k : cases)
            {
                clearArena();
                env.prepare();
                t181test::seedDefaultHeap();
                const uint32_t empty = t181test::heapUsed();
                uint32_t panels[4]{};
                for (uint32_t &panel : panels)
                {
                    panel = t181test::heapTake(0x200u);
                    std::memset(mem(panel), 0, 0x200u);
                }
                const uint32_t full = t181test::heapUsed();
                for (const auto &[pool, first] : {std::pair<uint32_t, uint32_t>{kData_Pool_Panels_t195, kRecords},
                                                  {kData_Pool_CgNodes_t173, kNodes}})
                {
                    std::memset(mem(pool), 0, 0x14u);
                    put32(pool, first);
                    put32(pool + 4u, 0x100u);
                    put32(pool + 8u, 4u);
                }
                const uint32_t slot = kSlots + 0x50u + 8u * k.index;
                const uint32_t in = kRecords, out = kRecords + 0x100u;
                put32(slot, k.incoming ? in : 0u);
                put32(slot + 4u, k.outgoing ? out : 0u);
                for (uint32_t r = 0; r < 2u; ++r)
                {
                    const uint32_t record = r == 0u ? in : out, node = kNodes + 0x100u * r, links = kLinks + 0x40u * r;
                    put32(record + 4u, 0x00630000u);
                    put32(record + 0x1cu, 0x42800000u);
                    put32(record + 0x20u, 0x42000000u);
                    if (!k.parts)
                        continue;
                    put32(record + 0x10u, panels[2u * r]);
                    put32(record + 0x14u, panels[2u * r + 1u]);
                    put32(record + 0x18u, node);
                    put32(node, links);             // next
                    put32(node + 4u, links + 0x20u); // previous
                    put32(node + 8u, 7u);            // a type that holds nothing
                }
                env.prepare();
                Game_RetirePanelSlot_C03421(gptr<void>(kSlots), k.index, k.bits);
                GA2T_CHECK(env.preserved());
                const bool outReleased = k.incoming && k.outgoing, inReleased = k.incoming && k.bits == 0u,
                           moved = k.incoming && k.bits != 0u;
                GA2T_CHECK(get32(slot) == 0u);
                GA2T_CHECK(get32(slot + 4u) == (moved ? in : !k.incoming && k.outgoing ? out : 0u));
                const uint32_t released = (outReleased ? 1u : 0u) + (inReleased ? 1u : 0u);
                GA2T_CHECK(get32(kData_Pool_Panels_t195 + 0xcu) == released);
                GA2T_CHECK(get32(kData_Pool_Panels_t195 + 0x10u) == (inReleased ? in : outReleased ? out : 0u));
                GA2T_CHECK(get32(kData_Pool_CgNodes_t173 + 0xcu) == (k.parts ? released : 0u));
                if (k.parts && released == 2u)
                    GA2T_CHECK(t181test::heapUsed() == empty);
                if (released == 0u || !k.parts)
                    GA2T_CHECK(t181test::heapUsed() == full);
                if (k.parts && released == 1u)
                    GA2T_CHECK(t181test::heapUsed() < full && t181test::heapUsed() > empty);
                for (uint32_t r = 0; r < 2u; ++r)
                {
                    const uint32_t record = r == 0u ? in : out;
                    const bool gone = r == 0u ? inReleased : outReleased;
                    if (!k.parts)
                        continue;
                    GA2T_CHECK(get32(record + 0x10u) == (gone ? 0u : panels[2u * r]));
                    GA2T_CHECK(get32(record + 0x14u) == (gone ? 0u : panels[2u * r + 1u]));
                    GA2T_CHECK(get32(record + 0x18u) == (gone ? 0u : kNodes + 0x100u * r));
                    GA2T_CHECK(get32(kLinks + 0x40u * r + 0x20u) == (gone ? kLinks + 0x40u * r : 0u));
                }
                // the slide state: its bit 0 sets the step at +0x34; the outgoing record never gets it
                if (k.incoming && !inReleased)
                    GA2T_CHECK(get32(in + 0x34u) == ((k.bits & 1u) != 0u ? 0x3f800000u : 0u));
                GA2T_CHECK(get32(out + 0x34u) == 0u);
            }
        }
    }

    int runW195Game()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        staticCases(env);
        flipCases(env);
        dropCases(env);
        retireCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW195Game);
}
GA2_END_DISC_NS
