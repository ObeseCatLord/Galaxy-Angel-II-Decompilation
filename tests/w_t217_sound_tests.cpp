// t217: sound command 0 (C04226), the ioctl of the file service (C05904) and the bank command that starts a load
// (C00792). The expected words follow the listings; see w_t194_support.h for the threads.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_wave_t217.h"
#include "w_t185_support.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sound217
    {
        using namespace t194test;

        uint64_t get64(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, mem(at), 8);
            return v;
        }
        void put64(uint32_t at, uint64_t v) { std::memcpy(mem(at), &v, 8); }
        uint32_t half217(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf217(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }

        // ------------------------------------------------------------------------------------------ C04226
        void voiceCases()
        {
            struct Case
            {
                uint32_t id;
                int shape; // 0 free, 1 a command pending, 2 the buffer full
            };
            const Case cases[] = {{0x12340000u, 0}, {0xabcd002fu, 0}, {0x00010007u, 1},
                                  {0x00000009u, 2}, {0x00000005u, 0}, {0x55550030u, 0}, {0x0000ffffu, 0}};
            const uint32_t word = 0x89abcdefu, tag = 0x1111beefu, base = 0x0000f000u, bank = 0x123u;
            const uint32_t left = 0x12348001u, right = 0x00007ffeu;
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    t191test::PrintSpy spy(world.runtime);
                    put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                    put32(kData_Byte_SoundLockCount_t165, 0u);
                    put32(kData_Word_SndCmd_t191, 0xffffffffu);
                    put32(kData_Word_SndCmdCount_t191, 0x55u);
                    putHalf217(kData_Half_SndCmdFull_t191, k.shape == 2 ? 1u : 0u);
                    put32(kData_Word_SndCmdOffset_t185, 0u);
                    put32(kData_Word_SndRpcSent_t185, 0u);
                    if (k.shape == 1)
                    {
                        put32(kData_Word_SndCmd_t191, 0x80000007u);
                        put32(kData_Word_SndCmdCount_t191, 1u);
                        putHalf217(kData_Buf_SndCmdData_t191, 0x1111u);
                    }
                    putHalf217(kData_Half_SndVoiceVolumeA_t191, 0x2233u);
                    putHalf217(kData_Half_SndVoiceVolumeB_t191, 0x4455u);
                    const uint32_t voice = k.id & 0xffffu;
                    const bool valid = voice < 0x30u;
                    int32_t result = 99;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            const ::ga2::Env saved = ::ga2::g_env;
                            ::ga2::g_env.ctx = &c;
                            if (guest)
                                result = static_cast<int32_t>(enter<&Game_SoundStartVoice_C04226>(
                                    kAddr_Game_SoundStartVoice_C04226, c, rt, {word, k.id, left, right, tag, base, bank}));
                            else
                                result = Game_SoundStartVoice_C04226(word, k.id, left, right, tag, base, bank);
                            ::ga2::g_env = saved;
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(result == (valid ? 0 : -1));
                    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                    if (!valid)
                    {
                        GA2T_CHECK(t191test::prints().empty());
                        GA2T_CHECK(get32(kData_Word_SndCmd_t191) == 0xffffffffu);
                        GA2T_CHECK(get32(kData_Word_SndCmdCount_t191) == 0x55u);
                        continue;
                    }
                    GA2T_CHECK(mem(kData_Buf_SndVoiceState_t191 + voice)[0] == 3u);
                    GA2T_CHECK(get32(kData_Buf_SndVoiceWord_t217 + 4u * voice) == word);
                    // the pair table gets the upper half of the id, the volume tables the low halves of left and right
                    GA2T_CHECK(get32(kData_PairTab250 + 4u * voice) == (k.id & 0xffff0000u));
                    GA2T_CHECK(half217(kData_PairTab190 + 2u * voice) == (left & 0xffffu));
                    GA2T_CHECK(half217(kData_PairTab1F0 + 2u * voice) == (right & 0xffffu));

                    std::vector<t191test::Print> want;
                    std::vector<uint32_t> data;
                    uint32_t command = 0u;
                    if (k.shape == 1)
                    {
                        want = {{kData_Str_SndStartError_t191, 0u, 0u},
                                {kData_Str_SndStartPrevious_t191, 0xffffffff80000007ull, 0u},
                                {kData_Str_SndStartMustEnd_t191, 0u, 0u}};
                        command = 7u;
                        data = {0x1111u};
                    }
                    if (k.shape == 2)
                    {
                        want.push_back({kData_Str_SndAddOver_t191, 0u, 0u});
                        want.push_back({kData_Str_SndAddFull_t191, 0u, 0u});
                        for (int i = 0; i < 5; ++i) // one test for the word's two halves, one per later halfword
                        {
                            want.push_back({kData_Str_SndAddOver2_t191, 0u, 0u});
                            want.push_back({kData_Str_SndAddFull_t191, 0u, 0u});
                        }
                    }
                    else
                    {
                        // the volumes pushed are the two halfwords Common_StorePairScaled has just written
                        const uint32_t volumeA = half217(kData_Half_SndVoiceVolumeA_t191),
                                       volumeB = half217(kData_Half_SndVoiceVolumeB_t191);
                        if ((k.id & 0xffff0000u) == 0u)
                            GA2T_CHECK(volumeA == (left & 0xffffu) && volumeB == (right & 0xffffu));
                        for (const uint32_t h : {word >> 16u, word & 0xffffu, voice, volumeA, volumeB, tag & 0xffffu,
                                                 (base + (bank << 8u)) & 0xffffu})
                            data.push_back(h);
                    }
                    GA2T_CHECK(t191test::prints() == want);
                    // the closed command's record
                    const uint32_t record = kData_Buf_SndCmd_t185;
                    GA2T_CHECK(get32(kData_Word_SndCmd_t191) == 0xffffffffu);
                    GA2T_CHECK(half217(record + 4u) == command);
                    GA2T_CHECK(half217(record + 6u) == data.size());
                    for (size_t i = 0; i < data.size(); ++i)
                        GA2T_CHECK(half217(record + 8u + 2u * static_cast<uint32_t>(i)) == data[i]);
                }
        }

        // ------------------------------------------------------------------------------------------ C00792
        void bankCases()
        {
            constexpr uint32_t kObject = 0x00640000u;
            World world;
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(16u);
            seedClient(kData_Obj_SndRpcClient_t185);
            const uint32_t state = kData_State_Ms_t195;
            std::memset(mem(state), 0, 0x200u);
            put32(state + 0x10u, 8u);
            put32(state + 0x14u, 8u);
            put32(state + 0x18u, 0x1000u);
            put32(state + 0x1cu, 0x100000u);
            put32(state + 0x20u, 0x1000u);
            seedClient(kData_Sif_ClientScreamLoad_t196);
            put32(kData_Word_QueueQuiet_t186, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kObject, 0x55u);
            put32(kObject + 8u, 0x89abcdefu);
            put32(kObject + 0x10u, 0x55u);
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Common_ScreamBankCommandReordered_C00792>(
                        kAddr_Common_ScreamBankCommandReordered_C00792, c, rt, {0u, 0x123u, kObject});
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            GA2T_CHECK(get32(kObject) == 2u);
        }

        // ------------------------------------------------------------------------------------------ C05904
        struct Step217
        {
            std::function<int()> semaphore;
            std::function<void()> act;
        };
        // `body` on the waiter; the IOP side acts each time the waiter sleeps on the step's semaphore.
        int run217(World &world, Body body, const std::vector<Step217> &steps)
        {
            int done = 0;
            world.run(
                body,
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (done < static_cast<int>(steps.size()))
                    {
                        const int id = steps[static_cast<size_t>(done)].semaphore();
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        steps[static_cast<size_t>(done)].act();
                        ++done;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            return done;
        }

        void ioctlCases()
        {
            struct Case
            {
                uint64_t fd;
                int64_t command;
                uint64_t buffer;
                uint32_t initDone, flags, slots, reply;
                int busy; // the word of the no-wait table that is not free, -1: none
                int32_t want;
            };
            constexpr uint32_t kUser = 0x00620000u;
            constexpr int32_t kResult = 0x1234;
            constexpr uint32_t kCmdTable217 = 0x00660000u;
            const Case cases[] = {
                {32u, 1, kUser, 1u, 3u, 4u, 1u, -1, -9},             // no such descriptor
                {0x100000005ull, 1, kUser, 1u, 3u, 4u, 1u, -1, -9},  // the whole register is compared
                {5u, 7, kUser, 0u, 0u, 0u, 1u, -1, -9},              // not up: sceFsInit first (it gives up, no packet)
                {5u, 7, kUser, 1u, 0u, 4u, 1u, -1, -9},              // not open
                {5u, 1, kUser, 1u, 3u, 4u, 1u, -1, 0},               // nothing out
                {5u, 1, kUser, 1u, 3u, 4u, 1u, 0, 0},                // one request out, first word
                {31u, 1, kUser, 1u, 3u, 4u, 1u, 31, 0},              // last word
                {5u, 2, kUser, 1u, 3u, 4u, 1u, -1, 0},               // the record's word
                {5u, 3, kUser, 1u, 3u, 4u, 1u, -1, 0},               // the record's doubleword
                {5u, 7, kUser, 1u, 3u, 4u, 1u, -1, kResult},         // to the IOP with the argument bytes
                {5u, 0x100000001ll, kUser, 1u, 3u, 4u, 1u, -1, kResult}, // the command is compared as 64 bits
                {5u, -1, 0u, 1u, 1u, 4u, 0x80000000u, -1, kResult},  // no argument
                {5u, 4, 0x100000000ull, 1u, 1u, 4u, 1u, -1, kResult}, // a buffer whose low word is 0 is still copied
                {5u, 7, kUser, 1u, 3u, 4u, 0u, -1, -11},             // the IOP refuses
                {5u, 7, kUser, 1u, 3u, 0u, 0u, -1, -11},             // no packet: the old reply word decides
            };
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202,
                               table = kData_FsNowaitTable_t202;
                seedClient(client);
                std::memset(mem(send), 0x5a, 0x440u);
                for (uint32_t i = 0; i < 0x400u; ++i)
                {
                    mem(kUser + i)[0] = static_cast<uint8_t>(i * 7u + 1u);
                    mem(i)[0] = static_cast<uint8_t>(i * 3u + 2u);
                }
                const int iob = world.semaphore(1), fio = world.semaphore(1), noWaitSema = world.semaphore(1);
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iob));
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                put32(kData_FsNowaitSema_t202, static_cast<uint32_t>(noWaitSema));
                put32(kData_FsInitDone_t202, k.initDone);
                // what sceFsInit writes before its first bind
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_SifCmdTableSys_t81, kCmdTable217);
                put32(kData_Word_FsCmdPair_t190, 0x55u);
                for (int i = 0; i < 32; ++i)
                    put32(table + 4u * static_cast<uint32_t>(i), i == k.busy ? 0x77u : 0xffffffffu);
                const uint32_t fd = static_cast<uint32_t>(k.fd) & 0x1fu;
                const uint32_t entry = kData_FsIobTable_t202 + 16u * fd;
                put32(entry, 0x77u);
                put32(entry + 4u, k.flags);
                put32(receive, k.slots == 0u ? k.reply : 0x55u);
                put32(kData_FsRecordIndex_t217, 3u);
                const uint32_t record = kData_FsRecords_t217 + 3u * 0x440u;
                put64(record, 0x1122334455667788ull);
                put64(kUser, 0xeeeeeeeeeeeeeeeeull);

                const bool sends = k.want == kResult || k.want == -11;
                const uint32_t frame = kSp - 0xc0u;
                int request = 0;
                std::vector<Step217> steps;
                if (sends && k.slots != 0u)
                    steps.push_back({[&] { return static_cast<int>(get32(client + 8u)); },
                                     [&] {
                                         request = static_cast<int>(get32(send));
                                         GA2T_CHECK(get32(kPackets + 0x20u) == 5u && get32(kPackets + 0x24u) == 0x420u);
                                         GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                         GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                                         GA2T_CHECK(get32(send + 0xcu) == 0x77u);
                                         GA2T_CHECK(get32(send + 0x10u) == static_cast<uint32_t>(k.command));
                                         GA2T_CHECK(get32(send + 0x414u) == 0u && get32(send + 0x418u) == 0u);
                                         if (k.buffer == 0u)
                                         {
                                             GA2T_CHECK(get32(send + 0x41cu) == 0u);
                                             GA2T_CHECK(get32(send + 0x14u) == 0x5a5a5a5au);
                                         }
                                         else
                                         {
                                             GA2T_CHECK(get32(send + 0x41cu) == 0x400u);
                                             GA2T_CHECK(std::memcmp(mem(send + 0x14u),
                                                                    mem(static_cast<uint32_t>(k.buffer)), 0x400u) == 0);
                                         }
                                         const auto *s = world.runtime.eeScheduler().semaphore(request);
                                         GA2T_CHECK(s && s->maxCount == 1 && s->count == 0 &&
                                                    s->option == kData_Str_FsIoctlSema_t217);
                                         put32(receive, k.reply);
                                         freePackets();
                                     }});
                if (sends && k.reply != 0u)
                    steps.push_back({[&] { return request; }, [&] { put32(frame + 0x30u, static_cast<uint32_t>(kResult)); }});
                int32_t result = 1234;
                const int acted = run217(
                    world,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Sce_FileIoctl_C05904>(
                            kAddr_Sce_FileIoctl_C05904, c, rt,
                            {k.fd, static_cast<uint64_t>(k.command), k.buffer}));
                    },
                    steps);
                if (acted != static_cast<int>(steps.size()) || result != k.want)
                    std::fprintf(stderr, "t217 ioctl case %d: acted %d of %zu, result %d want %d\n",
                                 static_cast<int>(&k - cases), acted, steps.size(), result, k.want);
                GA2T_CHECK(acted == static_cast<int>(steps.size()));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(iob) == 1 && world.count(fio) == 1 && world.count(noWaitSema) == 1);
                GA2T_CHECK(get32(kData_Word_FsCmdPair_t190) == (k.initDone == 0u ? 0u : 0x55u));
                if (k.want == 0 && k.command == 1)
                    GA2T_CHECK(get32(kUser) == (k.busy < 0 ? 0u : 1u) && get32(kUser + 4u) == 0xeeeeeeeeu);
                if (k.want == 0 && k.command == 2)
                    GA2T_CHECK(get64(kUser) == 0xeeeeeeee55667788ull);
                if (k.want == 0 && k.command == 3)
                    GA2T_CHECK(get64(kUser) == 0x1122334455667788ull);
                GA2T_CHECK(get32(kData_FsUserBuffer_t217) == static_cast<uint32_t>(k.buffer));
                if (!sends)
                    continue;
                if (k.slots == 0u)
                    continue;
                GA2T_CHECK(request > 0 && world.runtime.eeScheduler().semaphore(request) == nullptr);
            }
        }
    }

    int runW217Sound()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        sound217::voiceCases();
        sound217::bankCases();
        sound217::ioctlCases();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW217Sound);
}
GA2_END_DISC_NS
