// t208: the two sound commands (C04306, C04309) and the stream open (C05109). Expected values come from the listings:
// the record that C04224 (run for real) leaves in the command buffer, the path the open formats on its frame.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t157_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        // ---------------------------------------------------------------- C04306, C04309
        void seedSound208(World &world)
        {
            seedPrinter(world.runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "E0\n"},      {kData_Str_SndStartPrevious_t185, "E1 %d\n"},
                {kData_Str_SndStartMustEnd_t185, "E2\n"},    {kData_Str_SndEndError_t185, "E3\n"},
                {kData_Str_SndEndBeforeStart_t185, "E4\n"},  {kData_Str_SndEndExiting_t185, "E5\n"},
                {kData_Str_SndAddError_t185, "A0\n"},        {kData_Str_SndAddFull_t185, "A1\n"},
                {kData_Str_SndAdd32Error_t194, "B0\n"}};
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
            *mem(kData_SndFlagE_t208) = 0u;
            put32(kData_SndParamE_t208, 0u);
        }
        void soundRecord208(uint32_t command, std::initializer_list<uint32_t> data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 8u;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            uint32_t i = 0;
            for (const uint32_t value : data)
                GA2T_CHECK(half(record + 8u + 2u * i++) == (value & 0xffffu));
            GA2T_CHECK(half(record + 8u + 2u * i) == 0xeeeeu);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 4u + 2u + data.size());
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
        }

        enum class Mode208
        {
            Plain,
            Pending,
            Full
        };

        template <auto Fn>
        void soundCommand208(uint32_t entry, uint32_t command, uint32_t value, bool wide)
        {
            for (const Mode208 mode : {Mode208::Plain, Mode208::Pending, Mode208::Full})
            {
                World world;
                seedSound208(world);
                if (mode == Mode208::Pending)
                {
                    put32(kData_Word_SndCmd_t185, 5u);
                    put32(kData_Word_SndCmdCount_t185, 1u);
                    putHalf(kData_Buf_SndCmdData_t185, 0x1111u);
                }
                if (mode == Mode208::Full)
                    putHalf(kData_Half_SndCmdFull_t185, 1u);
                uint64_t result = 0x5555u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) { result = enter<Fn>(entry, c, rt, {value}); });
                GA2T_CHECK(static_cast<int32_t>(result) != 0x5555);
                if (mode == Mode208::Plain)
                {
                    GA2T_CHECK(printed().empty());
                    if (wide)
                        soundRecord208(command, {value >> 16u, value & 0xffffu}); // the high half first (C04309, 0x2130ac)
                    else
                        soundRecord208(command, {value});
                }
                else if (mode == Mode208::Pending)
                {
                    GA2T_CHECK(printed() == "E0\nE1 5\nE2\n");
                    if (wide)
                        soundRecord208(5u, {0x1111u, value >> 16u, value & 0xffffu});
                    else
                        soundRecord208(5u, {0x1111u, value});
                }
                else
                {
                    // only the data is refused; the end of the command (C04224) still writes the record, with no data
                    const std::string refused = wide ? "B0\nA1\n" : "A0\nA1\n";
                    GA2T_CHECK(printed().find(refused.substr(3)) != std::string::npos);
                    GA2T_CHECK(printed().substr(0, 3) == refused.substr(0, 3));
                    soundRecord208(command, {});
                }
                if (wide)
                    GA2T_CHECK(*mem(kData_SndFlagE_t208) == 1u && get32(kData_SndParamE_t208) == value);
                else
                    GA2T_CHECK(*mem(kData_SndFlagE_t208) == 0u && get32(kData_SndParamE_t208) == 0u);
            }
        }

        // ---------------------------------------------------------------- C05109
        constexpr uint32_t kStream208 = 0x00620000u, kPath208 = 0x00621000u, kWords208 = 0x00622000u;

        std::string textAt208(uint32_t at) { return std::string(reinterpret_cast<const char *>(mem(at))); }

        void openCases208()
        {
            struct Case
            {
                const char *path, *formatted, *after;
                uint32_t stream;
            };
            const Case cases[] = {
                // a disc path: the name is turned in place into backslashes and upper case
                {"cdrom0:/dir/file_1.bin;1", "<\\DIR\\FILE_1.BIN;1|v>", "cdrom0:\\DIR\\FILE_1.BIN;1", 0u},
                {"cdrom0:abc.xyz", "<ABC.XYZ|n>", "cdrom0:ABC.XYZ", 0u},
                {"host0:/dir/a.b;1", "[host0:/dir/a.b;1]", "host0:/dir/a.b;1", 1u},
                {"plain/name", "[dflt:plain/name]", "plain/name", 1u},
            };
            for (const Case &k : cases)
            {
                World world;
                t157test::seedStdio();
                seedPrinter(world.runtime);
                putText(kData_StrDeviceCd_t208, "cdrom0");
                putText(kData_StrSuffixVersion_t208, "v");
                putText(kData_StrSuffixNoVersion_t208, "n");
                putText(kData_FmtDisc_t208, "<%s|%s>");
                putText(kData_FmtDevice_t208, "[%s:%s]");
                putText(kData_StrDefaultDevice_t208, "dflt");
                for (int c = -128; c < 128; ++c)
                    *mem(kData_CtypeTable + static_cast<uint32_t>(c)) = c >= 'a' && c <= 'z' ? 2u : 0u;
                putText(kPath208, k.path);
                // the disc side: every command channel is busy, so no command is sent
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
                put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
                put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(world.semaphore(0)));
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Word_CdDebug_t192, 0u);
                put32(kData_Word_IopHeapReady_t187, 0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
                put32(kData_CdStreamRing_t208, 0x00123440u);
#endif
                // the file side: the descriptor table is full, so sceOpen refuses without a call
                seedPackets(8u);
                const int fs = world.semaphore(1), iob = world.semaphore(1);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fs));
                put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(iob));
                put32(kData_Word_FioInit_t201, 1u);
                std::memset(mem(kData_Table_FioIob_t201), 0, 0x200u);
                for (uint32_t i = 0; i < 32u; ++i)
                    put32(kData_Table_FioIob_t201 + 0x10u * i + 4u, 0x10000000u);
                put32(kData_CdStreamError_t208, 7u);
                std::memset(mem(kStream208), 0x5a, 0x40u);
                std::memset(mem(kSp - 0x400u), 0xaa, 0x400u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Common_OpenStreamFile_C05109>(
                        kAddr_Common_OpenStreamFile_C05109, c, rt, {kStream208, kPath208}));
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kData_CdStreamError_t208) == 0u);
                GA2T_CHECK(get32(kStream208) == k.stream);
                GA2T_CHECK(textAt208(kSp - 0x180u) == k.formatted);
                GA2T_CHECK(textAt208(kPath208) == k.after);
                GA2T_CHECK(get32(kStream208 + 4u) == 0x5a5a5a5au);
                if (k.stream == 0u)
                {
#if GA2_DISC_IS(EIGOU_1)
                    GA2T_CHECK(get32(kStream208 + 0x2cu) == 0x00123440u);
#else
                    GA2T_CHECK(get32(kStream208 + 0x2cu) == 0u);
#endif
                    GA2T_CHECK(get32(kStream208 + 0x30u) == 0x5a5a5a5au);
                }
                else
                {
                    GA2T_CHECK(get32(kStream208 + 0x2cu) == 0x5a5a5a5au);
                    GA2T_CHECK(get32(kStream208 + 0x30u) == static_cast<uint32_t>(-19));
                }
                GA2T_CHECK(world.count(fs) == 1 && world.count(iob) == 1);
            }
        }
    }

    int runW208Sound()
    {
        const int before = counters().failures;
        soundCommand208<&Game_SoundCommand18_C04306>(kAddr_Game_SoundCommand18_C04306, 0x18u, 0x00054321u, false);
        soundCommand208<&Game_SoundCommandE_C04309>(kAddr_Game_SoundCommandE_C04309, 0xeu, 0x87654321u, true);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Sound);

    int runW208Stream()
    {
        const int before = counters().failures;
        openCases208();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Stream);
}
GA2_END_DISC_NS
