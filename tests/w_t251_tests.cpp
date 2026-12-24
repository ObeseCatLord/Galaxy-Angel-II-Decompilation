// t251: packet layouts and the ASN equality walk, using synthetic guest memory.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"
#include "w_t176_support.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t187.h"
#include "w_t181_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using ::t36test::get32;
        using ::t36test::put32;
        using ::t36test::mem;

        constexpr uint32_t send251 = 0x00a50000u, records251 = 0x00a52000u;
        constexpr uint32_t words251[]{0x11223344u, 0x89abcdefu, 0x10203040u, 0xfedcba98u,
                                       0x76543210u, 0x80000001u, 0x55667788u};

        uint64_t read64_251(uint32_t p)
        {
            uint64_t v;
            std::memcpy(&v, mem(p), sizeof(v));
            return v;
        }

        // Hold batched commands until their packet layout is checked.
        void seed251()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(send251), 0, 0x2000u);
            std::memset(mem(records251), 0, 0x100u);
            put32(kData_Word_QueueIndex_t186, 0u);
            put32(kData_Ptr_QueueSend_t186, send251);
            put32(kData_Ptr_QueueSend_t186 + 4u, send251);
            put32(kData_Ptr_ScreamRecords_t200, records251);
            put32(kData_Word_ScreamFree_t200, 0xffcu);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);

        }

        template <auto Fn>
        void packet251(uint32_t entry, uint32_t command, unsigned n, bool wait,
                       std::initializer_list<uint64_t> args, bool wide = false)
        {
            ::t169test::World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram) return;
            seed251();
            bool replied = false;
            const uint32_t client = kData_Sif_ClientQueue_t186;
            constexpr uint32_t entries = 0x00610000u;
            const uint32_t receive = kData_Obj_ScreamRpcReceive_t195;
            if (wait)
            {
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
                put32(kData_Ptr_QueueSend_t186, send251);
                put32(send251, 0u);
                const uint32_t send = kData_Buf_ScreamRpcSend_t195;
                std::memset(mem(send), 0xaa, 0x40u);
            }
            uint64_t result = 0u;
            world.run([&](R5900Context &ctx, PS2Runtime &rt) {
                if (wait)
                    ::t176test::onWait(rt, [&] {
                        if (!replied && get32(client) != 0u && get32(entries + 0x28u) == receive)
                        {
                            replied = true;
                            put32(receive, 0xffffffffu);
                            put32(receive + 8u, 0xffffffffu);
                            put32(receive + 4u, 0x12345678u);
                            put32(get32(client) + 0x10u, 0u);
                        }
                    });
                // SQ a3 in C05413 includes the high doubleword of the register.
                if (wide)
                    ctx.r[7] = _mm_set_epi64x(0x123456789abcdefll, 0);
                result = ::t169test::enter<Fn>(entry, ctx, rt, args);
            }, [](R5900Context &, PS2Runtime &) {}, 2);
            if (wait)
            {
                ::t176test::atCheckpoint() = nullptr;
                GA2T_CHECK(replied);
                GA2T_CHECK(static_cast<uint32_t>(result) == 0x12345678u);
                const uint32_t p = kData_Buf_ScreamRpcSend_t195;
                if (wide)
                {
                    GA2T_CHECK(get32(p) == words251[0]);
                    GA2T_CHECK(read64_251(p + 8u) == 0x0123456789abcdefull);
                    GA2T_CHECK(read64_251(p + 0x10u) == 0xfedcba9876543210ull);
                    GA2T_CHECK(read64_251(p + 0x18u) == 0x0123456789abcdefull);
                    GA2T_CHECK(get32(p + 0x20u) == words251[4]);
                }
                else
                    for (unsigned i = 0; i < n; ++i)
                        GA2T_CHECK(get32(p + 4u * i) == words251[i]);
            }
            else
            {
                GA2T_CHECK(static_cast<uint32_t>(result) == 0u);
                uint16_t id, size;
                std::memcpy(&id, mem(send251 + 4u), 2);
                std::memcpy(&size, mem(send251 + 6u), 2);
                GA2T_CHECK(id == command && size == 4u * n);
                GA2T_CHECK(get32(send251) == 1u);
                for (unsigned i = 0; i < n; ++i)
                    GA2T_CHECK(get32(send251 + 8u + 4u * i) == words251[i]);
            }
        }

        void packets251()
        {
            const auto w = [](unsigned i) { return static_cast<uint64_t>(words251[i]); };
#define PACKET251(F, C, N, WAIT, ...) packet251<&F>(kAddr_##F, C, N, WAIT, {__VA_ARGS__})
            PACKET251(Sce_ScreamCommand33Words3_C05400, 0x33u, 3, false, w(0), w(1), w(2));
            PACKET251(Sce_ScreamCommand17Words3_C05428, 0x17u, 3, false, w(0), w(1), w(2));
            PACKET251(Sce_ScreamCommand1EWords4_C05439, 0x1eu, 4, false, w(0), w(1), w(2), w(3));
            PACKET251(Sce_ScreamCommand1FWords5_C05440, 0x1fu, 5, false, w(0), w(1), w(2), w(3), w(4));
            PACKET251(Sce_ScreamCommand20Words4_C05441, 0x20u, 4, false, w(0), w(1), w(2), w(3));
            PACKET251(Sce_ScreamCommand21Words4_C05442, 0x21u, 4, false, w(0), w(1), w(2), w(3));
            PACKET251(Sce_ScreamCommand34Words5_C05455, 0x34u, 5, false, w(0), w(1), w(2), w(3), w(4));
            PACKET251(Sce_ScreamWait13Words6_C05404, 0xdu, 6, true, w(0), w(1), w(2), w(3), w(4), w(5));
            PACKET251(Sce_ScreamWait1DWords6_C05436, 0x1du, 6, true, w(0), w(1), w(2), w(3), w(4), w(5));
            PACKET251(Sce_ScreamWait31Words7_C05471, 0x31u, 7, true, w(0), w(1), w(2), w(3), w(4), w(5), w(6));
#undef PACKET251
            packet251<&Sce_ScreamWait3AWords_C05413>(kAddr_Sce_ScreamWait3AWords_C05413, 0x3au, 0x30u, true,
                {w(0), 0x0123456789abcdefull, w(2), 0xfedcba9876543210ull, w(4)}, true);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void walk251()
        {
            constexpr uint32_t table = 0x00a60000u, buckets = table + 0x100u, entry = table + 0x200u;
            for (unsigned mode = 0; mode < 3; ++mode)
            {
                t181test::Fixture f;
                GA2T_CHECK(f.env.ok);
                if (!f.env.ok) return;
                GA2T_CHECK(f.env.scope.runtime.registerFunction(kAddr_Unknown_EqualXor_C04476,
                    &::ga2::abi::callin<&Unknown_EqualXor_C04476, 0u>));
                std::memset(mem(table), 0, 0x300u);
                put32(table + 4u, mode == 0 ? 0u : 1u);
                put32(table + 8u, mode == 0 ? 0u : 1u);
                put32(table + 0xcu, buckets);
                put32(buckets, mode == 0 ? 0u : entry);
                if (mode != 0)
                {
                    // Callback compares the entry's second word with user. A match unlinks and frees it.
                    const uint32_t allocated = mode == 2 ? t181test::heapTake(0x10u) : entry;
                    put32(buckets, allocated);
                    put32(allocated + 4u, 0x11111111u);
                    put32(allocated + 8u, mode == 2 ? 0x33333333u : 0x22222222u);
                    put32(allocated + 0xcu, 0u);
                }
                f.env.prepare();
                (void)::t115test::invoke<&Asn_VisitAndRestoreWord8_C07243>(
                    f.env, true, kAddr_Asn_VisitAndRestoreWord8_C07243, gptr<void>(table), uint64_t{0x33333333u});
                GA2T_CHECK(get32(table + 8u) == (mode == 0 ? 0u : 1u));
                if (mode == 1) GA2T_CHECK(get32(buckets) == entry);
                if (mode == 2) GA2T_CHECK(get32(buckets) == 0u);
                GA2T_CHECK(f.env.preserved());
            }
        }
#endif
    }

    int runW251()
    {
        const int before = ::ga2test::counters().failures;
        packets251();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        walk251();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW251);
}
GA2_END_DISC_NS
