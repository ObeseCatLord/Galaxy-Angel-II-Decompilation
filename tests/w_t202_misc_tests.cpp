// t202: the timed voices and the play request, the movie set-up, the drive check, the model step and the queued stream.
// Sound commands are read back from the command buffer (record: command, halfword count, data).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t202.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        void soundSeed202(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x80u);
        }
        using Record = std::vector<uint32_t>; // command, data...
        // The command buffer holds exactly these records.
        void checkRecords(uint32_t buffer, const std::vector<Record> &records)
        {
            uint32_t at = 0u;
            for (const Record &r : records)
            {
                GA2T_CHECK(half(buffer + 4u + 2u * at) == r[0]);
                GA2T_CHECK(half(buffer + 6u + 2u * at) == r.size() - 1u);
                for (size_t i = 1; i < r.size(); ++i)
                    GA2T_CHECK(half(buffer + 6u + 2u * (at + static_cast<uint32_t>(i))) == (r[i] & 0xffffu));
                at += static_cast<uint32_t>(r.size()) + 1u;
            }
        }
        uint32_t recordsSize(const std::vector<Record> &records)
        {
            uint32_t size = 0u;
            for (const Record &r : records)
                size += static_cast<uint32_t>(r.size()) + 1u;
            return size;
        }

        // ------------------------------------------------------------------------------------------ C00650
        void timedCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlots = 0xd0u;
#else
            constexpr uint32_t kSlots = 0xa8u;
#endif
            constexpr uint32_t kSelf = 0x00600000u;
            struct Slot
            {
                uint32_t flags, id;
                float time;
                int32_t mono, left, right;
                uint32_t voice;
                uint32_t flagsAfter;
            };
            struct Case
            {
                uint32_t stereo;
                Slot slots[4];
                std::vector<Record> sent;
            };
            const Case cases[] = {
                // not in use; its id is gone (table byte 0); in use and not timed; the time is used up exactly
                {0u,
                 {{2u, 3u, 9.0f, 0, 0, 0, 0u, 2u},
                  {3u, 4u, 9.0f, 0, 0, 0, 0u, 0u},
                  {1u, 5u, 9.0f, 0, 0, 0, 0u, 1u},
                  {3u, 6u, 0.5f, 0, 0, 0, 9u, 0u}},
                 {{5u, 9u}}},
                // one level, scaled by the time left (2.0) and 8; a negative one is moved up by 0x7fff; then an id whose
                // mask bit is clear (the lookup is -1) with the time run past
                {0u,
                 {{3u, 7u, 2.5f, -700, 11, 12, 0u, 3u},
                  {3u, 8u, 2.5f, 100, 11, 12, 0u, 3u},
                  {0u, 3u, 9.0f, 0, 0, 0, 0u, 0u},
                  {3u, 17u, 0.25f, 0, 0, 0, 10u, 0u}},
                 {{2u, 7u, 21567u, 0u}, {2u, 8u, 1600u, 0u}, {5u, 10u}}},
                // two levels
                {1u,
                 {{3u, 0x22u, 2.5f, 999, 300, -500, 0u, 3u},
                  {0u, 3u, 9.0f, 0, 0, 0, 0u, 0u},
                  {3u, 7u, 2.5f, 999, -4000, 250, 0u, 3u},
                  {0u, 3u, 9.0f, 0, 0, 0, 0u, 0u}},
                 {{2u, 0x22u, 4800u, 24767u}, {2u, 7u, 0x85ffu, 4000u}}},
            };
            for (const Case &k : cases)
            {
                World world;
                soundSeed202(world);
                std::memset(mem(kSelf), 0, 0x400u);
                put32(kSelf, k.stereo);
                put32(kData_Word_2ce400, ~(1u << 17u));
                put32(kData_Word_2ce404, ~0u);
                for (uint32_t i = 0; i < 0x30u; ++i)
                    putByte(kData_Table_2ce130 + i, i == 4u ? 0u : 0x40u + i);
                for (uint32_t i = 0; i < 0x30u; ++i)
                    put32(kData_PairTab250 + 4u * i, 0u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const Slot &s = k.slots[i];
                    const uint32_t at = kSelf + kSlots + 0x48u * i;
                    put32(at, s.flags);
                    put32(at + 0xcu, floatBitsOf(s.time));
                    put32(at + 0x10u, static_cast<uint32_t>(s.mono));
                    put32(at + 0x18u, static_cast<uint32_t>(s.left));
                    put32(at + 0x1cu, static_cast<uint32_t>(s.right));
                    put32(at + 0x24u, s.voice);
                    put32(at + 0x2cu, s.id);
                }
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    c.f[12] = 0.5f;
                    (void)enter<&Common_UpdateTimedSounds_C00650>(kAddr_Common_UpdateTimedSounds_C00650, c, rt, {kSelf});
                });
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const Slot &s = k.slots[i];
                    const uint32_t at = kSelf + kSlots + 0x48u * i;
                    GA2T_CHECK(get32(at) == s.flagsAfter);
                    const bool counted = (s.flags & 3u) == 3u && s.id != 4u;
                    GA2T_CHECK(get32(at + 0xcu) == floatBitsOf(counted ? s.time - 0.5f : s.time));
                    if (counted && s.flagsAfter == 0u)
                        GA2T_CHECK(byteAt(kData_Buf_SndVoiceState_t190 + s.voice) == 3u);
                }
                checkRecords(kData_Buf_SndCmd_t185, k.sent);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == recordsSize(k.sent));
            }
        }

