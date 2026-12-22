// t198: the two sound commands and the found paths of the two stream routines. Expected values come from the listings:
// the command numbers and halfwords read back from the buffer C04224 (run for real) fills.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_t194_support.h"

#include <cstring>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kEntries198 = 0x00620000u, kRequest198 = 0x00612100u;

        void seedSound198(World &world)
        {
            seedPrinter(world.runtime);
            putText(kData_Str_SndStartError_t185, "E0\n");
            putText(kData_Str_SndStartPrevious_t185, "E1 %d\n");
            putText(kData_Str_SndStartMustEnd_t185, "E2\n");
            putText(kData_Str_SndEndError_t185, "E3\n");
            putText(kData_Str_SndAddError_t185, "A0\n");
            putText(kData_Str_SndAddFull_t185, "A1\n");
            putText(kData_Str_SndAdd32Error_t194, "B0\n");
            putText(kData_Str_GroupVolumeError_t198, "G0\n");
            putText(kData_Str_GroupVolumeGroup_t198, "G1 %d\n");
            putText(kData_Str_GroupVolumeLeft_t198, "G2 %d\n");
            putText(kData_Str_GroupVolumeRight_t198, "G3 %d\n");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x100u);
        }

        // the record at halfword offset `at` of the command buffer; returns the offset behind it
        uint32_t record198(uint32_t at, uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 2u * at;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            return at + 2u + static_cast<uint32_t>(data.size());
        }

        template <auto Fn>
        uint64_t call198(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            uint64_t result = 0x5555u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, args); });
            return result;
        }

        void groupVolumeCases198()
        {
            struct Case
            {
                uint64_t owner, left, right;
                int32_t result;
                const char *text;
            };
            const Case cases[] = {
                {0x00010005u, 0u, 0x1000u, 0, ""},
                {0x00040000u, 0x1000u, 1u, 0, ""},
                {0x00000005u, 7u, 9u, 0, ""},
                {0x100000000ull, 7u, 9u, 0, ""}, // group 0, the register as a whole is not 0
                {0u, 1u, 1u, -1, "G0\nG1 0\n"},
                {0x00050000u, 1u, 1u, -1, "G0\nG1 5\n"},
                {0xffff0001u, 1u, 1u, -1, "G0\nG1 65535\n"},
                {0x00010000u, 0x1001u, 0x1001u, -2, "G0\nG2 4097\n"},
                {0x00010000u, 0x100000000ull, 1u, -2, "G0\nG2 0\n"},
                {0x00010000u, 1u, 0x1001u, -3, "G0\nG3 4097\n"},
                {0x00010000u, 1u, 0x100000000ull, -3, "G0\nG3 0\n"},
            };
            for (const Case &c : cases)
            {
                World world;
                seedSound198(world);
                std::memset(mem(kData_Tab_GroupVolumeLeft_t198 - 4u), 0xcc, 0x18u);
                const uint64_t r = call198<&Game_SoundSetGroupMasterVolume_C04347>(
                    world, kAddr_Game_SoundSetGroupMasterVolume_C04347, {c.owner, c.left, c.right});
                GA2T_CHECK(static_cast<int32_t>(r) == c.result);
                GA2T_CHECK(printed() == c.text);
                std::vector<uint8_t> want(0x18u, 0xccu);
                if (c.result == 0)
                {
                    const int32_t at = (static_cast<int32_t>(static_cast<uint32_t>(c.owner) >> 16u) - 1) * 2 + 4;
                    const uint16_t left = static_cast<uint16_t>(c.left), right = static_cast<uint16_t>(c.right);
                    std::memcpy(want.data() + at + 8, &right, 2);
                    std::memcpy(want.data() + at, &left, 2);
                }
                GA2T_CHECK(std::memcmp(mem(kData_Tab_GroupVolumeLeft_t198 - 4u), want.data(), 0x18u) == 0);
                GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu); // no voice is owned
            }
            // the voices of the owner are updated: voice 3 gets a command 2
            World world;
            seedSound198(world);
            put32(kData_Word_SndVoiceOwner_t191 + 12u, 0x00020007u);
            *mem(kData_Buf_SndVoiceState_t191 + 3u) = 1u;
            const uint64_t r = call198<&Game_SoundSetGroupMasterVolume_C04347>(
                world, kAddr_Game_SoundSetGroupMasterVolume_C04347, {0x00020007u, 0x800u, 0x400u});
            GA2T_CHECK(static_cast<int32_t>(r) == 0);
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == 2u && half(record + 6u) == 3u && half(record + 8u) == 3u);
        }

        void command49Cases198()
        {
            enum class Mode
            {
                Plain,
                Pending,
                Full
            };
            const uint32_t buffer = kData_Buf_SndCmd49Arg_t198;
            for (const Mode mode : {Mode::Plain, Mode::Pending, Mode::Full})
            {
                World world;
                seedSound198(world);
                if (mode == Mode::Pending)
                {
                    put32(kData_Word_SndCmd_t185, 5u);
                    put32(kData_Word_SndCmdCount_t185, 1u);
                    putHalf(kData_Buf_SndCmdData_t185, 0x1111u);
                }
                if (mode == Mode::Full)
                    putHalf(kData_Half_SndCmdFull_t185, 1u);
                const uint64_t r =
                    call198<&Game_SoundCommand49_C04359>(world, kAddr_Game_SoundCommand49_C04359, {});
                GA2T_CHECK(static_cast<int32_t>(r) == -1);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
                if (mode == Mode::Plain)
                    GA2T_CHECK(printed().empty() && record198(4u, 0x49u, {buffer >> 16u, buffer}) == 8u);
                else if (mode == Mode::Pending)
                    GA2T_CHECK(printed() == "E0\nE1 5\nE2\n" &&
                               record198(4u, 5u, {0x1111u, buffer >> 16u, buffer}) == 9u);
                else
                    GA2T_CHECK(printed() == "B0\nA1\n" && record198(4u, 0x49u, {}) == 6u);
            }
        }

        // ---------------------------------------------------------------- the streams
        void seedState198(int32_t count)
        {
            const uint32_t state = kData_MsState_t162;
            put32(state + 0x1a8u, kEntries198);
            put32(state + 0x1acu, static_cast<uint32_t>(count));
            std::memset(mem(kEntries198), 0, 0x300u);
        }

        void abortCases198()
        {
            for (const int32_t voice : {5, -1})
                for (const uint32_t handle : {0x00050002u, 0x80000002u})
                    for (const int32_t mode : {4, 3, 5})
                    {
                        World world;
                        seedSound198(world);
                        seedState198(3);
                        put32(kData_MsState_t162 + 0x1b4u, static_cast<uint32_t>(voice));
                        const uint32_t entry = kEntries198 + 2u * 0xb8u;
                        put32(entry + 0x84u, handle);
                        put32(entry + 0x80u, static_cast<uint32_t>(mode));
                        put32(entry + 0xa0u, 0x44u);
                        *mem(entry + 0xa9u) = 0x40u;
                        put32(kData_Word_2cdc60, 0x12345678u);
                        const uint64_t r = call198<&Game_SoundAbortFileRead_C04441>(
                            world, kAddr_Game_SoundAbortFileRead_C04441,
                            {static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(handle)))});
                        const bool hit = mode == 4;
                        GA2T_CHECK(static_cast<int32_t>(r) == (hit ? 1 : 0));
                        GA2T_CHECK(get32(entry + 0x80u) == (hit ? 3u : static_cast<uint32_t>(mode)));
                        GA2T_CHECK(get32(entry + 0xa0u) == (hit ? 0x12345678u : 0x44u));
                        GA2T_CHECK(*mem(entry + 0xa9u) == (hit ? 0x41u : 0x40u));
                        GA2T_CHECK(*mem(kData_Buf_SndVoiceState_t190 + 5u) == (hit && voice == 5 ? 3u : 0u));
                        if (hit && voice == 5)
                            GA2T_CHECK(record198(4u, 5u, {5u}) == 7u);
                        else
                            GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 12u) == 0xeeeeu);
                    }
        }

        void openCases198()
        {
            for (const uint32_t flags : {0u, 2u, 1u, 3u})
                for (const uint32_t free : {0u, 1u})
                {
                    World world;
                    seedSound198(world);
                    seedState198(3);
                    for (uint32_t i = 0; i < free; ++i)
                        put32(kEntries198 + 0xb8u * i + 0x80u, 3u);
                    const uint32_t entry = kEntries198 + 0xb8u * free;
                    std::memset(mem(entry), 0x77, 0xb8u);
                    put32(entry + 0x80u, 0u);
                    put32(entry + 0x84u, 0x8001a5c3u);
                    put32(kRequest198, flags);
                    const bool path = (flags & 1u) != 0u;
                    if (path)
                        putText(kRequest198 + 4u, "a\\b");
                    else
                        put32(kRequest198 + 4u, 0x00345678u);
                    put32(kRequest198 + 0x84u, 0x00090008u);
                    put32(kRequest198 + 0x88u, 0x00070006u);
                    putText(kData_Str_2eb5b8, "pfx00:");
                    putText(kData_Str_MsLogicalName_t198, "open by Logical");
                    const uint64_t r = call198<&Game_SoundOpenLogicalFile_C04421>(
                        world, kAddr_Game_SoundOpenLogicalFile_C04421, {kRequest198});
                    GA2T_CHECK(static_cast<uint32_t>(r) == 0x8001a5c3u);
                    const uint32_t id = 0x1000a5c3u;
                    if (!path)
                    {
                        GA2T_CHECK(record198(4u, 0x1eu,
                                             {id >> 16u, id, 0x34u, 0x5678u, 7u, 6u, 1u, 9u, 8u}) == 15u);
                        GA2T_CHECK(half(kData_Buf_SndCmd_t185 + 34u) == 0xeeeeu);
                    }
                    else
                    {
                        const uint32_t next = record198(4u, 0x1eu, {id >> 16u, id, 0u, 0u, 7u, 6u, 0u, 9u, 8u});
                        const uint32_t record = kData_Buf_SndCmd_t185 + 2u * next;
                        GA2T_CHECK(half(record + 4u) == 0x22u && half(record + 6u) == 7u);
                        GA2T_CHECK(half(record + 8u) == (id >> 16u) && half(record + 10u) == (id & 0xffffu));
                        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(record + 12u)), "pfx00:a/b") == 0);
                    }
                    GA2T_CHECK(get32(entry + 0x88u) == (path ? 0u : 0x00345678u));
                    GA2T_CHECK(get32(entry + 0x8cu) == 0x00070006u && get32(entry + 0x90u) == (path ? 0u : 1u));
                    GA2T_CHECK(get32(entry + 0x94u) == 0u && get32(entry + 0x98u) == 0u && get32(entry + 0x9cu) == 0u);
                    GA2T_CHECK(std::memcmp(mem(entry), "open by Logical", 16u) == 0);
                    GA2T_CHECK(get32(entry + 0x80u) == 3u && get32(entry + 0xacu) == 0u && get32(entry + 0xb4u) == 0u);
                    GA2T_CHECK(get32(entry + 0xa0u) == 0x77777777u && get32(entry + 0xb0u) == 0x77777777u);
                }
        }
    }

    int runW198SoundCommands()
    {
        const int before = counters().failures;
        groupVolumeCases198();
        command49Cases198();
        abortCases198();
        openCases198();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198SoundCommands);
}
GA2_END_DISC_NS
