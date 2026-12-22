// t200 tests of the calls that reach the IOP, the IPU or the sound driver (C06700, C04423, C05906, C05903, C05449,
// C05326). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        uint64_t sx200(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        void readOnly200()
        {
#ifdef runNative
            // origcheck.py supplies the game's read-only data to the original: both runs of a comparison need it
            ::origcheck::readOnlyData();
#endif
        }

        // The sound command queue and its RPC client, idle.
        void seedSound200(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
        }

        std::vector<uint8_t> image200()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        bool sameImage200(const std::vector<uint8_t> &got, const std::vector<uint8_t> &want, int line)
        {
            if (got == want)
                return true;
            size_t i = 0;
            while (got[i] == want[i])
                ++i;
            std::fprintf(stderr, "t200 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], want[i]);
            return false;
        }

        // ------------------------------------------------------------------------------------------------ C06700
#if GA2_DISC_IS(ZETTAI)
        struct Volume
        {
            uint32_t flags, ready, deferred, separate;
            int32_t first, second;
            float time;
        };

        std::vector<uint8_t> runVolume(const Volume &c, bool model)
        {
            constexpr uint32_t kSound = 0x00a00000u, kF = 0x7878u;
            World world;
            seedSound200(world);
            std::memset(mem(kSound), 0, 0x10000u);
            for (uint32_t i = 0; i < 0x80u; i += 4u)
                put32(kSound + kF - 0x64u + i, 0x70000000u + i);
            put32(kSound, c.separate);
            put32(kSound + kF, c.flags);
            put32(kSound + kF - 0x38u, c.ready);
            put32(kSound + kF - 0x14u, c.deferred);
            put32(kSound + kF - 0x60u, 3u);
            put32(kSound + kF - 0x48u, 0x10005u);
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                readOnly200();
                if (!model)
                {
                    ctx.f[12] = c.time;
                    (void)enter<&Common_FadeBgmVolumePair_C06700>(kAddr_Common_FadeBgmVolumePair_C06700, ctx, rt,
                                                                  {kSound, sx200(static_cast<uint32_t>(c.first)),
                                                                   sx200(static_cast<uint32_t>(c.second))});
                    return;
                }
                set(ctx, 29u, kSp);
                ::ga2::g_env.ctx = &ctx;
                const uint32_t f = kSound + kF;
                const float time = c.time < 0.0f ? 0.0f : c.time;
                const uint32_t bits = floatBitsOf(time), a = static_cast<uint32_t>(c.first),
                               b = static_cast<uint32_t>(c.second);
                if ((c.flags & 1u) != 0u)
                {
                    if (static_cast<int32_t>(c.deferred) >= 0)
                    {
                        put32(f - 4u, bits);
                        put32(f - 0x10u, a);
                        put32(f - 0xcu, b);
                    }
                    return;
                }
                if (static_cast<int32_t>(c.ready) < 0)
                    return;
                if (time > 0.0f)
                {
                    put32(f, c.flags | 2u);
                    put32(f - 0x28u, get32(f - 0x30u));
                    put32(f - 0x24u, get32(f - 0x2cu));
                    put32(f - 0x20u, a);
                    put32(f - 0x1cu, b);
                    put32(f + 4u, 0u);
                    put32(f + 8u, bits);
                    return;
                }
                for (const uint32_t at : {f - 0x30u, f - 0x28u, f - 0x20u})
                    put32(at, a);
                for (const uint32_t at : {f - 0x2cu, f - 0x24u, f - 0x1cu})
                    put32(at, b);
                put32(f, 0u);
                put32(f + 4u, 0u);
                put32(f + 8u, 0u);
                if (c.separate != 0u)
                {
                    (void)Game_SoundSetVoicePair_C04228(3u, static_cast<int16_t>(a), 0);
                    (void)Game_SoundSetVoicePair_C04228(0x10005u, 0, static_cast<int16_t>(b));
                }
                else
                {
                    (void)Game_SoundSetVoicePair_C04228(3u, static_cast<int16_t>(c.first / 2), 0);
                    (void)Game_SoundSetVoicePair_C04228(0x10005u, static_cast<int16_t>(c.second / 2), 0);
                }
            });
            return image200();
        }

        void volumeCases200()
        {
            const Volume cases[] = {
                {0x11u, 0u, 0u, 0u, 100, -201, 2.0f},
                {0x11u, 0u, 0x7fffffffu, 0u, 100, -201, -3.0f}, // a negative time is kept as 0
                {0x11u, 0u, 0x80000000u, 0u, 100, -201, 2.0f},  // deferred changes off
                {0x10u, 0x80000000u, 0u, 0u, 100, -201, 2.0f},  // no voices
                {0x10u, 1u, 0x80000000u, 0u, 100, -201, 0.5f},
                {0x14u, 0u, 0u, 1u, 0x1234, 0x2345, 0.001f},
                {0x14u, 0u, 0u, 1u, 0x1234, -0x2345, 0.0f},
                {0x14u, 0u, 0u, 0x80000000u, 7, -7, -1.0f},
                {0x14u, 0u, 0u, 0u, 101, -201, 0.0f}, // halves round towards 0
                {0x16u, 0u, 0u, 0u, -101, 0x1234, -0.5f},
            };
            for (const Volume &c : cases)
                GA2T_CHECK(sameImage200(runVolume(c, false), runVolume(c, true), __LINE__));
        }
