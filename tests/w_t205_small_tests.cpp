// t205 tests: the voice and BGM manager resets (C00656, C00691), the BGM stop (C00705), the bank command (C00793), the
// text write (C00168) and the queued SCREAM commands (C05412, C05420, C05421, C05438). Callees run on a fiber thread.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace small205
    {
        using namespace t194test;

        constexpr uint32_t kObject = 0x00640000u, kBlock = 0x00b00000u, kLimit = 0x01c00000u;
        constexpr uint32_t kText = 0x00620000u, kSuffix = 0x00621000u;
        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u,
                           kRecords1 = 0x00627000u, kServe = 0x00628000u, kBytes = 0x00629000u;
        constexpr uint32_t kGp[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};

        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        void seedSound(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(16u);
            seedClient(kData_Obj_SndRpcClient_t185);
            const uint32_t state = kData_State_Ms_t195;
            std::memset(mem(state), 0, 0x200u);
            put32(state + 0x10u, 8u);
            put32(state + 0x14u, 8u);
            put32(state + 0x18u, 0x1000u);
            put32(state + 0x1cu, 0x100000u);
            put32(state + 0x20u, 0x1000u);
        }

        // The memory left below the thread stacks after `body` runs on a fiber thread of a fresh machine.
        std::vector<uint8_t> run(const std::function<void(World &)> &seed,
                                 const std::function<void(R5900Context &, PS2Runtime &)> &body)
        {
            World world;
            readOnly();
            seed(world);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                set(c, 28u, kGp[GA2_DISC]);
                ::ga2::g_env.ctx = &c;
                body(c, rt);
            });
            return std::vector<uint8_t>(mem(0u), mem(0u) + kLimit);
        }
        void compare(const std::vector<uint8_t> &got, const std::vector<uint8_t> &want, int line)
        {
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i < got.size())
                std::fprintf(stderr, "t205 small line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
        }
        uint32_t wordOf(const std::vector<uint8_t> &image, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, image.data() + at, 4u);
            return v;
        }

        // ---------------------------------------------------------------- C00656
        void voiceResetCases()
        {
            const auto seed = [](World &world) {
                seedSound(world);
                std::memset(mem(kObject), 0x5a, 0x300u);
                for (uint32_t i = 0; i < 720u; ++i)
                    put32(kData_Table_Angles720_t201 + 4u * i, i % 361u);
            };
            int32_t got = 1234, want = 5678;
            const auto native = run(seed, [&](R5900Context &c, PS2Runtime &rt) {
                got = static_cast<int32_t>(
                    enter<&Common_VoiceMgrReset_C00656>(kAddr_Common_VoiceMgrReset_C00656, c, rt, {kObject}));
            });
            const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                put32(kObject, 1u);
                put32(kObject + 4u, 0u);
                want = Common_VoiceMgrInit_C00649(gptr<void>(kObject));
            });
            GA2T_CHECK(got == want);
            compare(native, model, __LINE__);
            GA2T_CHECK(wordOf(native, kObject) == 1u);
        }

        // ---------------------------------------------------------------- C00691
        void bgmResetCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kMinus[]{0x7864u, 0x7840u}, kZero[]{0x7878u, 0x780cu, 0x7844u};
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kMinus[]{0xaba4u, 0xab80u}, kZero[]{0xabb8u, 0xab4cu, 0xab84u};
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kMinus[]{0x83a4u, 0x8380u}, kZero[]{0x83b8u, 0x834cu, 0x8384u};
#else
            constexpr uint32_t kMinus[]{0xd8a4u, 0xd880u}, kZero[]{0xd8b8u, 0xd84cu, 0xd884u};
