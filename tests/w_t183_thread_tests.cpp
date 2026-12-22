// t183: C05366 and InitThread (C05822) on the runtime's scheduler, and the IPU wrappers C05053 / C05054.
#include "ga2/data_addr_wave_t183.h"
#include "w_t169_support.h"
#include "w_t173_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    int runW183Threads()
    {
        using namespace w173;
        const int before = counters().failures;
        constexpr uint32_t entries[]{0x0025a468u, 0x00274068u, 0x0025bf18u, 0x00280de8u, 0x002750d8u};
        constexpr uint32_t stacks[]{0x0082a790u, 0x005482d0u, 0x0082c410u, 0x00556b50u, 0x00549750u};
        constexpr uint32_t pointers[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
        for (const bool exhausted : {false, true})
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            world.runtime.registerFunction(entries[GA2_DISC], [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
            bool done = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    if (exhausted)
                    {
                        EeThreadCreateParams params{};
                        params.entry = entries[GA2_DISC];
                        params.priority = 100;
                        while (rt.eeScheduler().createThread(params) > 0)
                        {
                        }
                    }
                    const int32_t id = static_cast<int32_t>(
                        enter<&Sce_StartC05366Thread_C05366>(kAddr_Sce_StartC05366Thread_C05366, ctx, rt, {}));
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    if (exhausted)
                    {
                        GA2T_CHECK(id == -1);
                        return;
                    }
                    const auto *thread = rt.eeScheduler().thread(id);
                    GA2T_CHECK(id > 0 && thread != nullptr);
                    if (!thread)
                        return;
                    GA2T_CHECK(thread->entry == entries[GA2_DISC] && thread->stack == stacks[GA2_DISC] &&
                               thread->stackSize == 0x800u && thread->gp == pointers[GA2_DISC]);
                    GA2T_CHECK(thread->initialPriority == 0x68 && thread->option == kData_Name_C05366Thread_t183);
                    GA2T_CHECK(thread->status != EeThreadStatus::Dormant && thread->arg == 0u);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183Threads);

    int runW183InitThread()
    {
        using namespace w173;
        const int before = counters().failures;
        constexpr uint32_t stacks[]{0x0082fca0u, 0x0054d7e0u, 0x00831920u, 0x0055c060u, 0x0054ec60u};
        enum Case { kAlready, kRefused, kNoSemaphore };
        for (const uint32_t initial : {0u, 0xffffffffu, 5u})
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            put32(kData_Word_InitThreadId_t183, initial);
            put32(kData_Word_InitThreadSema_t183, 0x1234u);
            const int probe = world.semaphore(0);
            bool done = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    const int32_t result = static_cast<int32_t>(enter<&InitThread>(kAddr_InitThread, ctx, rt, {}));
                    done = true;
                    GA2T_CHECK(result == -1 && ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    if (initial == 5u)
                    {
                        GA2T_CHECK(get32(kData_Word_InitThreadId_t183) == 5u && get32(kData_Word_InitThreadSema_t183) == 0x1234u);
                        return;
                    }
                    // the runtime refuses priority 0: the semaphore was made and is deleted again
                    GA2T_CHECK(get32(kData_Word_InitThreadSema_t183) == static_cast<uint32_t>(probe + 1));
                    GA2T_CHECK(rt.eeScheduler().semaphore(probe + 1) == nullptr);
                    GA2T_CHECK(static_cast<int32_t>(get32(kData_Word_InitThreadId_t183)) < 0);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done);
        }
        // CreateThread served by a system call override (priority 0 is allowed on the console): the success path
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            constexpr uint32_t kEntry = 0x002bfac0u, kOverride = 0x002bfb00u;
            static int g_made = 0;
            static uint32_t g_param[8];
            world.runtime.registerFunction(kEntry, [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
            world.runtime.registerFunction(kOverride, [](uint8_t *, R5900Context *ctx, PS2Runtime *) {
                const uint32_t param = static_cast<uint32_t>(get(*ctx, 4u));
                for (uint32_t i = 0; i < 8u; ++i)
                    g_param[i] = get32(param + 4u * i + 4u);
                set(*ctx, 2u, static_cast<uint64_t>(g_made));
                ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
            });
            put32(kData_Word_InitThreadId_t183, 0u);
            put32(kData_Buf_InitThreadArgs_t183, 0x77u);
            put32(kData_Buf_InitThreadArgs_t183 + 4u, 0x88u);
            bool done = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    EeThreadCreateParams params{};
                    params.entry = kEntry;
                    params.stack = 0x00d00000u;
                    params.stackSize = 0x1000u;
                    params.priority = 100;
                    g_made = rt.eeScheduler().createThread(params);
                    rt.setEeSyscallOverride(world.ram, 0x20u, kOverride);
                    const int32_t result = static_cast<int32_t>(enter<&InitThread>(kAddr_InitThread, ctx, rt, {}));
                    done = true;
                    GA2T_CHECK(result == g_made && ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    GA2T_CHECK(get32(kData_Word_InitThreadId_t183) == static_cast<uint32_t>(g_made));
                    GA2T_CHECK(get32(kData_Buf_InitThreadArgs_t183) == 0u && get32(kData_Buf_InitThreadArgs_t183 + 4u) == 0u);
                    // entry, stack, size, gp, priority
                    GA2T_CHECK(g_param[1] == stacks[GA2_DISC] && g_param[2] == 0x400u && g_param[4] == 0u &&
                               g_param[7] == kData_Name_InitThread_t183);
                    const auto *thread = rt.eeScheduler().thread(g_made);
                    GA2T_CHECK(thread != nullptr && thread->status != EeThreadStatus::Dormant &&
                               thread->arg == kData_Buf_InitThreadArgs_t183);
                    const auto *self = rt.eeScheduler().thread(rt.eeScheduler().currentThreadId());
                    GA2T_CHECK(self != nullptr && self->currentPriority == 1);
                    const auto *semaphore = rt.eeScheduler().semaphore(static_cast<int>(get32(kData_Word_InitThreadSema_t183)));
                    GA2T_CHECK(semaphore != nullptr && semaphore->maxCount == 0xff && semaphore->count == 0);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183InitThread);

    int runW183IpuWrappers()
    {
        using namespace ::t169test;
        const int before = counters().failures;
        constexpr uint32_t kObject = kData_Word_IpuObject_t183 + 0xc0u;
        for (const bool restore : {false, true})
            for (const uint32_t state : {0u, 1u, 2u})
            {
                World world;
                GA2T_CHECK(world.ram != nullptr);
                if (!world.ram)
                    return counters().failures - before;
                const int semaphore = world.semaphore(1);
                std::memset(mem(kObject), 0, 0x60u);
                put32(kData_Word_IpuObject_t183, state);
                put32(kObject + 0x40u, static_cast<uint32_t>(semaphore));
                put32(kObject + 0x44u, restore ? 0u : 1u);
                put32(kObject + 0x1cu, 0xabcdu);
                world.setReg(0x10002010u, 0x40000000u);
                for (const uint32_t r : {0x1000b000u, 0x1000b400u})
                    world.setReg(r, 0u);
                world.setReg(0x1000b410u, 0x00301230u);
                bool done = false;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        const uint64_t result =
                            restore ? enter<&Game_RestoreIpuStateIfActive_C05054>(kAddr_Game_RestoreIpuStateIfActive_C05054, c, rt, {})
                                    : enter<&Game_SaveIpuStateIfActive_C05053>(kAddr_Game_SaveIpuStateIfActive_C05053, c, rt, {});
                        done = true;
                        GA2T_CHECK(result == 1u && c.pc == kReturnTo && get(c, 29u) == kSp);
                    },
                    [](R5900Context &, PS2Runtime &) {});
                GA2T_CHECK(done && world.count(semaphore) == 1);
                // saving clears the word +0x44 and stores D4's MADR at +0x1c; restoring sets the word and leaves +0x1c
                const uint32_t untouched = restore ? 0u : 1u;
                GA2T_CHECK(get32(kObject + 0x44u) == (state == 1u ? 1u - untouched : untouched));
                GA2T_CHECK(get32(kObject + 0x1cu) == (state == 1u && !restore ? 0x00301230u : 0xabcdu));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183IpuWrappers);
}
GA2_END_DISC_NS