#endif

        // ------------------------------------------------------------------------------------------------ C04423
        constexpr uint32_t kEntries200 = 0x00a20000u;

        struct Close
        {
            uint64_t handle;
            uint32_t mode, open, entryHandle;
            uint32_t newHandle; // expected; entryHandle = untouched
            int32_t result;
        };

        struct CloseRun
        {
            std::vector<uint8_t> image;
            std::string text;
            int32_t result = 1234;
        };

        CloseRun runClose(const Close &c, bool model)
        {
            World world;
            seedSound200(world);
            t185test::seedStdout();
            // the formats the closing and its assertion print with
            putText(kData_Str_MsErrorFormat_t200, "E%x;");
            putText(kData_Str_MsNoHandle_t200, "N%x;");
            putText(kData_Str_MsNotOpened_t200, "O%x;");
            putText(kData_Str_MsAssertFormat_t200, "A%x;");
            const uint32_t state = kData_MsState_t200;
            std::memset(mem(state), 0, 0x200u);
            std::memset(mem(kEntries200), 0, 0x400u);
            put32(state + 0x1a8u, kEntries200);
            put32(state + 0x1acu, 3u);
            put32(state + 0x1b4u, 5u);
            put32(state + 0x1ccu, c.open);
            const uint32_t entry = kEntries200 + (static_cast<uint32_t>(c.handle) & 0xffffu) * 0xb8u;
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kEntries200 + i * 0xb8u + 0x80u, c.mode);
                put32(kEntries200 + i * 0xb8u + 0x84u, c.entryHandle);
            }
            CloseRun out;
            const bool known = c.result >= -1;
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                readOnly200();
                if (!model)
                {
                    out.result = static_cast<int32_t>(
                        enter<&AxlMsFileClose>(kAddr_AxlMsFileClose, ctx, rt, {c.handle}));
                    return;
                }
                set(ctx, 29u, kSp);
                ::ga2::g_env.ctx = &ctx;
                const uint32_t index = static_cast<uint32_t>(c.handle) & 0xffffu;
                const bool found = index < 3u && sx200(c.entryHandle) == c.handle;
                if (!found || c.mode == 0u || c.mode > 4u)
                    return;
                if (c.mode == 3u)
                    (void)Game_SoundCommand20_C04316((c.entryHandle & 0xffffu) | 0x10000000u);
                if (c.mode == 4u)
                    (void)Game_SoundAbortFileRead_C04441(c.handle);
                if (c.mode == 2u)
                {
                    if (c.open != index)
                        trap::assertionFailed({kData_Str_MsAssertFormat_t200, kData_Str_MsAssertFile_t200, 0x614u,
                                                      kData_Str_MsCloseName_t200, kData_Str_MsCloseExpr_t200},
                                                     kAddr_AxlMsFileClose + 0x10cu);
                    put32(state + 0x1ccu, 0xffffffffu);
                }
                put32(entry + 0x80u, 0u);
                put32(entry + 0x84u, c.newHandle);
                out.result = c.result;
            });
            (void)known;
            out.image = image200();
            out.text = t185test::printed();
            return out;
        }

        void closeCases200()
        {
            const Close cases[] = {
                {0x00050001u, 1u, 9u, 0x00050001u, 0x00060001u, 1},
                {0xffff0002u + 0xffffffff00000000ull, 1u, 9u, 0xffff0002u, 0x00010002u, 1},
                {0x00050000u, 2u, 0u, 0x00050000u, 0x00060000u, 1},
                {0x00050001u, 2u, 2u, 0x00050001u, 0x00060001u, 1}, // another entry is open: the assertion
                {0x00050002u, 3u, 9u, 0x00050002u, 0x00060002u, 1},
                {0xfffe0002u + 0xffffffff00000000ull, 3u, 9u, 0xfffe0002u, 0xffff0002u, 1},
                {0x00050001u, 4u, 9u, 0x00050001u, 0x00060001u, 0},
                {0x00050001u, 0u, 9u, 0x00050001u, 0x00050001u, 0},       // no known state
                {0x00050001u, 5u, 9u, 0x00050001u, 0x00050001u, 0},
                {0x00050001u, 1u, 9u, 0x00040001u, 0x00040001u, 0},       // stale generation
                {0x00050003u, 1u, 9u, 0x00050003u, 0x00050003u, 0},       // index not below the count
                {0x80050001u, 1u, 9u, 0x80050001u, 0x80050001u, 0},       // the entry word is sign-extended
                {0x100050001ull, 1u, 9u, 0x00050001u, 0x00050001u, 0},    // all 64 bits of the handle count
            };
            for (const Close &c : cases)
            {
                const CloseRun got = runClose(c, false), want = runClose(c, true);
                const uint32_t index = static_cast<uint32_t>(c.handle) & 0xffffu;
                const bool found = index < 3u && sx200(c.entryHandle) == c.handle;
                const bool asserts = found && c.mode == 2u && c.open != index;
                GA2T_CHECK(got.result == c.result);
                if (found && c.mode >= 1u && c.mode <= 4u)
                {
                    GA2T_CHECK(sameImage200(got.image, want.image, __LINE__));
                }
                char expected[64] = "";
                if (!found || c.mode == 0u || c.mode > 4u)
                    std::snprintf(expected, sizeof expected, "E%x;%c%x;", kData_Str_MsCloseName_t200, found ? 'O' : 'N',
                                  static_cast<uint32_t>(c.handle));
                else if (asserts)
                    std::snprintf(expected, sizeof expected, "A%x;", kData_Str_MsAssertFile_t200);
                if (got.text != expected)
                    std::fprintf(stderr, "t200 close handle %llx mode %u: \"%s\" want \"%s\"\n",
                                 static_cast<unsigned long long>(c.handle), c.mode, got.text.c_str(), expected);
                GA2T_CHECK(got.text == expected);
            }
        }

        // ------------------------------------------------------------------------------------------ C05906, C05903
        constexpr uint32_t kName200 = 0x00620000u, kData200 = 0x00621000u;

        // Like served(), with the waiter's context handed to the reply so it can make kernel calls.
        int served200(World &world, uint32_t client, const Body &body,
                      const std::function<void(int, PS2Runtime &)> &reply)
        {
            int turns = 0;
            world.run(
                body,
                [&](R5900Context &, PS2Runtime &rt) {
                    while (turns < 8)
                    {
                        const int id = static_cast<int32_t>(get32(client + 8u));
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        reply(turns++, rt);
                        rt.eeScheduler().signalSemaphore(id, false);
                        rt.eeScheduler().transferIfRequested(false);
                    }
                },
                2);
            return turns;
        }

        struct FileSeed
        {
            int fsSema = 0, iobSema = 0, queueSema = 0;
        };
        FileSeed seedFiles(World &world)
        {
            FileSeed s;
            seedPrinter(world.runtime);
            seedPackets(8u);
            seedClient(kData_Sif_ClientFs_t200);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            s.fsSema = world.semaphore(1);
            s.iobSema = world.semaphore(1);
            s.queueSema = world.semaphore(1);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(s.fsSema));
            put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(s.iobSema));
            put32(kData_Word_2d25cc_t106, static_cast<uint32_t>(s.queueSema));
            put32(kData_Word_FsInitDone_t200, 1u);
            std::memset(mem(kData_Buf_FsSend_t200), 0xee, 0x500u);
            put32(kData_Buf_FsReceive_t200, 0x12345678u);
            return s;
        }

        void callCodeCases200()
        {
            struct Case
            {
                uint32_t length, function, accepted;
                bool packets;
            };
            const Case cases[] = {{0u, 6u, 1u, true},     {1u, 7u, 1u, true},     {20u, 17u, 0u, true},
                                  {0x3feu, 8u, 1u, true}, {0x3ffu, 9u, 1u, true}, {0x400u, 9u, 1u, true},
                                  {0x500u, 9u, 1u, true}};
            for (const Case &c : cases)
            {
                World world;
                const FileSeed seeds = seedFiles(world);
                std::string name;
                for (uint32_t i = 0; i < c.length; ++i)
                    name.push_back(static_cast<char>('a' + i % 23u));
                std::memset(mem(kName200), 0x77, 0x600u);
                std::memcpy(mem(kName200), name.c_str(), name.size() + 1u);
                const uint32_t copied = c.length < 0x400u ? c.length : 0x3ffu;
                const uint32_t send = kData_Buf_FsSend_t200;
                int32_t result = 1234;
                int own = 0;
                const int turns = served200(
                    world, kData_Sif_ClientFs_t200,
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&_sceCallCode>(kAddr__sceCallCode, ctx, rt, {kName200, c.function}));
                    },
                    [&](int, PS2Runtime &rt) {
                        const uint32_t packet = get32(kData_Sif_ClientFs_t200);
                        GA2T_CHECK(get32(packet + 0x20u) == c.function && get32(packet + 0x24u) == copied + 0xdu);
                        GA2T_CHECK(get32(packet + 0x28u) == kData_Buf_FsReceive_t200 && get32(packet + 0x2cu) == 4u);
                        own = static_cast<int32_t>(get32(send));
                        GA2T_CHECK(rt.eeScheduler().semaphore(own) != nullptr && get32(send + 8u) == 4u);
                        for (uint32_t i = 0; i < copied; ++i)
                            GA2T_CHECK(byteAt(send + 0xcu + i) == static_cast<uint32_t>('a' + i % 23u));
                        GA2T_CHECK(byteAt(send + 0xcu + copied) == 0u);
                        GA2T_CHECK(byteAt(send + 0xcu + copied + 1u) == 0xeeu);
                        put32(kData_Buf_FsReceive_t200, c.accepted);
                        put32(get32(send + 4u), 0x55667788u);
                        rt.eeScheduler().signalSemaphore(own, false);
                        freePackets();
                    });
                GA2T_CHECK(turns == 1);
                GA2T_CHECK(result == (c.accepted != 0u ? 0x55667788 : -11));
                GA2T_CHECK(world.count(seeds.fsSema) == 1);
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(own) == nullptr); // deleted
            }
        }

        struct Write
        {
            uint64_t fd;
            uint32_t init, flags, offset;
            int64_t size;
            uint32_t accepted;
            int freeSlot; // for a no-wait call: the pending table's first free slot, -1 none
            int32_t result;
        };

        void writeCases200()
        {
            const Write cases[] = {
                {2u, 0u, 1u, 0u, 16, 1u, -1, -9},
                {0x20u, 1u, 1u, 0u, 16, 1u, -1, -9},
                {2u, 1u, 0u, 0u, 16, 1u, -1, -9},
                {2u, 1u, 1u, 0u, 0x40, 1u, -1, 0x55667788},
                {3u, 1u, 0x20000001u, 1u, 0x40, 1u, -1, 0x55667788},
                {3u, 1u, 1u, 15u, 0x40, 0u, -1, -11},
                {4u, 1u, 1u, 3u, 5, 1u, -1, 0x55667788},  // shorter than the run to the boundary
                {4u, 1u, 1u, 3u, 13, 1u, -1, 0x55667788}, // exactly that run
                {4u, 1u, 1u, 3u, 0, 1u, -1, 0x55667788},
                {4u, 1u, 1u, 3u, -4, 1u, -1, 0x55667788},
                {5u, 1u, 0x8001u, 2u, 0x40, 1u, 0, 0},
                {5u, 1u, 0x8001u, 2u, 0x40, 1u, 1, 0},
                {5u, 1u, 0x8001u, 0u, 0x40, 1u, 31, 0},
                {5u, 1u, 0x8001u, 9u, 0x40, 1u, -1, 0},
                {5u, 1u, 0x8001u, 0u, 0x40, 0u, 0, -11},
            };
            for (const Write &c : cases)
            {
                World world;
                const FileSeed seeds = seedFiles(world);
                put32(kData_Word_FsInitDone_t200, c.init);
                const uint32_t entry = kData_Table_FsIob_t200 + (static_cast<uint32_t>(c.fd) << 4);
                if (c.fd < 0x20u)
                {
                    put32(entry, 0x41u);
                    put32(entry + 4u, c.flags);
                }
                const uint32_t table = kData_Table_WriteSema_t200;
                for (int i = 0; i < 32; ++i)
                    put32(table + 4u * static_cast<uint32_t>(i), i == c.freeSlot ? 0xffffffffu : 0x1000u + i);
                for (uint32_t i = 0; i < 0x80u; ++i)
                    putByte(kData200 + i, i + 1u);
                const uint32_t buffer = kData200 + c.offset;
                const uint32_t send = kData_Buf_FsSend_t200;
                const bool noWait = (c.flags & 0x8000u) != 0u;
                const int64_t toBoundary = (buffer & 0xfu) != 0u ? 16 - static_cast<int64_t>(buffer & 0xfu) : 0;
                const int64_t head = c.size < toBoundary ? c.size : toBoundary;
                int32_t result = 1234;
                int own = 0;
                const int turns = served200(
                    world, kData_Sif_ClientFs_t200,
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&sceWrite>(kAddr_sceWrite, ctx, rt,
                                                                       {c.fd, buffer, static_cast<uint64_t>(c.size)}));
                    },
                    [&](int, PS2Runtime &rt) {
                        const uint32_t packet = get32(kData_Sif_ClientFs_t200);
                        GA2T_CHECK(get32(packet + 0x20u) == 3u && get32(packet + 0x24u) == 0x30u);
                        GA2T_CHECK(get32(packet + 0x28u) == kData_Buf_FsReceive_t200 && get32(packet + 0x2cu) == 4u);
                        const int32_t first = static_cast<int32_t>(get32(send));
                        own = noWait && c.freeSlot >= 0 ? -first : first;
                        GA2T_CHECK(rt.eeScheduler().semaphore(own) != nullptr);
                        if (noWait && c.freeSlot >= 0)
                            GA2T_CHECK(get32(table + 4u * static_cast<uint32_t>(c.freeSlot)) == static_cast<uint32_t>(own));
                        GA2T_CHECK(get32(send + 8u) == 4u && get32(send + 0xcu) == 0x41u);
                        GA2T_CHECK(get32(send + 0x10u) == buffer &&
                                   get32(send + 0x14u) == static_cast<uint32_t>(c.size));
                        GA2T_CHECK(get32(send + 0x18u) == static_cast<uint32_t>(head));
                        GA2T_CHECK(get32(send + 0x2cu) == static_cast<uint32_t>(c.fd));
                        for (int64_t i = 0; i < 16; ++i)
                        {
                            const uint32_t want = i < head ? byteAt(buffer + static_cast<uint32_t>(i)) : 0xeeu;
                            GA2T_CHECK(byteAt(send + 0x1cu + static_cast<uint32_t>(i)) == want);
                        }
                        put32(kData_Buf_FsReceive_t200, c.accepted);
                        put32(get32(send + 4u), 0x55667788u);
                        if (!noWait)
                            rt.eeScheduler().signalSemaphore(own, false);
                        freePackets();
                    });
                const bool refused = c.result == -9;
                GA2T_CHECK(turns == (refused ? 0 : 1));
                GA2T_CHECK(result == c.result);
                GA2T_CHECK(world.count(seeds.fsSema) == 1 && world.count(seeds.queueSema) == 1 &&
                           world.count(seeds.iobSema) == 1);
                if (refused)
                {
                    GA2T_CHECK(get32(send + 0xcu) == 0xeeeeeeeeu);
                }
                else
                {
                    GA2T_CHECK(world.runtime.eeScheduler().semaphore(own) == nullptr); // deleted
                }
                if (noWait && c.freeSlot < 0)
                {
                    for (int i = 0; i < 32; ++i)
                        GA2T_CHECK(get32(table + 4u * static_cast<uint32_t>(i)) == 0x1000u + i);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C05449
        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u, kRecords1 = 0x00627000u,
                           kServe200 = 0x00628000u, kBytes200 = 0x00629000u;
        constexpr uint32_t kCallback200 = 0x002bfd00u, kLoaded200 = 0x002bfd40u;

        std::function<void()> g_busyEnd200;
        decltype(::ga2::abi::g_checkpointService) g_realService200 = nullptr;
        int g_rounds200 = 0;
        bool service200(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_busyEnd200)
            {
                ++g_rounds200;
                g_busyEnd200();
                runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
            }
#ifdef runNative
            if (std::getenv("ORIGCHECK_NATIVE") == nullptr && ctx && runtime.hasFunction(ctx->pc))
                return g_realService200(runtime, ctx);
#else
            (void)runtime;
            (void)ctx;
#endif
            return true;
        }
        void onBusyWait200(PS2Runtime &runtime, std::function<void()> action)
        {
            g_rounds200 = 0;
            g_busyEnd200 = std::move(action);
            if (::ga2::abi::g_checkpointService != &service200)
            {
                g_realService200 = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &service200;
            }
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
        }

        void seedScream200(uint32_t index, uint32_t count, uint32_t free, uint32_t hold, bool quiet)
        {
            t185test::seedStdout();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, index);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kSend1), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            std::memset(mem(kRecords1), 0xcc, 0x1100u);
            put32(index == 0u ? kSend0 : kSend1, count);
            put32(index == 0u ? kSend1 : kSend0, 0u);
            put32(kData_Word_ScreamFree_t200, free);
            put32(kData_Word_ScreamFree_t200 + 4u, free);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, hold);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, quiet ? 1u : 0u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            putText(kData_Str_ScreamBusy_t200, "BUSY\n");
            putText(kData_Str_ScreamWaiting_t200, "W %d %d\n");
            putText(kData_Str_ScreamWaited_t200, "D %d\n");
            for (uint32_t i = 0; i < 0x40u; ++i)
                putByte(kBytes200 + i, 0x80u + i);
        }

        void screamDirectCases200()
        {
            enum class Path
            {
                Free,
                NoPacket,
                BusyQuiet,
                BusyPrints
            };
            for (const Path path : {Path::Free, Path::NoPacket, Path::BusyQuiet, Path::BusyPrints})
            {
                const bool busy = path == Path::BusyQuiet || path == Path::BusyPrints;
                const uint32_t client = kData_Sif_ClientScream_t200;
                World world;
                seedScream200(0u, 3u, 0x800u, 0u, path == Path::BusyQuiet);
                if (path == Path::NoPacket)
                    seedPackets(0u);
                if (busy)
                {
                    put32(client, kServe200);
                    put32(client + 4u, 0x55u);
                    put32(kServe200 + 0x18u, 0x55u);
                    put32(kServe200 + 0x10u, 1u);
                }
                put32(kData_Buf_ScreamReceive_t200, 0x99999999u);
                put32(kData_Buf_ScreamReceive_t200 + 8u, 0x99999999u);
                int32_t result = 1234;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    if (busy)
                        onBusyWait200(rt, [&] { put32(kServe200 + 0x10u, 0u); });
                    result = static_cast<int32_t>(enter<&Sce_ScreamSendCommand_C05449>(
                        kAddr_Sce_ScreamSendCommand_C05449, c, rt, {0x1234567u, 0u, kBytes200, 0u, 0x55u}));
                });
                g_busyEnd200 = nullptr;
                const std::string text = t185test::printed();
                GA2T_CHECK(result == (path == Path::NoPacket ? -1 : 0));
                bool textRight = text == (path == Path::BusyPrints ? "BUSY\n" : "");
