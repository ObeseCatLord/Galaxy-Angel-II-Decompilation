// t219: the sound commands C04265, C04295 and C04399 against a model that runs the listing's callees and stores from the
// same state, with the queued halfwords also checked by value; the block allocator C04289 by the memory it must leave.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t219.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kBlocks219 = 0x00660000u;

        void seedSound219(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            seedPackets(0u); // a flush's RPC finds no packet and returns at once
            seedClient(kData_Obj_SndRpcClient_t185);
            putText(kData_Str_SndStartError_t219, "E;");
            putText(kData_Str_SndStartNumber_t219, "P%d;");
            putText(kData_Str_SndStartEnd_t219, "M;");
            putText(kData_Str_SndAddLongError_t219, "L;");
            putText(kData_Str_SndAddOver_t219, "O;");
            putText(kData_Str_SndAddDataError_t219, "D;");
            putHalf(kData_Half_SndCmdFull_t219, 0u);
            for (uint32_t i = 0; i < 32u; ++i)
                putHalf(kData_Buf_SndCmdData_t219 + 2u * i, 0x5a00u + i);
        }

        std::vector<uint8_t> image219()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        struct Run219
        {
            std::vector<uint8_t> memory;
            std::string text;
            uint64_t result = 0;
        };

        template <class Seed, class Body>
        Run219 onSound219(Seed seed, Body body)
        {
            Run219 out;
            World world;
            seedSound219(world.runtime);
            seed();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            world.run([&](R5900Context &ctx, PS2Runtime &rt) { out.result = body(ctx, rt); },
                      [](R5900Context &, PS2Runtime &) {}, 2);
            out.memory = image219();
            out.text = printed();
            return out;
        }

        void modelContext219(R5900Context &ctx)
        {
            set(ctx, 29u, kSp);
            ::ga2::g_env.ctx = &ctx;
        }

        void print219t(uint32_t format, uint64_t value = 0u)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), value, 0u, 0u, 0u, 0u, 0u, 0u);
        }

        // Start of a command as all three listings have it.
        void modelStart219(uint32_t command)
        {
            if (get32(kData_Word_SndCmd_t219) != 0xffffffffu)
            {
                print219t(kData_Str_SndStartError_t219);
                print219t(kData_Str_SndStartNumber_t219,
                          static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(get32(kData_Word_SndCmd_t219)))));
                print219t(kData_Str_SndStartEnd_t219);
            }
            else
            {
                put32(kData_Word_SndCmd_t219, command);
                put32(kData_Word_SndCmdCount_t219, 0u);
            }
        }

        void modelPush219(std::initializer_list<uint32_t> halves, uint32_t fullText)
        {
            if (half(kData_Half_SndCmdFull_t219) == 1u)
            {
                print219t(fullText);
                print219t(kData_Str_SndAddOver_t219);
                return;
            }
            uint32_t count = get32(kData_Word_SndCmdCount_t219);
            for (const uint32_t value : halves)
                putHalf(kData_Buf_SndCmdData_t219 + 2u * count++, value);
            put32(kData_Word_SndCmdCount_t219, count);
        }

        uint32_t queued219(uint32_t index) { return half(kData_Buf_SndCmdData_t219 + 2u * index); }

        // ------------------------------------------------------------------------------------------- C04295
        void streamCommandCases()
        {
            struct Case
            {
                uint64_t second, third;
                uint32_t pending, full;
                const char *printed;
            };
            const Case cases[] = {
                {0x1234u, 0x0005u, 0xffffffffu, 0u, ""},
                {0xffffffffffff8001u, 0x12347fffu, 0xffffffffu, 2u, ""}, // only the low 16 bits count, signed
                {7u, 3u, 0x80000005u, 0u, "E;P-2147483643;M;"},
                {7u, 3u, 0xffffffffu, 1u, "L;O;L;O;D;O;D;O;"},
                {7u, 0x8000u, 0xffffffffu, 0u, ""}, // negative as 16 bits: nothing happens
                {7u, 0x10000u, 0xffffffffu, 0u, ""}};
            constexpr uint64_t buffer = 0xdeadbeef00abcdefull;
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    put32(kData_Word_SndCmd_t219, c.pending);
                    put32(kData_Word_SndCmdCount_t219, 6u);
                    putHalf(kData_Half_SndCmdFull_t219, c.full);
                };
                const int32_t size = static_cast<int16_t>(c.third);
                const Run219 got = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundStreamCommand_C04295>(kAddr_Game_SoundStreamCommand_C04295, ctx, rt,
                                                                  {buffer, c.second, c.third});
                });
                const Run219 want = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    if (size < 0)
                        return 0u;
                    modelContext219(ctx);
                    (void)C04410();
                    put32(kData_Word_SndRate_t219, static_cast<uint32_t>(size));
                    modelStart219(0x6fu);
                    modelPush219({0x00abu, 0xcdefu}, kData_Str_SndAddLongError_t219);
                    modelPush219({kData_Buf_SndStream_t219 >> 16, kData_Buf_SndStream_t219 & 0xffffu},
                                 kData_Str_SndAddLongError_t219);
                    modelPush219({static_cast<uint32_t>(c.second) & 0xffffu}, kData_Str_SndAddDataError_t219);
                    modelPush219({static_cast<uint32_t>(c.third) & 0xffffu}, kData_Str_SndAddDataError_t219);
                    (void)Game_SoundEndCommand_C04224();
                    (void)C04409();
                    return static_cast<uint64_t>(static_cast<int64_t>(size) << 10);
                });
                GA2T_CHECK(got.memory == want.memory);
                GA2T_CHECK(got.result == want.result);
                GA2T_CHECK(got.text == c.printed);
                GA2T_CHECK(want.text == c.printed);
            }
        }

        // ------------------------------------------------------------------------------------------- C04399
        void bufferCommandCases()
        {
            struct Case
            {
                uint32_t pending, full;
                const char *printed;
            };
            const Case cases[] = {{0xffffffffu, 0u, ""}, {0x11u, 0u, "E;P17;M;"}, {0xffffffffu, 1u, "L;O;"}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    put32(kData_Word_SndCmd_t219, c.pending);
                    put32(kData_Word_SndCmdCount_t219, 4u);
                    putHalf(kData_Half_SndCmdFull_t219, c.full);
                };
                const Run219 got = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundBufferCommand_C04399>(kAddr_Game_SoundBufferCommand_C04399, ctx, rt,
                                                                  {0x00654321ull});
                });
                uint32_t unlocked = 0u;
                const Run219 want = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext219(ctx);
                    (void)C04410();
                    modelStart219(0x68u);
                    modelPush219({0x0065u, 0x4321u}, kData_Str_SndAddLongError_t219);
                    (void)Game_SoundEndCommand_C04224();
                    unlocked = static_cast<uint32_t>(C04409());
                    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(unlocked)));
                });
                GA2T_CHECK(got.memory == want.memory);
                GA2T_CHECK(got.result == want.result); // the tail call's result
                GA2T_CHECK(got.text == c.printed);
            }
        }

        // ------------------------------------------------------------------------------------------- C04265
        void voiceCommandCases()
        {
            struct Case
            {
                uint64_t voice;
                uint32_t value;
                uint64_t left, right;
                int32_t result;
                uint32_t pending, full;
                const char *printed;
            };
            const Case cases[] = {
                {3u, 0x00000005u, 0x1111u, 0xffffffffffff8000u, 0, 0xffffffffu, 0u, ""},
                {0u, 0x0000002fu, 0x12347fffu, 0x0002u, 0, 0x22u, 0u, "E;P34;M;"},
                {7u, 0x00000001u, 5u, 6u, 0, 0xffffffffu, 1u, "D;O;D;O;D;O;D;O;"},
                {3u, 0x00000030u, 5u, 6u, -1, 0xffffffffu, 0u, ""},
                {8u, 0x00000005u, 5u, 6u, -2, 0xffffffffu, 0u, ""},
                {0xffffffffffffffffu, 0x00000005u, 5u, 6u, -2, 0xffffffffu, 0u, ""},
                {0x100000000u, 0x00000005u, 5u, 6u, -2, 0xffffffffu, 0u, ""}}; // compared in 64 bits
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    put32(kData_Word_SndVoiceCount_t219, 8u);
                    put32(kData_Word_SndCmd_t219, c.pending);
                    put32(kData_Word_SndCmdCount_t219, 0u);
                    putHalf(kData_Half_SndCmdFull_t219, c.full);
                };
                bool held = false, queuedRight = true;
                const Run219 got = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    const uint64_t v0 = enter<&Game_SoundVoiceCommand_C04265>(
                        kAddr_Game_SoundVoiceCommand_C04265, ctx, rt, {c.voice, c.value, c.left, c.right});
                    held = get32(kData_Word_SoundLockOwner_t165) != 0xffffffffu;
                    if (c.result == 0 && c.full != 1u)
                        queuedRight = queued219(0) == (c.voice & 0xffffu) && queued219(1) == (c.value & 0xffffu) &&
                                      queued219(2) == (c.left & 0xffffu) && queued219(3) == (c.right & 0xffffu);
                    return v0;
                });
                GA2T_CHECK(static_cast<int64_t>(got.result) == c.result);
                GA2T_CHECK(held); // no path unlocks: the listing (zettai 20e0a0 .. 20e31c) never calls the unlock
                GA2T_CHECK(queuedRight);
                GA2T_CHECK(got.text == c.printed);
            }
        }

        // ------------------------------------------------------------------------------------------- C04289
        void block219(uint32_t index, uint32_t address, uint32_t size, uint32_t next)
        {
            put32(kBlocks219 + 20u * index, address);
            put32(kBlocks219 + 20u * index + 4u, size);
            put32(kBlocks219 + 20u * index + 8u, next);
        }

        void allocatorCases()
        {
            struct Case
            {
                uint64_t kind;
                uint32_t size, firstStart, blocks, limit;
                int32_t result;
                const char *printed;
            };
            const Case cases[] = {
                {2u, 0x100u, 0x1000u, kBlocks219, 64u, 0x1fff00, ""},    // the widest gap's top
                {9u, 0x1ff000u, 0x1000u, kBlocks219, 64u, 0x1000, ""},   // an exact fit
                {2u, 0x20000u, 0x1f0000u, kBlocks219, 64u, -2, "W;X;"},  // no gap
                {10u, 0x100u, 0x1000u, kBlocks219, 64u, -1, "R;N10;F;K;"},
                {2u, 0x100u, 0x1000u, 0u, 64u, -1, "F;I;"},
                {2u, 0x100u, 0x1000u, kBlocks219, 1u, -1, "U;V;"}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    putText(kData_Str_SndBankRange_t219, "R;");
                    putText(kData_Str_SndBankNumber_t219, "N%d;");
                    putText(kData_Str_SndAllocFail_t219, "F;");
                    putText(kData_Str_SndAllocKind_t219, "K;");
                    putText(kData_Str_SndAllocNoInit_t219, "I;");
                    putText(kData_Str_SndAllocFull_t219, "U;");
                    putText(kData_Str_SndAllocFullTwo_t219, "V;");
                    putText(kData_Str_SndAllocNoRoom_t219, "W;");
                    putText(kData_Str_SndAllocNoRoomTwo_t219, "X;");
                    if (c.kind < 10u)
                        put32(kData_Table_SndBankSizes_t219 + 4u * static_cast<uint32_t>(c.kind), c.size);
                    put32(kData_Ptr_SndBlocks_t219, c.blocks);
                    putHalf(kData_Half_SndBlockCount_t219, 1u);
                    put32(kData_Word_SndBlockLimit_t219, c.limit);
                    put32(kData_Word_SndBlockFree_t219, 5u);
                    block219(0u, c.firstStart, 0u, 1u);
                    block219(1u, 0x200000u, 0u, 0u);
                    block219(5u, 0u, 0u, 7u);
                };
                const Run219 got = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Common_AllocSoundBlock_C04289>(kAddr_Common_AllocSoundBlock_C04289, ctx, rt, {c.kind});
                });
                const Run219 want = onSound219(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext219(ctx);
                    (void)C04410();
                    if (c.result >= 0)
                    {
                        put32(kData_Word_SndBlockFree_t219, 7u);
                        block219(5u, static_cast<uint32_t>(c.result), c.size, 1u);
                        put32(kBlocks219 + 8u, 5u);
                        putHalf(kData_Half_SndBlockCount_t219, 2u);
                    }
                    (void)C04409();
                    return static_cast<uint64_t>(static_cast<int64_t>(c.result));
                });
                // the diagnostics' own buffers are not written by the model: compare the allocator's data
                GA2T_CHECK(static_cast<int64_t>(got.result) == c.result);
                GA2T_CHECK(got.text == c.printed);
                for (const uint32_t at : {kBlocks219, kData_Word_SndBlockFree_t219 & ~3u, kData_Half_SndBlockCount_t219,
                                          kData_Word_SoundLockOwner_t165})
                    GA2T_CHECK(std::memcmp(got.memory.data() + at, want.memory.data() + at, at == kBlocks219 ? 0x80u : 4u) ==
                               0);
            }
        }
    }

    int runW219Sound()
    {
        const int before = counters().failures;
        streamCommandCases();
        bufferCommandCases();
        voiceCommandCases();
        allocatorCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Sound);
} // namespace tests
GA2_END_DISC_NS
