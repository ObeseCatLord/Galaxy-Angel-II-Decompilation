// t214: the two sound command senders (C04227, C04279) and the voice angle (C00653). They take the sound lock, so they
// run on a guest thread (w_t169_support.h). The command records and the printed lines are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t214.h"
#include "w_t176_support.h"

#include <bit>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w214v
    {
        using ::ga2::gptr;
        using namespace ::t169test;

        constexpr uint32_t kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kEntries = 0x00610000u, kManager = 0x00620000u;
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        std::string g_printed;

        void emit(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
            if (c != '\0')
                g_printed.push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void text(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t half(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }

        // the printer, the RPC client of the sound commands, the lock and an empty command
        void seed(World &world)
        {
            constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
            const uint32_t base = tables[GA2_DISC];
            for (unsigned i = 0u; i < 89u; ++i)
                put32(base + i * 4u, kFormatter + 0x7ccu);
            put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter + 0x364u);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            world.runtime.registerFunction(kFormatter + 0x59cu, &emit);
            world.runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
            world.runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &emit);
            g_printed.clear();
            text(kData_Str_SndStartError_t185, "E0\n");
            text(kData_Str_SndStartPrevious_t185, "E1 %d\n");
            text(kData_Str_SndStartMustEnd_t185, "E2\n");
            text(kData_Str_SndAddError_t185, "E9\n");
            text(kData_Str_SndAddError32_t214, "E3\n");
            text(kData_Str_SndAddFull_t185, "F\n");
            text(kData_Str_SndFlushBusy_t185, "");
            text(kData_Str_SndFlushDone_t185, "");
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries), 0, 0x800u);
            put32(table, 7u);
            put32(table + 4u, kEntries);
            put32(table + 8u, 16u);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            std::memset(mem(kData_Obj_SndRpcClient_t185), 0, 0x30u);
            put32(kData_Obj_SndRpcClient_t185 + 0x14u, kServer);
        }

        bool record(uint32_t command, const std::vector<uint32_t> &data)
        {
            const uint32_t at = kData_Buf_SndCmd_t185;
            bool good = half(at + 4u) == command && half(at + 6u) == data.size();
            for (uint32_t i = 0; i < data.size(); ++i)
                good = good && half(at + 8u + 2u * i) == (data[i] & 0xffffu);
            return good;
        }
        bool unlocked() { return get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu; }

        template <class Body>
        void onThread(World &world, Body body)
        {
            world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
        }
        uint64_t wide(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ------------------------------------------------------------------------------------------ C04227
        void startVoice()
        {
            struct Case
            {
                uint32_t id, last, previous;
                bool full;
                int32_t result;
            };
            const Case cases[] = {{5u, 0xffffu, 0xffffffffu, false, 0},   {0x10030u, 1u, 0xffffffffu, false, -1},
                                  {0x2fu, 0x10000u, 0xffffffffu, false, -2}, {0x2fu, 7u, 4u, false, 0},
                                  {5u, 7u, 0xffffffffu, true, 0}};
            for (const Case &c : cases)
            {
                World world;
                seed(world);
                put32(kData_Word_SndCmd_t185, c.previous);
                putHalf(kData_Half_SndCmdFull_t185, c.full ? 1u : 0u);
                int32_t result = 99;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Game_SoundStartVoice_C04227>(
                        kAddr_Game_SoundStartVoice_C04227, x, rt,
                        {0x12345678u, c.id, wide(100u), wide(0xffffff9cu), 0x21u, 0x34u, 2u, c.last}));
                });
                GA2T_CHECK(unlocked() && result == c.result);
                if (c.result != 0)
                {
                    GA2T_CHECK(get32(kData_Word_SndCmdCount_t185) == 0u && g_printed.empty());
                    continue;
                }
                const uint32_t voice = c.id & 0xffffu;
                GA2T_CHECK(*mem(kData_Buf_SndVoiceKind_t214 + voice) == 3u);
                GA2T_CHECK(get32(kData_Buf_SndVoiceData_t214 + 4u * voice) == 0x12345678u);
                const std::string start = c.previous == 0xffffffffu ? "" : "E0\nE1 4\nE2\n";
                const std::string added = c.full ? "E3\nF\nE9\nF\nE9\nF\nE9\nF\nE9\nF\nE9\nF\nE9\nF\n" : "";
                GA2T_CHECK(g_printed == start + added);
                const uint32_t command = c.previous == 0xffffffffu ? 0x39u : c.previous;
                // the data word high half first, the voice, the published pair, p5, pitch + (bank << 8), last
                if (c.full)
                    GA2T_CHECK(record(command, {}));
                else
                    GA2T_CHECK(record(command, {0x1234u, 0x5678u, voice, 100u, 0xff9cu, 0x21u, 0x234u, c.last}));
            }
        }

        // ------------------------------------------------------------------------------------------ C04279
        void command5f()
        {
            for (const bool full : {false, true})
            {
                World world;
                seed(world);
                putHalf(kData_Half_SndCmdFull_t185, full ? 1u : 0u);
                // both halfword adds pass their value, sign extended, as the print's second argument (delay slots at
                // zettai 0x20fc1c and 0x20fc74); the program's own strings have no conversion
                text(kData_Str_SndAddError_t185, "E9 %d\n");
                const uint32_t first = full ? 0x8001u : 0x11u;
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    (void)enter<&Game_SoundCommand5F_C04279>(kAddr_Game_SoundCommand5F_C04279, x, rt,
                                                             {first, 0x2222u, 0x33334444u, wide(0xaaaabbbbu), 0x77778888u});
                });
                GA2T_CHECK(unlocked());
                GA2T_CHECK(g_printed == (full ? "E9 -32767\nF\nE9 8738\nF\nE3\nF\nE3\nF\nE3\nF\n" : ""));
                if (full)
                    GA2T_CHECK(record(0x5fu, {}));
                else
                    GA2T_CHECK(record(0x5fu, {0x11u, 0x2222u, 0x3333u, 0x4444u, 0xaaaau, 0xbbbbu, 0x7777u, 0x8888u}));
            }
        }

        // ------------------------------------------------------------------------------------------ C00653
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kId = 0xd8u, kAngle = 0xe4u, kVolume = 0xe0u, kLeft = 0xe8u, kPair = 0xd0u, kVoice = 0xfcu;
#else
        constexpr uint32_t kId = 0xb0u, kAngle = 0xbcu, kVolume = 0xb8u, kLeft = 0xc0u, kPair = 0xa8u, kVoice = 0xd4u;
