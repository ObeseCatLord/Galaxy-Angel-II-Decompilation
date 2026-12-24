// t263: Scream payloads and exception wrappers, with synthetic guest data.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "w_t176_support.h"
#include "w_t194_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t194test;
        constexpr uint32_t send263 = 0x00622000u, entries263 = 0x00610000u, source263 = 0x00650000u;
        constexpr uint32_t words263[]{0x80000001u, 0x12345678u, 0xffffffffu, 0x76543210u,
                                      0x01020304u, 0x89abcdefu, 0x11223344u, 0x55667788u,
                                      0x98765432u, 0xabcdef01u, 0x13579bdfu, 0x2468ace0u};

        void readOnly263()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        template <auto Fn>
        void wait263(uint32_t entry, uint32_t command, unsigned words, bool pointer)
        {
            World world;
            readOnly263();
            const uint32_t client = kData_Sif_ClientQueue_t186, send = kData_Buf_ScreamRpcSend_t195;
            const uint32_t receive = kData_Obj_ScreamRpcReceive_t195;
            std::memset(mem(entries263), 0, 0x400u);
            put32(kData_Obj_SifRpcPackets_t175, 7u);
            put32(kData_Obj_SifRpcPackets_t175 + 4u, entries263);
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
            put32(kData_Ptr_QueueSend_t186, send263);
            put32(send263, 0u);
            std::memset(mem(send), 0xaa, 0x40u);
            for (unsigned i = 0; i < 12u; ++i) put32(source263 + i * 4u, words263[i]);
            bool replied = false;
            uint32_t result = 0;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                ::t176test::onWait(rt, [&] {
                    if (!replied && get32(client) != 0u && get32(entries263 + 0x28u) == receive)
                    {
                        replied = true;
                        GA2T_CHECK(get32(entries263 + 0x20u) == command);
                        GA2T_CHECK(get32(entries263 + 0x24u) == words * 4u);
                        put32(receive, 0xffffffffu);
                        put32(receive + 8u, 0xffffffffu);
                        put32(receive + 4u, 0x81234567u);
                        put32(get32(client) + 0x10u, 0u);
                    }
                });
                if (pointer) result = static_cast<uint32_t>(enter<Fn>(entry, c, rt, {source263}));
                else if (words) result = static_cast<uint32_t>(enter<Fn>(entry, c, rt, {0x1234567880000001ull}));
                else result = static_cast<uint32_t>(enter<Fn>(entry, c, rt, {}));
            });
            ::t176test::atCheckpoint() = nullptr;
            GA2T_CHECK(replied && result == 0x81234567u);
            for (unsigned i = 0; i < words; ++i) GA2T_CHECK(get32(send + 4u * i) == words263[i]);
            GA2T_CHECK(get32(send + 4u * words) == 0xaaaaaaaau);
        }

        void reply263(uint8_t *, R5900Context *c, PS2Runtime *)
        {
            set(*c, 2u, 0x00654000u);
            c->pc = static_cast<uint32_t>(get(*c, 31u));
        }

        void eh263()
        {
            World world;
            readOnly263();
            GA2T_CHECK(world.runtime.registerFunction(kAddr_eh_context_initialize, &reply263));
            put32(kData_Word_EhInfoFn_t111, kAddr_eh_context_initialize);
            put32(0x00654008u, 0x00655000u);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                GA2T_CHECK(static_cast<uint32_t>(enter<&Libgcc_GetDynamicHandlerChain_C05527>(
                    kAddr_Libgcc_GetDynamicHandlerChain_C05527, c, rt, {})) == 0x00654004u);
                GA2T_CHECK(static_cast<uint32_t>(enter<&Libc_CpExceptionInfo_C05589>(
                    kAddr_Libc_CpExceptionInfo_C05589, c, rt, {})) == 0x00655008u);
            });
        }

        void match263()
        {
            constexpr uint32_t a = 0x00651000u, b = 0x00651100u, text = 0x00651200u;
            for (uint32_t value : {0u, 0x80000001u, 0xffffffffu})
            {
                World world;
                readOnly263();
                put32(a, text);
                put32(b, text);
                std::memcpy(mem(text), "type", 5u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    const uint32_t got = static_cast<uint32_t>(enter<&Common_MatchExceptionValue_C05609>(
                        kAddr_Common_MatchExceptionValue_C05609, c, rt, {a, b, 0x1234567800000000ull | value}));
                    GA2T_CHECK(got == value);
                });
            }
        }
    }

    int runW263()
    {
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        wait263<&Sce_ScreamWait2C_C05463>(kAddr_Sce_ScreamWait2C_C05463, 0x2cu, 1u, false);
        wait263<&Sce_ScreamWait1_C05376>(kAddr_Sce_ScreamWait1_C05376, 0x1u, 0u, false);
        wait263<&Sce_ScreamWait26_C05377>(kAddr_Sce_ScreamWait26_C05377, 0x26u, 0u, false);
        wait263<&Sce_ScreamWait9_C05397>(kAddr_Sce_ScreamWait9_C05397, 0x9u, 0u, false);
        wait263<&Sce_ScreamWait3D_C05410>(kAddr_Sce_ScreamWait3D_C05410, 0x3du, 12u, true);
        wait263<&Sce_ScreamWait22_C05444>(kAddr_Sce_ScreamWait22_C05444, 0x22u, 0u, false);
        wait263<&Sce_ScreamWait28_C05458>(kAddr_Sce_ScreamWait28_C05458, 0x28u, 0u, false);
        wait263<&Sce_ScreamWait2F_C05466>(kAddr_Sce_ScreamWait2F_C05466, 0x2fu, 0u, false);
        wait263<&Sce_ScreamWait30_C05468>(kAddr_Sce_ScreamWait30_C05468, 0x30u, 0u, false);
        eh263();
        match263();
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW263);
}
GA2_END_DISC_NS