#endif
            const auto seed = [](World &world) {
                seedSound(world);
                seedHeap(kData_Obj_Heap_t201, kBlock, 0x20000u);
                putText(kData_Str_BgmAreaName_t201, "bgm");
                putText(kData_Str_BgmFile_t201, "bgmmgr.cpp");
                std::memset(mem(kObject), 0x5a, 0xe000u);
            };
            const auto native = run(seed, [&](R5900Context &c, PS2Runtime &rt) {
                (void)enter<&Common_BgmMgrReset_C00691>(kAddr_Common_BgmMgrReset_C00691, c, rt, {kObject});
            });
            const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                for (const uint32_t at : kMinus)
                    put32(kObject + at, 0xffffffffu);
                for (const uint32_t at : kZero)
                    put32(kObject + at, 0u);
                put32(kObject, 1u);
                put32(kObject + 4u, 0u);
                put32(kObject + 8u, 0u);
                Common_BgmMgrInit_C00683(gptr<void>(kObject));
            });
            compare(native, model, __LINE__);
            GA2T_CHECK(wordOf(native, kObject) == 1u);
        }

        // ---------------------------------------------------------------- C00705
        void bgmStopCases()
        {
#if !GA2_DISC_IS(ZETTAI)
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kShift = 0xffffd800u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kShift = 0x2d00u;
#else
            constexpr uint32_t kShift = 0u;
#endif
            constexpr uint32_t o = kObject + kShift;
            struct Case
            {
                uint32_t flags, tail, stream;
                float fade;
            };
            const Case cases[] = {
                {0u, 0u, 0u, 2.5f},  {1u, 0u, 0u, 2.5f},        {2u, 0u, 0u, 0.5f},          {3u, 0u, 0u, 0.5f},
                {4u, 0u, 0u, 2.5f},  {5u, 0u, 0x00070000u, 2.5f}, {0u, 1u, 0u, 2.5f},          {1u, 7u, 0x00070000u, 2.5f},
                {0u, 0u, 0u, 0.0f},  {0u, 0u, 0x00070000u, -1.0f}, {1u, 0u, 0x00070000u, 0.0f},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&](World &world) {
                    seedSound(world);
                    std::memset(mem(o + 0xab00u), 0x3c, 0x100u);
                    put32(o + 0xab84u, k.tail);
                    put32(o + 0xabb8u, k.flags);
                    put32(o + 0xab88u, 0x11111111u);
                    put32(o + 0xab8cu, 0x22222222u);
                    put32(o + 0xab50u, 0xffffffffu);
                    put32(o + 0xab4cu, k.stream);
                };
                const auto native = run(seed, [&](R5900Context &c, PS2Runtime &rt) {
                    c.f[12] = k.fade;
                    (void)enter<&Common_BgmMgrStop_C00705>(kAddr_Common_BgmMgrStop_C00705, c, rt, {kObject});
                });
                const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                    put32(o + 0xaba4u, 0xffffffffu);
                    const float fade = k.tail != 0u || (k.flags & 4u) != 0u ? 0.0f : k.fade;
                    if (0.0f < fade)
                    {
                        if ((k.flags & 1u) != 0u)
                            return;
                        put32(o + 0xabbcu, 0u);
                        put32(o + 0xabc0u, floatBitsOf(fade));
                        put32(o + 0xabb8u, 1u);
                        put32(o + 0xab90u, 0x11111111u);
                        put32(o + 0xab94u, 0x22222222u);
                        put32(o + 0xab98u, 0u);
                        put32(o + 0xab9cu, 0u);
                        return;
                    }
                    (void)Game_SoundStopVoice_C04230(-1);
                    put32(o + 0xab80u, 0xffffffffu);
                    put32(o + 0xabb8u, 0u);
                    put32(o + 0xab84u, 0u);
                    if (k.stream != 0u)
                    {
                        (void)AxlMsFileClose(k.stream);
                        put32(o + 0xab4cu, 0u);
                    }
                });
                compare(native, model, __LINE__);
                GA2T_CHECK(wordOf(native, o + 0xaba4u) == 0xffffffffu);
            }
