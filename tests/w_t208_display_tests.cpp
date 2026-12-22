// t208: the display system's start (C04830). The native and a model making the listing's calls one by one run in the same
// kind of world; the memory left, the printed text and the hardware words must agree.
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"

#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t208.h"
#include "w_t176_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kSource208 = 0x00600000u, kChannel208 = 0x00601000u, kList208 = 0x00602000u,
                           kBuffer208 = 0x00a00000u;

        struct Start208
        {
            std::vector<uint8_t> image;
            std::string printed;
            int32_t value = 99;
        };

        // C04591 spins on a display list's state word (+0xc, +0x1c of the block) that C04576 set to 3. In the game the
        // VIF1 transfer's end interrupt (C04576's handler, zettai 0x223a38: `sw $zero` on the word holding 3) ends it.
        using Service208 = decltype(::ga2::abi::g_checkpointService);
        Service208 &replaced208()
        {
            static Service208 service = nullptr;
            return service;
        }
        bool completeTransfer208(PS2Runtime &runtime, R5900Context *ctx)
        {
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t slot = kData_Obj_GsKick_t192 + 0xcu + 16u * i;
                if (get32(slot) == 3u)
                {
                    put32(slot, 0u);
                    break;
                }
            }
            return replaced208() ? replaced208()(runtime, ctx) : true;
        }
        void completeOnCheckpoint208()
        {
            replaced208() = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &completeTransfer208;
        }

        // The entry table's built-in plug-in descriptor lies in the program's data, which an ordinary run does not load;
        // C04722 calls its +0x14 (init) and +0x18 (select) functions. Called through a null pointer the waiter thread just ends and nothing wakes.
        constexpr uint32_t kPlugin208 = 0x002bfe10u;
        void pluginStart208(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        Start208 runStart208(uint32_t width, int32_t handlerWord, bool model)
        {
            Start208 out;
            World world;
            t185test::seedStdout();
            t185test::putText(kData_StrDisplayInterlace_t208, "i ");
            t185test::putText(kData_StrDisplay_t208, "p ");
            t185test::putText(kData_Str_DisplayErrorPrefix_t196, "E: ");
            t185test::putText(kData_Str_DisplayErrorDrawWidth_t196, "draw\n");
            const uint32_t source[13] = {0u, 0u, width, 0x1c0u, 0x30u, 0u, width, 0x1c0u, 1u, 2u, 3u, 4u, 5u};
            for (uint32_t i = 0; i < 13u; ++i)
                put32(kSource208 + 4u * i, source[i]);
            std::memset(mem(kData_Obj_DisplayState_t196), 0x77, 0xa8u);
            std::memset(mem(kChannel208), 0, 0x40u);
            put32(kData_SceTable10 + 8u, kChannel208);
            world.runtime.memory().writeIORegister(0x1000e000u, 0u);
            put32(kData_DisplayFlag_t208, static_cast<uint32_t>(handlerWord));
            put32(kData_DisplayCount_t208, 0x55u);
            put64(kData_DisplayTimeA_t208, 0x1122u);
            put64(kData_DisplayTimeB_t208, 0x3344u);
            // ten writes to the no-operation register, each with its own data word
            for (uint32_t i = 0; i < 10u; ++i)
            {
                put64(kData_DisplayRegisters_t208 + 16u * i, 0x1111u * (i + 1u));
                put64(kData_DisplayRegisters_t208 + 16u * i + 8u, 0x7fu);
            }
            put32(kData_RenderParam_t208, 1u);
            GA2T_CHECK(world.runtime.registerFunction(kPlugin208, &pluginStart208));
            put32(kData_ClumpDesc_t167 + 0x14u, kPlugin208);
            put32(kData_ClumpDesc_t167 + 0x18u, kPlugin208);

            std::function<void()> watch;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    watch = [&] {
                        if ((get32(kChannel208) & 0x100u) != 0u)
                            put32(kChannel208, get32(kChannel208) & ~0x100u);
                        t176test::onWait(rt, watch);
                        completeOnCheckpoint208();
                    };
                    t176test::onWait(rt, watch);
                    completeOnCheckpoint208();
                    std::memset(mem(kSp - 0x800u), 0, 0x800u);
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0, as every thread of the runtime has it
                    set(ctx, 29u, kSp);
                    ::ga2::g_env.ctx = &ctx;
                    if (!model)
                    {
                        out.value = static_cast<int32_t>(enter<&Axl_InitDisplaySystem_C04830>(
                            kAddr_Axl_InitDisplaySystem_C04830, ctx, rt, {kSource208, kBuffer208, 0x40000u}));
                        return;
                    }
                    set(ctx, 29u, kSp - 0xe0u);
                    const uint32_t version = static_cast<uint32_t>(Axl_Const_3030());
                    (void)Libc_printf(
                        gptr<const char>((version & 0xfu) != 0u ? kData_StrDisplayInterlace_t208 : kData_StrDisplay_t208),
                        (version >> 12u) & 0xfu, (version >> 8u) & 0xfu, (version >> 4u) & 0xfu, version & 0xfu, 0u, 0u, 0u,
                        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    out.value = 0;
                    if (Axl_StartDisplay_C04648(gptr<const void>(kSource208), 0u) == 0)
                        return;
                    if (handlerWord < 0)
                    {
                        put64(kData_DisplayTimeA_t208, 0u);
                        put64(kData_DisplayTimeB_t208, 0u);
                        put32(kData_DisplayCount_t208, 0u);
                        const uint32_t semaphore = kSp - 0xe0u;
                        put32(semaphore + 4u, 1u);
                        put32(semaphore + 8u, 0u);
                        put32(semaphore + 0x14u, 0u);
                        put32(kData_DisplaySema_t208, static_cast<uint32_t>(CreateSema(semaphore)));
#if GA2_DISC_IS(ZETTAI)
                        constexpr uint32_t handler = 0x2377f8u;
#elif GA2_DISC_IS(MUGEN_1)
                        constexpr uint32_t handler = 0x251258u;
#elif GA2_DISC_IS(MUGEN_2)
                        constexpr uint32_t handler = 0x2392a8u;
#elif GA2_DISC_IS(EIGOU_1)
                        constexpr uint32_t handler = 0x25df58u;
#else
                        constexpr uint32_t handler = 0x2522c8u;
#endif
                        put32(kData_DisplayFlag_t208, static_cast<uint32_t>(AddIntcHandler(2u, handler, 0u)));
                        (void)EnableIntc(2u);
                    }
                    Common_InitSplitBuffer_C04574(kBuffer208, 0x40000u);
                    Axl_ResetEntryTable_C04722();
                    Axl_InitBlock_2cef90();
                    Axl_InitState();
                    Axl_InitPacketRecords();
                    const uint32_t state = Axl_GetStateMember().addr;
                    Axl_SetScreenSizeWords_2cf360(get32(state + 8u), get32(state + 0xcu));
                    (void)Axl_SetRenderParam7_C04746(get32(kData_RenderParam_t208));
                    (void)Axl_SetDepthParams_C04745(0.0f, 255.0f, ::t115test::floatOf(0x4b7ffffeu), ::t115test::floatOf(0x4b7fffffu));
                    std::memcpy(mem(kList208), mem(kData_DisplayRegisters_t208), 0xa0u);
                    Gs_WriteRegisterList(gptr<void>(kList208), 10);
                    Axl_FinishPacketBuffer();
                    (void)Gs_KickPendingList_C04576(0u);
                    (void)Axl_WaitPacketSlot_C04591(0u);
                    out.value = 1;
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            out.printed = t185test::printed();
            std::memset(mem(kList208), 0, 0xa0u);
            out.image.assign(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.image.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void startCases()
        {
            struct Case
            {
                uint32_t width;
                int32_t handlerWord;
                int32_t result;
            };
            for (const Case &c : {Case{0x281u, -1, 0}, Case{0x280u, -1, 1}, Case{0x280u, 3, 1}})
            {
                const Start208 got = runStart208(c.width, c.handlerWord, false);
                const Start208 want = runStart208(c.width, c.handlerWord, true);
                GA2T_CHECK(got.value == c.result && want.value == c.result);
                GA2T_CHECK(got.printed == want.printed);
                if (got.image != want.image)
                {
                    size_t i = 0;
                    while (got.image[i] == want.image[i])
                        ++i;
                    std::fprintf(stderr, "t208 display: first difference at %zx\n", i);
                }
                GA2T_CHECK(got.image == want.image);
            }
        }
    }

    int runW208Display()
    {
        const int before = counters().failures;
        startCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Display);
}
GA2_END_DISC_NS
