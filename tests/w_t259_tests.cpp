// Synthetic objects for the t259 routines. Each invocation uses a fresh guest context.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t60.h"
#include "w_t176_support.h"
#include "w_t194_support.h"
#include "w_t115_support.h"
#include "w_d1_support.h"

#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace w259
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t obj = 0x00910000u, path = obj + 0x200u, source = obj + 0x300u;
        constexpr uint32_t poolRecord = obj + 0x1000u, table = obj + 0x2000u, context = obj + 0x3000u;
        constexpr uint32_t send = obj + 0x5000u, records = obj + 0x7000u;
        void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        void stream(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            std::memset(mem(obj), 0, 0x4000u);
            putText(path, "first.bin");
            putText(source, "second.bin");
            const uint32_t p = kData_Ptr_LoadPool_t216;
            std::memset(mem(p), 0, 0x30u);
            put32(p + 0x1cu, poolRecord);
            put32(p + 0x20u, poolRecord);
            put32(poolRecord, p + 0x1cu);
            put32(poolRecord + 4u, p + 0x1cu);
            put32(poolRecord + 8u, 0x123u);
            put32(p + 0x24u, p + 0x24u);
            put32(p + 0x28u, p + 0x24u);
            put32(p + 0x18u, 8u);
            put32(kData_Word_LoadTag_t216, 0x987u);
            auto request = [&](uint32_t a, uint32_t deferred) {
                return static_cast<int32_t>(invoke<&Axl_MsRequestRange_C04448>(
                    env, guest, kAddr_Axl_MsRequestRange_C04448, gptr<void>(obj), gptr<const char>(a),
                    0x123u, 0x45u, gptr<const char>(source), 0x67u, 0x89u, deferred));
            };
            GA2T_CHECK(request(path, 1u) == 1);
            GA2T_CHECK(get32(obj + 0x9cu) == 1u);
            GA2T_CHECK(get32(poolRecord) == 1u && get32(poolRecord + 8u) == 0x987u);
            GA2T_CHECK(get32(poolRecord + 0x10u) == obj);
            GA2T_CHECK(get32(poolRecord + 0x94u) == 0x123u && get32(poolRecord + 0x98u) == 0x45u);
            GA2T_CHECK(get32(poolRecord + 0x11cu) == 0x67u && get32(poolRecord + 0x120u) == 0x89u);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(poolRecord + 0x14u)), "first.bin") == 0);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(poolRecord + 0x9cu)), "second.bin") == 0);
            GA2T_CHECK(get32(p + 0x24u) == poolRecord && get32(p + 4u) == 1u);
            std::memset(mem(path), 'x', 128u);
            *mem(path + 128u) = 0u;
            GA2T_CHECK(request(path, 1u) == 0);
            // Immediate read rejects a count larger than the destination capacity.
            put32(obj + 0x98u, 0u);
            GA2T_CHECK(request(path, 0u) == 0 && get32(obj + 0x9cu) == 3u);
            // A pending record outside the dispatch table remains in the ring.
            const uint32_t active = poolRecord + 0x200u, output = poolRecord + 0x400u;
            std::memset(mem(active), 0, 0x300u);
            put32(p + 0x24u, active);
            put32(active + 4u, 8u);
            put32(active + 0x10u, output);
            (void)invoke<&Axl_PollMsRequest_C04446>(env, guest, kAddr_Axl_PollMsRequest_C04446);
            GA2T_CHECK(get32(p + 0x24u) == active && get32(output + 0x9cu) == 1u);
            // Empty pending ring: polling must not touch the free ring.
            put32(p + 0x24u, p + 0x24u);
            (void)invoke<&Axl_PollMsRequest_C04446>(env, guest, kAddr_Axl_PollMsRequest_C04446);
            GA2T_CHECK(get32(p + 0x24u) == p + 0x24u);
        }

        // A registered CIE supplies the old exception table to each unwound
        // state. The first advance is mandatory even for a handler at pc.
        void oldHandler(bool guest, bool outer)
        {
            ::t169test::World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            constexpr uint32_t cie = 0x00a32000u, fde = 0x00a32100u, object = 0x00a33000u;
            constexpr uint32_t index = 0x00a33100u, base = 0x00a38000u, top = 0x00a40000u;
            const uint32_t ex = obj, adjustment = obj + 0x80u;
            d1::seedNewlibHeap(top, 0x4000u);
            const int lock = world.semaphore(1), sema = world.semaphore(1);
            put32(kData_HeapLockOwner, 0xffffffffu);
            put32(kData_HeapLockDepth, 0u);
            put32(kData_HeapLockSema, static_cast<uint32_t>(lock));
            put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
            put32(kData_Ptr_FrameObjects_t215, object);
            std::memset(mem(cie), 0, 0x200u);
            std::memset(mem(context), 0, 0x480u);
            std::memset(mem(base), 0, 0x40u);
            std::memset(mem(ex), 0, 0x100u);
            std::memset(mem(table), 0, 0x40u);
            const uint32_t objWords[]{0x1000u, 0x1500u, 0x00999000u, index, 1u, 0u};
            std::memcpy(mem(object), objWords, sizeof objWords);
            put32(index, fde);
            // CIE: "eh" augmentation, table pointer, alignments 1/-8,
            // return column 31, CFA = r29 + 16, r31 at CFA - 8.
            put32(cie, 20u);
            const uint8_t cieBytes[]{1u, 'e', 'h', 0u};
            std::memcpy(mem(cie + 8u), cieBytes, sizeof cieBytes);
            put32(cie + 12u, table);
            const uint8_t rules[]{1u, 0x78u, 31u, 0x0cu, 29u, 16u, 0x9fu, 1u};
            std::memcpy(mem(cie + 16u), rules, sizeof rules);
            put32(fde, 12u);
            put32(fde + 4u, fde + 4u - cie);
            put32(fde + 8u, 0x1000u);
            put32(fde + 12u, 0x500u);
            std::memcpy(mem(kData_Str_CieAugEmpty), "", 1u);
            std::memcpy(mem(kData_Str_CieAugEh), "eh", 3u);
            put32(context, base);
            // The lookup uses the advanced frame's CIE, not context+4.
            put32(context + 4u, 0u);
            put64(base + 8u, 0x1335u);
            put32(ex + 8u, 0x80000010u);
            put32(table, outer ? 0x1300u : 0x1200u);
            put32(table + 4u, outer ? 0x1400u : 0x1300u);
            put32(table + 8u, 0x5550u);
            put32(table + 12u, 0xffffffffu);
            uint32_t handler = 0u;
            t194test::onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                if (guest)
                    handler = static_cast<uint32_t>(::t169test::enter<&throw_helper>(
                        kAddr_throw_helper, ctx, rt, {ex, 0x1234u, context, adjustment}));
                else
                {
                    ::ga2::g_env.ctx = &ctx;
                    ::t169test::set(ctx, 29u, ::t169test::kSp);
                    ::t169test::set(ctx, 31u, ::t169test::kReturnTo);
                    ctx.pc = 0x00400100u;
                    handler = throw_helper(gptr<void>(ex), 0x1234u, gptr<void>(context), gptr<uint64_t>(adjustment));
                }
            });
            GA2T_CHECK(handler == 0x5550u && get32(ex) == 0x5550u);
            GA2T_CHECK(get64(adjustment) == (outer ? 16u : 0u));
            GA2T_CHECK(world.count(sema) == 1);
        }

        constexpr uint32_t callbackSlot()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x2cfa18u;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x2ec018u;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x2d1518u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x2fa118u;