#endif
        }

        // ---------------------------------------------------------------- C00793, the command that starts a load
        void bankStartCases()
        {
            const auto seed = [](World &world) {
                seedSound(world);
                seedClient(kData_Sif_ClientScreamLoad_t196);
                put32(kData_Word_QueueQuiet_t186, 1u);
                put32(kData_Word_ScreamLoadPending_t190, 0u);
                put32(kObject, 0x55u);
                put32(kObject + 8u, 0x89abcdefu);
                put32(kObject + 0x10u, 0x55u);
            };
            const auto native = run(seed, [&](R5900Context &c, PS2Runtime &rt) {
                (void)enter<&Common_ScreamBankCommand_C00793>(kAddr_Common_ScreamBankCommand_C00793, c, rt, {kObject, 0u});
            });
            const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                (void)Common_ScreamBankStartLoad_C00794(gptr<void>(kObject));
            });
            compare(native, model, __LINE__);
            GA2T_CHECK(wordOf(native, kObject) == 2u);
        }

        // ---------------------------------------------------------------- C00168
        void writeCases()
        {
            for (const int32_t fd : {-1, -1000, 3, 7})
            {
                World world;
                readOnly();
                seedPrinter(world.runtime);
                seedPackets(8u);
                seedClient(kData_Sif_ClientFs_t200);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                const int fsSema = world.semaphore(1), iobSema = world.semaphore(1), queueSema = world.semaphore(1);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fsSema));
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iobSema));
                put32(kData_Word_2d25cc_t106, static_cast<uint32_t>(queueSema));
                put32(kData_Word_FsInitDone_t200, 1u);
                std::memset(mem(kData_Buf_FsSend_t200), 0xee, 0x500u);
                putText(kText, "hello, world\n");
                putText(kSuffix, "!!");
                put32(kData_Word_TextFd_t205, static_cast<uint32_t>(fd));
                put32(kData_Word_TextFd_t205 + 4u, kSuffix);
                if (fd >= 0)
                {
                    const uint32_t entry = kData_Table_FsIob_t200 + (static_cast<uint32_t>(fd) << 4);
                    put32(entry, 0x41u);
                    put32(entry + 4u, 1u);
                }
                const uint32_t send = kData_Buf_FsSend_t200, client = kData_Sif_ClientFs_t200;
                int32_t result = 1234;
                int turns = 0;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        result = static_cast<int32_t>(enter<&Common_WriteTextAndSuffix_C00168>(
                            kAddr_Common_WriteTextAndSuffix_C00168, ctx, rt, {kText}));
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        while (turns < 4)
                        {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                return;
                            const uint32_t buffer = turns == 0 ? kText : kSuffix, size = turns == 0 ? 13u : 2u;
                            GA2T_CHECK(get32(send + 0x10u) == buffer && get32(send + 0x14u) == size);
                            GA2T_CHECK(get32(send + 0x2cu) == static_cast<uint32_t>(fd));
                            const int own = static_cast<int32_t>(get32(send));
                            put32(kData_Buf_FsReceive_t200, 1u);
                            put32(get32(send + 4u), 100u + static_cast<uint32_t>(turns));
                            ++turns;
                            rt.eeScheduler().signalSemaphore(own, false);
                            freePackets();
                            rt.eeScheduler().signalSemaphore(id, false);
                            rt.eeScheduler().transferIfRequested(false);
                        }
                    },
                    2);
                GA2T_CHECK(turns == (fd < 0 ? 0 : 2));
                GA2T_CHECK(result == (fd < 0 ? fd : 101));
            }
        }

        // ---------------------------------------------------------------- C05412, C05420, C05421, C05438
        void seedScream()
        {
            t185test::seedStdout();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            put32(kSend0, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            // an RPC still runs, so a command is only queued
            put32(kData_Word_ScreamPending_t200, kBytes);
            put32(kData_Sif_ClientData_t159, kServe);
            put32(kData_Sif_ClientData_t159 + 4u, 0x55u);
            put32(kServe + 0x18u, 0x55u);
            put32(kServe + 0x10u, 1u);
        }
        void checkQueued(uint32_t command, const std::vector<uint32_t> &words, uint32_t callback, uint64_t data)
        {
            const uint32_t at = kSend0 + 0x1000u - 0x800u, size = static_cast<uint32_t>(words.size()) * 4u;
            GA2T_CHECK(get32(at) == (command | (size << 16)));
            for (uint32_t i = 0; i < words.size(); ++i)
                GA2T_CHECK(get32(at + 4u + 4u * i) == words[i]);
            GA2T_CHECK(get32(at + 4u + size) == 0xccccccccu);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x800u - size - 4u);
            GA2T_CHECK(get32(kRecords0 + 0x20u) == callback && get64(kRecords0 + 0x28u) == data);
            GA2T_CHECK(get32(kSend0) == 3u);
        }
        template <auto Fn>
        void queueCase(uint32_t address, std::initializer_list<uint64_t> args, uint32_t command,
                       const std::vector<uint32_t> &words, uint32_t callback, uint64_t data)
        {
            World world;
            readOnly();
            seedScream();
            int32_t result = 1234;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                result = static_cast<int32_t>(enter<Fn>(address, c, rt, args));
            });
            GA2T_CHECK(result == 1);
            checkQueued(command, words, callback, data);
        }
        void screamCases()
        {
            for (const uint32_t value : {0u, 0x89abcdefu})
            {
                queueCase<&Sce_ScreamCommand11_C05412>(kAddr_Sce_ScreamCommand11_C05412, {sx(value)}, 0x11u, {value}, 0u, 0u);
                queueCase<&Sce_ScreamCommandF_C05420>(kAddr_Sce_ScreamCommandF_C05420, {sx(value)}, 0xfu, {value}, 0u, 0u);
                queueCase<&Sce_ScreamCommand10_C05421>(kAddr_Sce_ScreamCommand10_C05421, {sx(value)}, 0x10u, {value}, 0u,
                                                       0u);
            }
            const std::vector<uint32_t> words{1u, 0x80000002u, 3u, 4u, 0xffffffffu, 6u};
            queueCase<&Sce_ScreamCommand1D_C05438>(
                kAddr_Sce_ScreamCommand1D_C05438,
                {sx(words[0]), sx(words[1]), sx(words[2]), sx(words[3]), sx(words[4]), sx(words[5]), 0x002bfd00u,
                 0x123456789abcdef0ull},
                0x1du, words, 0x002bfd00u, 0x123456789abcdef0ull);
        }
    }

    int runW205Small()
    {
        using namespace small205;
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        voiceResetCases();
        bgmResetCases();
        bgmStopCases();
        bankStartCases();
        writeCases();
        screamCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW205Small);
}
GA2_END_DISC_NS