#endif
        void voiceAngle()
        {
            struct Case
            {
                uint32_t id, stored;
                uint32_t last;
                int32_t angle;
                int32_t after; // -1: nothing happens
                uint32_t law;
                float l, r;    // the sine table's pair
                int32_t left, right;
                uint32_t stereo;
            };
            const Case cases[] = {
                {0u, 0u, 0u, 10, -1, 0u, 0.0f, 0.0f, 0, 0, 0u},
                {0x104u, 0x104u, 0u, 10, -1, 0u, 0.0f, 0.0f, 0, 0, 0u},
                {0x101u, 0x201u, 0u, 10, -1, 0u, 0.0f, 0.0f, 0, 0, 0u},
                {0x101u, 0x101u, 700u, 10, 10, 0u, 0.5f, -0.25f, 500, -250, 0u},
                {0x101u, 0x101u, 0u, 2000, 560, 1u, 0.5f, -0.25f, 250, -62, 1u},
                {0x101u, 0x101u, 0u, -100, 620, 2u, 0.5f, -0.25f, 1000, -250, 0u},
                {0x101u, 0x101u, 100u, 10, 10, 2u, 0.25f, -0.5f, 250, -1000, 1u},
                {0x103u, 0x103u, 0u, 180, 180, 2u, -0.5f, 0.5f, -1000, 1000, 0u},
            };
            for (const Case &c : cases)
            {
                World world;
                seed(world);
                const uint32_t record = kManager + (c.id & 0xffu) * 72u;
                std::memset(mem(kManager), 0, 0x200u);
                put32(kManager, 1u); // the pair read back is the one just stored
                put32(record + kId, c.stored);
                put32(record + kAngle, c.last);
                put32(record + kVolume, 1000u);
                put32(record + kVoice, 9u);
                put32(record + kLeft, 0x55u);
                put32(kData_Word_PanLaw_t214, c.law);
                put32(kData_Word_PanLaw_t214 + 4u, c.stereo);
                if (c.after >= 0)
                {
                    put32(kData_Table_PanCircle_t214 + 8u * static_cast<uint32_t>(c.after), std::bit_cast<uint32_t>(c.l));
                    put32(kData_Table_PanCircle_t214 + 8u * static_cast<uint32_t>(c.after) + 4u, std::bit_cast<uint32_t>(c.r));
                }
                put32(kData_PairTab250 + 4u * 9u, 0u);
                putHalf(kData_Arr_SndVolume_t197 + 2u * 9u, 0x7777u);
                putHalf(kData_PairTab190 + 2u * 9u, 0x7777u);
                onThread(world, [&](R5900Context &x, PS2Runtime &rt) {
                    (void)enter<&Game_SetVoiceAngle_C00653>(kAddr_Game_SetVoiceAngle_C00653, x, rt,
                                                            {kManager, c.id, wide(static_cast<uint32_t>(c.angle))});
                });
                GA2T_CHECK(unlocked());
                if (c.after < 0)
                {
                    GA2T_CHECK(get32(record + kAngle) == c.last && get32(record + kLeft) == 0x55u);
                    continue;
                }
                GA2T_CHECK(get32(record + kAngle) == static_cast<uint32_t>(c.after));
                GA2T_CHECK(static_cast<int32_t>(get32(record + kLeft)) == c.left);
                GA2T_CHECK(static_cast<int32_t>(get32(record + kLeft + 4u)) == c.right);
                // a negative value gets 0x7fff added before it is sent
                const uint32_t a = static_cast<uint16_t>(c.left < 0 ? c.left + 0x7fff : c.left);
                if (c.stereo != 0u)
                    GA2T_CHECK(half(kData_Arr_SndVolume_t197 + 2u * 9u) == a);
                else
                    GA2T_CHECK(half(kData_PairTab190 + 2u * 9u) == a);
                (void)kPair;
            }
        }
    }

    int runW214Sound()
    {
        const int before = ::ga2test::counters().failures;
        w214v::startVoice();
        w214v::command5f();
        w214v::voiceAngle();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW214Sound);
}
GA2_END_DISC_NS