#if !GA2_DISC_IS(EIGOU_1)
        // ------------------------------------------------------------------------------------------ C06696
        void playCases()
        {
            struct Case
            {
                uint64_t play, entry, flush;
            };
            // the second argument of family A is the flush word, of mugen-1 and eigou-2 the fifth after it
            const Case cases[] = {{1u, 0u, 0u},           {1u, 3u, 0u},           {1u, 0u, 1u},
                                  {0u, 0u, 0u},           {0u, 3u, 1u},           {0x100000000ull, 3u, 0x100000000ull},
                                  {0u, 0x100000000ull, 0u}};
            for (const Case &k : cases)
            {
#if GA2_FAMILY_IS(A)
                const bool send = k.entry != 0u;
                const Record played{0x13u, 0u, 4u, 0xf5cu, 0xf5cu, 0u, 0u};
                const bool valid = true;
#else
                const bool send = k.flush != 0u;
                const Record played{0x13u, 0u, static_cast<uint32_t>(k.entry), 0x1aaaau, 0x1aaaau, 0x234u, 0x567u};
                const bool valid = static_cast<int64_t>(k.entry) < 10;
#endif
                const bool sends = k.play != 0u;
                std::vector<Record> records;
                if (!sends)
                    records.push_back({0x14u, 0u});
                else if (valid)
                    records.push_back(played);
                World world;
                soundSeed202(world);
                const uint32_t client = kData_Obj_SndRpcClient_t185;
                seedPackets(4u);
                seedClient(client);
                *mem(kData_Byte_SndCmdBusy_t185) = 1u;
                put32(kData_Tbl_SndSlotFirst_t192, 0x99u);
                put32(kData_Tbl_SndSlotSecond_t192, 0x99u);
                put32(kData_Arr_SndSlotEntry_t193, 0x55u);
                put32(kData_Arr_SndSlotEntry_t193 + 4u, 0u);
                for (uint32_t i = 0; i < 10u; ++i)
                    put32(kData_Tbl_SndEntry_t193 + 4u * i, 0xc0de0000u + i);
                std::memset(mem(kData_Buf_SndRpcSend_t185), 0, 0x40u);
                int64_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int64_t>(enter<&Common_PlayOrStopSound_C06696>(
                            kAddr_Common_PlayOrStopSound_C06696, c, rt,
                            {0xdeadu, k.play, k.entry, 0x1aaaau, 0x234u, 0x567u, k.flush}));
                    },
                    [&](int) { freePackets(); });
                GA2T_CHECK(turns == (send ? 1 : 0));
                if (!send)
                {
                    GA2T_CHECK(result == (sends ? (valid ? 0 : -1) : -1));
                    checkRecords(kData_Buf_SndCmd_t185, records);
                    GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == recordsSize(records));
                }
                else
                {
                    // the flush returns the halfwords it sent: the records and the two words of the head
                    GA2T_CHECK(result == static_cast<int64_t>(recordsSize(records)));
                    GA2T_CHECK(half(kData_Buf_SndRpcSend_t185) == 0x48u);
                    checkRecords(kData_Buf_SndRpcSend_t185, records);
                    GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u);
                }
                // sound command 0x14 clears the two slot words; the play stores the entry and its table value in them
                const uint32_t slot = sends && valid ? records[0][2] : 0u;
                GA2T_CHECK(get32(kData_Tbl_SndSlotFirst_t192) == (!sends ? 0u : valid ? 0xc0de0000u + slot : 0x99u));
                GA2T_CHECK(get32(kData_Tbl_SndSlotSecond_t192) == (!sends ? 0u : valid ? slot : 0x55u));
            }
        }