#ifdef runNative
                // the recompiled loop reaches a served checkpoint only after several rounds, each of which prints
                if (path == Path::BusyPrints && std::getenv("ORIGCHECK_NATIVE") == nullptr)
                {
                    textRight = text.size() >= 5u;
                    for (size_t i = 0; textRight && i < text.size(); ++i)
                        textRight = text[i] == "BUSY\n"[i % 5u];
                }
#endif
                GA2T_CHECK(textRight);
                GA2T_CHECK(get32(kData_Word_ScreamPending_t200) == kData_Buf_ScreamReceive_t200);
                GA2T_CHECK(get32(kData_Buf_ScreamReceive_t200) == 0u && get32(kData_Buf_ScreamReceive_t200 + 8u) == 0u);
                GA2T_CHECK(get32(kSend0) == 3u && get32(kData_Word_ScreamFree_t200) == 0x800u);
                if (path != Path::NoPacket)
                {
                    GA2T_CHECK(get32(kPackets + 0x20u) == 0x1234567u && get32(kPackets + 0x24u) == 0u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == kData_Buf_ScreamReceive_t200 &&
                               get32(kPackets + 0x2cu) == 0xcu);
                }
            }
        }

        struct Queue
        {
            uint32_t index, count, free, hold, pending;
            int64_t size;
            uint32_t callback;
            uint32_t need; // expected
        };

        void checkQueued(const Queue &c, uint32_t command, uint64_t data, uint32_t freeBefore, uint32_t countBefore)
        {
            const uint32_t send = c.index == 0u ? kSend0 : kSend1, records = c.index == 0u ? kRecords0 : kRecords1;
            const uint32_t at = send + 0x1000u - freeBefore;
            GA2T_CHECK(half(at) == (command & 0xffffu) && half(at + 2u) == (static_cast<uint32_t>(c.size) & 0xffffu));
            const int64_t copied = c.size > 0 ? c.size : 0;
            for (int64_t i = 0; i < copied; ++i)
                GA2T_CHECK(byteAt(at + 4u + static_cast<uint32_t>(i)) == 0x80u + i);
            GA2T_CHECK(byteAt(at + 4u + static_cast<uint32_t>(copied)) == 0xccu);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200 + 4u * c.index) == freeBefore - c.need);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200 + 4u * (c.index ^ 1u)) == c.free);
            const uint32_t record = records + (countBefore << 4);
            GA2T_CHECK(get32(record) == c.callback && get64(record + 8u) == data);
            GA2T_CHECK(get32(record + 4u) == 0xccccccccu);
            GA2T_CHECK(get32(send) == countBefore + 1u);
        }

        void screamQueueCases200()
        {
            const Queue cases[] = {
                {0u, 2u, 0x800u, 1u, 0u, 0, kCallback200, 4u},
                {1u, 0u, 0x800u, 1u, 0u, 0, kCallback200, 4u},
                {0u, 1u, 0xff0u, 1u, 0u, 1, 0u, 8u},
                {0u, 1u, 0xff0u, 1u, 0u, 2, 0u, 8u},
                {0u, 1u, 0xff0u, 1u, 0u, 3, 0u, 8u},
                {0u, 1u, 0xff0u, 1u, 0u, 4, 0u, 8u},
                {0u, 1u, 0xff0u, 1u, 0u, 5, 0u, 12u},
                {1u, 7u, 0x400u, 1u, 0u, 8, kCallback200, 12u},
                {1u, 7u, 24u, 1u, 0u, 17, kCallback200, 24u}, // exactly the room left
                {0u, 1u, 0x800u, 1u, 0u, -1, 0u, 4u},
                {0u, 1u, 0x800u, 1u, 0u, -6, 0u, 4u},
                {0u, 1u, 0x800u, 1u, 0u, -8, 0u, static_cast<uint32_t>(-4)},
                // queued because something is pending, although there is no data and no callback
                {0u, 1u, 0x800u, 0u, 1u, 0, 0u, 4u},
            };
            for (const Queue &c : cases)
            {
                const uint64_t data = 0x123456789abcdef0ull;
                World world;
                seedScream200(c.index, c.count, c.free, c.hold, false);
                if (c.pending != 0u)
                { // an RPC still runs: nothing is polled or sent
                    put32(kData_Word_ScreamPending_t200, kBytes200 + 0x100u);
                    put32(kData_Sif_ClientData_t159, kServe200);
                    put32(kData_Sif_ClientData_t159 + 4u, 0x55u);
                    put32(kServe200 + 0x18u, 0x55u);
                    put32(kServe200 + 0x10u, 1u);
                }
                int32_t result = 1234;
                onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&Sce_ScreamSendCommand_C05449>(
                        kAddr_Sce_ScreamSendCommand_C05449, ctx, rt,
                        {0x89abcdefu, static_cast<uint64_t>(c.size), kBytes200, c.callback, data}));
                });
                GA2T_CHECK(result == (c.pending != 0u ? 1 : 0));
                GA2T_CHECK(t185test::printed().empty());
                GA2T_CHECK(get32(kData_Word_ScreamHold_t200) == c.hold);
                checkQueued(c, 0x89abcdefu, data, c.free, c.count);
                GA2T_CHECK(get32(kPackets + 0x20u) == 0u); // no RPC
            }
        }

        // a finished load whose callback makes room, during the first turn's poll
        std::function<void()> g_loaded200;
        void loaded200(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_loaded200();
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void screamWaitCases200()
        {
            struct Case
            {
                uint32_t count, free; // of the current buffer at the start
                uint32_t hold;
                bool quiet;
                int rounds; // served checkpoints until there is room; 0: a load callback makes it in the first poll
            };
            const Case cases[] = {{0x100u, 0x800u, 1u, false, 1}, {0x100u, 0x800u, 1u, false, 2},
                                  {0x100u, 0x800u, 0u, false, 3}, {3u, 4u, 1u, false, 2},
                                  {3u, 4u, 1u, true, 2},          {0x100u, 0x800u, 1u, true, 2},
                                  {0x100u, 0x800u, 1u, false, 0}, {3u, 4u, 0u, false, 0}};
            for (const Case &c : cases)
            {
                World world;
                seedScream200(0u, c.count, c.free, c.hold, c.quiet);
                // nothing is sent when the hold is restored or absent: the other buffer is empty and an RPC is pending
                put32(kData_Word_ScreamPending_t200, kBytes200 + 0x100u);
                put32(kData_Sif_ClientData_t159, kServe200);
                put32(kData_Sif_ClientData_t159 + 4u, 0x55u);
                put32(kServe200 + 0x18u, 0x55u);
                put32(kServe200 + 0x10u, 1u);
                const bool byCount = c.count == 0x100u;
                uint32_t countBefore = byCount ? 2u : c.count;
                const uint32_t freeAfter = byCount ? c.free : 0x600u;
                int32_t result = 1234;
                const auto makeRoom = [&] {
                    if (byCount)
                        put32(kSend0, countBefore);
                    else
                        put32(kData_Word_ScreamFree_t200, freeAfter);
                };
                if (c.rounds == 0)
                {
                    g_loaded200 = makeRoom;
                    GA2T_CHECK(world.runtime.registerFunction(kLoaded200, &loaded200));
                    put32(kData_Word_ScreamLoadPending_t190, 1u);
                    put32(kData_Word_ScreamLoadResult_t190, 7u);
                    put32(kData_Ptr_ScreamLoadCallback_t190, kLoaded200);
                }
                onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    if (c.rounds != 0)
                        onBusyWait200(rt, [&] {
                            if (g_rounds200 == c.rounds)
                                makeRoom();
                        });
                    result = static_cast<int32_t>(enter<&Sce_ScreamSendCommand_C05449>(
                        kAddr_Sce_ScreamSendCommand_C05449, ctx, rt, {7u, 8u, kBytes200, kCallback200, 0x55u}));
                });
                g_busyEnd200 = nullptr;
                const std::string text = t185test::printed();
                GA2T_CHECK(result == 1);
                GA2T_CHECK(get32(kData_Word_ScreamHold_t200) == c.hold);
                const Queue queued{0u, countBefore, byCount ? c.free : freeAfter, c.hold, 1u, 8, kCallback200, 12u};
                const uint32_t send = kSend0, at = send + 0x1000u - queued.free;
                GA2T_CHECK(half(at) == 7u && half(at + 2u) == 8u && byteAt(at + 4u) == 0x80u && byteAt(at + 11u) == 0x87u);
                GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == queued.free - 12u);
                GA2T_CHECK(get32(kRecords0 + (countBefore << 4)) == kCallback200);
                GA2T_CHECK(get32(send) == countBefore + 1u);
                char waiting[32], waited[32];
                // printed in the second turn: with room made after the first it shows the word as it is by then
                std::snprintf(waiting, sizeof waiting, "W 0 %d\n",
                              static_cast<int>(byCount && c.rounds == 1 ? countBefore : c.count));
                // the room is seen by the test after the turn that follows the checkpoint
                std::snprintf(waited, sizeof waited, "D %d\n", c.rounds + 1);
                std::string want;
                if (!c.quiet)
                {
                    if (c.rounds >= 1)
                        want += waiting;
                    want += waited;
                }
