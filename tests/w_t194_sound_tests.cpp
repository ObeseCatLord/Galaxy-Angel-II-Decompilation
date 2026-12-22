// t194: the sound command natives (C04223 to C04354). Expected values come from the instruction listings: the command
// number and the halfwords the original appends, read back from the command buffer that C04224 (run for real) fills.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "w_t194_support.h"

#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kName = 0x00612000u, kQueueThread = 0x77u;

        void seedSound(World &world)
        {
            seedPrinter(world.runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "E0\n"},
                {kData_Str_SndStartPrevious_t185, "E1 %d\n"},
                {kData_Str_SndStartMustEnd_t185, "E2\n"},
                {kData_Str_SndEndError_t185, "E3\n"},
                {kData_Str_SndEndBeforeStart_t185, "E4\n"},
                {kData_Str_SndEndExiting_t185, "E5\n"},
                {kData_Str_SndAddError_t185, "A0\n"},
                {kData_Str_SndAddFull_t185, "A1\n"},
                {kData_Str_SndAdd32Error_t194, "B0\n"},
                {kData_Str_SndAddStringError_t194, "B1\n"},
                {kData_Str_SndPlayRange_t194, "P0\n"},
                {kData_Str_SndChannelRange_t194, "P1 %d %d\n"},
                {kData_Str_SndRangeExit_t194, "P2\n"},
                {kData_Str_SndSetError_t194, "Q0\n"},
                {kData_Str_SndSetBank_t194, "Q1 %d\n"},
                {kData_Str_SndSetNumber_t194, "Q2 %d\n"},
                {kData_Str_SndStopError_t194, "S0\n"},
                {kData_Str_SndStopRange_t194, "S1 %d %d\n"},
                {kData_Str_SndStopZero1_t194, "Z1\n"},
                {kData_Str_SndStopZero2_t194, "Z2\n"},
                {kData_Str_SndStopZero3_t194, "Z3\n"},
                {kData_Str_SndStopZero4_t194, "Z4\n"},
                {kData_Str_SndVolError_t194, "V0\n"},
                {kData_Str_SndVolChannel_t194, "V1 %d\n"},
                {kData_Str_SndVolExit_t194, "V2\n"},
                {kData_Str_SndAreaError_t194, "R0\n"},
                {kData_Str_SndAreaStart_t194, "R1 %d\n"},
                {kData_Str_SndAreaExit_t194, "R2\n"},
                {kData_Str_SndAreaEnd_t194, "R3 %d\n"},
                {kData_Str_SndAreaEqual_t194, "R4 %d\n"},
                {kData_Str_SndAreaExitEqual_t194, "R5\n"},
                {kData_Str_SndBindError_t194, "N0\n"}};
            for (const auto &s : strings)
                putText(s.first, s.second);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            put32(kData_Word_SndChannelLimit_t194, 0x30u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x100u);
        }

        // the record C04224 wrote at the starting offset 4
        void expectRecord(uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(data.size())) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u + 2u + data.size());
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
        void expectNoCommand()
        {
            GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
        void refusedStart(uint32_t command)
        {
            put32(kData_Word_SndCmd_t185, command);
            put32(kData_Word_SndCmdCount_t185, 1u);
            putHalf(kData_Buf_SndCmdData_t185, 0x1111u);
        }
        const char *const kRefused5 = "E0\nE1 5\nE2\n";

        template <auto Fn>
        uint64_t call(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x5555u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); });
            return result;
        }

        enum class Mode
        {
            Plain,
            Pending,
            Full
        };
        constexpr Mode kModes[]{Mode::Plain, Mode::Pending, Mode::Full};
        void prepare(World &world, Mode mode)
        {
            seedSound(world);
            if (mode == Mode::Pending)
                refusedStart(5u);
            if (mode == Mode::Full)
                putHalf(kData_Half_SndCmdFull_t185, 1u);
        }
        // the record and diagnostics for a command whose adds print `perAdd` when the buffer is full
        void expectSent(Mode mode, uint32_t command, const std::vector<uint32_t> &data, const std::string &fullText)
        {
            if (mode == Mode::Plain)
            {
                GA2T_CHECK(printed().empty());
                expectRecord(command, data);
            }
            else if (mode == Mode::Pending)
            {
                std::vector<uint32_t> all{0x1111u};
                all.insert(all.end(), data.begin(), data.end());
                GA2T_CHECK(printed() == kRefused5);
                expectRecord(5u, all);
            }
            else
            {
                GA2T_CHECK(printed() == fullText);
                expectRecord(command, {});
                GA2T_CHECK(half(kData_Half_SndCmdFull_t185) == 0u);
            }
        }
        const std::string kFull16 = "A0\nA1\n", kFull32 = "B0\nA1\n";

        void testWordCommands() // C04316, C04354
        {
            for (const Mode mode : kModes)
                for (const uint32_t value : {0x89abcdefu, 0x00010000u})
                {
                    World world;
                    prepare(world, mode);
                    const uint64_t r = call<&Game_SoundCommand20_C04316>(world, kAddr_Game_SoundCommand20_C04316,
                                                                         {0xdead000000000000ull | value});
                    GA2T_CHECK(static_cast<int32_t>(r) == -1);
                    expectSent(mode, 0x20u, {value >> 16u, value}, kFull32);

                    World second;
                    prepare(second, mode);
                    putByte(kData_Byte_SndFlag7_t194, 0x40u);
                    put32(kData_Word_SndParam7_t194, 0u);
                    const uint64_t s = call<&Game_SoundCommand31_C04354>(second, kAddr_Game_SoundCommand31_C04354, {value});
                    GA2T_CHECK(static_cast<int32_t>(s) == -1);
                    expectSent(mode, 0x31u, {value >> 16u, value}, kFull32);
                    // kept whether or not the command starts
                    GA2T_CHECK(byteAt(kData_Byte_SndFlag7_t194) == 1u && get32(kData_Word_SndParam7_t194) == value);
                }
            { // a full word that is not exactly 1 in the halfword is not full
                World world;
                seedSound(world);
                putHalf(kData_Half_SndCmdFull_t185, 0x0101u);
                (void)call<&Game_SoundCommand20_C04316>(world, kAddr_Game_SoundCommand20_C04316, {7u});
                expectRecord(0x20u, {0u, 7u});
            }
        }

        void testName() // C04246
        {
            for (const Mode mode : kModes)
                for (const char *name : {"", "AB", "ABC", "ABCDEFG"})
                {
                    World world;
                    prepare(world, mode);
                    // what the terminator and the zero store do not write keeps the old bytes
                    std::memset(mem(kData_Buf_SndCmdData_t185 + 2u), 0x66, 0x80u);
                    putText(kName, name);
                    putByte(kData_Counter8, 0xfeu);
                    const uint64_t r =
                        call<&Game_SoundCommand1D_C04246>(world, kAddr_Game_SoundCommand1D_C04246, {kName});
                    GA2T_CHECK(r == 0xfeu);
                    GA2T_CHECK(byteAt(kData_Counter8) == 0xffu);
                    const size_t length = std::strlen(name);
                    std::vector<uint8_t> bytes(name, name + length);
                    bytes.push_back(0u);
                    bytes.resize((length + 2u) / 2u * 2u, 0x66u);
                    std::vector<uint32_t> data{0xfeu};
                    for (size_t i = 0; i < bytes.size(); i += 2u)
                        data.push_back(bytes[i] | (static_cast<uint32_t>(bytes[i + 1u]) << 8u));
                    expectSent(mode, 0x1du, data, "A0\nA1\nB1\nA1\n");
                }
        }

        void testVolume() // C04236
        {
            struct Case
            {
                int64_t channel, flag;
                uint32_t value;
            };
            const Case cases[]{{0, 1, 0x12345678u},
                               {0x2f, 0, 0xffff0001u},
                               {5, 0x100000001ll, 3u},
                               {-1, 2, 4u},
                               {static_cast<int64_t>(0xffffffff00000001ull), 1, 5u},
                               {7, -1, 0x80000000u}};
            for (const Mode mode : kModes)
                for (const Case &c : cases)
                {
                    World world;
                    prepare(world, mode);
                    const uint32_t index = static_cast<uint32_t>(c.channel), word = index * 4u;
                    for (const uint32_t table :
                         {kData_Tab_SndVolume_t194, kData_Tab_SndVolumeB_t194, kData_Tab_SndVolumeC_t194})
                        put32(table + word, 0xaaaaaaaau);
                    putByte(kData_Tab_SndVolumeFlag_t194 + index, 0x55u);
                    const uint64_t r = call<&Game_SoundCommandD_C04236>(
                        world, kAddr_Game_SoundCommandD_C04236,
                        {static_cast<uint64_t>(c.channel), static_cast<uint64_t>(c.flag), c.value});
                    GA2T_CHECK(r == 0u);
                    for (const uint32_t table :
                         {kData_Tab_SndVolume_t194, kData_Tab_SndVolumeB_t194, kData_Tab_SndVolumeC_t194})
                        GA2T_CHECK(get32(table + word) == c.value);
                    GA2T_CHECK(byteAt(kData_Tab_SndVolumeFlag_t194 + index) == (c.flag == 1 ? 1u : 0u));
                    const uint32_t sent = c.flag == 1 ? 0u : static_cast<uint32_t>(c.flag);
                    expectSent(mode, 0xdu, {index, sent >> 16u, sent, c.value >> 16u, c.value},
                               kFull16 + kFull32 + kFull32);
                }
            for (const int64_t channel : {0x30ll, 0x7fffffffll, 0x100000000ll})
            {
                World world;
                seedSound(world);
                put32(kData_Tab_SndVolume_t194, 0xaaaaaaaau);
                const uint64_t r = call<&Game_SoundCommandD_C04236>(world, kAddr_Game_SoundCommandD_C04236,
                                                                    {static_cast<uint64_t>(channel), 1u, 2u});
                GA2T_CHECK(r == ~0ull);
                const std::string want = "V0\nV1 " + std::to_string(static_cast<int32_t>(channel)) + "\nV2\n";
                GA2T_CHECK(printed() == want);
                GA2T_CHECK(get32(kData_Tab_SndVolume_t194) == 0xaaaaaaaau);
                expectNoCommand();
            }
        }

        // what the print of `text` alone returns
        uint64_t printResult(const char *text)
        {
            World world;
            seedSound(world);
            putText(kName, text);
            return call<&Libc_PrintBufferedDiagnostic_C05848>(world, kAddr_Libc_PrintBufferedDiagnostic_C05848, {kName});
        }

        void testPlay() // C04251
        {
            const uint64_t tail = printResult("P2\n");
            for (const Mode mode : kModes)
                for (const int64_t channel : {0ll, 0x2fll, -1ll, static_cast<long long>(0xffffffff00000001ull)})
                {
                    World world;
                    prepare(world, mode);
                    const uint64_t r = call<&Game_SoundCommand2B_C04251>(
                        world, kAddr_Game_SoundCommand2B_C04251,
                        {static_cast<uint64_t>(channel), 0xabcd1234u, 0x55667788u});
                    GA2T_CHECK(static_cast<int64_t>(r) == -1);
                    expectSent(mode, 0x2bu, {static_cast<uint32_t>(channel), 0x1234u, 0x5566u, 0x7788u},
                               kFull16 + kFull16 + kFull32);
                }
            for (const int64_t channel : {0x10ll, 0x7fffll, 0x100000000ll})
            {
                World world;
                seedSound(world);
                put32(kData_Word_SndChannelLimit_t194, 0x10u);
                const uint64_t r = call<&Game_SoundCommand2B_C04251>(world, kAddr_Game_SoundCommand2B_C04251,
                                                                     {static_cast<uint64_t>(channel), 1u, 2u});
                GA2T_CHECK(r == tail);
                const std::string want = "P0\nP1 " + std::to_string(static_cast<int32_t>(channel)) + " 15\nP2\n";
                GA2T_CHECK(printed() == want);
                expectNoCommand();
            }
            { // a negative limit refuses channel 0 (signed)
                World world;
                seedSound(world);
                put32(kData_Word_SndChannelLimit_t194, 0x80000000u);
                (void)call<&Game_SoundCommand2B_C04251>(world, kAddr_Game_SoundCommand2B_C04251, {0u, 1u, 2u});
                expectNoCommand();
            }
        }

        void testStart() // C04252
        {
            struct Case
            {
                int64_t channel;
                uint64_t bank;
                uint32_t number, a3, t0, t1, t2;
            };
            const Case cases[]{{3, 0x2f, 0x0005u, 0x1234u, 0x8001u, 0x0002u, 0xcafef00du},
                               {0x2f, 0, 0x0002002fu, 0xffff0007u, 0x00017fffu, 0xffffffffu, 1u},
                               {-1, 1, 0xfffc0000u, 3u, 4u, 5u, 6u}};
            for (const Mode mode : kModes)
                for (const Case &c : cases)
                {
                    World world;
                    prepare(world, mode);
                    const uint32_t number = c.number & 0xffffu, high = c.number & 0xffff0000u;
                    const uint32_t channel = static_cast<uint32_t>(c.channel);
                    putByte(kData_Tab_SndChanState_t194 + channel, 0x70u);
                    putByte(kData_Tab_SndBankState_t194 + number, 0x70u);
                    put32(kData_Tab_SndChanWord_t194 + 4u * number, 0xffffffffu);
                    put32(kData_Half_SndBankA_t194, 0x4444u);
                    put32(kData_Half_SndBankB_t194, 0x5555u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putHalf(kData_Tab_SndCoreA_t194 + 2u * i, 0x0800u);
                        putHalf(kData_Tab_SndCoreB_t194 + 2u * i, 0x0400u);
                    }
                    const uint64_t r = call<&Game_SoundCommand2C_C04252>(
                        world, kAddr_Game_SoundCommand2C_C04252,
                        {static_cast<uint64_t>(c.channel), c.bank, c.number, c.a3, c.t0, c.t1, c.t2});
                    GA2T_CHECK(static_cast<int64_t>(r) == -1);
                    GA2T_CHECK(byteAt(kData_Tab_SndChanState_t194 + channel) == 2u);
                    GA2T_CHECK(byteAt(kData_Tab_SndBankState_t194 + number) == 3u);
                    GA2T_CHECK(get32(kData_Tab_SndChanWord_t194 + 4u * number) == high);
                    GA2T_CHECK(half(kData_Tab_SndHalfA_t194 + 2u * number) == (c.t0 & 0xffffu));
                    GA2T_CHECK(half(kData_Tab_SndHalfB_t194 + 2u * number) == (c.t1 & 0xffffu));
                    // C04350 writes the pair the command then sends
                    if (high == 0u)
                        GA2T_CHECK(half(kData_Half_SndBankA_t194) == (c.t0 & 0xffffu) &&
                                   half(kData_Half_SndBankB_t194) == (c.t1 & 0xffffu));
                    else
                        GA2T_CHECK(get32(kData_Half_SndBankA_t194) != 0x4444u);
                    const uint32_t first = (channel << 8u) | static_cast<uint32_t>(c.bank);
                    expectSent(mode, 0x2cu,
                               {first, number, c.a3, half(kData_Half_SndBankA_t194), half(kData_Half_SndBankB_t194),
                                c.t2 >> 16u, c.t2},
                               kFull16 + kFull16 + kFull16 + kFull16 + kFull16 + kFull32);
                }
            const uint64_t tail2 = printResult("P2\n");
            struct Refusal
            {
                int64_t channel;
                uint64_t bank;
                uint32_t number;
                std::string text;
            };
            const Refusal refusals[]{{0x30, 0, 0, "Q0\nP1 48 47\nP2\n"},
                                     {0x100000000ll, 0x99, 0x99, "Q0\nP1 0 47\nP2\n"},
                                     {0, 0x30, 0x99, "Q0\nQ1 48\n"},
                                     {0, 0x100000000ull, 0, "Q0\nQ1 0\n"},
                                     {0, ~0ull, 0, "Q0\nQ1 -1\n"},
                                     {0, 0, 0x12340030u, "Q0\nQ2 48\n"},
                                     {0, 0x2f, 0xffffu, "Q0\nQ2 65535\n"}};
            for (const Refusal &c : refusals)
            {
                World world;
                seedSound(world);
                putByte(kData_Tab_SndChanState_t194, 0x70u);
                const uint64_t r = call<&Game_SoundCommand2C_C04252>(
                    world, kAddr_Game_SoundCommand2C_C04252,
                    {static_cast<uint64_t>(c.channel), c.bank, c.number, 1u, 2u, 3u, 4u});
                GA2T_CHECK(printed() == c.text);
                GA2T_CHECK(byteAt(kData_Tab_SndChanState_t194) == 0x70u);
                expectNoCommand();
                const std::string last = c.text.substr(c.text.rfind('\n', c.text.size() - 2u) + 1u);
                if (last == "P2\n")
                    GA2T_CHECK(r == tail2);
            }
        }

        void testStop() // C04254
        {
            for (const Mode mode : kModes)
                for (const int64_t value : {1ll, 0x89ab0000ll, 0x100000000ll, -1ll})
                {
                    World world;
                    prepare(world, mode);
                    const uint64_t r = call<&Game_SoundCommand63_C04254>(world, kAddr_Game_SoundCommand63_C04254,
                                                                         {0x2fu, static_cast<uint64_t>(value)});
                    GA2T_CHECK(r == 0u);
                    const uint32_t v = static_cast<uint32_t>(value);
                    expectSent(mode, 0x63u, {0x2fu, v >> 16u, v}, kFull16 + kFull32);
                }
            for (const int64_t channel : {0x30ll, 0x100000000ll})
            {
                World world;
                seedSound(world);
                GA2T_CHECK(call<&Game_SoundCommand63_C04254>(world, kAddr_Game_SoundCommand63_C04254,
                                                             {static_cast<uint64_t>(channel), 0u}) == ~0ull);
                const std::string want = "S0\nS1 " + std::to_string(static_cast<int32_t>(channel)) + " 47\nP2\n";
                GA2T_CHECK(printed() == want);
                expectNoCommand();
            }
            World world;
            seedSound(world);
            GA2T_CHECK(call<&Game_SoundCommand63_C04254>(world, kAddr_Game_SoundCommand63_C04254, {1u, 0u}) == ~0ull);
            GA2T_CHECK(printed() == "Z1\nZ2\nZ3\nZ4\n");
            expectNoCommand();
        }

        void testArea() // C04285
        {
            struct Case
            {
                uint64_t first, last, wantFirst, wantLast;
            };
            const Case good[]{{0u, 0x12345u, 0x1fffffu, 0x1dffffu},
                              {0x3ffffu, 0x5ffffu, 0x3ffffu, 0x5ffffu},
                              {0x10001ffffull, 0x1ffffu, 0x10001ffffull, 0x1ffffu}};
            for (const Mode mode : kModes)
                for (const Case &c : good)
                {
                    World world;
                    prepare(world, mode);
                    put32(kData_Word_SndAreaStart_t194, 0u);
                    put32(kData_Word_SndAreaStart_t194 + 4u, 0u);
                    const uint64_t r = call<&Game_SoundCommand67_C04285>(world, kAddr_Game_SoundCommand67_C04285,
                                                                         {c.first, c.last});
                    GA2T_CHECK(r == 0u);
                    const uint32_t a = static_cast<uint32_t>(c.wantFirst), b = static_cast<uint32_t>(c.wantLast);
                    GA2T_CHECK(get32(kData_Word_SndAreaStart_t194) == a);
                    GA2T_CHECK(get32(kData_Word_SndAreaStart_t194 + 4u) == b);
                    expectSent(mode, 0x67u, {a >> 16u, a, b >> 16u, b}, kFull32 + kFull32);
                }
            struct Bad
            {
                uint64_t first, last;
                int64_t result;
                std::string text;
            };
            const Bad bad[]{{0x1fffeu, 0x1ffffu, -1, "R0\nR1 131070\nR2\n"},
                            {0x100000000ull, 0x1ffffu, -1, "R0\nR1 0\nR2\n"},
                            {0x1ffffu, 0u, -2, "R0\nR3 0\nR2\n"},
                            {0x3ffffu, 0x3ffffu, -3, "R0\nR4 262143\nR5\n"}};
            for (const Bad &c : bad)
            {
                World world;
                seedSound(world);
                put32(kData_Word_SndAreaStart_t194, 0x77u);
                const uint64_t r = call<&Game_SoundCommand67_C04285>(world, kAddr_Game_SoundCommand67_C04285,
                                                                     {c.first, c.last});
                GA2T_CHECK(static_cast<int64_t>(r) == c.result);
                GA2T_CHECK(printed() == c.text);
                GA2T_CHECK(get32(kData_Word_SndAreaStart_t194) == 0x77u);
                expectNoCommand();
            }
        }

        void testThree() // C04232
        {
            for (const Mode mode : kModes)
            {
                World world;
                prepare(world, mode);
                put32(kData_Half_SndReverbDepth_t194, 0x55558123u);
                put32(kData_Word_SndAreaSet_t194, 0u);
                const uint64_t r = call<&Game_SoundCommandC_C04232>(world, kAddr_Game_SoundCommandC_C04232,
                                                                    {0x11112222u, 0x8000u, 0xffff0003u});
                GA2T_CHECK(static_cast<int32_t>(r) == -1);
                GA2T_CHECK(get32(kData_Word_SndAreaSet_t194) == 1u);
                expectSent(mode, 0xcu, {0x2222u, 0x8000u, 3u, 0x8123u}, kFull16 + kFull16 + kFull16 + kFull16);
            }
        }

        void testLocked() // C04300
        {
            for (const Mode mode : kModes)
                for (const bool free : {true, false})
                {
                    World world;
                    prepare(world, mode);
                    put32(kData_Word_SndArea2_t194, 0u);
                    put32(kData_Word_SndArea2_t194 + 4u, 0u);
                    int64_t result = 0;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        // already ours: no wait either
                        if (!free)
                            put32(kData_Word_SoundLockOwner_t165,
                                  static_cast<uint32_t>(rt.eeScheduler().currentThreadId()));
                        result = static_cast<int32_t>(enter<&Game_SoundCommand72_C04300>(
                            kAddr_Game_SoundCommand72_C04300, c, rt, {0x11223344u, 0x99aabbccu}));
                    });
                    GA2T_CHECK(result == -1);
                    GA2T_CHECK(byteAt(kData_Byte_SoundLockCount_t165) == 0u);
                    GA2T_CHECK(get32(kData_Word_SndArea2_t194) == 0x11223344u);
                    GA2T_CHECK(get32(kData_Word_SndArea2_t194 + 4u) == 0x99aabbccu);
                    expectSent(mode, 0x72u, {0x1122u, 0x3344u, 0x99aau, 0xbbccu}, kFull32 + kFull32);
                }
            // another owner: queues itself and sleeps; on the way out it wakes the next waiter in the queue
            World world;
            seedSound(world);
            put32(kData_Word_SoundLockOwner_t165, kQueueThread);
            putByte(kData_Byte_SoundLockCount_t165, 3u);
            putByte(kData_Byte_SndQueueRead_t194, 1u);
            for (uint32_t i = 0; i < 5u; ++i)
                put32(kData_Obj_SoundLockQueue_t165 + 4u * i, 0u);
            int64_t result = 0;
            int self = 0, sleeper = 0, woken = 0;
            bool waiterSlept = false;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    self = rt.eeScheduler().currentThreadId();
                    result = static_cast<int32_t>(enter<&Game_SoundCommand72_C04300>(
                        kAddr_Game_SoundCommand72_C04300, c, rt, {1u, 2u}));
                    woken = static_cast<int>(rt.eeScheduler().thread(sleeper)->status != EeThreadStatus::Waiting);
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    // runs when the waiter sleeps: put this thread second in the queue, wake the waiter and sleep
                    waiterSlept = true;
                    sleeper = rt.eeScheduler().currentThreadId();
                    put32(kData_Obj_SoundLockQueue_t165 + 4u * 1u, static_cast<uint32_t>(sleeper));
                    ::ga2::g_env.ctx = &c;
                    rt.eeScheduler().wakeupThread(self, false);
                    (void)SleepThread();
                },
                1);
            GA2T_CHECK(waiterSlept);
            GA2T_CHECK(result == -1);
            GA2T_CHECK(woken == 1);
            GA2T_CHECK(byteAt(kData_Byte_SoundLockCount_t165) == 4u);
            GA2T_CHECK(byteAt(kData_Byte_SndQueueRead_t194) == 2u);
            GA2T_CHECK(get32(kData_Obj_SoundLockQueue_t165 + 4u * 3u) == static_cast<uint32_t>(self));
            expectRecord(0x72u, {0u, 1u, 0u, 2u});
        }
    }

    int runW194SoundCommands()
    {
        testWordCommands();
        testName();
        testVolume();
        testPlay();
        testStart();
        testStop();
        testArea();
        testThree();
        testLocked();
        return 0;
    }
    GA2T_REGISTER(runW194SoundCommands);
}
GA2_END_DISC_NS
