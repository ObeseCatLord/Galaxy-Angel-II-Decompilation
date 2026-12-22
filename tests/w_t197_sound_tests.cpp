// t197: the sound commands 0x60 (C04278) and 0x5c (C04284). The expected halfwords come from the listings; they are read
// back from the command buffer that C04224 (run for real) fills.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t197.h"
#include "w_t194_support.h"

#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t194test;

    namespace
    {
        void seed197(World &world, int mode)
        {
            seedPrinter(world.runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "E0\n"},    {kData_Str_SndStartPrevious_t185, "E1 %d\n"},
                {kData_Str_SndStartMustEnd_t185, "E2\n"},  {kData_Str_SndEndError_t185, "E3\n"},
                {kData_Str_SndEndBeforeStart_t185, "E4\n"}, {kData_Str_SndEndExiting_t185, "E5\n"},
                {kData_Str_SndAddError_t185, "A0\n"},      {kData_Str_SndAddFull_t185, "A1\n"},
                {kData_Str_SndVolRange_t197, "R0\n"},      {kData_Str_SndVolChannel_t197, "R1 %d\n"}};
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
            if (mode == 1) // a command is pending
            {
                put32(kData_Word_SndCmd_t185, 5u);
                put32(kData_Word_SndCmdCount_t185, 1u);
                putHalf(kData_Buf_SndCmdData_t185, 0x1111u);
            }
            if (mode == 2)
                putHalf(kData_Half_SndCmdFull_t185, 1u);
        }

        void expectSent197(int mode, uint32_t command, std::vector<uint32_t> data)
        {
            if (mode == 0)
                GA2T_CHECK(printed().empty());
            else if (mode == 1)
            {
                GA2T_CHECK(printed() == "E0\nE1 5\nE2\n");
                data.insert(data.begin(), 0x1111u);
                command = 5u;
            }
            else
            {
                std::string text;
                for (size_t i = 0; i < data.size(); ++i)
                    text += "A0\nA1\n";
                GA2T_CHECK(printed() == text);
                data.clear();
            }
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(data.size())) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }
        void expectNothing197()
        {
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u && half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }

        template <auto Fn>
        int32_t call197(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x5555u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); });
            return static_cast<int32_t>(result);
        }

        void volumePan197()
        {
            struct Case
            {
                uint32_t a0, a1, a2;
                uint32_t group; // the channel's group word
            };
            const Case cases[] = {{5u, 100u, 0xff9cu, 0u},
                                  {0x00070005u, 0x00018000u, 0x12347fffu, 0u},
                                  {0x2fu, 1000u, 2000u, 0x00010000u},
                                  {0u, 0xffffff00u, 77u, 0x00030005u}};
            for (const Case &c : cases)
                for (int mode = 0; mode < 3; ++mode)
                {
                    World world;
                    seed197(world, mode);
                    const int16_t channel = static_cast<int16_t>(c.a0), volume = static_cast<int16_t>(c.a1),
                                  pan = static_cast<int16_t>(c.a2);
                    const uint32_t ch = static_cast<uint32_t>(channel);
                    put32(kData_Arr_SndGroup_t197 + 4u * ch, c.group);
                    for (uint32_t i = 0; i < 8u; ++i)
                        putHalf(kData_Arr_SndGroupScale_t197 + 2u * i, 0x1000u * (i + 1u));
                    const int32_t result = call197<&Common_SoundVolumePanCommand_C04278>(
                        world, kAddr_Common_SoundVolumePanCommand_C04278, {c.a0, c.a1, c.a2});
                    GA2T_CHECK(result == 0);
                    int32_t first = volume, second = pan;
                    if (c.group != 0u)
                    {
                        const uint32_t g = (c.group >> 16u) - 1u; // scales at 2 g and 8 + 2 g bytes
                        first = Common_ScaleMirrored15(static_cast<int16_t>(0x1000u * (g + 1u)), volume);
                        second = Common_ScaleMirrored15(static_cast<int16_t>(0x1000u * (g + 5u)), pan);
                    }
                    GA2T_CHECK(half(kData_Arr_SndVolume_t197 + 2u * ch) == (static_cast<uint32_t>(volume) & 0xffffu));
                    GA2T_CHECK(half(kData_Arr_SndPan_t197 + 2u * ch) == (static_cast<uint32_t>(pan) & 0xffffu));
                    GA2T_CHECK(get32(kData_Word_SndScaled_t197) == static_cast<uint32_t>(first));
                    GA2T_CHECK(get32(kData_Word_SndScaled_t197 + 4u) == static_cast<uint32_t>(second));
                    expectSent197(mode, 0x60u,
                                  {ch, static_cast<uint32_t>(first), static_cast<uint32_t>(second)});
                }
            const std::pair<uint32_t, const char *> refused[]{
                {0x30u, "R0\nR1 48\n"}, {0xffffu, "R0\nR1 -1\n"}, {0x8000u, "R0\nR1 -32768\n"}};
            for (const auto &r : refused)
            {
                World world;
                seed197(world, 0);
                GA2T_CHECK(call197<&Common_SoundVolumePanCommand_C04278>(world, kAddr_Common_SoundVolumePanCommand_C04278,
                                                                         {r.first, 1u, 2u}) == -1);
                GA2T_CHECK(printed() == r.second);
                expectNothing197();
            }
        }

        void value197()
        {
            struct Case
            {
                uint64_t channel, value;
                uint32_t where, data;
            };
            // where = channel / 24 | (channel % 24) << 1 | 0x400
            const Case cases[] = {{0u, 0u, 0x400u, 0x1fc0u},
                                  {47u, 3u, 0x42fu, 0x1fc3u},
                                  {24u, 31u, 0x401u, 0x1fdfu},
                                  {23u, 16u, 0x42eu, 0x1fd0u}};
            for (const Case &c : cases)
                for (int mode = 0; mode < 3; ++mode)
                {
                    World world;
                    seed197(world, mode);
                    GA2T_CHECK(call197<&Common_SoundValueCommand_C04284>(world, kAddr_Common_SoundValueCommand_C04284,
                                                                         {c.channel, c.value}) == 0);
                    expectSent197(mode, 0x5cu, {c.where, c.data});
                }
            const std::pair<std::pair<uint64_t, uint64_t>, int32_t> refused[]{
                {{0u, 0x20u}, -1}, {{0x30u, 0x20u}, -1}, {{0u, 0x100000000ull}, -1},
                {{0x30u, 0u}, -2}, {{0x100000000ull, 1u}, -2}, {{~0ull, 0x1fu}, -2}};
            for (const auto &r : refused)
            {
                World world;
                seed197(world, 0);
                GA2T_CHECK(call197<&Common_SoundValueCommand_C04284>(world, kAddr_Common_SoundValueCommand_C04284,
                                                                     {r.first.first, r.first.second}) == r.second);
                GA2T_CHECK(printed().empty());
                expectNothing197();
            }
        }
    }

    int runW197Sound()
    {
        const int before = counters().failures;
        volumePan197();
        value197();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW197Sound);
}
GA2_END_DISC_NS
