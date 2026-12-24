#pragma once
// Synthetic multistream state and IOP replies for the t244 suites.
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t244.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t50.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace ms244test
{
    using namespace t194test;
    constexpr uint32_t kEntries = 0x00640000u, kData = 0x0064a000u, kRpcEntries = 0x00680000u;
    constexpr uint32_t kSelf = 0x00600000u, kPath = 0x00601000u, kOut = 0x00620000u;
    constexpr uint32_t kVsyncs[5] = {0x002cf77cu, 0x002ebd7cu, 0x002d127cu, 0x002f9e7cu, 0x002ece3cu};
    constexpr uint32_t kTables[5] = {0x002e8cd0u, 0x00306460u, 0x002ea970u, 0x00314cd0u, 0x003078f0u};
    constexpr uint32_t kSteps[5] = {0x00219190u, 0x002329c0u, 0x0021ac40u, 0x0023f6c0u, 0x00233a30u};
    constexpr uint32_t kTargets[8] = {0x78u, 0xb0u, 0x1f8u, 0x230u, 0x254u, 0x290u, 0x40cu, 0x40cu};

    inline void readOnly()
    {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
    }

    inline decltype(::ga2::abi::g_checkpointService) realService = nullptr;
    inline bool service(PS2Runtime &runtime, R5900Context *ctx)
    {
        put32(kData_Word_2cdc18, 0u);
        return ctx && runtime.hasFunction(ctx->pc) ? realService(runtime, ctx) : true;
    }

    inline void seedOpen(uint32_t media)
    {
        t185test::seedStdout();
        putText(kData_Str_AxlMsErrHead_t201, "E[%s]");
        putText(kData_Str_AxlMsOpenName_t201, "N");
        putText(kData_Str_AxlMsStartFail_t201, "F%x;");
        putText(kData_Str_MsGetInfoHandle_t205, "I;");
        putText(kData_Str_MsOpenFailed_t205, "O[%s];");
        putText(kData_Str_MsErrorHead_t205, "H[%s];");
        putText(kData_Str_MsGetInfoName_t205, "G");
        putText(kData_Str_MsNoHandle_t205, "%x?;");
        putText(kData_Str_MsLongName_t205, "L%c;");
        const uint32_t state = kData_State_AxlMs_t205;
        std::memset(mem(state), 0, 0x200u);
        std::memset(mem(kEntries), 0, 4u * 0xb8u);
        put32(state + 0x1a8u, kEntries);
        put32(state + 0x1acu, 3u);
        put32(state + 0x1b0u, media);
        put32(state + 0x1ccu, 0xffffffffu);
        put32(state + 0x1d0u, 0xffffffffu);
        for (uint32_t i = 0u; i < 3u; ++i)
            put32(kEntries + i * 0xb8u + 0x84u, 0x00070000u | i);
        put32(kData_Word_SndStreamCount_t191, 8u);
        *mem(kData_Byte_2ce0d0_t85) = 0u;
        *mem(kData_Byte_2ce0d1_t85) = 0u;
        *mem(kData_Byte_2ce0d2_t85) = 0u;
        // The IOP reports stream 0 idle so synchronous reads can complete.
        *mem(kData_Bytes_7ed708_t85) = 0u;
        put32(kData_StateBlock_7f8d20 + 0x94u, 0xffffffffu);
        *mem(kData_Counter8) = 5u;
        std::memset(mem(kData_Words6), 0, 0x18u);
        putText(kData_CdromPrefix, "cdrom0:");
        putText(kData_Str_2eb5b8, "host0:");
        put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
        put32(kData_Byte_SoundLockCount_t165, 0u);
        put32(kData_Word_SndCmd_t185, 0xffffffffu);
        put32(kData_Word_SndRpcSent_t185, 0u);
        std::memset(mem(kRpcEntries), 0, 0x800u);
        put32(kData_Obj_SifRpcPackets_t175, 7u);
        put32(kData_Obj_SifRpcPackets_t175 + 4u, kRpcEntries);
        put32(kData_Obj_SifRpcPackets_t175 + 8u, 16u);
        put32(kData_Word_SifCmdData_t157, kCmdBuffer);
        std::memset(mem(kData_Obj_SndRpcClient_t185), 0, 0x30u);
        put32(kData_Obj_SndRpcClient_t185 + 0x14u, kServer);
    }

    inline void seedTable()
    {
        for (uint32_t i = 0u; i < 8u; ++i)
            put32(kTables[GA2_DISC] + 4u * i, kSteps[GA2_DISC] + kTargets[i]);
    }

    template <class Body>
    void runServed(World &world, Body body)
    {
        const int sema = world.semaphore(0);
        put32(kVsyncs[GA2_DISC], static_cast<uint32_t>(sema));
        const auto previousService = ::ga2::abi::g_checkpointService;
        world.run([&](R5900Context &ctx, PS2Runtime &rt) {
            if (::ga2::abi::g_checkpointService != &service)
            {
                realService = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &service;
            }
            body(ctx, rt);
        }, [&](R5900Context &, PS2Runtime &rt) {
            for (unsigned turns = 0u; turns < 64u; ++turns)
            {
                const int rpc = static_cast<int32_t>(get32(kData_Obj_SndRpcClient_t185 + 8u));
                if (world.waiters(sema) == 1u)
                {
                    put32(kData_Word_2cdc18, 0u);
                    // C04225 sets the stream busy. The simulated IOP finishes it on the next vertical sync.
                    const uint32_t stream = get32(kData_State_AxlMs_t205 + 0x1b4u);
                    if (stream < get32(kData_Word_SndStreamCount_t191))
                        *mem(kData_Bytes_7ed708_t85 + stream) = 0u;
                    rt.eeScheduler().signalSemaphore(sema, false);
                }
                else if (rt.eeScheduler().semaphore(rpc) != nullptr && world.waiters(rpc) == 1u)
                {
                    for (uint32_t i = 0u; i < 16u; ++i)
                        put32(kRpcEntries + 0x40u * i + 0x10u, get32(kRpcEntries + 0x40u * i + 0x10u) & ~1u);
                    rt.eeScheduler().signalSemaphore(rpc, false);
                }
                else
                    return;
                rt.eeScheduler().transferIfRequested(false);
            }
        }, 2);
        if (::ga2::abi::g_checkpointService == &service)
            ::ga2::abi::g_checkpointService = previousService;
    }
}
GA2_END_DISC_NS
