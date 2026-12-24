// t231: the sound command senders (C04304 ... C04408) and SOUND_MemFindLargest (C04402). The command numbers, values and
// the allocator addresses are written out from the listings; the diagnostics are seeded with tagged texts.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t231.h"
#include "w_t193_support.h"

#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sound231
    {
        using namespace t193test;

        constexpr uint64_t kSaved = 0x1122334400000000ull;
        constexpr uint32_t kBlocks = 0x00600000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kBlocksAt = 0x002ce438u, kTailAt = 0x007ee3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBlocksAt = 0x002eaa38u, kTailAt = 0x0050bf08u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBlocksAt = 0x002cff38u, kTailAt = 0x007f0048u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlocksAt = 0x002f8b38u, kTailAt = 0x0051a788u;
#else
        constexpr uint32_t kBlocksAt = 0x002ebaf8u, kTailAt = 0x0050d388u;
#endif

        void seed(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            putText(kData_Str_SndStartError_t185, "SE\n");
            putText(kData_Str_SndStartPrevious_t185, "SP %d\n");
            putText(kData_Str_SndStartMustEnd_t185, "SM\n");
            putText(kData_Str_SndAddError_t185, "AE\n");
            putText(kData_Str_SndAddFull_t185, "AF\n");
            putText(kData_Str_SndEndError_t185, "EE\n");
            putText(kData_Str_SndEndFull_t185, "EF\n");
            putText(kData_Str_SndMemNoInit_t231, "NI\n");
            putText(kData_Str_SndMemLargestError_t231, "LE\n");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmdData_t185), 0xee, 0x40u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x80u);
        }

        // Command state before the call: nothing pending; command 5 pending with one halfword; the data buffer full.
        enum class Before
        {
            Idle,
            Pending,
            Full
        };

        // the two doublewords under the entry stack pointer, seen at the first printed character
        uint64_t g_slot0, g_slot1;
        uint32_t g_frame;
        void peekEmit(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
        {
            if (g_printed.empty())
            {
                g_slot0 = get64Frame(kSp - g_frame);
                g_slot1 = get64Frame(kSp - g_frame + (g_frame == 0x10u ? 8u : 0x10u));
            }
            captureEmit(ram, ctx, runtime);
        }

        template <auto Fn>
        uint64_t call(World &world, uint32_t entry, std::initializer_list<uint64_t> args, uint32_t frame)
        {
            uint64_t result = 99u;
            bool back = false;
            const std::vector<uint64_t> a(args);
            g_frame = frame;
            g_slot0 = g_slot1 = 0u;
            world.runtime.registerFunction(kFormatter + 0x59cu, &peekEmit);
            world.runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &peekEmit);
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
                result = get(c, 2u);
                back = c.pc == kReturnTo && static_cast<uint32_t>(get(c, 29u)) == kSp;
            });
            GA2T_CHECK(back);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            return result;
        }

        template <auto Fn>
        void sender(uint32_t entry, uint32_t command, uint32_t stored, bool takesValue)
        {
            for (const Before before : {Before::Idle, Before::Pending, Before::Full})
            {
                World world;
                seed(world.runtime);
                if (before == Before::Pending)
                {
                    put32(kData_Word_SndCmd_t185, 5u);
                    put32(kData_Word_SndCmdCount_t185, 1u);
                    putHalf(kData_Buf_SndCmdData_t185, 0x7777u);
                }
                else if (before == Before::Full)
                    putHalf(kData_Half_SndCmdFull_t185, 1u);
                const uint32_t frame = takesValue ? 0x20u : 0x10u;
                uint64_t got;
                if constexpr (std::is_invocable_v<decltype(Fn), uint32_t>)
                    got = call<Fn>(world, entry, {0xffffffff1234abcdull}, frame);
                else
                    got = call<Fn>(world, entry, {}, frame);
                GA2T_CHECK(got == 0xffffffffffffffffull);
                std::string text = before == Before::Pending ? "SE\nSP 5\nSM\n" : "";
                if (before == Before::Full)
                    text = "AE\nAF\n";
                GA2T_CHECK(g_printed == text);
                if (!text.empty()) // the frame: s0 +0 and ra +0x10 (value senders), s0 +0 and ra +8
                    GA2T_CHECK(g_slot0 == kSaved + 16u && g_slot1 == kReturnTo);
                std::vector<uint32_t> want;
                uint32_t sent = command;
                if (before == Before::Pending)
                {
                    sent = 5u;
                    want.push_back(0x7777u);
                }
                if (before != Before::Full)
                    want.push_back(stored);
                const uint32_t record = kData_Buf_SndCmd_t185;
                GA2T_CHECK(half(record + 4u) == sent && half(record + 6u) == want.size());
                for (size_t i = 0; i < want.size(); ++i)
                    GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == want[i]);
                GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 2u + want.size());
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdCount_t185) == 0u);
                GA2T_CHECK(get32(kData_Word_SndCmdSerial_t185) == 8u);
            }
        }

        void testSenders()
        {
            sender<&Game_SoundCommand16_C04304>(kAddr_Game_SoundCommand16_C04304, 0x16u, 0xabcdu, true);
            sender<&Game_SoundCommand25_C04357>(kAddr_Game_SoundCommand25_C04357, 0x25u, 0xabcdu, true);
            sender<&Game_SoundCommand23_C04363>(kAddr_Game_SoundCommand23_C04363, 0x23u, 0xabcdu, true);
            sender<&Game_SoundCommand54_C04374>(kAddr_Game_SoundCommand54_C04374, 0x54u, 0xabcdu, true);
            sender<&Game_SoundCommand53_C04375>(kAddr_Game_SoundCommand53_C04375, 0x53u, 0xabcdu, true);
            sender<&Game_SoundCommand56_C04376>(kAddr_Game_SoundCommand56_C04376, 0x56u, 0xabcdu, true);
            sender<&Game_SoundCommand2A_C04408>(kAddr_Game_SoundCommand2A_C04408, 0x2au, 6u, false);
            sender<&Game_SoundCommand3E0_C04341>(kAddr_Game_SoundCommand3E0_C04341, 0x3eu, 0u, false);
            sender<&Game_SoundCommand3E1_C04342>(kAddr_Game_SoundCommand3E1_C04342, 0x3eu, 1u, false);
            sender<&Game_SoundCommand410_C04344>(kAddr_Game_SoundCommand410_C04344, 0x41u, 0u, false);
            sender<&Game_SoundCommand411_C04345>(kAddr_Game_SoundCommand411_C04345, 0x41u, 1u, false);
        }

        void testLargest()
        {
            struct Case
            {
                uint32_t tail, last, want;
            };
            // blocks 0 -> 2 -> 1 -> 3: gaps 0x700 (ends 0x1100), 0x7f0 (ends 0x1810), then last - 0x2010
            const Case cases[]{{0u, 0x2030u, 0x700u},          // one step
                               {1u, 0x2030u, 0x7f0u},          // two
                               {2u, 0x2030u, 0x7f0u},          // the last gap 0x20 is smaller
                               {2u, 0x2900u, 0x8f0u},          // the last gap is the largest
                               {2u, 0x1000u, 0xffffeff0u}};    // gaps compare unsigned
            for (const Case &k : cases)
            {
                World world;
                seed(world.runtime);
                const auto record = [&](uint32_t i, uint32_t start, uint32_t size, uint32_t next) {
                    put32(kBlocks + 20u * i, start);
                    put32(kBlocks + 20u * i + 4u, size);
                    put32(kBlocks + 20u * i + 8u, next);
                    put32(kBlocks + 20u * i + 12u, 0xdeadbeefu);
                    put32(kBlocks + 20u * i + 16u, 0xdeadbeefu);
                };
                record(0u, 0x1000u, 0x100u, 2u);
                record(2u, 0x1800u, 0x10u, 1u);
                record(1u, 0x2000u, 0x10u, 3u);
                record(3u, k.last, 0x10u, 0u);
                put32(kBlocksAt, kBlocks);
                put32(kTailAt, 0xabcd0000u | k.tail);
                const uint64_t got = call<&SOUND_MemFindLargest>(world, kAddr_SOUND_MemFindLargest, {}, 0x10u);
                GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(k.want))));
                GA2T_CHECK(g_printed.empty());
            }
            World world;
            seed(world.runtime);
            put32(kBlocksAt, 0u);
            put32(kTailAt, 2u);
            GA2T_CHECK(call<&SOUND_MemFindLargest>(world, kAddr_SOUND_MemFindLargest, {}, 0x10u) == 0u);
            GA2T_CHECK(g_printed == "LE\nNI\n");
            GA2T_CHECK(g_slot0 == kSaved + 16u && g_slot1 == kReturnTo);
        }
    }

    int runW231Sound()
    {
        sound231::testSenders();
        sound231::testLargest();
        return 0;
    }
    GA2T_REGISTER(runW231Sound);
}
GA2_END_DISC_NS