#endif

        // ------------------------------------------------------------------------------------------ C05014
        void movieCases()
        {
            constexpr uint32_t kObject = kData_Obj_2cfa28, kInput = 0x00700000u;
            constexpr uint32_t kShift = GA2_DISC_IS(EIGOU_1) ? 4u : 0u;
            for (const uint32_t control : {0u, 0x1cu})
            {
                World world;
                std::memset(mem(kObject), 0, 0x200u);
                put32(kObject + 0x1c4u, 0x20u);
                put32(kObject + 0x1c8u, 0x10u);
                put32(kObject + 0x1c0u, 1u);
                put32(kObject + 0x1b4u, 1u);
                put32(kObject + 0x60u + kShift, 2u);
                put32(kData_MovieFlag_t202, 0x55u);
                std::memset(mem(kInput), 0xa5, 0x40000u);
                world.setReg(0x1000e000u, control);
                int32_t result = 1234;
                const auto effects = world.record([&] {
                    result = static_cast<int32_t>(
                        enter<&Game_PrepareMovie_C05014>(kAddr_Game_PrepareMovie_C05014, world.ctx, world.runtime, {kInput}));
                });
                GA2T_CHECK(result == 2); // the layout sets the decoder state 1
                std::vector<Effect> dma;
                for (const Effect &e : effects)
                    if ((e.kind == Effect::Load || e.kind == Effect::Store) && e.addr >= 0x1000e000u && e.addr <= 0x1000e010u)
                        dma.push_back(e);
                GA2T_CHECK(dma.size() >= 3u && dma[0].kind == Effect::Load && dma[0].addr == 0x1000e000u);
                GA2T_CHECK(dma.size() >= 3u && dma[1].kind == Effect::Store && dma[1].addr == 0x1000e000u &&
                           dma[1].lo == (control | 3u));
                GA2T_CHECK(dma.size() >= 3u && dma[2].kind == Effect::Store && dma[2].addr == 0x1000e010u && dma[2].lo == 4u);
                GA2T_CHECK(get32(kData_MovieFlag_t202) == 1u && get32(kObject) == 1u);
                GA2T_CHECK(get32(kObject + 0x54u + kShift) == kInput);
                GA2T_CHECK(get32(kData_Obj_Mpeg_t196 + 0x40u) == get32(kObject + 0x50u));
            }
        }

        // ------------------------------------------------------------------------------------------ C05114
        void driveCases()
        {
            constexpr uint32_t kState = 0x00600000u;
            struct Case
            {
                uint32_t state;
                bool free;
                uint32_t answer, mode;
                int32_t want;
            };
            const Case cases[] = {
                {1u, true, 1u, 0x14u, 0},     {0x80000000u, true, 1u, 0x14u, 0},
                {0u, true, 1u, 0u, -1},       {0u, true, 2u, 0u, 0},
                {0u, true, 2u, 0x31u, -1},    {0u, true, 0x101u, 0x32u, -1},
                {0u, false, 1u, 0x31u, -1},   {0u, false, 1u, 0x32u, -1},
                {0u, false, 1u, 0x14u, -1},   {0u, false, 1u, 0x30u, 0},
                {0u, false, 1u, 0x33u, 0},    {0u, false, 1u, 0x15u, 0},
                {0u, false, 1u, 0x13u, 0},    {0u, false, 1u, 0x10031u, 0},
            };
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(4u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                const int command = world.semaphore(k.free ? 1 : 0);
                put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(command));
                put32(kData_Word_CdScmdBound_t190, 0u);
                put32(kData_Word_CdDebug_t190, 0u);
                putText(kData_Str_CdScmdBusy_t190, "");
                const uint32_t client = kData_Sif_ClientCdStatus_t195;
                seedClient(client);
                put32(kState, k.state);
                put32(kData_CdMode_t202, k.mode);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&Game_CheckDrive_C05114>(kAddr_Game_CheckDrive_C05114, c, rt, {kState}));
                    },
                    [&](int) {
                        put32(kData_Buf_CdReadyReceive_t192, k.answer);
                        freePackets();
                    });
                GA2T_CHECK(turns == (k.state == 0u && k.free ? 1 : 0));
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(get32(kState) == k.state);
                GA2T_CHECK(world.count(command) == (k.free ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------ C01780
        void modelCases()
        {
            constexpr uint32_t kSelf = 0x00600000u, kModel = 0x00601000u, kList = 0x00602000u, kMotions = 0x00603000u,
                               kEntry = 0x00604000u, kObject = 0x00605000u, kClump = 0x00606000u, kNode = 0x00607000u;
            for (const float dt : {0.25f, 0.5f})
                for (const uint32_t wrapped : {kObject, kObject + 0x400u})
                {
                    World world;
                    std::memset(mem(kSelf), 0, 0x10u);
                    std::memset(mem(wrapped), 0, 0x200u);
                    std::memset(mem(kClump), 0, 0x100u);
                    std::memset(mem(kNode), 0, 0x200u);
                    put32(kSelf + 4u, wrapped);
                    put32(wrapped + 0x24u, kList);
                    put32(wrapped + 0x44u, kMotions);
                    put32(wrapped + 0x50u, 2u);
                    put32(kMotions + 8u, kEntry);
                    put32(kEntry, 3u);
                    put32(kEntry + 4u, 0u);
                    put32(kEntry + 8u, 1u);
                    put32(kEntry + 0xcu, floatBitsOf(3.0f));
                    put32(kEntry + 0x14u, floatBitsOf(10.0f));
                    put32(kEntry + 0x18u, 0u);
                    put32(kList + 12u, kModel);
                    put32(kModel + 4u, kClump);
                    put32(kClump + 0xcu, kNode);
                    put32(wrapped + 0xdcu, 1u);
                    put32(wrapped + 0x100u, 0x55u);
                    put32(wrapped + 0x104u, floatBitsOf(1.0f));
                    world.ctx.f[12] = dt;
                    (void)enter<&CLODModel_vfn_4>(kAddr_CLODModel_vfn_4, world.ctx, world.runtime, {kSelf});
                    GA2T_CHECK(get32(wrapped + 0x104u) == floatBitsOf(1.0f + dt * 3.0f));
                    GA2T_CHECK(get32(wrapped + 0x100u) == 0x55u);
                }
        }

        // ------------------------------------------------------------------------------------------ C04453
        void streamCases()
        {
            constexpr uint32_t kEntries = 0x00600000u, kData = 0x00610000u, kObject = kData_StreamObj_t202;
            struct Case
            {
                uint32_t index;
                uint8_t kind, wanted;
                uint32_t data;
                int32_t want;
            };
            const Case cases[] = {
                {0xffffffffu, 0x42u, 0x42u, 0u, -2},       {0x80000000u, 0x42u, 0x42u, 0u, 0},
                {0x90000003u, 0x42u, 0x42u, 0u, 0x20000006}, {2u, 0x42u, 0x41u, 0u, 0x42},
                {0u, 0xc3u, 0x43u, 0u, 0xc3},              {2u, 0x42u, 0x42u, 0u, 0},
                {1u, 0xc3u, 0xc3u, kData, 1},
            };
            for (const Case &k : cases)
            {
                World world;
                soundSeed202(world);
                std::memset(mem(kEntries), 0, 0x400u);
                put32(kObject + 0x1a8u, kEntries);
                put32(kObject + 0x1ccu, k.index);
                const uint32_t words[6] = {0x11110000u, k.data, 0x22220000u, 0x33330000u | k.kind, 0x44440000u, 0x55550000u};
                for (uint32_t i = 0; i < 6u; ++i)
                    put32(kData_Words6 + 4u * i, words[i]);
                const bool queued = static_cast<int32_t>(k.index) >= 0;
                const uint32_t entry = kEntries + (queued ? k.index * 0xb8u : 0u);
                if (queued)
                {
                    put32(entry + 0x84u, 0x0123u);
                    put32(entry + 0xa4u, 1u);
                    putByte(entry + 0xa8u, k.wanted);
                }
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(
                        enter<&Game_StartQueuedStream_C04453>(kAddr_Game_StartQueuedStream_C04453, c, rt, {}));
                });
                GA2T_CHECK(result == k.want);
                const bool started = queued && k.kind == k.wanted;
                GA2T_CHECK(get32(kObject + 0x1ccu) == (started ? 0xffffffffu : k.index));
                if (!queued)
                    continue;
                for (uint32_t i = 0; i < 6u; ++i)
                    GA2T_CHECK(get32(entry + 0x88u + 4u * i) == (started ? words[i] : 0u));
                GA2T_CHECK(get32(entry + 0x80u) == (!started ? 0u : k.data == 0u ? 1u : 3u));
                if (started && k.data != 0u)
                    GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 4u) == 0x1eu);
                else
                    GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u);
            }
        }
    }

    int runW202Sound()
    {
        const int before = counters().failures;
        timedCases();
#if !GA2_DISC_IS(EIGOU_1)
        playCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Sound);

    int runW202Small()
    {
        const int before = counters().failures;
        movieCases();
        driveCases();
        modelCases();
        streamCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Small);
}
GA2_END_DISC_NS