#ifdef runNative
                if (std::getenv("ORIGCHECK_NATIVE") == nullptr)
                {
                    // the recompiled loop takes more rounds per served checkpoint: the turn count differs
                    GA2T_CHECK(c.quiet ? text.empty() : text.find("D ") != std::string::npos);
                    continue;
                }
#endif
                if (text != want)
                    std::fprintf(stderr, "t200 wait: got \"%s\" want \"%s\"\n", text.c_str(), want.c_str());
                GA2T_CHECK(text == want);
            }
        }

        // ------------------------------------------------------------------------------------------------ C05326
        constexpr uint32_t kCtrl200 = 0x10002010u, kCmd200 = 0x10002000u, kBp200 = 0x10002020u;
        constexpr uint32_t kDec200 = 0x00641000u;
        constexpr uint32_t kHandlers200 = 0x002b0000u;

        std::vector<std::pair<uint32_t, uint32_t>> g_handled200;
        template <uint32_t N>
        void handler200(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_handled200.push_back({N, static_cast<uint32_t>(get(*ctx, 4u))});
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        template <uint32_t... N>
        void registerHandlers200(PS2Runtime &runtime, std::integer_sequence<uint32_t, N...>)
        {
            (runtime.registerFunction(kHandlers200 + 0x40u * N, &handler200<N>), ...);
        }

        Effect wide200(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        // origcheck's run of the recompiled original: its indirect calls run the handler and are not effects
        bool original200()
        {
#ifdef runNative
            return std::getenv("ORIGCHECK_NATIVE") == nullptr;
#else
            return false;
#endif
        }
        // the call of a handler through the table: replay does not run it, the script holds the boundary
        Effect handled200(uint32_t identifier)
        {
            Effect e;
            e.kind = Effect::Call;
            e.addr = kHandlers200 + 0x40u * identifier;
            e.name = "indirect call";
            e.args.resize(24u);
            e.args[0] = kDec200;
            return e;
        }
        // byte alignment on a byte boundary: only two loads
        void aligned200(std::vector<Effect> &script) { append(script, {L(kCtrl200, 0u), L(kBp200, 0u)}); }
        // a flush of `bits` bits that leaves `next` in the bit buffer
        void flush200(std::vector<Effect> &script, uint32_t bits, uint32_t next)
        {
            append(script, {L(kCtrl200, 0u), S(kCmd200, 0x40000000u | bits), wide200(kCmd200, next)});
        }

        void extensionCases200()
        {
            struct Case
            {
                uint32_t word, ended;
                std::vector<Effect> script;
                uint32_t result;
                std::vector<uint32_t> handlers;
            };
            std::vector<Case> cases;
            {
                Case c{0x000001b3u, 0u, {}, 0x000001b3u, {}};
                aligned200(c.script);
                cases.push_back(c);
            }
            { // not at a start code: a byte is flushed until there is one
                Case c{0x12345678u, 0u, {}, 0x000001b8u, {}};
                aligned200(c.script);
                flush200(c.script, 8u, 0x23456789u);
                flush200(c.script, 8u, 0x000001b8u);
                cases.push_back(c);
            }
            { // the end flag stops the search; a word with bit 31 set comes back as it is
                Case c{0x92345678u, 1u, {}, 0x92345678u, {}};
                aligned200(c.script);
                cases.push_back(c);
            }
            { // user data is skipped
                Case c{0x000001b2u, 0u, {}, 0x000001b7u, {}};
                aligned200(c.script);
                flush200(c.script, 0x20u, 0x000001b7u);
                aligned200(c.script);
                cases.push_back(c);
            }
            for (const uint32_t identifier : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 15u})
            {
                Case c{0x000001b5u, 0u, {}, 0x000001b7u, {identifier > 10u ? 0u : identifier}};
                aligned200(c.script);
                flush200(c.script, 0x20u, (identifier << 28) | 0x123u);
                flush200(c.script, 4u, 0x000001b7u);
                if (!original200())
                    c.script.push_back(handled200(c.handlers[0]));
                aligned200(c.script);
                cases.push_back(c);
            }
            for (const Case &c : cases)
            {
                World world;
                registerHandlers200(world.runtime, std::make_integer_sequence<uint32_t, 11>{});
                g_handled200.clear();
                std::memset(mem(kDec200), 0, 0x1000u);
                put32(kDec200 + 0x848u, c.word);
                put32(kDec200 + 0x84cu, 0x20u);
                put32(kDec200 + 0x878u, c.ended);
                for (uint32_t i = 0; i < 11u; ++i)
                    put32(kData_Tab_MpegExtension_t200 + 4u * i, kHandlers200 + 0x40u * i);
                uint32_t result = 1234u;
                onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                    GA2T_CHECK(world.replay(c.script, [&] {
                        result = static_cast<uint32_t>(
                            enter<&_extensionAndUserData>(kAddr__extensionAndUserData, ctx, rt, {kDec200}));
                    }));
                });
                GA2T_CHECK(result == c.result);
                if (original200())
                {
                    GA2T_CHECK(g_handled200.size() == c.handlers.size());
                    for (size_t i = 0; i < c.handlers.size() && i < g_handled200.size(); ++i)
                        GA2T_CHECK(g_handled200[i].first == c.handlers[i] && g_handled200[i].second == kDec200);
                }
            }
        }
    }

    int runW200Sdk()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        volumeCases200();
#endif
        closeCases200();
        callCodeCases200();
        writeCases200();
        screamDirectCases200();
        screamQueueCases200();
        screamWaitCases200();
        extensionCases200();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW200Sdk);
}
GA2_END_DISC_NS
