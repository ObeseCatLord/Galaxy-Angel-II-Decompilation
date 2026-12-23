// t218: the sound command senders C04383, C04235, C04244, C04294, the reset C04291 and the wait C04271. Expected halfwords come from
// the listings and are read back from the command buffer that C04224 (run for real) fills.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_copy-four-tables.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t218.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_t194_support.h"

#include <initializer_list>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t194test;

    namespace
    {
        void seed218(World &world)
        {
            seedPrinter(world.runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "E0\n"},     {kData_Str_SndStartPrevious_t185, "E1 %d\n"},
                {kData_Str_SndStartMustEnd_t185, "E2\n"},   {kData_Str_SndEndError_t185, "E3\n"},
                {kData_Str_SndEndBeforeStart_t185, "E4\n"}, {kData_Str_SndEndExiting_t185, "E5\n"},
                {kData_Str_SndAddError_t185, "A0\n"},       {kData_Str_SndAddFull_t185, "A1\n"},
                {kData_Str_SndSetBufferError_t218, "B0\n"}, {kData_Str_SndStreamRange_t218, "B1\n"},
                {kData_Str_SndStreamLimits_t218, "B2\n"},   {kData_Str_SndStreamMore_t218, "C2\n"},
                {kData_Str_SndChainError_t218, "C0\n"},     {kData_Str_SndChannelRange_t218, "C1 %d\n"},
                {kData_Str_SndCountRange_t218, "C3 %d\n"},  {kData_Str_SndCountLimits_t218, "C4\n"},
                {kData_Str_SndWaitError_t218, "W0\n"},      {kData_Str_SndWaitRange_t218, "W1 %d\n"}};
            for (const auto &s : strings)
                putText(s.first, s.second);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x100u);
        }

        void expectSent218(uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(data.size())) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
        void expectNothing218()
        {
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u && half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }

        template <auto Fn>
        int32_t call218(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x5555u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); });
            return static_cast<int32_t>(result);
        }

        void command5c218()
        {
            World world;
            seed218(world);
            // C04383 ends with a jump to C04409 and returns what that returns (-1: the lock is free again)
            GA2T_CHECK(call218<&Game_SoundCommand5C_C04383>(world, kAddr_Game_SoundCommand5C_C04383,
                                                            {0x12345678u, 0x00018001u}) == -1);
            expectSent218(0x5cu, {0x5678u, 0x8001u});
            GA2T_CHECK(printed().empty());
        }

        void setBuffer218()
        {
            for (const uint64_t loop : {uint64_t{0}, uint64_t{1}, uint64_t{0x100000001ull}})
            {
                World world;
                seed218(world);
                GA2T_CHECK(call218<&Game_SoundSetStreamBuffer_C04235>(
                               world, kAddr_Game_SoundSetStreamBuffer_C04235,
                               {3u, 0x11112222u, 0x33334444u, loop, 0x55556666u}) == 0);
                GA2T_CHECK(get32(kData_Buf_SndStreamExtra_t218 + 12u) == 0x55556666u);
                GA2T_CHECK(get32(kData_Buf_SndStreamSizeA_t218 + 12u) == 0x33334444u);
                GA2T_CHECK(get32(kData_Buf_SndStreamSizeB_t218 + 12u) == 0x33334444u);
                // the test is a 64-bit comparison with 1: only exactly 1 sets the flag and is sent as 0
                GA2T_CHECK(byteAt(kData_Buf_SndStreamLoop_t218 + 3u) == (loop == 1u ? 1u : 0u));
                const uint32_t sent = loop == 1u ? 0u : static_cast<uint32_t>(loop);
                expectSent218(0x73u, {3u, 0x1111u, 0x2222u, 0x3333u, 0x4444u, 0u, sent, 0x5555u, 0x6666u});
            }
            for (const uint64_t stream : {uint64_t{0x30}, uint64_t{0x100000000ull}})
            {
                World world;
                seed218(world);
                GA2T_CHECK(call218<&Game_SoundSetStreamBuffer_C04235>(world, kAddr_Game_SoundSetStreamBuffer_C04235,
                                                                      {stream, 1u, 2u, 1u, 3u}) == -1);
                GA2T_CHECK(printed() == "B0\nB1\nB2\n");
                expectNothing218();
            }
        }

        void chain218()
        {
            constexpr uint32_t kValues = 0x00a00000u;
            const auto seed = [](World &world) {
                seed218(world);
                put32(kData_Word_SndValueLimit_t190, 4u);
                for (uint32_t i = 0; i < 6u; ++i)
                    put32(kValues + 4u * i, 0x10002000u * (i + 1u) + i);
            };
            {
                World world;
                seed(world);
                GA2T_CHECK(call218<&Game_SoundChainStreams_C04244>(world, kAddr_Game_SoundChainStreams_C04244,
                                                                   {2u, 2u, kValues}) == 0);
                std::vector<uint32_t> data{2u, 2u};
                // each triple is sent as the words +0, +8, +4
                for (const uint32_t i : {0u, 2u, 1u, 3u, 5u, 4u})
                {
                    const uint32_t v = get32(kValues + 4u * i);
                    data.push_back(v >> 16);
                    data.push_back(v & 0xffffu);
                }
                expectSent218(0x1bu, data);
            }
            const std::pair<std::pair<uint64_t, uint64_t>, int32_t> refused[]{
                {{4u, 1u}, -1}, {{2u, 0u}, -2}, {{2u, 9u}, -2}};
            for (const auto &r : refused)
            {
                World world;
                seed(world);
                GA2T_CHECK(call218<&Game_SoundChainStreams_C04244>(world, kAddr_Game_SoundChainStreams_C04244,
                                                                   {r.first.first, r.first.second, kValues}) == r.second);
                GA2T_CHECK(!printed().empty());
                expectNothing218();
            }
        }

        void command6d218()
        {
            struct Case
            {
                uint64_t channel, parameter, value;
                int32_t result;
                uint32_t sentFirst, sentValue;
            };
            const Case cases[] = {
                {1u, 0u, 0x200u, 0, 1u, 0x200u},   {1u, 0u, 0x201u, -1, 0u, 0u},     {1u, 4u, 0x101u, -1, 0u, 0u},
                {7u, 1u, 0x100u, 0, 7u, 0x100u},   {1u, 2u, 0x99999u, 0, 0x1234u, 0x9999u},
                {1u, 0x11u, 2u, -1, 0u, 0u},       {1u, 5u, 2u, 0, 1u, 2u},          {1u, 8u, 0x100u, -1, 0u, 0u},
                {1u, 0xfu, 0x7fffu, 0, 1u, 0x7fffu}, {1u, 0xau, 0x8000u, -1, 0u, 0u}, {1u, 0xeu, 0x800u, 0, 1u, 0x800u},
                {1u, 0xcu, 0u, 0, 1u, 1u},         {1u, 0xdu, 0x21u, -1, 0u, 0u},    {1u, 0x10u, 0x10u, 0, 1u, 0x10u},
                {1u, 0x13u, 0x123456789ull, 0, 1u, 0x7fffu}, {1u, 0x12u, 0u, -2, 0u, 0u}, {1u, 6u, 0u, -2, 0u, 0u},
                {8u, 0u, 0u, -3, 0u, 0u},          {0x100000000ull, 0u, 0u, -3, 0u, 0u}};
            for (const Case &c : cases)
            {
                World world;
                seed218(world);
                put32(kData_Word_SndParamChannel_t218, 0x00051234u);
                GA2T_CHECK(call218<&Game_SoundCommand6D_C04294>(world, kAddr_Game_SoundCommand6D_C04294,
                                                                {c.channel, c.parameter, c.value}) == c.result);
                if (c.result == 0)
                    expectSent218(0x6du, {c.sentFirst, static_cast<uint32_t>(c.parameter), c.sentValue});
                else
                    expectNothing218();
            }
        }

        void waitRefused218()
        {
            World world;
            seed218(world);
            put32(kData_Word_SndValueLimit_t190, 3u);
            // only the low byte is the stream channel
            GA2T_CHECK(call218<&Game_SoundWaitForFileToLoad_C04271>(world, kAddr_Game_SoundWaitForFileToLoad_C04271,
                                                                    {0x0103u, 1u}) == -1);
            GA2T_CHECK(printed() == "W0\nW1 3\n");
            expectNothing218();
        }

        // the hook C04406 calls instead of freeing
        constexpr uint32_t kFreeHook218 = 0x002bff00u;
        std::vector<uint32_t> &freed218()
        {
            static std::vector<uint32_t> blocks;
            return blocks;
        }
        void freeHook218(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            freed218().push_back(static_cast<uint32_t>(get(*ctx, 4u)));
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void reset218()
        {
            for (const uint32_t block : {0x00a00000u, 0u})
            {
                World world;
                seed218(world);
                std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x800u);
                GA2T_CHECK(world.runtime.registerFunction(kFreeHook218, &freeHook218));
                freed218().clear();
                put32(kData_Word_SndValueLimit_t190, 2u);
                put32(kData_Word_SndResetClear_t218, 1u);
                put32(kData_Ptr_SndBlock_t218, block);
                put32(kData_Word_2ce40c_t118, kFreeHook218);
                put32(kData_Word_2ce410_t118, 5u);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    put32(kData_Arr_SndSize_t193 + 4u * i, 0x77u);
                    put32(kData_Arr_SndState_t193 + 4u * i, 0x77u);
                    put32(kData_Arr_SndCapacity_t193 + 4u * i, 0x77u);
                    mem(kData_Arr_SndFlag_t193 + i)[0] = 0x77u;
                }
                GA2T_CHECK(call218<&Game_SoundResetAll_C04291>(world, kAddr_Game_SoundResetAll_C04291, {}) == -1);

                std::vector<std::pair<uint32_t, std::vector<uint32_t>>> want{
                    {0xfu, {0u}}, {0xfu, {1u}}, {0x24u, {}}, {0x26u, {}}, {0x4fu, {}}};
                for (uint32_t voice = 0; voice < 0x30u; ++voice)
                {
                    want.push_back({0x5cu, {(voice / 24u) | ((voice % 24u) << 1u) | 0x400u, 0x1fc0u}});
                    want.push_back({4u, {voice}});
                }
                want.push_back({0x10u, {0u}});
                uint32_t at = kData_Buf_SndCmd_t185 + 8u;
                for (const auto &record : want)
                {
                    GA2T_CHECK(half(at + 4u) == record.first);
                    GA2T_CHECK(half(at + 6u) == record.second.size());
                    for (size_t i = 0; i < record.second.size(); ++i)
                        GA2T_CHECK(half(at + 8u + 2u * static_cast<uint32_t>(i)) == record.second[i]);
                    at += 4u + 2u * static_cast<uint32_t>(record.second.size());
                }
                GA2T_CHECK(half(at + 4u) == 0xeeeeu);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t left = i < 2u ? 0u : 0x77u;
                    GA2T_CHECK(get32(kData_Arr_SndSize_t193 + 4u * i) == left);
                    GA2T_CHECK(get32(kData_Arr_SndState_t193 + 4u * i) == left);
                    GA2T_CHECK(get32(kData_Arr_SndCapacity_t193 + 4u * i) == left);
                    GA2T_CHECK(byteAt(kData_Arr_SndFlag_t193 + i) == left);
                }
                GA2T_CHECK(get32(kData_Word_SndResetClear_t218) == 0u);
                GA2T_CHECK(get32(kData_Word_SndLimit_t193) == 0u);
                GA2T_CHECK(freed218() == (block != 0u ? std::vector<uint32_t>{block} : std::vector<uint32_t>{}));
                GA2T_CHECK(get32(kData_Word_2ce410_t118) == (block != 0u ? 4u : 5u));
                GA2T_CHECK(get32(kData_Ptr_SndBlock_t218) == 0u);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                GA2T_CHECK(printed().empty());
            }
        }

        // The wait loop has no callee of its own to stub: a second thread plays the sound processor while the waiter spins.
        void waitLoop218()
        {
            struct Case
            {
                uint32_t channel, number, table;
                uint64_t keep;
                int32_t result;
            };
            const Case cases[] = {
                {0x0002u, 5u, 0u, 1u, 6},          // any channel's event; the tables stop the load: number + 1
                {0x0102u, 5u, 0u, 1u, 0},          // only channel 2: another channel's event is ignored
                {0x0102u, 2u, 0u, 1u, 3},          // only channel 2: its own event
                {0x0002u, 5u, 0x7cu, 1u, 0},       // tables+4 0x7c: command 9 and on until the stream stops
                {0x0002u, 0xffffffffu, 0u, 1u, 0}, // no event number
                {0x0002u, 5u, 0u, 0u, 6},          // keep 0: command 0x49 before the wait and after it
            };
            for (const Case &c : cases)
            {
                World world;
                seed218(world);
                seedPackets(0u); // a flush's RPC finds no packet and returns at once
                seedClient(kData_Obj_SndRpcClient_t185);
                put32(kData_Word_SndCmdOffset_t185, 0u);
                put32(kData_Word_SndValueLimit_t190, 4u); // also the bound C04258 checks
                put32(kData_Word_2ce0f4_t85, 4u);
                mem(kData_Bytes_7ed708_t85 + 2u)[0] = 1u; // stream 2 is loading
                put32(kData_Buf_SndLoadEvent_t218, 0x1111u);
                put32(kData_Word_SndLoadSeen_t218, 0u);
                mem(kData_Byte_C04259_Header)[0] = static_cast<uint8_t>(c.table);
                // the scheduler resumes a fiber only at an address it knows: the native's own entry (never called)
                GA2T_CHECK(world.runtime.registerFunction(kAddr_Game_SoundWaitForFileToLoad_C04271, &freeHook218));
                freed218().clear();
                int32_t result = 0x5555;
                bool done = false, posted = false;
                world.run(
                    [&](R5900Context &r, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Game_SoundWaitForFileToLoad_C04271>(
                            kAddr_Game_SoundWaitForFileToLoad_C04271, r, rt, {c.channel, c.keep}));
                        done = true;
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        // the waiter has read the event word once and is in its loop
                        GA2T_CHECK(!done && get32(kData_Word_SndLoadSeen_t218) == 0x1111u);
                        if (c.keep == 0u)
                        {
                            const uint32_t sent = kData_Buf_SndRpcSend_t185;
                            GA2T_CHECK(half(sent + 4u) == 0x49u && half(sent + 6u) == 2u);
                            GA2T_CHECK(half(sent + 8u) == (kData_Buf_SndLoadEvent_t218 >> 16));
                            GA2T_CHECK(half(sent + 10u) == (kData_Buf_SndLoadEvent_t218 & 0xffffu));
                        }
                        // the reply to the flush made before the wait: the word every later flush waits on (no IOP here)
                        GA2T_CHECK(get32(kData_Word_2cdc18) == 1u);
                        put32(kData_Word_2cdc18, 0u);
                        put32(kData_Word_2cdc5c, c.number);
                        put32(kData_Buf_SndLoadEvent_t218, 0x2222u);
                        mem(kData_Bytes_7ed708_t85 + 2u)[0] = 0u;
                        posted = true;
                    });
                GA2T_CHECK(done && posted && result == c.result);
                GA2T_CHECK(freed218().empty());
                GA2T_CHECK(get32(kData_Word_SndLoadSeen_t218) == 0x2222u);
            }
        }
    }

    int runW218Sound()
    {
        const int before = counters().failures;
        command5c218();
        setBuffer218();
        chain218();
        command6d218();
        waitRefused218();
        reset218();
        waitLoop218();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Sound);
}
GA2_END_DISC_NS
