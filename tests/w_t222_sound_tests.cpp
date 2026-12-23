// t222: the sound list pass (C00804), the flagged sound query (C03845), the bank block upload (C04296) and the three
// sound commands (C04292, C04248, C04272). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t222.h"
#include "w_t169_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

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
        constexpr uint32_t kSend222 = 0x00622000u, kSendB222 = 0x00624000u, kRecords222 = 0x00626000u,
                           kRecordsB222 = 0x00627000u;

        void readOnly222()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // The Scream queue held (commands stay in the send buffer), the staged sound command idle, the lock free.
        void seedSound222(World &world)
        {
            t185test::seedStdout();
            seedPrinter(world.runtime);
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend222);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB222);
            std::memset(mem(kSend222), 0, 0x1200u);
            std::memset(mem(kSendB222), 0, 0x1200u);
            std::memset(mem(kRecords222), 0, 0x400u);
            put32(kSend222, 0u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords222);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecordsB222);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xcc, 0x80u);
        }

        template <class Body>
        void thread222(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                readOnly222();
                ::ga2::g_env.ctx = &c;
                set(c, 29u, kSp);
                body(c);
            });
        }

        // ------------------------------------------------------------------------------------------------- C00804
        struct Queued
        {
            uint32_t command;
            std::vector<uint32_t> words;
            uint64_t callback, userData;
        };
        std::vector<Queued> queued222()
        {
            std::vector<Queued> out;
            const uint32_t count = get32(kSend222);
            uint32_t at = kSend222 + 0x1000u - 0x800u;
            for (uint32_t i = 0; i < count; ++i)
            {
                Queued q{half(at), {}, get32(kRecords222 + 0x10u * i), get64(kRecords222 + 0x10u * i + 8u)};
                const uint32_t size = half(at + 2u);
                for (uint32_t k = 0; k < size / 4u; ++k)
                    q.words.push_back(get32(at + 4u + 4u * k));
                at += 4u + ((size + 3u) & ~3u);
                out.push_back(q);
            }
            return out;
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kDone804 = 0x0012f238u, kStarted804 = 0x0012f280u, kLoaded804 = 0x0012f1a8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDone804 = 0x0012f8f8u, kStarted804 = 0x0012f940u, kLoaded804 = 0x0012f868u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDone804 = 0x0012fc10u, kStarted804 = 0x0012fc58u, kLoaded804 = 0x0012fb80u;
#else
        constexpr uint32_t kDone804 = 0x0012fab0u, kStarted804 = 0x0012faf8u, kLoaded804 = 0x0012fa20u;
#endif
        constexpr uint32_t kSelf804 = 0x00a00000u, kTable804 = 0x00a00100u, kNodes804 = 0x00a10000u,
                           kEntries804 = 0x00a12000u, kEndWord = 0x00a14000u, kSentinel = 0x00a14100u,
                           kFree804 = 0x00a15000u, kPoolHead = 0x00a16000u, kPoolFirst = 0x00a16100u,
                           kPoolNode = 0x00a17000u, kMethod = 0x002bfd40u;

        std::vector<uint64_t> gMethodArgs;
        void method804(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            for (unsigned r = 4u; r < 9u; ++r)
                gMethodArgs.push_back(get(*ctx, r));
            set(*ctx, 2u, 0x4321u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        constexpr uint32_t node804(uint32_t i) { return kNodes804 + 0x10u * i; }
        constexpr uint32_t entry804(uint32_t i) { return kEntries804 + 0x40u * i; }

        struct Entry804
        {
            uint32_t flags, handle, state, data;
        };

        void seedList804(World &world, const std::vector<Entry804> &entries)
        {
            seedSound222(world);
            std::memset(mem(kSelf804), 0, 0x18000u);
            world.runtime.registerFunction(kMethod, &method804);
            put32(kSelf804, kTable804);
            t115test::put16(kTable804 + 0x20u, 4u);
            put32(kTable804 + 0x24u, kMethod);
            const uint32_t list = kData_Obj_SoundList_t222, n = static_cast<uint32_t>(entries.size());
            put32(list, node804(0));
            put32(list + 4u, kEndWord);
            put32(kEndWord, kSentinel);
            put32(list + 0xcu, kFree804);
            put32(list + 0x18u, n);
            for (uint32_t i = 0; i < n; ++i)
            {
                put32(node804(i), i + 1u < n ? node804(i + 1u) : kSentinel);
                put32(node804(i) + 4u, i == 0u ? list : node804(i - 1u));
                put32(node804(i) + 8u, entry804(i));
                const uint32_t e = entry804(i);
                put32(e, entries[i].flags);
                put32(e + 4u, entries[i].handle);
                put32(e + 8u, entries[i].state);
                put32(e + 0xcu, 9u);
                put32(e + 0x10u, 0x00050000u + i);
                put32(e + 0x14u, 0x140u + i);
                put32(e + 0x18u, i);
                put32(e + 0x1cu, 0x1c0u + i);
                put32(e + 0x20u, 0x200u + i);
                put32(e + 0x24u, entries[i].data);
                put32(kData_Table_SoundIds_t222 + 4u * i, 0x7000u + i);
            }
            const uint32_t pool = kData_Obj_SoundPool_t222;
            put32(pool + 4u, kPoolHead);
            put32(pool + 0xcu, kPoolNode);
            put32(pool + 0x18u, 0u);
            put32(kPoolHead, kPoolFirst);
            put32(kPoolNode, pool + 0xcu);
        }

        void listCases()
        {
            const std::vector<Entry804> entries{
                {8u, 0x11u, 2u, 0u},           // counts only
                {0x11u, 0x22u, 3u, 0u},        // flags 1: stopped, retired into the pool
                {0x100u, 0u, 0u, 0u},          // state 0: retired
                {4u, 0x33u, 4u, 0x00a20000u},  // flag 4, then the start with data
                {0u, 0x44u, 4u, 0u},           // start without data
                {0u, 0x55u, 2u, 0u},           // load
                {0u, 0x66u, 3u, 0x00a21000u},  // data of a running one
                {0u, 0x77u, 3u, 0u},           // nothing
                {0u, 0x88u, 1u, 0u}};          // nothing
            {
                World world;
                seedList804(world, entries);
                gMethodArgs.clear();
                thread222(world, [&](R5900Context &) { Common_C00804(gptr<void>(kSelf804), 0); });
                const std::vector<Queued> q = queued222();
                const uint32_t want[]{0x11u, 0xfu, 0x1du, 0x15u, 0xdu, 0x1du};
                const bool sized = q.size() == 6u;
                GA2T_CHECK(sized);
                for (uint32_t i = 0; sized && i < 6u; ++i)
                    GA2T_CHECK(q[i].command == want[i]);
                if (sized)
                {
                    GA2T_CHECK(q[0].words.size() == 1u && q[0].words[0] == 0x22u);
                    GA2T_CHECK(q[1].words.size() == 1u && q[1].words[0] == 0x33u);
                    GA2T_CHECK(q[2].words.size() == 6u && q[2].words[0] == 0x33u && q[2].words[1] == 0x00a20000u &&
                               q[2].words[2] == 0x143u && q[2].words[3] == 0x7003u && q[2].words[4] == 0x1c3u &&
                               q[2].words[5] == 0x203u && q[2].callback == kDone804 && q[2].userData == entry804(3));
                    GA2T_CHECK(q[3].words.size() == 1u && q[3].words[0] == 0x44u && q[3].callback == kStarted804 &&
                               q[3].userData == entry804(4));
                    GA2T_CHECK(q[4].words.size() == 6u && q[4].words[0] == 0x4321u && q[4].words[1] == 5u &&
                               q[4].words[2] == 0x145u && q[4].words[3] == 0x7005u && q[4].words[4] == 0x1c5u &&
                               q[4].words[5] == 0x205u && q[4].callback == kLoaded804 && q[4].userData == entry804(5));
                    GA2T_CHECK(q[5].words[0] == 0x66u && q[5].words[1] == 0x00a21000u && q[5].userData == entry804(6));
                }
                GA2T_CHECK(gMethodArgs.size() == 5u && gMethodArgs[0] == kSelf804 + 4u && gMethodArgs[1] == 5u &&
                           gMethodArgs[2] == (static_cast<uint64_t>(entry804(5)) << 32u) &&
                           gMethodArgs[3] == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(~0x00050005u))) &&
                           gMethodArgs[4] == 1u);
                GA2T_CHECK(get32(entry804(0) + 0xcu) == 10u);
                GA2T_CHECK(get32(entry804(1) + 4u) == 0u && get32(entry804(1) + 8u) == 5u);
                GA2T_CHECK(get32(entry804(2)) == 0u);
                GA2T_CHECK(get32(entry804(3)) == (8u | 2u | 0x80u) && get32(entry804(3) + 0x24u) == 0u &&
                           get32(entry804(3) + 0xcu) == 0u);
                GA2T_CHECK(get32(entry804(4)) == (8u | 0x40u) && get32(entry804(4) + 0xcu) == 0u);
                GA2T_CHECK(get32(entry804(5)) == (8u | 0x20u) && get32(entry804(5) + 8u) == 1u &&
                           get32(entry804(5) + 0xcu) == 0u);
                GA2T_CHECK(get32(entry804(6)) == (8u | 0x80u) && get32(entry804(6) + 0x24u) == 0u);
                GA2T_CHECK(get32(entry804(7)) == 0u && get32(entry804(7) + 0xcu) == 9u);
                // two nodes left the list: node 0 now leads to node 3
                GA2T_CHECK(get32(node804(0)) == node804(3) && get32(node804(3) + 4u) == node804(0));
                GA2T_CHECK(get32(kData_Obj_SoundList_t222 + 0x18u) == 7u);
                GA2T_CHECK(get32(kData_Obj_SoundList_t222 + 0xcu) == node804(2));
                GA2T_CHECK(get32(kData_Obj_SoundPool_t222 + 0x18u) == 1u);
                GA2T_CHECK(get32(kPoolHead) == kPoolNode && get32(kPoolNode) == kPoolFirst &&
                           get32(kPoolNode + 8u) == entry804(1) && get32(kPoolFirst + 4u) == kPoolNode);
            }
            {
                // a stop request: entries with a handle are stopped and retired, one without goes on
                World world;
                seedList804(world, {{0u, 0x91u, 3u, 0u}, {0u, 0u, 1u, 0u}});
                thread222(world, [&](R5900Context &) { Common_C00804(gptr<void>(kSelf804), 1); });
                const std::vector<Queued> q = queued222();
                GA2T_CHECK(q.size() == 1u && q[0].command == 0x11u && q[0].words[0] == 0x91u);
                GA2T_CHECK(get32(entry804(0) + 8u) == 5u);
                GA2T_CHECK(get32(kData_Obj_SoundList_t222 + 0x18u) == 1u && get32(kData_Obj_SoundList_t222) == node804(1));
            }
            {
                World world; // an empty list
                seedList804(world, {{0u, 0x91u, 3u, 0u}});
                put32(kData_Obj_SoundList_t222, kSentinel);
                thread222(world, [&](R5900Context &) { Common_C00804(gptr<void>(kSelf804), 1); });
                GA2T_CHECK(queued222().empty() && get32(entry804(0) + 8u) == 3u);
            }
        }

        // ------------------------------------------------------------------------------------------------- C03845
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFlags3845 = 0x7878u, kArgument3845 = 0x7810u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlags3845 = 0x83b8u, kArgument3845 = 0x8350u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlags3845 = 0xd8b8u, kArgument3845 = 0xd850u;
#else
        constexpr uint32_t kFlags3845 = 0xabb8u, kArgument3845 = 0xab50u;
#endif

        void flaggedCases()
        {
            constexpr uint32_t kManager = 0x00a00000u;
            const struct
            {
                uint32_t flags;
                uint64_t a3;
                uint32_t result, after;
                bool stops;
            } cases[]{{0xcu, 1u, 4u, 0xcu, false},
                      {0u, 0u, 0u, 0u, false},
                      {8u, 0u, 0u, 8u, false},
                      {4u, 0u, 1u, 4u, false},
                      {0x1cu, 0u, 0u, 0x10u, true}};
            for (const auto &k : cases)
            {
                World world;
                seedSound222(world);
                std::memset(mem(kManager), 0, 0x10000u);
                put32(kData_Ptr_FlaggedSound_t222, kManager);
                put32(kData_Word_SndValueLimit_t190, 100u);
                put32(kManager + kFlags3845, k.flags);
                put32(kManager + kArgument3845, 7u);
                uint32_t result = 99u;
                thread222(world, [&](R5900Context &) { result = Game_C03845(1u, 2u, 3u, k.a3); });
                GA2T_CHECK(result == k.result);
                GA2T_CHECK(get32(kManager + kFlags3845) == k.after);
                const uint32_t record = kData_Buf_SndCmd_t185;
                if (k.stops)
                    GA2T_CHECK(half(record + 4u) == 0x2eu && half(record + 6u) == 1u && half(record + 8u) == 7u);
                else
                    GA2T_CHECK(half(record + 4u) == 0xccccu);
            }
        }

        // ------------------------------------------------------------------------------------------------- C04296
        void bankCases()
        {
            constexpr uint32_t kSource = 0x00a30000u, kIop = 0x00040000u;
            const struct
            {
                int64_t id;
                uint32_t owner, count, divisor;
                uint64_t wait;
                uint32_t pending;
                int32_t result;
            } cases[]{{5, 5u, 3u, 8u, 0u, 0xffffffffu, 0},     {7, 7u, 3u, 8u, 0u, 0xffffffffu, 0},
                      {5, 6u, 3u, 8u, 0u, 0xffffffffu, -2},    {5, 5u, 3u, 8u, 2u, 0xffffffffu, -3},
                      {9, 9u, 3u, 8u, 0u, 0xffffffffu, -1},    {9, 9u, 0u, 8u, 0u, 0xffffffffu, -1},
                      {5, 5u, 3u, 8u, 0u, 0x33u, 0}};
            for (const auto &k : cases)
            {
                World world;
                seedSound222(world);
                world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841 + 0x59cu, &captureEmit);
                put32(kData_Word_BankOwner_t222, k.owner);
                put32(kData_Word_BankCount_t222, k.count);
                put32(kData_Word_BankDivisor_t222, k.divisor);
                put32(kData_Word_BankSum_t222, 100u);
                put32(kData_Word_BankDirty_t222, 0u);
                put32(kData_Half_BankMode_t222, 0u);
                put32(kData_Word_BankSerial_t222, k.pending);
                put32(kData_Word_BankCursor_t222, 0u);
                put32(kData_Word_DmaBusy_C04256, 0u);
                const uint32_t ids[]{3u, 5u, 7u};
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    put32(kData_Table_Banks_t222 + 0xcu * i, kIop + 0x1000u * i);
                    put32(kData_Table_Banks_t222 + 0xcu * i + 8u, ids[i]);
                }
                for (uint32_t i = 0; i < 0x400u; ++i)
                    mem(kSource)[i] = static_cast<uint8_t>(i * 3u + 1u);
                std::vector<uint8_t> blank(0x400u, 0u);
                GA2T_CHECK(world.runtime.writeIopMemory(kIop + 0x1000u, blank.data(), blank.size()));
                putText(kData_Str_BankMissing_t222, "miss %d %d|");
                putText(kData_Str_BankLoadB_t222, "serial %d|");
                int32_t result = 1234;
                thread222(world, [&](R5900Context &) {
                    result = Game_SoundSendBankBlock_C04296(k.id, kSource, k.wait);
                });
                GA2T_CHECK(result == k.result);
                const uint32_t record = kData_Buf_SndCmd_t185;
                if (k.result != 0)
                {
                    GA2T_CHECK(get32(kData_Word_BankSum_t222) == 100u && get32(kData_Word_BankOwner_t222) == k.owner);
                    if (k.result == -1)
                        GA2T_CHECK(t185test::printed() ==
                                   (k.count == 0u ? "miss " + std::to_string(kSource) + " 0|" : std::string("miss 36 3|")));
                    continue;
                }
                const uint32_t index = k.id == 5 ? 1u : 2u;
                GA2T_CHECK(get32(kData_Table_Banks_t222 + 0xcu * index + 8u) == (static_cast<uint32_t>(k.id) | 0x8000u));
                std::vector<uint8_t> got(0x400u, 0u);
                GA2T_CHECK(world.runtime.readIopMemory(kIop + 0x1000u * index, got.data(), got.size()));
                GA2T_CHECK(std::memcmp(got.data(), mem(kSource), got.size()) == 0);
                GA2T_CHECK(get32(kData_Word_BankSum_t222) == 100u + static_cast<uint32_t>(k.id));
                GA2T_CHECK(get32(kData_Word_BankDirty_t222) == 1u);
                GA2T_CHECK(get32(kData_Word_BankOwner_t222) == (k.owner + 1u) % k.divisor);
                const uint32_t number = k.pending == 0xffffffffu ? 0x70u : k.pending;
                GA2T_CHECK(half(record + 4u) == number && half(record + 6u) == 1u &&
                           half(record + 8u) == static_cast<uint32_t>(k.id));
                if (k.pending != 0xffffffffu)
                    GA2T_CHECK(printed() == "serial 51|");
            }
        }

        // ------------------------------------------------------------------------------- C04292, C04248, C04272
        bool recordIs(uint32_t command, const std::vector<uint32_t> &halves)
        {
            const uint32_t record = kData_Buf_SndCmd_t185;
            bool good = half(record + 4u) == command && half(record + 6u) == halves.size();
            for (uint32_t i = 0; good && i < halves.size(); ++i)
                good = half(record + 8u + 2u * i) == halves[i];
            return good;
        }
        void traceTexts222(int16_t mode)
        {
            putText(kData_Str_BankModeA_t222, "A|");
            putText(kData_Str_BankModeB_t222, "B|");
            putText(kData_Str_BankModeC_t222, "C|");
            putText(kData_Str_BankModeD_t222, "D|");
            putText(kData_Str_VoiceKindB_t222, "kind %d|");
            putHalf(kData_Half_BankMode_t222, static_cast<uint32_t>(mode));
        }

        void commandCases()
        {
            for (const uint64_t kind : {1ull, 2ull, 0x10002ull})
            {
                World world;
                seedSound222(world);
                traceTexts222(0);
                int32_t result = 99;
                thread222(world, [&](R5900Context &) {
                    result = Game_SoundCommand6A_C04292(0x12345678u, kind, 0x00abcdefu);
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(recordIs(0x6au, {0x1234u, 0x5678u, static_cast<uint32_t>(kind & 0xffffu), 0x00abu, 0xcde0u}));
            }
            for (const uint64_t kind : {0ull, 3ull, 0xffffull})
            {
                World world;
                seedSound222(world);
                traceTexts222(0);
                int32_t result = 99;
                thread222(world, [&](R5900Context &) { result = Game_SoundCommand6A_C04292(1u, kind, 2u); });
                GA2T_CHECK(result == -1);
                GA2T_CHECK(printed() == "kind " + std::to_string(static_cast<int>(kind)) + "|");
                GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 4u) == 0xccccu);
            }
            {
                World world; // trace mode: every word is printed, nothing is queued
                seedSound222(world);
                traceTexts222(1);
                thread222(world, [&](R5900Context &) { (void)Game_SoundCommand6A_C04292(1u, 1u, 2u); });
                GA2T_CHECK(printed() == "C|B|A|B|C|B|");
                GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 6u) == 0u);
            }
            for (const int32_t id : {0x00030004, -1})
            {
                World world;
                seedSound222(world);
                traceTexts222(0);
                putText(0x00a30000u, "abcd");
                int32_t result = 99, next = 0;
                thread222(world, [&](R5900Context &) {
                    result = Game_SoundCommand1F_C04248(id, gptr<const char>(0x00a30000u), 0x000a000bu);
                });
                if (id == -1)
                    next = result;
                else
                    GA2T_CHECK(result == id);
                const uint32_t used = static_cast<uint32_t>(id == -1 ? next : id);
                const uint32_t record = kData_Buf_SndCmd_t185;
                GA2T_CHECK(half(record + 4u) == 0x1fu && half(record + 6u) == 7u);
                const uint32_t want[]{used >> 16u, used & 0xffffu, 0x000au, 0x000bu, 0x6261u, 0x6463u};
                for (uint32_t i = 0; i < 6u; ++i)
                    GA2T_CHECK(half(record + 8u + 2u * i) == want[i]);
                GA2T_CHECK((half(record + 8u + 12u) & 0xffu) == 0u);
            }
            {
                World world;
                seedSound222(world);
                traceTexts222(1);
                putText(0x00a30000u, "abcd");
                thread222(world, [&](R5900Context &) {
                    (void)Game_SoundCommand1F_C04248(5, gptr<const char>(0x00a30000u), 6u);
                });
                GA2T_CHECK(printed() == "C|B|C|B|D|B|");
            }
            for (const int64_t skip : {0ll, 1ll})
            {
                // the first flush, then a changed sequence word (made while the first stream query prints) causes a second
                // one, and the second query reports the end; without `skip`, command 0x49 of C04362 goes out last
                World world;
                seedSound222(world);
                traceTexts222(0);
                const uint32_t block = kData_Buf_StreamCommand_t222, client = kData_Obj_SndRpcClient_t185;
                put32(block, 0x55u);
                seedClient(client);
                put32(kData_Word_SndRpcSent_t185, 0u);
                put32(kData_Word_SndRpcState_t185, 0u);
                put32(kData_Word_SndCmdSerial_t185, 0u);
                *mem(kData_Byte_SndCmdBusy_t185) = 0u;
                put32(kData_Word_StreamSequence_t222, 0u);
                put32(kData_Word_2ce0f4_t85, 0u);
                *mem(kData_Byte_2cdc44_t85) = 1u;
                putText(kData_Str_2e7688_t85, "q");
                printHook() = [block](PS2Runtime &) {
                    put32(block, 0x56u);
                    *mem(kData_Byte_2cdc44_t85) = 0u;
                };
                int turns = 0;
                served(
                    world, client, [&](R5900Context &c, PS2Runtime &rt) {
                        readOnly222();
                        ::t169test::enter<&Game_SoundResetStreams_C04272>(kAddr_Game_SoundResetStreams_C04272, c, rt,
                                                              {static_cast<uint64_t>(skip)});
                    },
                    [&](int turn) {
                        if (turn == 0 && skip == 0)
                        {
                            const uint32_t send = kData_Buf_SndRpcSend_t185;
                            GA2T_CHECK(half(send + 4u) == 0x49u && half(send + 6u) == 2u);
                            GA2T_CHECK(half(send + 8u) == (block >> 16u) && half(send + 10u) == (block & 0xffffu));
                        }
                        ++turns;
                        put32(kData_Word_SndRpcSent_t185, 0u);
                        put32(client, 0u);
                        freePackets();
                    });
                GA2T_CHECK(turns == (skip == 0 ? 3 : 2));
                GA2T_CHECK(get32(kData_Word_StreamSequence_t222) == 0x56u);
                // the first call has already copied the trace byte when it prints, so one more round prints too
                GA2T_CHECK(printed() == "qq");
                printHook() = nullptr;
            }
        }
    }

    int runW222Sound()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        listCases();
        flaggedCases();
        bankCases();
        commandCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW222Sound);
}
GA2_END_DISC_NS
