// t261: synthetic Scream command, reply and frame registration fixtures.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_d1_support.h"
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
        constexpr uint32_t send261 = 0x00622000u, sendB261 = 0x00624000u;
        constexpr uint32_t rec261 = 0x00626000u, recB261 = 0x00627000u;

        void seed261()
        {
            t160test::seedPrintf();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, send261);
            put32(kData_Ptr_ScreamSend_t200 + 4u, sendB261);
            std::memset(mem(send261), 0xcc, 0x1200u);
            std::memset(mem(rec261), 0xcc, 0x1100u);
            put32(send261, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, rec261);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, recB261);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        template <auto Fn>
        void queue261(uint32_t entry, uint32_t command, bool callback, uint64_t cb, uint64_t data)
        {
            World world;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seed261();
            int32_t result = -1;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                if (callback)
                    result = static_cast<int32_t>(enter<Fn>(entry, c, rt, {cb, data}));
                else
                    result = static_cast<int32_t>(enter<Fn>(entry, c, rt, {}));
            });
            // The wrapper returns the commit/poll result: held queue, no RPC or load pending.
            GA2T_CHECK(result == 0);
            GA2T_CHECK(get32(send261 + 0x800u) == command);
            GA2T_CHECK(get32(send261 + 0x804u) == 0xccccccccu);
            GA2T_CHECK(get32(rec261 + 0x20u) == static_cast<uint32_t>(cb));
            GA2T_CHECK(get64(rec261 + 0x28u) == data);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x7fcu);
            GA2T_CHECK(get64(kSp - 0x10u) == kReturnTo);
        }

        template <auto Fn>
        void wait261(uint32_t entry, uint32_t command, bool two, uint32_t first, uint32_t second)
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
            put32(kData_Ptr_QueueSend_t186, send261);
            put32(send261, 0u);
            const uint32_t send = kData_Buf_ScreamRpcSend_t195;
            const uint32_t receive = kData_Obj_ScreamRpcReceive_t195;
            std::memset(mem(send), 0xaa, 0x40u);
            bool replied = false;
            uint32_t result = 0;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                ::t176test::onWait(rt, [&] {
                    if (!replied && get32(client) != 0u && get32(entries + 0x28u) == receive)
                    {
                        replied = true;
                        GA2T_CHECK(get32(entries + 0x20u) == command);
                        put32(receive, 0xffffffffu);
                        put32(receive + 8u, 0xffffffffu);
                        put32(receive + 4u, 0x1234u);
                        put32(get32(client) + 0x10u, 0u);
                    }
                });
                if (two)
                    result = static_cast<uint32_t>(enter<Fn>(entry, c, rt, {first, second}));
                else
                    result = static_cast<uint32_t>(enter<Fn>(entry, c, rt, {first}));
            });
            ::t176test::atCheckpoint() = nullptr;
            GA2T_CHECK(replied && result == 0x1234u);
            GA2T_CHECK(get32(send) == first);
            if (two) GA2T_CHECK(get32(send + 4u) == second);
            GA2T_CHECK(get32(send + (two ? 8u : 4u)) == 0xaaaaaaaau);
            GA2T_CHECK(get64(kSp - 0x10u) == kReturnTo);
        }

        void frame261()
        {
            World world;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            constexpr uint32_t top = 0x00a40000u, info = 0x00a32000u;
            d1::seedNewlibHeap(top, 0x4000u);
            const int lock = world.semaphore(1);
            const int sema = world.semaphore(1);
            put32(kData_HeapLockOwner, 0xffffffffu);
            put32(kData_HeapLockDepth, 0u);
            put32(kData_HeapLockSema, static_cast<uint32_t>(lock));
            const uint32_t semas[]{0x82fc00u, 0x54d740u, 0x831880u, 0x55bfc0u, 0x54ebc0u};
            const uint32_t heads[]{0x82fc98u, 0x54d7d8u, 0x831918u, 0x55c058u, 0x54ec58u};
            put32(semas[GA2_DISC], static_cast<uint32_t>(sema));
            put32(heads[GA2_DISC], 0x00a33000u);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                (void)enter<&Libgcc_RegisterFrame_C05559>(kAddr_Libgcc_RegisterFrame_C05559, c, rt, {info});
            });
            const uint32_t node = get32(heads[GA2_DISC]);
            GA2T_CHECK(node == top + 8u);
            GA2T_CHECK(get32(node) == 0u && get32(node + 4u) == 0u);
            GA2T_CHECK(get32(node + 8u) == info && get32(node + 0xcu) == info);
            GA2T_CHECK(get32(node + 0x10u) == 0u && get32(node + 0x14u) == 0x00a33000u);
            GA2T_CHECK(get64(kSp - 8u) == kReturnTo);
        }
    }
    int runW261()
    {
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        frame261();
        queue261<&Sce_ScreamCommand26_C05378>(kAddr_Sce_ScreamCommand26_C05378, 0x26u, true, 0x12345678u, 0x1122334455667788ull);
        queue261<&Sce_ScreamCommand9_C05398>(kAddr_Sce_ScreamCommand9_C05398, 0x9u, true, 0x12345678u, 0x1122334455667788ull);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait16_C05402>(kAddr_Sce_ScreamWait16_C05402, 0x16u, true, value, 0x76543210u);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait18_C05429>(kAddr_Sce_ScreamWait18_C05429, 0x18u, true, value, 0x76543210u);
        queue261<&Sce_ScreamCommand22_C05445>(kAddr_Sce_ScreamCommand22_C05445, 0x22u, true, 0x12345678u, 0x1122334455667788ull);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait29_C05459>(kAddr_Sce_ScreamWait29_C05459, 0x29u, true, value, 0x76543210u);
        queue261<&Sce_ScreamCommand2B_C05461>(kAddr_Sce_ScreamCommand2B_C05461, 0x2bu, false, 0u, 0u);
        queue261<&Sce_ScreamCommand2F_C05467>(kAddr_Sce_ScreamCommand2F_C05467, 0x2fu, true, 0x12345678u, 0x1122334455667788ull);
        queue261<&Sce_ScreamCommand30_C05469>(kAddr_Sce_ScreamCommand30_C05469, 0x30u, true, 0x12345678u, 0x1122334455667788ull);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait7_C05393>(kAddr_Sce_ScreamWait7_C05393, 0x7u, false, value, 0x76543210u);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait15_C05426>(kAddr_Sce_ScreamWait15_C05426, 0x15u, false, value, 0x76543210u);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait19_C05431>(kAddr_Sce_ScreamWait19_C05431, 0x19u, false, value, 0x76543210u);
        for (uint32_t value : {0u, 0x89abcdefu})
            wait261<&Sce_ScreamWait27_C05446>(kAddr_Sce_ScreamWait27_C05446, 0x27u, false, value, 0x76543210u);
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW261);
}
GA2_END_DISC_NS
