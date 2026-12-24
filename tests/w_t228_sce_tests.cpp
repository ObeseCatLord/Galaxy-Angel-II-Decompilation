// t228: sceAddDrv (C05911), the sound request (C05384), the movie stream step (C05052) and the multistream start
// (C04436). The calls that reach the scheduler run on guest threads; expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t228.h"
#include "w_t157_support.h"
#include "w_t185_support.h"
#include "w_t207_support.h"
#include "w_t213_support.h"

#include <cstring>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228s2
    {
        using ::ga2::gptr;
        using namespace t207test;

        constexpr uint32_t kCallbackAt = 0x002bfd40u;

        // ------------------------------------------------------------------------------------------------- C05911
        void addDriverCases()
        {
            struct Case
            {
                uint32_t slots, reply;
                int32_t result, want;
            };
            for (const Case &k : {Case{0u, 1u, 5, -11}, Case{4u, 0u, 5, -11}, Case{4u, 1u, 5, 5}, Case{4u, 1u, -3, -3}})
            {
                const uint32_t client = kData_Sif_ClientFio_t228, packet = kData_Buf_AddDrvPacket_t228,
                               reply = kData_Buf_AddDrvReply_t228;
                World world;
                readOnly207();
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                seedClient(client);
                const int fio = world.semaphore(1);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                put32(kData_Word_FioInit_t228, 1u);
                putText(kData_Str_AddDrvSema_t228, "adddrv");
                int32_t got = 99;
                const auto body = [&](R5900Context &c, PS2Runtime &) {
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = sceAddDrv(0x00654320u);
                };
                if (k.slots != 0u)
                    (void)served(world, client, body, [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 0xfu && get32(kPackets + 0x24u) == 0x10u);
                        GA2T_CHECK(get32(kPackets + 0x28u) == reply && get32(kPackets + 0x2cu) == 4u);
                        GA2T_CHECK(get32(packet + 0xcu) == 0x00654320u && get32(packet + 8u) == 4u);
                        put32(reply, k.reply);
                        put32(get32(packet + 4u), static_cast<uint32_t>(k.result));
                        if (k.reply != 0u)
                            (void)world.runtime.eeScheduler().signalSemaphore(static_cast<int>(get32(packet)), false);
                    });
                else
                    onThread(world, body);
                GA2T_CHECK(got == k.want);
                GA2T_CHECK(world.count(fio) == 1);
                GA2T_CHECK(world.runtime.eeScheduler().semaphore(static_cast<int>(get32(packet))) == nullptr);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05384
        void requestCases()
        {
            struct Case
            {
                uint32_t busy, quiet;
            };
            for (const Case &k : {Case{1u, 7u}, Case{1u, 0u}, Case{0u, 0u}, Case{0u, 1u}})
            {
                const uint32_t client = kData_Sif_ClientScreamRequest_t228, send = kData_Buf_ScreamRequest_t228,
                               block = kData_Buf_ScreamRequestBlock_t228,
                               receive = kData_Buf_ScreamRequestReply_t228;
                const Seed207 seed = [&](World &world) {
                    t185test::seedStdout();
                    seedPrinter(world.runtime);
                    seedPackets(4u);
                    seedClient(client);
                    put32(kData_Word_ScreamRequestBusy_t228, k.busy);
                    put32(kData_Word_ScreamRequestQuiet_t228, k.quiet);
                    put32(kData_Word_ScreamRequestResult_t228, 0x1234u);
                    putText(kData_Str_ScreamRequestBusy_t228, "b%d,%d,%d|");
                };
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) -> uint64_t {
                        return static_cast<uint32_t>(Sce_ScreamSendRequest_C05384(11u, 22u, 33u, 0x100000044ull));
                    },
                    [&](R5900Context &, PS2Runtime &) -> uint64_t {
                        put32(kData_Word_ScreamRequestResult_t228, 0u);
                        if (k.busy != 0u)
                        {
                            if (k.quiet != 0u)
                                return k.quiet;
                            return static_cast<uint32_t>(Libc_printf(
                                gptr<const char>(kData_Str_ScreamRequestBusy_t228), uint64_t{22u}, uint64_t{33u},
                                uint64_t{0x100000044ull}, uint64_t{22u}, uint64_t{33u}, uint64_t{0x100000044ull},
                                uint64_t{11u}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f));
                        }
                        put32(send + 4u, 22u);
                        put32(block, 33u);
                        put64(block + 8u, 0x100000044ull);
                        put32(receive, 0xffffffffu);
                        put32(send, 11u);
                        GA2T_CHECK(sceSifCheckStatRpc(gptr<void>(client)) == 0);
                        put32(kData_Word_ScreamRequestBusy_t228, 1u);
                        return static_cast<uint32_t>(sceSifCallRpc(gptr<void>(client), 3u, 1u, uint64_t{send}, 8,
                                                                   uint64_t{receive}, 4, 0u, 0u));
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05052
        struct CallbackSeen
        {
            uint32_t calls = 0u, a0 = 0u, a1 = 0u;
        };
        CallbackSeen &callbackSeen()
        {
            static CallbackSeen seen;
            return seen;
        }
        void callbackHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            CallbackSeen &s = callbackSeen();
            ++s.calls;
            s.a0 = static_cast<uint32_t>(get(*ctx, 4u));
            s.a1 = static_cast<uint32_t>(get(*ctx, 5u));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void stepCases()
        {
            struct Case
            {
                uint32_t state, callback, steps, stepsAfter;
                int32_t result;
            };
            const Case cases[] = {{3u, kCallbackAt, 300u, 300u, 1}, {0u, 0u, 10u, 11u, 1},  {3u, 0u, 299u, 300u, 1},
                                  {3u, 0u, 300u, 301u, 0},          {2u, 0u, 400u, 401u, 0}, {1u, 0u, 300u, 301u, 0},
                                  {1u, kCallbackAt, 1000u, 1001u, 0}};
            for (const Case &k : cases)
            {
                const uint32_t base = kData_Obj_StreamState_t228, ring = base + 0xc0u;
                World world;
                readOnly207();
                seedPrinter(world.runtime);
                callbackSeen() = CallbackSeen{};
                (void)world.runtime.registerFunction(kCallbackAt, &callbackHandler);
                world.runtime.memory().writeIORegister(0x1000b400u, 0x100u); // the feed channel is busy
                std::memset(mem(base), 0, 0x200u);
                put32(base, k.state);
                put32(base + 0x1b0u, 9u);
                put32(ring + 0x40u, static_cast<uint32_t>(world.semaphore(1)));
                put32(kData_Word_StreamSteps_t228, k.steps);
                put32(kData_Ptr_StreamCallback_t228, k.callback);
                int32_t got = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = Sce_StreamStep_C05052();
                });
                GA2T_CHECK(got == k.result);
                GA2T_CHECK(get32(kData_Word_StreamSteps_t228) == k.stepsAfter);
                GA2T_CHECK(get32(base + 0x1b0u) == (k.result == 0 ? 0u : 9u));
                const bool called = k.result == 1 && k.callback != 0u;
                GA2T_CHECK(callbackSeen().calls == (called ? 1u : 0u));
                if (called)
                    GA2T_CHECK(callbackSeen().a0 == 2u && callbackSeen().a1 == 0u);
            }
        }

        // State 1 past the drive check: an empty stream, no sound stream. The mode word (ring +0x50) is checked also when
        // it is 2, which only leaves out the padding (beq over one call in the listing).
        void pumpCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRingAt = 0x88u, kDrive = 0x8cu, kDelay = 0x68u, kLatch = 0x90u;
#else
            constexpr uint32_t kRingAt = 0x84u, kDrive = 0x88u, kDelay = 0x64u, kLatch = 0x8cu;
#endif
            constexpr uint32_t kScratch = 0x00640000u;
            struct Case
            {
                uint32_t delay, mode, mpegWord, limit;
                uint32_t delayAfter, modeAfter, latched;
            };
            const Case cases[] = {{0u, 2u, 0u, 0u, 0u, 3u, 0u},          {0u, 2u, 1u, 0u, 0u, 2u, 0u},
                                  {1u, 2u, 0u, 0u, 0u, 3u, 0u},          {2u, 2u, 0u, 0u, 1u, 2u, 1u},
                                  {0xffffffffu, 2u, 0u, 0u, 0xffffffffu, 2u, 1u}, {0u, 2u, 0u, 5u, 0u, 2u, 0u}};
            for (const Case &k : cases)
            {
                const uint32_t base = kData_Obj_StreamState_t228, ring = base + 0xc0u;
                World world;
                readOnly207();
                seedPrinter(world.runtime);
                callbackSeen() = CallbackSeen{};
                (void)world.runtime.registerFunction(kCallbackAt, &callbackHandler);
                std::memset(mem(base), 0, 0x200u);
                std::memset(mem(kScratch), 0, 0x100u);
                put32(base, 1u);
                put32(base + 0x1b0u, 9u);
                put32(base + kRingAt, kScratch);
                put32(base + kDrive, 1u); // a file, not the drive
                put32(base + kDelay, k.delay);
                put32(base + kLatch, 0x1234u);
                put32(base + 0x194u, k.limit);
                put32(base + 0x110u, k.mode);
                put32(base + 0x48u, kScratch + 0x40u);
                put32(kScratch + 0x44u, k.mpegWord);
                put32(ring + 0x40u, static_cast<uint32_t>(world.semaphore(1)));
                put32(kData_Word_StreamSteps_t228, 7u);
                put32(kData_Ptr_StreamCallback_t228, kCallbackAt);
                int32_t got = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = Sce_StreamStep_C05052();
                });
                GA2T_CHECK(got == 1);
                GA2T_CHECK(callbackSeen().calls == 1u && callbackSeen().a0 == 2u && callbackSeen().a1 == 0u);
                GA2T_CHECK(get32(kData_Word_StreamSteps_t228) == 8u && get32(base + 0x1b0u) == 9u);
                GA2T_CHECK(get32(base + 0x198u) == 1u && get32(base + 0x1a8u) == 1u);
                GA2T_CHECK(get32(base + kDelay) == k.delayAfter);
                GA2T_CHECK(get32(base + 0x110u) == k.modeAfter);
                GA2T_CHECK(get32(base + 0x190u) == (k.latched != 0u ? 0x1234u : 0u));
                GA2T_CHECK(get32(base + 0x194u) == (k.latched != 0u ? 0x1234u : k.limit));
            }
        }
    }

    namespace w228s3
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kRecords = 0x00630000u;

        void seedSoundLock()
        {
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndChannelLimit_t194, 0x30u);
            put32(kData_Word_SndLimit_t193, 0x30u);
            for (uint32_t i = 0; i < 0x30u; ++i)
            {
                put32(kData_Arr_SndState_t193 + 4u * i, 1u);
                put32(kData_Arr_SndCapacity_t193 + 4u * i, 0x10000u);
            }
        }

        // ------------------------------------------------------------------------------------------------- C04436
        void multiStreamCases()
        {
            struct Case
            {
                int32_t count, free; // free: the index of the first free record, -1 when none
            };
            for (const Case &k : {Case{4, 0}, Case{4, 2}, Case{3, -1}, Case{0, -1}, Case{-2, -1}})
            {
                const uint32_t table = kData_Obj_MultiStream_t228,
                               record = kRecords + 0xb8u * static_cast<uint32_t>(k.free < 0 ? 0 : k.free);
                same(
                    [&] {
                        std::memset(mem(kRecords), 0x5a, 0x400u);
                        t157test::seedStdio();
                        seedSoundLock();
                        put32(table + 0x1a8u, kRecords);
                        put32(table + 0x1acu, static_cast<uint32_t>(k.count));
                        for (int32_t i = 0; i < 4; ++i)
                        {
                            const uint32_t at = kRecords + 0xb8u * static_cast<uint32_t>(i);
                            put32(at + 0x80u, k.free < 0 || i < k.free ? 2u : 0u);
                            put32(at + 0x84u, 0x00019abcu + static_cast<uint32_t>(i));
                        }
                        for (uint32_t i = 0; i < 12u; ++i)
                            *mem(kData_Str_MultiStreamTag_t228 + i) = static_cast<uint8_t>(0x41u + i);
                        std::memcpy(mem(kData_Str_MultiStreamName_t228), "ms", 3u);
                        std::memcpy(mem(kData_Str_MultiStreamNoRecord_t228), "n|", 3u);
                        std::memcpy(mem(kData_Str_MultiStreamLimit_t228), "l|", 3u);
                    },
                    [&](Env &env) {
                        const uint64_t result = invoke<&Sce_MultiStreamStartRequest_C04436>(
                            env, true, kAddr_Sce_MultiStreamStartRequest_C04436, 0x111u, 0x222u);
                        GA2T_CHECK(static_cast<uint32_t>(result) ==
                                   (k.free < 0 ? 0u : 0x00019abcu + static_cast<uint32_t>(k.free)));
                    },
                    [&] {
                        if (k.free < 0)
                        {
                            // the listing passes leftover registers on; the formats here use none of them
                            (void)Libc_printf(gptr<const char>(kData_Str_MultiStreamNoRecord_t228), 0u, 0u, 0u, 0u, 0u, 0u,
                                              0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                            (void)Libc_printf(gptr<const char>(kData_Str_MultiStreamLimit_t228), 0u, 0u, 0u, 0u, 0u, 0u,
                                              0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                            return;
                        }
                        const uint32_t id = 0x9abcu + static_cast<uint32_t>(k.free);
                        (void)Game_SoundCommand1E_C04247(uint64_t{id | 0x10000000u}, 0x111u, 0x222u, 1u, 0u);
                        std::memcpy(mem(record), mem(kData_Str_MultiStreamTag_t228), 12u);
                        put32(record + 0x90u, 1u);
                        put32(record + 0x88u, 0x111u);
                        put32(record + 0x8cu, 0x222u);
                        put32(record + 0x80u, 3u);
                        for (const uint32_t at : {0x94u, 0x98u, 0x9cu, 0xacu, 0xb4u})
                            put32(record + at, 0u);
                    });
            }
        }
    }

    int runW228Sce()
    {
        const int before = ::ga2test::counters().failures;
        const auto saved = ::ga2::g_env;
        w228s2::addDriverCases();
        w228s2::requestCases();
        w228s2::stepCases();
        w228s2::pumpCases();
        ::ga2::g_env = saved;
        w228s3::multiStreamCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Sce);
}
GA2_END_DISC_NS
