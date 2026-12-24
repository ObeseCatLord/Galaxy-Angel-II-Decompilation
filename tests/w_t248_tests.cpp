// t248: synthetic sound command blocks, exception records and deleting destructors.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t160_support.h"
#include "w_t176_support.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t194test;
        using ::ga2::gptr;
        constexpr uint32_t kObj248 = 0x00640000u, kOut248 = 0x00641000u;
        constexpr uint32_t kSend248 = 0x00622000u, kSendB248 = 0x00624000u;
        constexpr uint32_t kRec248 = 0x00626000u, kRecB248 = 0x00627000u;
        constexpr uint32_t kVtable248[]{0x2d4278u, 0x2f0878u, 0x2d5d78u, 0x2fe978u, 0x2f1938u};
        constexpr uint32_t kPool248[]{0x838aa0u, 0x5565e0u, 0x83a720u, 0x564e60u, 0x557a60u};

        void seedQueue248()
        {
            t160test::seedPrintf();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend248);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB248);
            std::memset(mem(kSend248), 0xcc, 0x1200u);
            std::memset(mem(kRec248), 0xcc, 0x1100u);
            put32(kSend248, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRec248);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecB248);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Word_ScreamPending_t200, kObj248);
        }

        template <auto Fn>
        void queue248(uint32_t entry, std::initializer_list<uint64_t> args, uint32_t command,
                      std::initializer_list<uint32_t> words, uint64_t callback = 0u, uint64_t data = 0u)
        {
            World world;
            seedQueue248();
            int32_t result = -99;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<int32_t>(enter<Fn>(entry, c, rt, args));
            });
            GA2T_CHECK(result == 1);
            const uint32_t at = kSend248 + 0x800u;
            GA2T_CHECK(get32(at) == (command | (static_cast<uint32_t>(words.size() * 4u) << 16u)));
            uint32_t offset = 4u;
            for (uint32_t word : words)
            {
                GA2T_CHECK(get32(at + offset) == word);
                offset += 4u;
            }
            GA2T_CHECK(get32(kRec248 + 0x20u) == static_cast<uint32_t>(callback));
            GA2T_CHECK(get64(kRec248 + 0x28u) == data);
        }

        void scream248()
        {
            queue248<&Sce_ScreamCommandE_C05406>(kAddr_Sce_ScreamCommandE_C05406,
                {1u, 2u, 3u, 4u, 5u, 6u}, 0xeu, {1u, 2u, 3u, 4u, 5u, 6u});
            queue248<&Sce_ScreamCommand31_C05472>(kAddr_Sce_ScreamCommand31_C05472,
                {1u, 2u, 3u, 4u, 5u, 6u, 7u}, 0x31u, {1u, 2u, 3u, 4u, 5u, 6u, 7u});
            queue248<&Sce_ScreamCommand3A_C05414>(kAddr_Sce_ScreamCommand3A_C05414,
                {1u, 2u, 3u, 4u, 5u, 0x1234u, 0x1122334455667788ull}, 0x3au,
                {1u, 3u, 2u, 0u, 4u, 0u, 0u, 0u, 5u, 0u, 0u, 0u}, 0x1234u, 0x1122334455667788ull);
            {
                World world;
                seedQueue248();
                for (uint32_t i = 0; i < 12u; ++i) put32(kObj248 + 4u * i, 0x100u + i);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Sce_ScreamCommand3D_C05411>(kAddr_Sce_ScreamCommand3D_C05411, c, rt,
                                                            {kObj248, 0x1234u, 0x5678u});
                });
                GA2T_CHECK(get32(kSend248 + 0x800u) == 0x0030003du);
                for (uint32_t i = 0; i < 12u; ++i) GA2T_CHECK(get32(kSend248 + 0x804u + 4u * i) == 0x100u + i);
            }
            {
                World world;
                seedQueue248();
                put32(kObj248, 11u);
                put32(kObj248 + 4u, 22u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Sce_ScreamCommand40_C05417>(kAddr_Sce_ScreamCommand40_C05417, c, rt,
                                                           {9u, kObj248});
                });
                GA2T_CHECK(get32(kSend248 + 0x800u) == 0x00140040u);
                GA2T_CHECK(get32(kSend248 + 0x804u) == 9u && get32(kSend248 + 0x808u) == 11u &&
                           get32(kSend248 + 0x80cu) == 22u);
            }
        }

        void wait248()
        {
            for (uint32_t first : {0u, 1u})
            {
                World world;
                const uint32_t client = kData_Sif_ClientQueue_t186;
                constexpr uint32_t entries = 0x00610000u;
                std::memset(mem(entries), 0, 0x400u);
                put32(kData_Obj_SifRpcPackets_t175, 7u);
                put32(kData_Obj_SifRpcPackets_t175 + 4u, entries);
                put32(kData_Obj_SifRpcPackets_t175 + 8u, 4u);
                put32(kData_Word_SifCmdData_t157, 0x00030000u);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                std::memset(mem(client), 0, 0x40u);
                put32(client + 0x14u, 0x00020000u);
                put32(client + 0x24u, 0x11223344u);
                put32(kData_Word_RpcPending_t159, 0u);
                put32(kData_Word_RpcIndex_t159, 0u);
                put32(kData_Word_RpcQuiet_t159, 1u);
                put32(kData_Word_ScreamLoadPending_t190, 0u);
                put32(kData_Word_ScreamBatchDone_t190, 0u);
                put32(kData_Word_ScreamHold_t190, 0u);
                put32(kData_Word_QueueIndex_t186, 0u);
                put32(kData_Ptr_QueueSend_t186, kSend248);
                put32(kSend248, 0u);
                const uint32_t send = kData_Buf_ScreamRpcSend_t195;
                const uint32_t receive = kData_Obj_ScreamRpcReceive_t195;
                std::memset(mem(send), 0xaa, 0x40u);
                bool replied = false;
                uint64_t got = 0u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    ::t176test::onWait(rt, [&] {
                        if (!replied && get32(client) != 0u && get32(entries + 0x28u) == receive)
                        {
                            replied = true;
                            put32(receive, 0xffffffffu);
                            put32(receive + 8u, 0xffffffffu);
                            put32(receive + 4u, 0x1234u);
                            put32(get32(client) + 0x10u, 0u);
                        }
                    });
                    got = enter<&Sce_ScreamCommandWait3D_C05405>(kAddr_Sce_ScreamCommandWait3D_C05405,
                                                                 c, rt, {first, 2u, 3u, 4u, 5u, 6u, 7u});
                });
                ::t176test::atCheckpoint() = nullptr;
                GA2T_CHECK(replied && got == 0x1234u);
                GA2T_CHECK(get32(send) == (first ? 1u : 2u));
                GA2T_CHECK(get32(send + 8u) == 4u && get32(send + 0xcu) == 5u);
                GA2T_CHECK(get32(send + 0x10u) == 3u && get32(send + 0x20u) == 0x00070006u);
            }
        }

        void printf248()
        {
            World world;
            t160test::seedPrintf();
            std::memcpy(mem(kObj248), "abc", 4u);
            uint64_t got = 0u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                got = enter<&Libc_printf_r_C05647>(kAddr_Libc_printf_r_C05647, c, rt,
                                                    {t160test::kReent, kObj248});
            });
            GA2T_CHECK(got == 3u && t160test::printed() == "abc");
        }

        void objects248()
        {
            for (uint32_t flags : {0u, 1u})
                for (uint32_t which = 0; which < 2u; ++which)
                {
                    World world;
                    const uint32_t pool = kPool248[GA2_DISC];
                    std::memset(mem(pool), 0, 0x20u);
                    put32(pool, kObj248);
                    put32(pool + 4u, 0x20u);
                    put32(pool + 8u, 1u);
                    put32(pool + 0x10u, kOut248);
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        if (which == 0u)
                            (void)enter<&Game_DeleteSoundKeepControl_C06206>(kAddr_Game_DeleteSoundKeepControl_C06206,
                                                                            c, rt, {kObj248, flags});
                        else
                            (void)enter<&Game_DeleteSoundShotControl_C06213>(kAddr_Game_DeleteSoundShotControl_C06213,
                                                                            c, rt, {kObj248, flags});
                    });
                    GA2T_CHECK(get32(kObj248) == (flags ? kOut248 : kVtable248[GA2_DISC]));
                    GA2T_CHECK(get32(pool + 0xcu) == flags);
                    GA2T_CHECK(get32(pool + 0x10u) == (flags ? kObj248 : kOut248));
                }
        }

        uint32_t kernelResult248 = 0u;
        void kernelStub248(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, kernelResult248);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void sound248()
        {
            constexpr uint32_t pending[]{0x2ce428u, 0x2eaa28u, 0x2cff28u, 0x2f8b28u, 0x2ebae8u};
            constexpr uint32_t handle[]{0x2ce438u, 0x2eaa38u, 0x2cff38u, 0x2f8b38u, 0x2ebaf8u};
            for (uint32_t state = 0; state < 3u; ++state)
            {
                World world;
                world.runtime.registerFunction(0x002bfc40u, &kernelStub248);
                world.runtime.setEeSyscallOverride(world.ram, 0x76u, 0x002bfc40u);
                kernelResult248 = state == 2u ? 0xffffffffu : 0u;
                put32(pending[GA2_DISC], state == 0u ? 0u : 1u);
                uint64_t got = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    got = enter<&Common_SifDmaPollOnce_C04366>(kAddr_Common_SifDmaPollOnce_C04366, c, rt, {});
                });
                GA2T_CHECK(got == (state == 1u ? 1u : 0u));
                GA2T_CHECK(get32(pending[GA2_DISC]) == (state == 1u ? 1u : 0u));
            }
            {
                World world;
                put32(handle[GA2_DISC], 0u);
                put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                *mem(kData_Word_SoundLockOwner_t165 + 4u) = 0u;
                *mem(kData_Word_SoundLockOwner_t165 + 5u) = 0u;
                uint64_t got = 0u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    got = enter<&Common_ClearSoundHandle_C04400>(kAddr_Common_ClearSoundHandle_C04400, c, rt, {});
                });
                GA2T_CHECK(got == UINT64_MAX && get32(handle[GA2_DISC]) == 0u);
            }
            for (uint32_t state = 0; state < 3u; ++state)
            {
                World world;
                const int sem = world.semaphore(1);
                put32(kObj248 + 0x40u, static_cast<uint32_t>(sem));
                put32(kObj248 + 0x10u, state == 1u ? 1u : 0u);
                put32(kObj248 + 0x14u, 0u);
                put32(kOut248 + 0x40u, kOut248 + 0x100u);
                put32(kOut248 + 0x104u, state == 2u ? 1u : 0u);
                uint64_t got = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    got = enter<&Common_StreamStep_C05105>(kAddr_Common_StreamStep_C05105, c, rt, {kObj248, kOut248});
                });
                GA2T_CHECK(got == (state == 0u ? 1u : 0u));
            }
        }

        void tasks248()
        {
            for (uint32_t which = 0; which < 2u; ++which)
            {
                World world;
                std::memset(mem(kObj248), 0, 0x80u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    if (which == 0u)
                        (void)enter<&Game_DeleteSceneConfigTask_C06251>(kAddr_Game_DeleteSceneConfigTask_C06251,
                                                                       c, rt, {kObj248, 0u});
                    else
                        (void)enter<&Game_DeleteSceneOmakeTask_C06275>(kAddr_Game_DeleteSceneOmakeTask_C06275,
                                                                      c, rt, {kObj248, 0u});
                });
                GA2T_CHECK(get32(kObj248 + 8u) == kData_Vtbl_TaskBaseRoot_t185);
                GA2T_CHECK(get32(kObj248 + 0x24u) == kData_Vtbl_TaskBaseSecond_t185);
                GA2T_CHECK(get32(kObj248 + 0x2cu) == kData_Vtbl_TaskBaseThird_t185);
            }
        }

        void ehStub248(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, kObj248);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void matchStub248(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void runtimeMatch248()
        {
            for (uint32_t enabled = 0; enabled < 2u; ++enabled)
            {
                World world;
                world.runtime.registerFunction(0x002bfc40u, &ehStub248);
                world.runtime.registerFunction(0x002bfc80u, &matchStub248);
                put32(kData_Word_EhInfoFn_t111, 0x002bfc40u);
                put32(kObj248 + 8u, kOut248);
                put32(kOut248, enabled ? 0x002bfc80u : 0u);
                uint64_t got = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    got = enter<&Libc_EhRuntimeMatch_C05530>(kAddr_Libc_EhRuntimeMatch_C05530, c, rt, {0x1234u});
                });
                GA2T_CHECK(got == enabled);
            }
        }

        void match248()
        {
            for (uint64_t flags : {0ull, 4ull, 6ull})
            {
                World world;
                put32(kOut248, 0xaaaaaaaau);
                uint64_t result = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&UserTypeInfo_vfn_2_C05577>(kAddr_UserTypeInfo_vfn_2_C05577, c, rt,
                        {kObj248, flags, kObj248, 0x87654321u, kOut248});
                });
                GA2T_CHECK(result == (flags == 4u ? 1u : 0u));
                GA2T_CHECK(get32(kOut248) == 0x87654321u && get32(kOut248 + 4u) == flags &&
                           get32(kOut248 + 8u) == 8u);
            }
            for (uint32_t tag : {3u, 4u})
            {
                World world;
                ::t115test::put16(kOut248 + 4u, tag);
                uint64_t result = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&Libc_MatchException_C05592>(kAddr_Libc_MatchException_C05592, c, rt,
                                                               {kObj248, UINT64_MAX, kOut248});
                });
                GA2T_CHECK(result == (tag == 4u ? 1u : 0u));
            }
        }
    }

    int runW248()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        wait248();
        printf248();
        sound248();
        tasks248();
        runtimeMatch248();
        scream248();
        objects248();
        match248();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW248);
}
GA2_END_DISC_NS
