// t235: the sound command senders without arguments, C04391, C04401 and C04389. Numbers and addresses are written out
// from the listings; the diagnostic strings are seeded with tagged texts so that the order and arguments of prints show.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t235.h"
#include "w_t193_support.h"

#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t193test;

    namespace w235s
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kResetWord = 0x002ce3f8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kResetWord = 0x002ea9f8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kResetWord = 0x002cfef8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kResetWord = 0x002f8af8u;
#else
        constexpr uint32_t kResetWord = 0x002ebab8u;
#endif
        constexpr uint64_t kSaved = 0x1122334400000000ull;

        struct Outcome
        {
            uint64_t result = 99u;
            std::string printed;
        };

        // Runs one native on an EE thread through its guest entry.
        template <auto Fn>
        Outcome call(World &world, uint32_t entry, std::initializer_list<uint64_t> args)
        {
            Outcome out;
            bool returned = false, spKept = false, saved = false;
            const std::vector<uint64_t> a(args);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                for (unsigned r = 16u; r <= 22u; ++r)
                    set(c, r, kSaved + r);
                unsigned r = 4u;
                for (const uint64_t v : a)
                    set(c, r++, v);
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                c.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &c, &rt);
                out.result = get(c, 2u);
                returned = c.pc == kReturnTo;
                spKept = static_cast<uint32_t>(get(c, 29u)) == kSp;
                saved = get(c, 16u) == kSaved + 16u;
            });
            GA2T_CHECK(returned && spKept && saved);
            out.printed = g_printed;
            return out;
        }

        void seed(PS2Runtime &runtime, const char *previousText)
        {
            seedPrinter(runtime);
            putText(kData_Str_SndStartError_t185, previousText);
            putText(kData_Str_SndStartPrevious_t185, "SP %d\n");
            putText(kData_Str_SndStartMustEnd_t185, "SM\n");
            putText(kData_Str_SndAddError_t185, "AE\n");
            putText(kData_Str_SndAddFull_t185, "AF\n");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmdData_t185), 0xee, 0x40u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x80u);
            put32(kResetWord, 0x12345678u);
        }

        // The record C04224 put at offset 0 of the command buffer.
        void checkSent(uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (data[i] & 0xffffu));
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 2u + data.size());
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdCount_t185) == 0u);
            GA2T_CHECK(get32(kData_Word_SndCmdSerial_t185) == 8u);
        }

        template <auto Fn>
        void commandCase(uint32_t entry, uint32_t command, bool clearsReset)
        {
            for (const bool pending : {false, true})
            {
                World world;
                // only C04315 leaves a value of its own in a1 for the first print
                seed(world.runtime, clearsReset ? "SE %d\n" : "SE\n");
                if (pending)
                {
                    put32(kData_Word_SndCmd_t185, 5u);
                    put32(kData_Word_SndCmdCount_t185, 1u);
                    putHalf(kData_Buf_SndCmdData_t185, 0x7777u);
                }
                const Outcome o = call<Fn>(world, entry, {});
                GA2T_CHECK(o.result == ~0ull);
                const std::string first = clearsReset ? "SE 5\n" : "SE\n";
                GA2T_CHECK(o.printed == (pending ? first + "SP 5\nSM\n" : std::string()));
                if (pending)
                    checkSent(5u, {0x7777u});
                else
                    checkSent(command, {});
                GA2T_CHECK(get32(kResetWord) == (clearsReset ? 0u : 0x12345678u));
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
                // the frame's ra, then the tail call's own ra over its s0 slot
                GA2T_CHECK(get64Frame(kSp - 8u) == kReturnTo);
                GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
            }
        }

        void tailSendCases()
        {
            for (const uint64_t value0 : {uint64_t{0x123456u}, ~uint64_t{0}, uint64_t{0xffffffffu}})
            {
                World world;
                seed(world.runtime, "SE\n");
                put32(kData_Word_SndOwnerA_t185, 0x55u);
                put32(kData_Word_SndOwnerB_t185, 0x66u);
                put32(kData_Byte_SndCmdBusy_t185, 0u);
                const Outcome o = call<&Game_SoundCommand9Tail_C04391>(world, kAddr_Game_SoundCommand9Tail_C04391,
                                                                       {value0, 0x9abcu});
                GA2T_CHECK(o.result == ~0ull && o.printed.empty());
                checkSent(9u, {static_cast<uint32_t>(value0), 0x9abcu});
                const bool keeps = value0 == ~uint64_t{0};
                GA2T_CHECK(get32(kData_Word_SndOwnerA_t185) == (keeps ? 0x55u : 1u));
                GA2T_CHECK(get32(kData_Word_SndOwnerB_t185) == (keeps ? 0x66u : 0xffffffffu));
                GA2T_CHECK(*mem(kData_Byte_SndCmdBusy_t185) == 1u);
            }
        }

        constexpr uint32_t kList = 0x00700000u;
        void seedList(World &world, const std::vector<uint32_t> &keys)
        {
            seed(world.runtime, "SE\n");
            putText(kData_Str_SoundNoListA_t235, "NA\n");
            putText(kData_Str_SoundNoListB_t165, "NB\n");
            putText(kData_Str_SoundError_t165, "ER\n");
            putText(kData_Str_SoundEmpty_t165, "EM\n");
            putText(kData_Str_SoundUnknown_t165, "UK %d\n");
            std::memset(mem(kList), 0, 0x200u);
            put32(kList + 8u, keys.empty() ? 0u : 1u);
            for (uint32_t i = 0; i < keys.size(); ++i)
            {
                const uint32_t entry = kList + 20u * (i + 1u);
                put32(entry, keys[i]);
                put32(entry + 8u, i + 2u);
                put32(entry + 0xcu, 0xaaaa0000u + i);
                *mem(entry + 0x10u) = 1u;
            }
            put32(kData_Ptr_SoundList_t165, kList);
            putHalf(kData_Half_SoundListCount_t165, static_cast<uint32_t>(keys.size()));
            put32(kData_Word_SoundListFree_t165, 0x40u);
        }

        void releaseCases()
        {
            { // no list
                World world;
                seedList(world, {});
                put32(kData_Ptr_SoundList_t165, 0u);
                const Outcome o = call<&Game_SoundReleaseAllBlocks_C04401>(world, kAddr_Game_SoundReleaseAllBlocks_C04401, {});
                GA2T_CHECK(o.result == ~0ull && o.printed == "NA\nNB\n");
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            }
            { // nothing used: nothing released
                World world;
                seedList(world, {});
                const Outcome o = call<&Game_SoundReleaseAllBlocks_C04401>(world, kAddr_Game_SoundReleaseAllBlocks_C04401, {});
                GA2T_CHECK(o.result == 0u && o.printed.empty());
                GA2T_CHECK(get32(kData_Word_SoundListFree_t165) == 0x40u);
                GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            }
            { // one record, a negative key (C04290 takes it sign-extended)
                World world;
                seedList(world, {0xfffffff0u});
                const Outcome o = call<&Game_SoundReleaseAllBlocks_C04401>(world, kAddr_Game_SoundReleaseAllBlocks_C04401, {});
                GA2T_CHECK(o.result == 0u && o.printed.empty());
                GA2T_CHECK((get32(kData_Half_SoundListCount_t165) & 0xffffu) == 0u);
                GA2T_CHECK(get32(kData_Word_SoundListFree_t165) == 1u && get32(kList + 20u + 0xcu) == 0u);
            }
            { // three records: the head record names entry 1 both times; its key is gone the second time
                World world;
                seedList(world, {10u, 20u, 30u});
                const Outcome o = call<&Game_SoundReleaseAllBlocks_C04401>(world, kAddr_Game_SoundReleaseAllBlocks_C04401, {});
                GA2T_CHECK(o.result == 0u);
                GA2T_CHECK(o.printed == "ER\nUK 10\n");
                GA2T_CHECK((get32(kData_Half_SoundListCount_t165) & 0xffffu) == 2u);
                GA2T_CHECK(get32(kList + 8u) == 2u && get32(kData_Word_SoundListFree_t165) == 1u);
                GA2T_CHECK(get32(kList + 40u + 0xcu) == 0xaaaa0001u);
                GA2T_CHECK(get64Frame(kSp - 8u) == kReturnTo);
            }
        }

        void unpackTailCases()
        {
            World world;
            seed(world.runtime, "SE\n");
            const uint32_t block = kData_V7eca00_C04239_t160, mode = kData_V2ce420_C04239_t160;
            put32(mode, 2u);
            put32(kData_V2ce424_C04239_t160, 0x77u);
            std::memset(mem(block), 0, 0x40u); // no records: the id word is at +4
            put32(block + 4u, 0x1234u);
            put32(kData_V2ce124_C04239_t160, 0x1234u); // already seen: nothing more
            put32(kData_V2cdc18_C04239_t160, 0x99u);
            put32(kData_V2cdc54_C04239_t160, 0x98u);
            put32(kData_V2cdc60_C04239_t160, 0x97u);
            call<&Game_UnpackFrameBlockTail_C04389>(world, kAddr_Game_UnpackFrameBlockTail_C04389, {});
            GA2T_CHECK(get32(mode) == 0u && get32(kData_V2ce424_C04239_t160) == 0u);
            GA2T_CHECK(get32(kData_V2cdc18_C04239_t160) == 0u && get32(kData_V2cdc54_C04239_t160) == 0u);
            GA2T_CHECK(get32(kData_V2cdc60_C04239_t160) == 0x1234u);
        }
    }

    int runW235SoundCommands()
    {
        using namespace w235s;
        const int before = counters().failures;
        commandCase<&Game_SoundCommand12_C04313>(kAddr_Game_SoundCommand12_C04313, 0x12u, false);
        commandCase<&Game_SoundCommand21_C04315>(kAddr_Game_SoundCommand21_C04315, 0x21u, true);
        commandCase<&Game_SoundCommand2D_C04322>(kAddr_Game_SoundCommand2D_C04322, 0x2du, false);
        commandCase<&Game_SoundCommand35_C04327>(kAddr_Game_SoundCommand35_C04327, 0x35u, false);
        commandCase<&Game_SoundCommand36_C04328>(kAddr_Game_SoundCommand36_C04328, 0x36u, false);
        commandCase<&Game_SoundCommand38_C04329>(kAddr_Game_SoundCommand38_C04329, 0x38u, false);
        commandCase<&Game_SoundCommand37_C04330>(kAddr_Game_SoundCommand37_C04330, 0x37u, false);
        commandCase<&Game_SoundCommand4B_C04367>(kAddr_Game_SoundCommand4B_C04367, 0x4bu, false);
        commandCase<&Game_SoundCommand4C_C04368>(kAddr_Game_SoundCommand4C_C04368, 0x4cu, false);
        commandCase<&Game_SoundCommand4F_C04369>(kAddr_Game_SoundCommand4F_C04369, 0x4fu, false);
        commandCase<&Game_SoundCommand57_C04378>(kAddr_Game_SoundCommand57_C04378, 0x57u, false);
        commandCase<&Game_SoundCommand58_C04379>(kAddr_Game_SoundCommand58_C04379, 0x58u, false);
        commandCase<&Game_SoundCommand5A_C04380>(kAddr_Game_SoundCommand5A_C04380, 0x5au, false);
        commandCase<&Game_SoundCommand59_C04381>(kAddr_Game_SoundCommand59_C04381, 0x59u, false);
        commandCase<&Game_SoundCommand6C_C04403>(kAddr_Game_SoundCommand6C_C04403, 0x6cu, false);
        commandCase<&Game_SoundCommand71_C04412>(kAddr_Game_SoundCommand71_C04412, 0x71u, false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW235SoundCommands);

    int runW235SoundOthers()
    {
        using namespace w235s;
        const int before = counters().failures;
        tailSendCases();
        releaseCases();
        unpackTailCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW235SoundOthers);
}
GA2_END_DISC_NS