#else
            return 0x2ed0d8u;
#endif
        }
        void callback(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            put32(callbackSlot(), 0u);
            GA2T_CHECK(invoke<&Common_CallbackStart_C05051>(env, guest, kAddr_Common_CallbackStart_C05051) == 1u);
            put32(callbackSlot(), stubAddress(0));
            GA2T_CHECK(invoke<&Common_CallbackStart_C05051>(env, guest, kAddr_Common_CallbackStart_C05051) == 1u);
            GA2T_CHECK(stubs().seen.size() == 1u);
            if (!stubs().seen.empty())
                GA2T_CHECK(stubs().seen[0].a0 == 1u && stubs().seen[0].a1 == 0u);
            put32(callbackSlot(), 0u);
        }

        void flush(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            std::memset(mem(obj), 0, 0x200u);
            put16(obj + 0xcu, 8u);
            GA2T_CHECK(invoke<&Libc_lflush_C05650>(env, guest, kAddr_Libc_lflush_C05650, obj) == 0u);
            GA2T_CHECK(get32(obj + 0x54u) == 0u);
            put32(obj + 0x54u, obj + 0x100u);
            put32(obj + 0x138u, 1u);
            put16(obj + 0xcu, 9u);
            GA2T_CHECK(invoke<&Libc_lflush_C05650>(env, guest, kAddr_Libc_lflush_C05650, obj) == 0u);
        }

        void queueSeed()
        {
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, send);
            put32(kData_Ptr_ScreamRecords_t200, records);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_RpcPending_t159, 0u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            std::memset(mem(send), 0, 0x1000u);
            std::memset(mem(records), 0, 0x20u);
        }
        template <auto Fn>
        void wordCommand(Env &env, bool guest, uint32_t addr, uint16_t command)
        {
            queueSeed();
            (void)invoke<Fn>(env, guest, addr, 0x89abcdefu);
            GA2T_CHECK(get32(send) == 1u && get16(send + 0x800u) == command);
            GA2T_CHECK(get16(send + 0x802u) == 4u && get32(send + 0x804u) == 0x89abcdefu);
            GA2T_CHECK(get32(records) == 0u && get64(records + 8u) == 0u);
        }
        template <auto Fn>
        void callbackCommand(Env &env, bool guest, uint32_t addr, uint16_t command)
        {
            queueSeed();
            (void)invoke<Fn>(env, guest, addr, 0x12345678u, 0x123400u, 0x123456789abcdef0ull);
            GA2T_CHECK(get32(send) == 1u && get16(send + 0x800u) == command);
            GA2T_CHECK(get16(send + 0x802u) == 4u && get32(send + 0x804u) == 0x12345678u);
            GA2T_CHECK(get32(records) == 0x123400u && get64(records + 8u) == 0x123456789abcdef0ull);
        }
        void commands(bool guest)
        {
            Env env;
            if (!env.ok) return;
            env.prepare();
            callbackCommand<&Sce_ScreamCommand07_C05394>(env, guest, kAddr_Sce_ScreamCommand07_C05394, 7u);
            wordCommand<&Sce_ScreamCommand43_C05401>(env, guest, kAddr_Sce_ScreamCommand43_C05401, 0x43u);
            wordCommand<&Sce_ScreamCommand12_C05423>(env, guest, kAddr_Sce_ScreamCommand12_C05423, 0x12u);
            wordCommand<&Sce_ScreamCommand13_C05424>(env, guest, kAddr_Sce_ScreamCommand13_C05424, 0x13u);
            callbackCommand<&Sce_ScreamCommand19_C05432>(env, guest, kAddr_Sce_ScreamCommand19_C05432, 0x19u);
            wordCommand<&Sce_ScreamCommand23_C05443>(env, guest, kAddr_Sce_ScreamCommand23_C05443, 0x23u);
            wordCommand<&Sce_ScreamCommand2A_C05460>(env, guest, kAddr_Sce_ScreamCommand2A_C05460, 0x2au);
        }
        void waitCommand()
        {
            ::t169test::World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram) return;
            constexpr uint32_t entries = 0x00610000u;
            const uint32_t client = kData_Sif_ClientQueue_t186;
            const uint32_t receive = kData_Obj_ScreamRpcReceive_t195;
            const uint32_t sendBuffer = kData_Buf_ScreamRpcSend_t195;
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
            put32(kData_Ptr_QueueSend_t186, send);
            put32(send, 0u);
            std::memset(mem(sendBuffer), 0xaa, 0x40u);
            bool replied = false;
            uint32_t result = 0u;
            t194test::onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                ::t176test::onWait(rt, [&] {
                    if (!replied && get32(client) != 0u && get32(entries + 0x28u) == receive)
                    {
                        replied = true;
                        GA2T_CHECK(get32(entries + 0x20u) == 0x44u);
                        put32(receive, 0xffffffffu);
                        put32(receive + 8u, 0xffffffffu);
                        put32(receive + 4u, 0x1234ab80u);
                        put32(get32(client) + 0x10u, 0u);
                    }
                });
                result = static_cast<uint32_t>(::t169test::enter<&Sce_ScreamCommand44_C05418>(
                    kAddr_Sce_ScreamCommand44_C05418, ctx, rt, {0x76543210u}));
            });
            ::t176test::atCheckpoint() = nullptr;
            GA2T_CHECK(replied && result == 0xffffff80u);
            GA2T_CHECK(get32(sendBuffer) == 0x76543210u);
            GA2T_CHECK(get32(sendBuffer + 4u) == 0xaaaaaaaau);
        }
        void registration()
        {
            ::t169test::World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            constexpr uint32_t top = 0x00a40000u;
            d1::seedNewlibHeap(top, 0x4000u);
            const int lock = world.semaphore(1), sema = world.semaphore(1);
            put32(kData_HeapLockOwner, 0xffffffffu);
            put32(kData_HeapLockDepth, 0u);
            put32(kData_HeapLockSema, static_cast<uint32_t>(lock));
            const uint32_t semas[]{0x2d25fcu, 0x2eebfcu, 0x2d40fcu, 0x2fccfcu, 0x2efcbcu};
            const uint32_t heads[]{0x82fc98u, 0x54d7d8u, 0x831918u, 0x55c058u, 0x54ec58u};
            put32(semas[GA2_DISC], static_cast<uint32_t>(sema));
            put32(heads[GA2_DISC], 0x00920000u);
            t194test::onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                (void)::t169test::enter<&Libgcc_RegisterFrame_C05557>(
                    kAddr_Libgcc_RegisterFrame_C05557, ctx, rt, {obj});
            });
            const uint32_t node = get32(heads[GA2_DISC]);
            GA2T_CHECK(node == top + 8u);
            if (node == top + 8u)
            {
                GA2T_CHECK(get32(node + 8u) == obj && get32(node + 0x14u) == 0x00920000u);
                GA2T_CHECK(get32(node) == 0u && get32(node + 4u) == 0u);
                GA2T_CHECK(get32(node + 0xcu) == 0u && get32(node + 0x10u) == 0u);
            }
            GA2T_CHECK(world.count(sema) == 1);
        }
    }

    int runW259Functions()
    {
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        for (bool guest : {false, true})
        {
            w259::stream(guest);
            w259::oldHandler(guest, false);
            w259::oldHandler(guest, true);
            w259::callback(guest);
            w259::flush(guest);
            w259::commands(guest);
        }
        w259::waitCommand();
        w259::registration();
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW259Functions);
}
GA2_END_DISC_NS
