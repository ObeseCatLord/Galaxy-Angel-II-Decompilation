// t227 tests: voice requests, exception support, the stream read, the music fade and the movie stream. Expected values
// come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_d1_support.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kSelf227 = 0x00a00000u, kEntry227 = 0x00a21000u, kVtable227 = 0x00a21800u,
                           kSend227 = 0x00a22000u, kSendB227 = 0x00a24000u, kRecords227 = 0x00a26000u,
                           kRecordsB227 = 0x00a27000u, kHeader227 = 0x00a28000u, kRows227 = 0x00a29000u,
                           kBlock227 = 0x00b00000u;
        constexpr uint32_t perDisc227(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            const uint32_t values[5]{a, b, c, d, e}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
            return values[GA2_DISC];
        }
        constexpr uint32_t kDefaultHeap227 = perDisc227(0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u);

        // A world's scheduler runs once: before another call in the same world it is started again (its semaphores are gone).
        void again227(World &world)
        {
            world.ctx.pc = kMainPc;
            set(world.ctx, 29u, kSp);
            world.runtime.eeScheduler().reset(world.ram, world.ctx);
        }

        template <class Body>
        void thread227(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                body();
            });
        }

        // The Scream driver's send buffer 0 empty, its commits held: command n is at +0x10 and after, record n at n * 16.
        void seedScream227(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend227);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB227);
            std::memset(mem(kSend227), 0xcc, 0x1200u);
            std::memset(mem(kRecords227), 0xcc, 0x100u);
            put32(kSend227, 0u);
            put32(kData_Word_ScreamFree_t200, 0xff0u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0xff0u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords227);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecordsB227);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }
        // the command at byte `at` of the queued data: number, size, words; returns the offset behind it
        uint32_t screamCommand227(uint32_t at, uint32_t number, const std::vector<uint32_t> &words)
        {
            const uint32_t p = kSend227 + 0x10u + at;
            GA2T_CHECK(half(p) == number);
            GA2T_CHECK(half(p + 2u) == 4u * words.size());
            for (uint32_t i = 0; i < words.size(); ++i)
                GA2T_CHECK(get32(p + 4u + 4u * i) == words[i]);
            return at + 4u + 4u * static_cast<uint32_t>(words.size());
        }
        void screamRecord227(uint32_t index, uint32_t callback, uint64_t userData)
        {
            GA2T_CHECK(get32(kRecords227 + 16u * index) == callback);
            GA2T_CHECK(get64(kRecords227 + 16u * index + 8u) == userData);
        }

        // ------------------------------------------------------------------------------------------- C00829, C00830
        void releaseCases227()
        {
            { // no entry
                World world;
                seedScream227(world);
                put32(kSelf227, 0u);
                int32_t a = 77;
                uint64_t b = 77u;
                thread227(world, [&] {
                    a = Game_ReleaseVoiceSlot_C00829(gptr<void>(kSelf227));
                    b = Game_DestroyVoiceSlot_C00830(gptr<void>(kSelf227), 0x100000000ull);
                });
                GA2T_CHECK(a == 0 && b == 0u);
                GA2T_CHECK(get32(kSend227) == 0u);
            }
            { // a sounding entry: command 0x11, state 5; the release keeps the slot
                World world;
                seedScream227(world);
                put32(kSelf227, kEntry227);
                put32(kEntry227, 0x100u);
                put32(kEntry227 + 4u, 0x4242u);
                put32(kEntry227 + 8u, 2u);
                int32_t a = 77;
                thread227(world, [&] { a = Game_ReleaseVoiceSlot_C00829(gptr<void>(kSelf227)); });
                GA2T_CHECK(a == 1);
                GA2T_CHECK(get32(kSelf227) == kEntry227 && get32(kEntry227) == 0x100u);
                GA2T_CHECK(get32(kEntry227 + 4u) == 0u && get32(kEntry227 + 8u) == 5u);
                (void)screamCommand227(0u, 0x11u, {0x4242u});
            }
            { // the destructor detaches: slot cleared, flag 0x10
                World world;
                seedScream227(world);
                put32(kSelf227, kEntry227);
                put32(kEntry227, 0x100u);
                put32(kEntry227 + 4u, 0x4242u);
                uint64_t b = 77u;
                thread227(world, [&] { b = Game_DestroyVoiceSlot_C00830(gptr<void>(kSelf227), 2u); });
                GA2T_CHECK(b == 0u);
                GA2T_CHECK(get32(kSelf227) == 0u && get32(kEntry227) == 0x110u);
                GA2T_CHECK(get32(kEntry227 + 4u) == 0u && get32(kEntry227 + 8u) == 5u);
            }
            // bit 0 of the flags: the slot goes back to the default heap, as a direct release of it does
            uint64_t results[2]{};
            uint32_t next[2]{};
            std::vector<uint8_t> heaps[2];
            for (uint32_t side = 0; side < 2u; ++side)
            {
                World world;
                seedScream227(world);
                seedHeap(kDefaultHeap227, kBlock227);
                uint32_t slot = 0u;
                thread227(world, [&] {
                    slot = C00059(0x40u).addr;
                    put32(slot, 0u);
                    if (side == 0u)
                        results[side] = Game_DestroyVoiceSlot_C00830(gptr<void>(slot), 0x100000001ull);
                    else
                        results[side] = C00060(gptr<void>(slot));
                    next[side] = C00059(0x40u).addr;
                });
                GA2T_CHECK(slot != 0u);
                heaps[side].assign(mem(kBlock227), mem(kBlock227) + 0x400u);
            }
            GA2T_CHECK(results[0] == results[1] && next[0] == next[1]);
            GA2T_CHECK(heaps[0] == heaps[1]);
        }

        // ------------------------------------------------------------------------------------------- C00657
        void managerCases227()
        {
            constexpr uint32_t kStreams = GA2_DISC_IS(EIGOU_1) ? 0xf4u : 0xccu;
            const auto seedManager = [&](uint32_t self) {
                std::memset(mem(self), 0, 0x200u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(self + kStreams + 0x48u * i, 0xffffffffu);
                    put32(self + kStreams + 0x48u * i + 8u, 0xffffffffu);
                }
                put32(self + 0xa4u, 0x77u); // the word C00662 clears (+0x9c of the record at +8)
            };
            for (const uint64_t flags : {0ull, 0x100000000ull})
            {
                World world;
                seedManager(kSelf227);
                uint64_t result = 77u;
                thread227(world, [&] { result = Game_DestroyVoiceManager_C00657(gptr<void>(kSelf227), flags); });
                GA2T_CHECK(result == 1u);
                GA2T_CHECK(get32(kSelf227 + 0xa4u) == 0u);
            }
            uint64_t results[2]{};
            uint32_t next[2]{};
            for (uint32_t side = 0; side < 2u; ++side)
            {
                World world;
                seedHeap(kDefaultHeap227, kBlock227);
                uint32_t self = 0u;
                thread227(world, [&] {
                    self = C00059(0x200u).addr;
                    seedManager(self);
                    if (side == 0u)
                        results[side] = Game_DestroyVoiceManager_C00657(gptr<void>(self), 0x100000001ull);
                    else
                    {
                        (void)Game_ReleaseVoiceManager_C00658(gptr<void>(self));
                        results[side] = C00060(gptr<void>(self));
                    }
                    next[side] = C00059(0x200u).addr;
                });
                GA2T_CHECK(self != 0u);
            }
            GA2T_CHECK(results[0] == results[1] && next[0] == next[1]);
        }

        // ------------------------------------------------------------------------------------- C00836, C00837, C00838
        constexpr uint32_t kStartCallback227 = perDisc227(0x0012f238u, 0x0012fab0u, 0x0012f8f8u, 0x0012fc10u, 0x0012fab0u);

        void seedEntry227(uint32_t state)
        {
            put32(kSelf227, kEntry227);
            std::memset(mem(kEntry227), 0, 0x40u);
            put32(kEntry227 + 4u, 0x1111u);
            put32(kEntry227 + 8u, state);
            put32(kEntry227 + 0x14u, 7u);
            put32(kEntry227 + 0x18u, 3u);
            put32(kEntry227 + 0x1cu, 0x1c1cu);
            put32(kEntry227 + 0x20u, 0x2020u);
            put32(kData_Word_VoiceManager_t227, kSelf227 + 0x100u);
            for (uint32_t i = 0; i < 360u; ++i)
                put32(kData_Table_ScreamGroupVolume_t227 + 4u * i, 0x7000u + i);
        }
        // the command of C00805: handle, the change bits, clip, the volume of the angle, +0x1c, +0x20
        void started227(uint32_t changed, uint32_t clip, uint32_t angle, uint32_t word1c, uint32_t word20)
        {
            GA2T_CHECK(get32(kEntry227) == 0x88u);
            GA2T_CHECK(get32(kEntry227 + 0x24u) == 0u);
            (void)screamCommand227(0u, 0x1du, {0x1111u, changed, clip, 0x7000u + angle, word1c, word20});
            screamRecord227(0u, kStartCallback227, kEntry227);
        }
        void silent227(uint32_t changed)
        {
            GA2T_CHECK(get32(kEntry227) == 0u);
            GA2T_CHECK(get32(kEntry227 + 0x24u) == changed);
            GA2T_CHECK(get32(kSend227) == 0u);
        }

        void setterCases227()
        {
            { // clip: empty slot, unchanged word, a clip with upper bits, the start
                World world;
                seedScream227(world);
                seedEntry227(3u);
                put32(kSelf227 + 0x40u, 0u);
                thread227(world, [&] {
                    Game_SetVoiceClip_C00837(gptr<void>(kSelf227 + 0x40u), 1, 1u);
                    Game_SetVoiceClip_C00837(gptr<void>(kSelf227), 7, 1u);
                });
                silent227(0u);
                again227(world);
                thread227(world, [&] { Game_SetVoiceClip_C00837(gptr<void>(kSelf227), 0x100000007ll, 0u); });
                GA2T_CHECK(get32(kEntry227 + 0x14u) == 7u);
                silent227(1u);
                put32(kEntry227 + 0x24u, 4u);
                again227(world);
                thread227(world, [&] { Game_SetVoiceClip_C00837(gptr<void>(kSelf227), 9, 0x100000000ull); });
                GA2T_CHECK(get32(kEntry227 + 0x14u) == 9u);
                started227(5u, 9u, 3u, 0x1c1cu, 0x2020u);
            }
            // angle: the wrap into [.., 360) with 64-bit compares and 32-bit sums
            struct Angle
            {
                int64_t in;
                uint32_t stored;
            };
            const Angle angles[] = {{-1, 359u},
                                    {-721, 359u},
                                    {360, 0u},
                                    {725, 5u},
                                    {0x100000005ll, 0xfffffe9du},
                                    {static_cast<int64_t>(0xffffffff00000001ull), 1u}};
            for (const Angle &k : angles)
            {
                World world;
                seedScream227(world);
                seedEntry227(3u);
                thread227(world, [&] { Game_SetVoiceAngle_C00838(gptr<void>(kSelf227), k.in, 0u); });
                GA2T_CHECK(get32(kEntry227 + 0x18u) == k.stored);
                silent227(4u);
            }
            {
                World world;
                seedScream227(world);
                seedEntry227(4u);
                put32(kSelf227 + 0x40u, 0u);
                thread227(world, [&] {
                    Game_SetVoiceAngle_C00838(gptr<void>(kSelf227 + 0x40u), 1, 1u);
                    Game_SetVoiceAngle_C00838(gptr<void>(kSelf227), 363, 1u); // wraps to the stored 3
                });
                silent227(0u);
                again227(world);
                thread227(world, [&] { Game_SetVoiceAngle_C00838(gptr<void>(kSelf227), 370, 1u); });
                GA2T_CHECK(get32(kEntry227 + 0x18u) == 10u);
                started227(4u, 7u, 10u, 0x1c1cu, 0x2020u);
            }
            { // all four words; a1 is not read
                World world;
                seedScream227(world);
                seedEntry227(3u);
                put32(kSelf227 + 0x40u, 0u);
                thread227(world, [&] {
                    Game_SetVoiceParameters_C00836(gptr<void>(kSelf227 + 0x40u), 0u, 1, 2, 3, 4, 1u);
                    // nothing changes and +0x24 is zero: no start
                    Game_SetVoiceParameters_C00836(gptr<void>(kSelf227), 0x5555u, 7, 363, 0x1c1c, 0x2020, 1u);
                });
                silent227(0u);
                again227(world);
                thread227(world, [&] {
                    Game_SetVoiceParameters_C00836(gptr<void>(kSelf227), 0u, 8, -1, 0x1c1c, 0x2020, 0u);
                });
                GA2T_CHECK(get32(kEntry227 + 0x14u) == 8u && get32(kEntry227 + 0x18u) == 359u);
                silent227(5u);
                again227(world);
                thread227(world, [&] {
                    Game_SetVoiceParameters_C00836(gptr<void>(kSelf227), 0u, 8, 359, 0x100001c1cll, 0x2121, 1u);
                });
                started227(0x1du, 8u, 359u, 0x1c1cu, 0x2121u);
                GA2T_CHECK(get32(kEntry227 + 0x1cu) == 0x1c1cu && get32(kEntry227 + 0x20u) == 0x2121u);
            }
            { // no change now, but +0x24 is left over from before: the start happens
                World world;
                seedScream227(world);
                seedEntry227(3u);
                put32(kEntry227 + 0x24u, 2u);
                thread227(world, [&] {
                    Game_SetVoiceParameters_C00836(gptr<void>(kSelf227), 0u, 7, 3, 0x1c1c, 0x2020, 1u);
                });
                started227(2u, 7u, 3u, 0x1c1cu, 0x2020u);
            }
        }

        // ------------------------------------------------------------------------------------------- C00806
        void playCases227()
        {
            constexpr uint32_t kCallback = perDisc227(0x0012f1a8u, 0x0012fa20u, 0x0012f868u, 0x0012fb80u, 0x0012fa20u);
            constexpr uint32_t kMgr = kSelf227 + 0x100u, kActive = kSelf227 + 0x200u, kFirst = kSelf227 + 0x220u,
                               kNode = kSelf227 + 0x240u, kFree = kSelf227 + 0x260u;
            const uint32_t lists = kData_Obj_SoundList_t227;
            struct Case
            {
                uint32_t flags, word10, count;
                int32_t result;
            };
            const Case cases[] = {{0x100u, 0xffffffffu, 0u, 1},
                                  {0x100u, 0x87654321u, 0u, 1},
                                  {0u, 0x00120034u, 3u, 1},
                                  {0u, 0x00120034u, 0x100u, 0}};
            for (const Case &k : cases)
            {
                World world;
                seedScream227(world);
                seedEntry227(3u);
                put32(kEntry227, k.flags);
                put32(kEntry227 + 4u, 0u);
                put32(kEntry227 + 0x10u, k.word10);
                put32(kEntry227 + 0x24u, 0x55u);
                put32(kEntry227 + 0xcu, 0x66u);
                put32(kMgr, kVtable227);
                putHalf(kVtable227 + 0x20u, 0xfff0u); // this adjustment -16
                put32(kVtable227 + 0x24u, t115test::stubAddress(0));
                put32(lists + 4u, kActive);
                put32(lists + 0xcu, kNode);
                put32(lists + 0x18u, k.count);
                put32(kNode, kFree);
                put32(kFree + 4u, kNode);
                put32(kActive, kFirst);
                put32(kFirst + 4u, kActive);
                world.runtime.registerFunction(t115test::stubAddress(0), &t115test::stubHandler<0>);
                t115test::stubs().reset();
                t115test::stubs().results[0] = {0x2468u};
                int32_t result = 77;
                thread227(world, [&] { result = Game_PlayVoiceEntry_C00806(gptr<void>(kMgr), gptr<void>(kSelf227)); });
                GA2T_CHECK(result == k.result);
                const auto &seen = t115test::stubs().seen;
                if (k.result == 0)
                {
                    GA2T_CHECK(seen.empty() && get32(kEntry227) == 0u && get32(lists + 0xcu) == kNode);
                    continue;
                }
                const uint32_t high = k.word10 == 0xffffffffu ? 0xffffffffu : (k.word10 == 0x87654321u ? 0xffff8765u : 0x12u);
                const uint32_t low = k.word10 == 0xffffffffu ? 0xffffffffu : (k.word10 == 0x87654321u ? 0x4321u : 0x34u);
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == kMgr - 16u);
                    GA2T_CHECK(seen[0].a1 == sx(high));
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].a2) == 0x128u);
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].a3) == ~k.word10);
                }
                GA2T_CHECK(get32(kEntry227) == 0x128u && get32(kEntry227 + 8u) == 1u);
                GA2T_CHECK(get32(kEntry227 + 0x24u) == 0u && get32(kEntry227 + 0xcu) == 0u);
                (void)screamCommand227(0u, 0x0du, {0x2468u, low, 7u, 0x7003u, 0x1c1cu, 0x2020u});
                screamRecord227(0u, kCallback, kEntry227);
                if (k.flags == 0u)
                {
                    GA2T_CHECK(get32(lists + 0xcu) == kFree && get32(kFree + 4u) == lists + 0xcu);
                    GA2T_CHECK(get32(kNode + 4u) == kActive && get32(kNode + 8u) == kEntry227);
                    GA2T_CHECK(get32(kNode) == kFirst && get32(kFirst + 4u) == kNode && get32(kActive) == kNode);
                    GA2T_CHECK(get32(lists + 0x18u) == k.count + 1u);
                }
                else
                    GA2T_CHECK(get32(lists + 0xcu) == kNode && get32(lists + 0x18u) == k.count);
            }
            { // an empty slot: C00807 answers 0
                World world;
                put32(kSelf227, 0u);
                int32_t result = 77;
                thread227(world, [&] { result = Game_PlayVoiceEntry_C00806(gptr<void>(kMgr), gptr<void>(kSelf227)); });
                GA2T_CHECK(result == 0);
            }
        }

        // ------------------------------------------------------------------------------------------- C00817
        void reportCases227()
        {
            constexpr uint32_t kCallback = perDisc227(0x0012fb18u, 0x00130390u, 0x001301d8u, 0x001304f0u, 0x00130390u);
            constexpr uint32_t kMgr = kSelf227 + 0x100u;
            for (const bool equal : {true, false})
            {
                World world;
                seedScream227(world);
                t157test::seedStdio();
                std::memcpy(mem(kData_Str_VoiceReport_t227), "%d %d %d %d %d %d", 18u);
                put32(kData_Table_VoiceMasks_t227, 0xff00000fu);
                put32(kData_Table_VoiceMasks_t227 + 4u, 0xffffffffu);
                put32(kData_Word_VoiceManager_t227, kMgr);
                std::memset(mem(kMgr), 0, 0x100u);
                const struct
                {
                    uint32_t slot, state, flags;
                } entries[] = {{0u, 0u, 0x100u}, {3u, 5u, 0u}, {4u, 5u, 0x100u}, {23u, 3u, 0u}, {24u, 3u, 0u}};
                for (uint32_t i = 0; i < 5u; ++i)
                {
                    const uint32_t entry = kEntry227 + 0x20u * i;
                    put32(entry, entries[i].flags);
                    put32(entry + 8u, entries[i].state);
                    put32(kMgr + 8u + 4u * entries[i].slot, entry);
                }
                put32(kData_Word_SoundListCount_t227, 5u);
                put32(kData_Word_VoiceFreeCount_t227, 7u);
                put32(kData_Word_VoiceReportLeft_t227, 9u);
                put32(kData_Word_VoiceReportRight_t227, equal ? 9u : 8u);
                const uint32_t text = kData_Obj_DebugText_t227;
                std::memset(mem(text), 0, 0x40u);
                put32(text + 0xcu, 64u);
                put32(text + 0x10u, 4u);
                put32(text + 0x14u, kRows227);
                put32(text + 0x1cu, 4u);
                std::memset(mem(kRows227), 0, 0x100u);
                thread227(world, [&] { Game_ReportVoiceCounts_C00817(); });
                uint32_t at = screamCommand227(0u, 0x27u, {0u});
                (void)screamCommand227(at, 0x27u, {1u});
                screamRecord227(0u, kCallback, 0u);
                screamRecord227(1u, kCallback, 1u);
                const std::string row(reinterpret_cast<const char *>(mem(kRows227)));
                GA2T_CHECK(row == (equal ? "4 24 5 7 4 2" : ""));
                GA2T_CHECK(get32(text + 0x24u) == (equal ? 1u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------------- C00620
        struct Allocation227
        {
            uint64_t a0, a1, a2, a3, t0, t1;
            unsigned calls;
        };
        Allocation227 g_allocation227{};
        struct Allocated227
        {
        };
        void allocator227(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_allocation227 = {get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u),
                               get(*ctx, 8u), get(*ctx, 9u), g_allocation227.calls + 1u};
            throw Allocated227{};
        }

        // Only the call of the allocator: everything behind it talks to the IOP.
        void voiceInitCases227()
        {
            World world;
            constexpr uint32_t kAllocator = kSelf227, kFunction = 0x002bff00u;
            put32(kAllocator, 0x77u);
            put32(kAllocator + 4u, kFunction);
            world.runtime.registerFunction(kFunction, &allocator227);
            g_allocation227 = {};
            thread227(world, [&] {
                try
                {
                    (void)Game_InitVoiceSystem_C00620(gptr<void>(kAllocator), 0u);
                }
                catch (const Allocated227 &)
                {
                }
            });
            GA2T_CHECK(g_allocation227.calls == 1u);
            GA2T_CHECK(g_allocation227.a0 == 0x77u && g_allocation227.a1 == 0x1700u && g_allocation227.a2 == 0x10u);
            GA2T_CHECK(static_cast<uint32_t>(g_allocation227.a3) ==
                       perDisc227(0x2db070u, 0x2f7880u, 0x2dcbf0u, 0x305b00u, 0x2f8980u));
            GA2T_CHECK(static_cast<uint32_t>(g_allocation227.t0) ==
                       perDisc227(0x2db080u, 0x2f7890u, 0x2dcc00u, 0x305b10u, 0x2f8990u));
            GA2T_CHECK(g_allocation227.t1 == 0x43u);
        }

        // ------------------------------------------------------------------------------------------- C05593
        constexpr uint32_t kTop227 = 0x00a40000u, kState227 = 0x00a30000u, kInsn227 = 0x00a31000u,
                           kInfo227 = 0x00a31800u, kPc227 = 0x00a31900u, kObject227 = 0x00a32000u,
                           kLists227 = 0x00a33000u, kRaise227 = 0x002bfe40u, kReent227 = 0x00a34000u,
                           kHandlers227 = 0x00a34800u;

        void enter227(d1::Rig &rig)
        {
            rig.f.enter(d1::kNativePc);
            rig.f.ctx->in_delay_slot = false;
        }

        void pushCases227()
        {
            constexpr uint32_t kDestructor = perDisc227(0x00263d80u, 0x0027f988u, 0x00265830u, 0x0028c708u, 0x002809f8u);
            constexpr uint32_t kEhStub = 0x002bff00u, kHead = kObject227 + 0x100u;
            d1::Rig rig;
            enter227(rig);
            d1::seedNewlibHeap(kTop227, 0x4000u);
            rig.armLock();
            rig.f.runtime.registerFunction(kEhStub, &t115test::stubHandler<0>);
            t115test::stubs().reset();
            t115test::stubs().results[0] = {kHead - 8u};
            put32(kData_Word_EhInfoFn_t111, kEhStub);
            put32(kHead, 0x00123450u);
            std::memset(mem(kTop227 + 8u), 0xcc, 0x40u);
            const uint32_t result = Libc_PushExceptionInfo_C05593(0x11112222u, 0x33334444u, 0x55556666u);
            const uint32_t record = kTop227 + 8u;
            GA2T_CHECK(result == kHead && get32(kHead) == record);
            GA2T_CHECK(get32(record) == kDestructor);
            GA2T_CHECK(half(record + 4u) == 4u && half(record + 6u) == 1u);
            GA2T_CHECK(get32(record + 8u) == 0x11112222u && get32(record + 0x28u) == 0x11112222u);
            GA2T_CHECK(get32(record + 0xcu) == 0x33334444u && get32(record + 0x10u) == 0x55556666u);
            GA2T_CHECK(get32(record + 0x14u) == 0u && get32(record + 0x18u) == 0x00123450u);
            GA2T_CHECK(get64(record + 0x20u) == 0u);
            GA2T_CHECK(get32(record + 0x1cu) == 0xccccccccu && get32(record + 0x2cu) == 0xccccccccu);
            GA2T_CHECK(t115test::stubs().seen.size() == 1u);
        }

        // ------------------------------------------------------------------------------------------- C05564
        void fde227(uint32_t at, uint32_t cie, uint32_t begin, uint32_t range)
        {
            put32(at, 12u);
            put32(at + 4u, cie);
            put32(at + 8u, begin);
            put32(at + 12u, range);
        }
        void frameInitCases227()
        {
            constexpr uint32_t kFdes = kLists227, kFdes2 = kLists227 + 0x100u, kArray = kLists227 + 0x200u;
            const auto seedObject = [](uint32_t begin, uint32_t single, uint32_t array, uint32_t count) {
                put32(kObject227, begin);
                put32(kObject227 + 4u, 0x1234u);
                put32(kObject227 + 8u, single);
                put32(kObject227 + 0xcu, array);
                put32(kObject227 + 0x10u, count);
            };
            const auto seedLists = [] {
                std::memset(mem(kFdes), 0, 0x300u);
                fde227(kFdes, 0u, 0x9999u, 0x10u); // a CIE
                fde227(kFdes + 16u, 20u, 0x2000u, 0x100u);
                fde227(kFdes + 32u, 36u, 0x1000u, 0x80u);
                fde227(kFdes2, 4u, 0x3000u, 0x40u);
            };
            const auto run = [](d1::Rig &rig, uint32_t top, uint32_t size) {
                enter227(rig);
                d1::seedNewlibHeap(top, size);
                rig.armLock();
                frame_init(gptr<void>(kObject227));
            };
            { // an empty list: no table, the range stays empty
                d1::Rig rig;
                enter227(rig);
                put32(kFdes, 0u);
                seedObject(0u, kFdes, 0u, 55u);
                run(rig, kTop227, 0x4000u);
                GA2T_CHECK(get32(kObject227) == 0xffffffffu && get32(kObject227 + 4u) == 0u);
                GA2T_CHECK(get32(kObject227 + 0xcu) == 0u && get32(kObject227 + 0x10u) == 0u);
            }
            { // a ranged object with no entries: nothing but the count
                d1::Rig rig;
                enter227(rig);
                seedObject(0x500u, kFdes, 0u, 0u);
                run(rig, kTop227, 0x4000u);
                GA2T_CHECK(get32(kObject227) == 0x500u && get32(kObject227 + 4u) == 0x1234u);
                GA2T_CHECK(get32(kObject227 + 0xcu) == 0u && get32(kObject227 + 0x10u) == 0u);
            }
            { // one list: counted, sorted, the table replaces +0xc
                d1::Rig rig;
                enter227(rig);
                seedLists();
                seedObject(0u, kFdes, 0u, 55u);
                run(rig, kTop227, 0x4000u);
                const uint32_t table = get32(kObject227 + 0xcu);
                GA2T_CHECK(table == kTop227 + 8u);
                GA2T_CHECK(get32(kObject227 + 0x10u) == 2u);
                GA2T_CHECK(get32(table) == kFdes + 32u && get32(table + 4u) == kFdes + 16u);
                GA2T_CHECK(get32(kObject227) == 0x1000u && get32(kObject227 + 4u) == 0x2100u);
            }
            { // an array of lists
                d1::Rig rig;
                enter227(rig);
                seedLists();
                put32(kArray, kFdes);
                put32(kArray + 4u, kFdes2);
                put32(kArray + 8u, 0u);
                seedObject(0u, 0u, kArray, 55u);
                run(rig, kTop227, 0x4000u);
                const uint32_t table = get32(kObject227 + 0xcu);
                GA2T_CHECK(table != kArray && get32(kObject227 + 0x10u) == 3u);
                GA2T_CHECK(get32(table) == kFdes + 32u && get32(table + 4u) == kFdes + 16u && get32(table + 8u) == kFdes2);
                GA2T_CHECK(get32(kObject227) == 0x1000u && get32(kObject227 + 4u) == 0x3040u);
            }
            { // no memory and no range yet: the range is still worked out, +0xc stays
                d1::Rig rig;
                enter227(rig);
                seedLists();
                seedObject(0u, kFdes, 0u, 55u);
                put32(kData_Word_Brk_C05801, 0x7f000000u);
                run(rig, kTop227, 0x10u);
                GA2T_CHECK(get32(kObject227 + 0xcu) == 0u && get32(kObject227 + 0x10u) == 2u);
                GA2T_CHECK(get32(kObject227) == 0x1000u && get32(kObject227 + 4u) == 0x2100u);
            }
        }

        // ------------------------------------------------------------------------------------------- C05568
        struct Raised227
        {
        };
        void raise227(uint8_t *, R5900Context *, PS2Runtime *) { throw Raised227{}; }

        uint32_t run227(const std::vector<uint8_t> &bytes, uint32_t at = kInsn227)
        {
            std::memcpy(mem(at), bytes.data(), bytes.size());
            return execute_cfa_insn(gptr<const uint8_t>(at), gptr<void>(kState227), gptr<void>(kInfo227),
                                    gptr<uint32_t>(kPc227))
                .addr;
        }
        void clearState227()
        {
            std::memset(mem(kState227), 0, 0x480u);
            putHalf(kState227 + 0x3f8u, 29u);
            put32(kPc227, 0x1000u);
            put32(kInfo227 + 8u, 4u);
            put32(kInfo227 + 0xcu, static_cast<uint32_t>(-4));
        }
        uint32_t kind227(uint32_t reg) { return byteAt(kState227 + 0x3fcu + reg); }
        uint64_t value227(uint32_t reg) { return get64(kState227 + 0x20u + 8u * reg); }

        void cfaCases227()
        {
            d1::Rig rig;
            enter227(rig);
            const auto advance = [](const std::vector<uint8_t> &bytes, uint32_t delta, uint32_t at = kInsn227) {
                clearState227();
                GA2T_CHECK(run227(bytes, at) == at + bytes.size());
                GA2T_CHECK(get32(kPc227) == 0x1000u + delta);
            };
            advance({0x45u}, 20u);
            advance({0xc3u}, 12u); // bit 6 is looked at first
            advance({0x02u, 0x90u}, 0x90u);
            advance({0x03u, 0x34u, 0x92u}, 0x9234u);
            advance({0x04u, 0x78u, 0x56u, 0x34u, 0x12u}, 0x12345678u, kInsn227 + 1u);
            advance({0x00u}, 0u);
            advance({0x07u}, 0u);
            advance({0x08u}, 0u);
            clearState227();
            GA2T_CHECK(run227({0x01u, 0x78u, 0x56u, 0x34u, 0x12u}, kInsn227 + 2u) == kInsn227 + 7u);
            GA2T_CHECK(get32(kPc227) == 0x12345678u);

            clearState227(); // offset: register 5, value 3, data factor -4
            GA2T_CHECK(run227({0x85u, 0x03u}) == kInsn227 + 2u);
            GA2T_CHECK(kind227(5u) == 1u && value227(5u) == 0xfffffffffffffff4ull);
            clearState227(); // the cfa register itself is left alone
            GA2T_CHECK(run227({0x9du, 0x03u}) == kInsn227 + 2u);
            GA2T_CHECK(kind227(29u) == 0u && value227(29u) == 0u);
            clearState227();
            GA2T_CHECK(run227({0x05u, 0x0au, 0x82u, 0x01u}) == kInsn227 + 4u); // value 130
            GA2T_CHECK(kind227(10u) == 1u && value227(10u) == static_cast<uint64_t>(-520ll));
            clearState227();
            GA2T_CHECK(run227({0x05u, 0x1du, 0x02u}) == kInsn227 + 3u);
            GA2T_CHECK(kind227(29u) == 0u && value227(29u) == 0u);
            clearState227();
            putByte(kState227 + 0x3fcu + 7u, 1u);
            GA2T_CHECK(run227({0x06u, 0x07u}) == kInsn227 + 2u);
            GA2T_CHECK(kind227(7u) == 0u);
            clearState227();
            put64(kState227 + 0x20u + 8u * 6u, ~0ull);
            GA2T_CHECK(run227({0x09u, 0x06u, 0x1fu}) == kInsn227 + 3u);
            GA2T_CHECK(kind227(6u) == 2u && value227(6u) == 31u);

            clearState227(); // def_cfa: register 3, offset 0x80000000 (sign-extended)
            GA2T_CHECK(run227({0x0cu, 0x03u, 0x80u, 0x80u, 0x80u, 0x80u, 0x08u}) == kInsn227 + 7u);
            GA2T_CHECK(half(kState227 + 0x3f8u) == 3u && get64(kState227 + 8u) == 0xffffffff80000000ull);
            clearState227();
            GA2T_CHECK(run227({0x0du, 0x1eu}) == kInsn227 + 2u);
            GA2T_CHECK(half(kState227 + 0x3f8u) == 30u);
            clearState227();
            GA2T_CHECK(run227({0x0eu, 0x20u}) == kInsn227 + 2u);
            GA2T_CHECK(get64(kState227 + 8u) == 0x20u);
            clearState227();
            GA2T_CHECK(run227({0x2eu, 0x30u}) == kInsn227 + 2u);
            GA2T_CHECK(get64(kState227 + 0x18u) == 0x30u);
            clearState227(); // negated offset, no look at the cfa register
            GA2T_CHECK(run227({0x2fu, 0x1du, 0x02u}) == kInsn227 + 3u);
            GA2T_CHECK(kind227(29u) == 1u && value227(29u) == 8u);
            clearState227();
            GA2T_CHECK(run227({0x2du}) == kInsn227 + 1u);
            for (uint32_t reg = 0u; reg < 34u; ++reg)
            {
                const bool window = reg >= 16u && reg < 32u;
                GA2T_CHECK(kind227(reg) == (window ? 1u : 0u));
                GA2T_CHECK(value227(reg) == (window ? (reg - 16u) * 4u : 0u));
            }
            clearState227(); // expression: register 13, offset 16, indirect
            put64(kState227 + 0x10u, ~0ull);
            GA2T_CHECK(run227({0x0fu, 0x04u, 0x5du, 0x23u, 0x10u, 0x06u}) == kInsn227 + 6u);
            GA2T_CHECK(half(kState227 + 0x3f8u) == 13u && get64(kState227 + 8u) == 16u);
            GA2T_CHECK(get64(kState227 + 0x10u) == 0u && byteAt(kState227 + 0x477u) == 1u);
            clearState227(); // an empty expression only clears
            put64(kState227 + 8u, ~0ull);
            putByte(kState227 + 0x477u, 1u);
            GA2T_CHECK(run227({0x0fu, 0x00u}) == kInsn227 + 2u);
            GA2T_CHECK(half(kState227 + 0x3f8u) == 0u && get64(kState227 + 8u) == 0u && byteAt(kState227 + 0x477u) == 0u);
        }

        void cfaStateCases227()
        {
            d1::Rig rig;
            enter227(rig);
            d1::seedNewlibHeap(kTop227, 0x4000u);
            rig.armLock();
            std::vector<uint8_t> original(0x480u);
            for (uint32_t i = 0u; i < 0x480u; ++i)
                original[i] = static_cast<uint8_t>(i * 7u + 1u);
            std::memcpy(mem(kState227), original.data(), 0x480u);
            GA2T_CHECK(run227({0x0au}) == kInsn227 + 1u);
            const uint32_t saved = get32(kState227 + 0x478u);
            GA2T_CHECK(saved == kTop227 + 8u);
            GA2T_CHECK(std::memcmp(mem(saved), original.data(), 0x480u) == 0);
            GA2T_CHECK(std::memcmp(mem(kState227), original.data(), 0x478u) == 0);
            std::memset(mem(kState227), 0x5a, 0x478u);
            GA2T_CHECK(run227({0x0bu}) == kInsn227 + 1u);
            GA2T_CHECK(std::memcmp(mem(kState227), original.data(), 0x480u) == 0);
            // the copy went back to the heap: the next allocation gets it again
            GA2T_CHECK(Libc_Malloc(0x480u).addr == saved);
        }

        void cfaAbortCases227()
        {
            d1::Rig rig;
            enter227(rig);
            rig.f.runtime.registerFunction(kRaise227, &raise227);
            std::memset(mem(kReent227), 0, 0x400u);
            put32(kData_Ptr_Reent_t201, kReent227);
            put32(kReent227 + 0x1d4u, kHandlers227);
            put32(kHandlers227 + 4u * 6u, kRaise227);
            clearState227();
            bool aborted = false;
            try
            {
                (void)run227({0x11u});
            }
            catch (const Raised227 &)
            {
                aborted = true;
            }
            GA2T_CHECK(aborted);
        }

        // ------------------------------------------------------------------------------------------- sound commands
        void seedSound227(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x200u);
        }
        struct Command227
        {
            uint32_t number;
            std::vector<uint32_t> data;
        };
        // the records written since seedSound227: command and count at +4 and +6, the halves from +8
        std::vector<Command227> commands227()
        {
            std::vector<Command227> out;
            const uint32_t end = get32(kData_Word_SndCmdOffset_t185);
            for (uint32_t at = 4u; at < end && out.size() < 16u;)
            {
                const uint32_t record = kData_Buf_SndCmd_t185 + 2u * at;
                Command227 command{half(record + 4u), {}};
                const uint32_t count = half(record + 6u);
                for (uint32_t i = 0; i < count && i < 16u; ++i)
                    command.data.push_back(half(record + 8u + 2u * i));
                out.push_back(command);
                at += 2u + count;
            }
            return out;
        }
        uint32_t count227(uint32_t number)
        {
            uint32_t n = 0u;
            for (const Command227 &c : commands227())
                n += c.number == number ? 1u : 0u;
            return n;
        }

        // ------------------------------------------------------------------------------------------- C04424
        void fileReadCases227()
        {
            constexpr uint32_t kRecords = kSelf227 + 0x1000u, kTick = kSelf227 + 0x2000u;
            struct Case
            {
                uint64_t handle, buffer, wait;
                uint32_t state, pending;
                const char *text;
                bool timer;
            };
            const Case cases[] = {
                {0x20002u, 0x00a80040u, 1u, 3u, 0xffffffffu, "HF;B20002;", false},       // index not below the count
                {0x100020001ull, 0x00a80040u, 1u, 3u, 0xffffffffu, "HF;B20001;", false}, // the whole register counts
                {0x20001u, 0x00a80040u, 1u, 4u, 0xffffffffu, "HF;Y20001;", false},
                {0x20001u, 0x00a80040u, 1u, 2u, 0xffffffffu, "HF;N20001;", false},
                {0x20001u, 0x00a80020u, 1u, 3u, 0xffffffffu, "HF;U;", false},
                {0x20001u, 0x00a80040u, 0x100000000ull, 3u, 0u, nullptr, false}, // another read is pending
                {0x20001u, 0x00a80040u, 1u, 3u, 0xffffffffu, "", false},
                {0x20001u, 0x00a80040u, 0x100000000ull, 3u, 0xffffffffu, "", true},
            };
            for (const Case &k : cases)
            {
                World world;
                seedSound227(world);
                t157test::seedStdio();
                const uint32_t system = kData_Obj_MsSystem_t227;
                std::memset(mem(system), 0, 0x200u);
                std::memset(mem(kRecords), 0, 0x200u);
                t157test::putText(kData_Str_FileReadHeader_t227, "H%s;");
                t157test::putText(kData_Str_FileReadFunction_t227, "F");
                t157test::putText(kData_Str_FileReadBadHandle_t227, "B%x;");
                t157test::putText(kData_Str_FileReadBusy_t227, "Y%x;");
                t157test::putText(kData_Str_FileReadNotOpen_t227, "N%x;");
                t157test::putText(kData_Str_FileReadUnaligned_t227, "U;");
                t157test::putText(kData_Str_FileReadPending_t227, "P%x;");
                put32(system + 0x1acu, 2u);
                put32(system + 0x1a8u, kRecords);
                put32(system + 0x1b4u, 2u);
                put32(system + 0x1d0u, k.pending);
                put64(system + 0x1e8u, 0x5555u);
                put32(kRecords + 0xb8u + 0x84u, 0x20001u);
                put32(kRecords + 0xb8u + 0x80u, k.state);
                put32(kData_Word_SndStreamCount_t191, 8u);
                put32(kData_StateBlock_7f8d20 + 0x94u, k.timer ? 0u : 0xffffffffu);
                put32(kData_StateBlock_7f8d20 + 0x98u + 4u, kTick);
                put32(kData_StateBlock_7f8d20 + 0x98u + 0x18u, 0xffffffffu);
                put32(kTick, 0x87654321u);
                int32_t result = 77;
                thread227(world, [&] {
                    result = AxlMsFileRead(k.handle, k.buffer, 0x00120034u, 0x00560078u, k.wait);
                });
                const bool reads = k.text != nullptr && k.text[0] == '\0';
                GA2T_CHECK(result == (reads ? 1 : 0));
                std::string want = k.text ? k.text : "";
                if (k.text == nullptr)
                {
                    char line[32];
                    std::snprintf(line, sizeof line, "HF;P%x;", kRecords);
                    want = line;
                }
                GA2T_CHECK(t157test::printed() == want);
                if (!reads)
                {
                    GA2T_CHECK(commands227().empty());
                    GA2T_CHECK(get32(kRecords + 0xb8u + 0x80u) == k.state && get32(system + 0x1d0u) == k.pending);
                    continue;
                }
                GA2T_CHECK(get32(kRecords + 0xb8u + 0x80u) == 4u && get32(kRecords + 0xb8u + 0xacu) == 0x00560078u);
                GA2T_CHECK(get32(system + 0x1d0u) == 1u);
                GA2T_CHECK(get64(system + 0x1e8u) == (k.timer ? 0x87654321ull : 0x5555ull));
                const std::vector<Command227> sent = commands227();
                GA2T_CHECK(!sent.empty() && sent[0].number == 0x29u);
                const std::vector<uint32_t> range{0x1000u, 0x0001u, 0x0012u, 0x0034u, 0x0056u, 0x0078u};
                GA2T_CHECK(!sent.empty() && sent[0].data == range);
                GA2T_CHECK(sent.size() >= 2u);
            }
        }

        // ------------------------------------------------------------------------------------------- music
        constexpr uint32_t kObj227 = perDisc227(0x7810u, 0xab50u, 0x8350u, 0xd850u, 0xab50u);

        void seedMusic227(World &world)
        {
            seedSound227(world);
            t157test::seedStdio();
            std::memset(mem(kSelf227), 0, 0xe000u);
            put32(kSelf227 + 8u, 3u);
            put32(kSelf227 + 0xa0u + 0xcu + 0x9cu, 2u); // entry 1 is stereo
            put32(kSelf227 + 0xa0u + 0xcu + 0x94u, kHeader227);
            std::memset(mem(kHeader227), 0, 0x20u);
            put32(kHeader227 + 8u, 1u); // one channel: the stream is not started
            const uint32_t object = kSelf227 + kObj227;
            put32(object, 3u);
            put32(object + 8u, 0x40u); // no such voices
            put32(object + 0x20u, 0x41u);
            put32(object + 0x30u, 0xffffffffu);
            put32(kData_Word_SndLimit_t193, 8u);
        }

        int32_t play227(int64_t index, uint32_t left, uint32_t right, uint64_t once)
        {
#if GA2_DISC_IS(ZETTAI)
            return Game_PlayBgmEntryOnce_C06702(gptr<void>(kSelf227), index, left, right, once);
#else
            return Game_PlayBgmEntryOnce_C00697(gptr<void>(kSelf227), index, left, right, once);
#endif
        }
        int32_t switch227(int64_t index, uint32_t left, uint32_t right, uint64_t once, float fadeOut, float fadeIn)
        {
#if GA2_DISC_IS(ZETTAI)
            return Game_SwitchBgmEntry_C06701(gptr<void>(kSelf227), index, left, right, once, fadeOut, fadeIn);
#else
            return Game_SwitchBgmEntry_C00696(gptr<void>(kSelf227), index, left, right, once, fadeOut, fadeIn);
#endif
        }
        void update227(float dt)
        {
#if GA2_DISC_IS(ZETTAI)
            Game_UpdateBgmFade_C06699(gptr<void>(kSelf227), dt);
#else
            Game_UpdateBgmFade_C00687(gptr<void>(kSelf227), dt);
#endif
        }
        // what a start at once leaves behind
        void startedAt227(uint32_t index, uint32_t left, uint32_t right)
        {
            const uint32_t object = kSelf227 + kObj227;
            GA2T_CHECK(get32(object + 0x30u) == index);
            GA2T_CHECK(get32(object + 0x38u) == left && get32(object + 0x3cu) == right);
            GA2T_CHECK(get32(object + 0x54u) == 0xffffffffu);
        }

        void playMusicCases227()
        {
            const uint32_t object = kSelf227 + kObj227;
            for (const int64_t index : {int64_t{-1}, int64_t{3}, int64_t{0}, int64_t{0x100000001ll}})
            {
                World world;
                seedMusic227(world);
                int32_t result = 77;
                thread227(world, [&] { result = play227(index, 100u, 200u, 0u); });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(object + 0x30u) == 0xffffffffu && get32(object + 0x68u) == 0u);
            }
            World world;
            seedMusic227(world);
            put32(object + 0x68u, 0x40u);
            int32_t result = 77;
            thread227(world, [&] { result = play227(1, 100u, 200u, 0u); });
            GA2T_CHECK(result == 1);
            startedAt227(1u, 100u, 200u);
            GA2T_CHECK(get32(object + 0x68u) == 4u); // the start cleared the state, then bit 2
            GA2T_CHECK(get32(object + 0x70u) == 0u);
            GA2T_CHECK(count227(0x2fu) == 1u);
            for (const Command227 &c : commands227())
                if (c.number == 0x2fu)
                    GA2T_CHECK(c.data == std::vector<uint32_t>{3u});
        }

        void switchMusicCases227()
        {
            const uint32_t object = kSelf227 + kObj227;
            const auto run = [&](uint32_t state, int32_t current, float fadeOut, float fadeIn, int64_t index,
                                 int32_t want) {
                World world;
                seedMusic227(world);
                put32(object + 0x68u, state);
                put32(object + 0x30u, static_cast<uint32_t>(current));
                put32(object + 0x38u, 11u);
                put32(object + 0x3cu, 12u);
                for (const uint32_t at : {0x40u, 0x44u, 0x48u, 0x4cu, 0x54u, 0x58u, 0x5cu, 0x60u, 0x64u, 0x6cu, 0x70u})
                    put32(object + at, 0x99u);
                int32_t result = 77;
                thread227(world, [&] { result = switch227(index, 100u, 200u, 0x100000007ull, fadeOut, fadeIn); });
                GA2T_CHECK(result == want);
                return std::vector<uint8_t>(mem(object), mem(object) + 0x90u);
            };
            const auto word = [](const std::vector<uint8_t> &image, uint32_t at) {
                uint32_t v;
                std::memcpy(&v, image.data() + at, 4u);
                return v;
            };
            // not an entry: nothing
            std::vector<uint8_t> image = run(0u, 1, 2.0f, 2.0f, 0, 0);
            GA2T_CHECK(word(image, 0x54u) == 0x99u && word(image, 0x68u) == 0u);
            // at once: waiting entry, nothing playing, no fade-out, a NaN fade-out
            const struct
            {
                uint32_t state;
                int32_t current;
                float fadeOut;
            } now[] = {{4u, 1, 5.0f}, {0u, -1, 3.0f}, {0u, 1, -1.0f}, {0u, 1, t115test::floatOf(0x7fc00000u)}};
            for (const auto &k : now)
            {
                image = run(k.state, k.current, k.fadeOut, 0.0f, 1, 1);
                GA2T_CHECK(word(image, 0x30u) == 1u && word(image, 0x38u) == 100u && word(image, 0x3cu) == 200u);
                GA2T_CHECK(word(image, 0x68u) == 0u && word(image, 0x54u) == 0xffffffffu);
                image = run(k.state, k.current, k.fadeOut, 1.5f, 1, 1); // the start gets the fade-in time
                GA2T_CHECK(word(image, 0x68u) == 2u && word(image, 0x70u) == floatBitsOf(1.5f));
                GA2T_CHECK(word(image, 0x48u) == 100u && word(image, 0x4cu) == 200u && word(image, 0x38u) == 0u);
            }
            // the current one fades out first
            image = run(2u, 0, 2.5f, -1.0f, 1, 1);
            GA2T_CHECK(word(image, 0x30u) == 0u && word(image, 0x68u) == 1u);
            GA2T_CHECK(word(image, 0x70u) == floatBitsOf(2.5f) && word(image, 0x6cu) == 0u);
            GA2T_CHECK(word(image, 0x40u) == 11u && word(image, 0x44u) == 12u);
            GA2T_CHECK(word(image, 0x48u) == 0u && word(image, 0x4cu) == 0u);
            GA2T_CHECK(word(image, 0x54u) == 1u && word(image, 0x58u) == 100u && word(image, 0x5cu) == 200u);
            GA2T_CHECK(word(image, 0x60u) == 7u && word(image, 0x64u) == 0u);
            // already fading out: only the request changes
            image = run(1u, 0, 2.5f, 1.5f, 1, 1);
            GA2T_CHECK(word(image, 0x68u) == 1u && word(image, 0x70u) == 0x99u && word(image, 0x40u) == 0x99u);
            GA2T_CHECK(word(image, 0x54u) == 1u && word(image, 0x64u) == floatBitsOf(1.5f));
        }

        void seedStream227(uint8_t state, uint8_t oneShotDone)
        {
            put32(kData_Word_2ce0f4_t85, 8u);
            putByte(kData_Bytes_7ed708_t85 + 3u, state);
            putByte(kData_Bytes_7ed7c8_t85 + 3u, oneShotDone);
        }
        void volumes227(uint32_t voice, int32_t first, int32_t second)
        {
            GA2T_CHECK(half(kData_PairTab190 + 2u * voice) == (static_cast<uint32_t>(first) & 0xffffu));
            GA2T_CHECK(half(kData_PairTab1F0 + 2u * voice) == (static_cast<uint32_t>(second) & 0xffffu));
        }

        void updateMusicCases227()
        {
            const uint32_t object = kSelf227 + kObj227;
            const auto seedFade = [&](World &world, uint32_t state, float elapsed, uint32_t whole) {
                seedMusic227(world);
                seedStream227(2u, 0u);
                put32(kSelf227, whole);
                put32(object + 8u, 1u);
                put32(object + 0x20u, 2u);
                put32(object + 0x30u, 1u);
                put32(object + 0x54u, 0xffffffffu);
                put32(object + 0x68u, state);
                put32(object + 0x40u, 100u);
                put32(object + 0x44u, 200u);
                put32(object + 0x48u, 1000u);
                put32(object + 0x4cu, static_cast<uint32_t>(-500));
                put32(object + 0x6cu, floatBitsOf(elapsed));
                put32(object + 0x70u, floatBitsOf(4.0f));
                for (const uint32_t voice : {1u, 2u})
                {
                    putHalf(kData_PairTab190 + 2u * voice, 0x7777u);
                    putHalf(kData_PairTab1F0 + 2u * voice, 0x7777u);
                }
            };
            { // nothing plays
                World world;
                seedFade(world, 2u, 1.0f, 1u);
                put32(object + 0x30u, 0xffffffffu);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf(1.0f) && commands227().empty());
            }
            // the ramp at ratio 0.375: 437 and -62, halved without the whole flag
            for (const uint32_t whole : {1u, 0u})
            {
                World world;
                seedFade(world, 2u, 1.0f, whole);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf(1.5f) && get32(object + 0x68u) == 2u);
                GA2T_CHECK(get32(object + 0x38u) == 437u && get32(object + 0x3cu) == static_cast<uint32_t>(-62));
                volumes227(1u, whole ? 437 : 218, 0);
                volumes227(2u, whole ? 0 : -31, whole ? -62 : 0);
            }
            { // past the end of a fade-in: the target, state 0
                World world;
                seedFade(world, 2u, 3.75f, 1u);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(get32(object + 0x38u) == 1000u && get32(object + 0x3cu) == static_cast<uint32_t>(-500));
                GA2T_CHECK(get32(object + 0x68u) == 0u && get32(object + 0x30u) == 1u);
                volumes227(1u, 1000, 0);
                volumes227(2u, 0, -500);
            }
            { // the hold word stops the ramp
                World world;
                seedFade(world, 2u, 1.0f, 1u);
                put32(object + 0x34u, 1u);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf(1.0f) && commands227().empty());
            }
            // the end of a fade-out: the stream stops, the file closes, the kept request starts
            for (const uint32_t pending : {0xffffffffu, 1u})
            {
                World world;
                seedFade(world, 1u, 4.0f, 1u);
                put32(object - 4u, 0x1234u);
                put32(object + 0x54u, pending);
                put32(object + 0x58u, 33u);
                put32(object + 0x5cu, 44u);
                put32(object + 0x60u, 1u);
                put32(object + 0x64u, 0u);
                put32(object + 8u, 0x40u);
                put32(object + 0x20u, 0x41u);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(byteAt(kData_Buf_SndVoiceState_t190 + 3u) == 3u && count227(5u) == 1u);
                GA2T_CHECK(get32(object - 4u) == 0u);
                if (pending == 1u)
                    startedAt227(1u, 33u, 44u);
                else
                    GA2T_CHECK(get32(object + 0x30u) == 0xffffffffu && get32(object + 0x68u) == 0u);
            }
            // the stream has ended by itself
            for (const uint32_t pending : {0xffffffffu, 1u})
            {
                World world;
                seedFade(world, 2u, 1.0f, 1u);
                seedStream227(0u, 0u);
                put32(object + 0x34u, 9u);
                put32(object + 0x54u, pending);
                put32(object + 0x58u, 33u);
                put32(object + 0x5cu, 44u);
                put32(object + 0x64u, floatBitsOf(2.0f));
                put32(object + 8u, 0x40u);
                put32(object + 0x20u, 0x41u);
                thread227(world, [&] { update227(0.5f); });
                if (pending == 1u)
                {
                    GA2T_CHECK(get32(object + 0x30u) == 1u && get32(object + 0x68u) == 2u);
                    GA2T_CHECK(get32(object + 0x48u) == 33u && get32(object + 0x4cu) == 44u);
                    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(2.0f));
                }
                else
                {
                    GA2T_CHECK(get32(object + 0x30u) == 0xffffffffu && get32(object + 0x34u) == 0u);
                    GA2T_CHECK(get32(object + 0x68u) == 0u && get32(object + 0x6cu) == floatBitsOf(1.0f));
                }
            }
            // a waiting entry (bit 2): bit 3 once the stream reports it
            struct Wait
            {
                uint32_t state;
                uint8_t done;
                uint32_t after;
            };
            for (const Wait &k : {Wait{4u, 0u, 4u}, Wait{4u, 1u, 12u}, Wait{13u, 1u, 13u}})
            {
                World world;
                seedFade(world, k.state, 1.0f, 1u);
                seedStream227(2u, k.done);
                thread227(world, [&] { update227(0.5f); });
                GA2T_CHECK(get32(object + 0x68u) == k.after && get32(object + 0x6cu) == floatBitsOf(1.0f));
            }
        }

        // ------------------------------------------------------------------------------------------- movie
        constexpr uint32_t kShift227 = GA2_DISC_IS(EIGOU_1) ? 4u : 0u;

        // every CD command channel is busy (no command is sent) and the file descriptors are all taken
        void seedDisc227(World &world)
        {
            t157test::seedStdio();
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_CdDebug_t192, 0u);
            put32(kData_Word_CdVerbose_t173, 0u);
            put32(kData_Word_IopHeapReady_t187, 0xffffffffu);
            put32(kData_Word_PadRpcReady_t186, 0xffffffffu);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kData_Table_FioIob_t201), 0, 0x200u);
            for (uint32_t i = 0; i < 32u; ++i)
                put32(kData_Table_FioIob_t201 + 0x10u * i + 4u, 0x10000000u);
        }
        void seedMovieBlock227()
        {
            const uint32_t block = kData_Obj_PssStream_t227;
            std::memset(mem(block), 0, 0x200u);
            put32(block + 0x1c4u, 0x20u);
            put32(block + 0x1c8u, 0x10u);
            put32(block + 0x1c0u, 1u);
            put32(block + 0x1b4u, 1u);
            put32(block + 0x60u + kShift227, 2u);
        }

        void pumpMovieCases227()
        {
            const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift227;
            struct Case
            {
                uint32_t active, error, mode, after;
                int32_t result;
            };
            const Case cases[] = {{0u, 1u, 0x31u, 0u, 0}, // not active
                                  {7u, 1u, 0x31u, 7u, 1}, // an error word set: the drive is not looked at
                                  {7u, 0u, 0x31u, 0u, 0}, // the drive check fails
                                  {7u, 0u, 0x10u, 7u, 1}};
            for (const Case &k : cases)
            {
                World world;
                seedDisc227(world);
                seedMovieBlock227();
                put32(block + 0x1b0u, k.active);
                put32(source, k.error);
                put32(kData_CdMode_t202, k.mode);
                int32_t result = 77;
                thread227(world, [&] { result = Game_PumpMovie_C05021(0u); });
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(get32(block + 0x1b0u) == k.after);
            }
        }

        void openBySectorCases227()
        {
            const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift227;
            constexpr uint32_t kInput = 0x00700000u;
            { // the start answers: the streams are set going
                World world;
                seedDisc227(world);
                seedMovieBlock227();
#if GA2_DISC_IS(EIGOU_1)
                put32(kData_Word_CdStBuffer_t207, 0x00123450u);
#endif
                int32_t result = 77;
                thread227(world, [&] { result = Game_OpenMovieBySector_C05017(0x1234u, 0x5678u, kInput, 0u); });
                GA2T_CHECK(result == 1);
                GA2T_CHECK(get32(block + 0x54u + kShift227) == kInput);
                GA2T_CHECK(get32(source) == 0u && get32(source + 8u) == 0x1234u);
                GA2T_CHECK(get32(source + 4u) == 0x5678u && get32(source + 0xcu) == 0x5678u);
                GA2T_CHECK(get32(block + 0x1b0u) == 1u);
            }
            // the drive answers 1 to every status request: 100 tries, then 0
            World world;
            seedDisc227(world);
            seedMovieBlock227();
            const uint32_t client = kData_Sif_ClientCdStatus_t195;
            const uint32_t sema = static_cast<uint32_t>(world.semaphore(1));
            put32(kData_Word_CdScmdSema_t190, sema);
            put32(kData_Word_CdReadySema_t192, sema);
            put32(kData_Word_CdScmdBound_t190, 0u);
            put32(kData_Word_CdBusy_t173, 0u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
            seedPackets(4u);
            seedClient(client);
            int32_t result = 77;
            int turns = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    result = Game_OpenMovieBySector_C05017(0x1234u, 0x5678u, kInput, 0u);
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (turns < 200)
                    {
                        const int id = static_cast<int32_t>(get32(client + 8u));
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        ++turns;
                        put32(kData_Buf_CdReadyReceive_t192, 1u);
                        freePackets();
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            GA2T_CHECK(turns == 100);
            GA2T_CHECK(result == 0);
            GA2T_CHECK(get32(block + 0x1b0u) == 0u);
        }

        void openByPathCases227()
        {
            const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift227;
            constexpr uint32_t kInput = 0x00700000u, kPath = kSelf227;
            World world;
            seedDisc227(world);
            seedMovieBlock227();
            seedPackets(8u);
            t157test::putText(kData_StrDeviceCd_t208, "cdrom0");
            t157test::putText(kData_FmtDevice_t208, "[%s:%s]");
            t157test::putText(kData_StrDefaultDevice_t208, "dflt");
            t157test::putText(kPath, "plain/name");
            put32(source + 0x30u, 0x5a5a5a5au);
            int32_t result = 77;
            thread227(world, [&] {
                result = Game_OpenMovieByPath_C05016(gptr<const char>(kPath), kInput, 0u);
            });
            GA2T_CHECK(result == 0);
            GA2T_CHECK(get32(block + 0x54u + kShift227) == kInput);
            GA2T_CHECK(get32(source) == 1u);
            GA2T_CHECK(get32(source + 0x30u) == static_cast<uint32_t>(-19));
            GA2T_CHECK(get32(block + 0x1b0u) == 0u);
        }

        void shutdownCases227()
        {
            const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift227;
            for (const uint32_t mode : {0u, 1u, 2u})
                for (const bool hasSema : {true, false})
                {
                    World world;
                    seedDisc227(world);
                    std::memset(mem(block), 0, 0x200u);
                    put32(block, mode);
                    put32(source, 1u); // a host file
                    put32(source + 0x30u, 0xffffffffu);
                    put32(block + 0x198u, 5u);
                    put32(block + 0x1a8u, 6u);
                    put32(block + 0x1b0u, 7u);
                    // the IPU ring at +0xc0: no room, so each of the padding's polls answers 0; its semaphore is at +0x40
                    const int ring = world.semaphore(1);
                    put32(block + 0xc0u, 0x00a90000u);
                    put32(block + 0xc0u + 0x8u, 4u);
                    put32(block + 0xc0u + 0xcu, 1u);
                    put32(block + 0xc0u + 0x10u, 2u);
                    put32(block + 0xc0u + 0x18u, 0x1000u);
                    put32(block + 0xc0u + 0x40u, static_cast<uint32_t>(ring));
                    bool ringExists = true;
                    const int sema = world.semaphore(1);
                    put32(kData_Word_MovieSema_t227, hasSema ? static_cast<uint32_t>(sema) : 0xfffffffeu);
                    for (const uint32_t at : {0x1000b410u, 0x1000b420u, 0x1000b430u})
                        world.setReg(at, 0x40u);
                    bool exists = true;
                    thread227(world, [&] {
                        Game_ShutdownMovie_C05031();
                        exists = world.runtime.eeScheduler().semaphore(sema) != nullptr;
                        ringExists = world.runtime.eeScheduler().semaphore(ring) != nullptr;
                    });
                    GA2T_CHECK(get32(block + 0x1a8u) == 0u);
                    GA2T_CHECK(get32(block + 0x1b0u) == (mode == 1u ? 0u : 7u));
                    GA2T_CHECK(get32(block + 0x198u) == (mode == 1u ? 0u : 5u));
                    GA2T_CHECK(exists == !hasSema);
                    GA2T_CHECK(ringExists == (mode != 1u)); // only the stream shutdown deletes the ring's semaphore
                    GA2T_CHECK(get32(kData_Word_MovieSema_t227) == (hasSema ? 0xffffffffu : 0xfffffffeu));
                    if (mode == 2u)
                        GA2T_CHECK(world.reg(0x1000b410u) == 0u && world.reg(0x1000b420u) == 0u &&
                                   world.reg(0x1000b430u) == 0u);
                    if (mode == 0u)
                        GA2T_CHECK(world.reg(0x1000b410u) == 0x40u);
                }
        }
    }

    int runW227Voice()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        releaseCases227();
        managerCases227();
        setterCases227();
        playCases227();
        reportCases227();
        voiceInitCases227();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW227Voice);

    int runW227Unwind()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        pushCases227();
        frameInitCases227();
        cfaCases227();
        cfaStateCases227();
        cfaAbortCases227();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW227Unwind);

    int runW227Stream()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        fileReadCases227();
        playMusicCases227();
        switchMusicCases227();
        updateMusicCases227();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW227Stream);

    int runW227Movie()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        pumpMovieCases227();
        openBySectorCases227();
        openByPathCases227();
        shutdownCases227();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW227Movie);
}
GA2_END_DISC_NS
