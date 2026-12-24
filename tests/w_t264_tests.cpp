// t264: synthetic entry, formatting, and callback fixtures.
#include "w_t115_support.h"
#include "w_t169_support.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t187.h"
#include "w_t197_support.h"
#include "w_t172_support.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t21.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t object = 0x00c40000u, table = 0x00c41000u, output = 0x00c42000u,
                           fmt = 0x00c43000u, args = 0x00c44000u, reent = 0x00c45000u,
                           send = 0x00c46000u, records = 0x00c48000u, pending = 0x00c4a000u;
        void text(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        void half(uint32_t at, uint16_t v) { std::memcpy(mem(at), &v, 2u); }
        uint32_t word(uint32_t at) { return get32(at); }

        void formatSeed()
        {
            constexpr uint32_t points[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            put32(kData_Ptr_Reent_t151, reent);
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(points[GA2_DISC], object);
            text(object, ".");
            std::memset(mem(reent), 0, 0x200u);
            put32(reent + 0x38u, 1u);
            std::memset(mem(output), 0x7e, 0x100u);
            text(fmt, "abc");
            put64(args, 0x8877665544332211ull);
        }

        struct Stop {};
        uint64_t observed;
        void stopSignal(uint8_t *, R5900Context *c, PS2Runtime *)
        {
            observed = get(*c, 4u);
            throw Stop{};
        }

        void screamSeed()
        {
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, send);
            put32(kData_Ptr_ScreamSend_t200 + 4u, send + 0x2000u);
            std::memset(mem(send), 0xcc, 0x2000u);
            std::memset(mem(records), 0xcc, 0x1100u);
            put32(send, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, records);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamPending_t200, pending);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
            put32(kData_Sif_ClientData_t159, pending);
            put32(kData_Sif_ClientData_t159 + 4u, 0x55u);
            put32(pending + 0x18u, 0x55u);
            put32(pending + 0x10u, 1u);
        }
    }

    int runW264Lib()
    {
        const int before = counters().failures;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return counters().failures - before;
            // A nonzero high word must affect the size test even when the low word is zero.
            for (uint64_t size : {uint64_t{0}, uint64_t{16}, uint64_t{0x100000010ull}})
            {
                formatSeed();
                env.prepare();
                const uint64_t r = invoke<&Libc_vsnprintf_r_C05690>(env, true, kAddr_Libc_vsnprintf_r_C05690,
                    gptr<void>(reent), gptr<char>(output), size, gptr<const char>(fmt), gptr<void>(args));
                GA2T_CHECK(r == 3u && env.preserved());
                if (size != 0u)
                    GA2T_CHECK(std::memcmp(mem(output), "abc", 4u) == 0);
                else
                    GA2T_CHECK(*mem(output) == 0x7eu);
            }
            formatSeed();
            env.prepare();
            GA2T_CHECK(invoke<&Libc_vsprintf_r_C05692>(env, true, kAddr_Libc_vsprintf_r_C05692,
                       gptr<void>(reent), gptr<char>(output), gptr<const char>(fmt), gptr<void>(args)) == 3u);
            GA2T_CHECK(std::memcmp(mem(output), "abc", 4u) == 0 && env.preserved());

            put32(kData_Ptr_Reent_t151, reent);
            text(kData_Str_LocaleC_t107, "C");
            text(kData_Str_LocaleOther_t107, "POSIX");
            text(fmt, "C");
            env.prepare();
            GA2T_CHECK(invoke<&Libc_SetlocaleEntry_C05702>(env, true, kAddr_Libc_SetlocaleEntry_C05702,
                       uint64_t{0x80000003u}, uint64_t{fmt}) == kData_Str_LocaleC_t107);
            GA2T_CHECK(word(reent + 0x30u) == 0x80000003u && word(reent + 0x34u) == fmt);
            text(fmt, "bad");
            env.prepare();
            GA2T_CHECK(invoke<&Libc_SetlocaleEntry_C05702>(env, true, kAddr_Libc_SetlocaleEntry_C05702,
                       uint64_t{2}, uint64_t{fmt}) == 0u);
            GA2T_CHECK(word(reent + 0x30u) == 0x80000003u && env.preserved());
            env.prepare();
            GA2T_CHECK(invoke<&Libc_SetlocaleEntry_C05702>(env, true, kAddr_Libc_SetlocaleEntry_C05702,
                       uint64_t{2}, uint64_t{0}) == kData_Str_LocaleC_t107);
        }
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return counters().failures - before;
            put32(object + 4u, table);
            half(table + 0x20u, 0xfff0u);
            put32(table + 0x24u, stubAddress(0));
            stubs().results[0] = {0x1234567887654321ull};
            env.prepare();
            GA2T_CHECK(invoke<&Libc_CallAdjustedEntry_C06664>(env, true, kAddr_Libc_CallAdjustedEntry_C06664,
                       gptr<void>(object), int64_t{-1}, uint64_t{0x9999}, uint64_t{4}, uint64_t{7}) == 0x1234567887654321ull);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == sx(object - 16u));
            for (int64_t index : {int64_t{-2}, int64_t{0}, int64_t{3}, int64_t{0x100000003ull}})
            {
                env.prepare();
                const uint64_t result = invoke<&Libc_CallAdjustedEntry_C06664>(env, true, kAddr_Libc_CallAdjustedEntry_C06664,
                    gptr<void>(object), index, uint64_t{0}, uint64_t{0x123400000004ull}, uint64_t{0x567800000007ull});
                GA2T_CHECK(result == (index == 3 ? 6u : 1u));
            }
            GA2T_CHECK(stubs().seen.size() == 1u && env.preserved());

            put32(kData_Word_EhInfoFn_t111, stubAddress(1));
            stubs().results[1] = {object};
            put32(object + 8u, 0x87654321u);
            env.prepare();
            GA2T_CHECK(invoke<&Libc_EhInfoWord_C05590>(env, true, kAddr_Libc_EhInfoWord_C05590) == sx(0x87654321u));
        }
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return counters().failures - before;
            GA2T_CHECK(env.scope.runtime.registerFunction(stubAddress(0), &stopSignal));
            put32(kData_Ptr_Reent_t201, reent);
            put32(reent + 0x1d4u, table);
            put32(table + 6u * 4u, stubAddress(0));
            observed = 0u;
            bool stopped = false;
            env.prepare();
            try { invoke<&Libc_AbortEntry_C05514>(env, true, kAddr_Libc_AbortEntry_C05514); }
            catch (const Stop &) { stopped = true; }
            ::ga2::g_env.ctx = &env.ctx;
            GA2T_CHECK(stopped && observed == 6u && word(table + 24u) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW264Lib);

    int runW264Sdk()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        screamSeed();
        const uint32_t words[]{0x11223344u, 0x80000002u, 0xffffffffu, 4u, 0x87654321u, 6u};
        env.prepare();
        const uint64_t r = invoke<&Sce_ScreamCommandEntry_C05437>(env, true, kAddr_Sce_ScreamCommandEntry_C05437,
            words[0], words[1], words[2], words[3], words[4], words[5]);
        GA2T_CHECK(r == 1u && word(send + 0x800u) == 0x0018001du);
        for (uint32_t i = 0; i < 6u; ++i)
            GA2T_CHECK(word(send + 0x804u + i * 4u) == words[i]);
        GA2T_CHECK(word(records + 0x20u) == 0u && get64(records + 0x28u) == 0u && env.preserved());

        // Poll sees a pending RPC and does not send; the wrapper clears the hold word first.
        put32(kData_Word_RpcPending_t159, pending);
        put32(kData_Word_ScreamHold_t200, 0x1234u);
        env.prepare();
        set(env.ctx, 28u, kData_Word_ScreamHold_t200 + 0x7fbcu);
        GA2T_CHECK(invoke<&Sce_ScreamPollEntry_C05452>(env, true, kAddr_Sce_ScreamPollEntry_C05452) == 1u);
        GA2T_CHECK(word(kData_Word_ScreamHold_t200) == 0u);
        // Bound loader with three distinct words takes the early error without an IOP request.
        put32(kData_Word_LfBound_t190, 0u);
        put32(kData_Word_834068, 1u);
        put32(kData_Word_2d2518, 2u);
        put32(kData_Word_2d25dc, table);
        put32(table, 3u);
        env.prepare();
        GA2T_CHECK(static_cast<int32_t>(invoke<&Sce_LoadModuleEntry_C05950>(env, true, kAddr_Sce_LoadModuleEntry_C05950,
                   gptr<const char>(fmt), int64_t{0x100000002ll}, gptr<const void>(args), gptr<int32_t>(output))) == -65540);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW264Sdk);

    int runW264ModulePayload()
    {
        const int before = counters().failures;
        for (const int64_t length : {int64_t{5}, int64_t{0x100000000ll}})
        {
            ::t169test::World world;
            constexpr uint32_t rpcEntries = 0x00c60000u, server = 0x00020000u, command = 0x00030000u;
            const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            std::memset(mem(rpcEntries), 0, 0x400u);
            put32(kData_Obj_SifRpcPackets_t175, 7u);
            put32(kData_Obj_SifRpcPackets_t175 + 4u, rpcEntries);
            put32(kData_Obj_SifRpcPackets_t175 + 8u, 4u);
            put32(kData_Word_SifCmdData_t157, command);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, server);
            put32(client + 0x24u, 0x11223344u);
            put32(kData_Word_LfBound_t190, 0u);
            put32(kData_Word_834068, 0u);
            put32(kData_Word_2d2518, 0u);
            put32(kData_Word_2d25dc, object);
            put32(object, 0u);
            std::memset(mem(block), 0xaa, 0x200u);
            text(fmt, "host:module");
            for (uint32_t i = 0; i < 0x100u; ++i) *mem(args + i) = static_cast<uint8_t>(i + 1u);
            put32(output, 0x5555u);
            int32_t result = 0;
            unsigned served = 0u;
            world.run([&](R5900Context &c, PS2Runtime &rt) {
                result = static_cast<int32_t>(::t169test::enter<&Sce_LoadModuleEntry_C05950>(
                    kAddr_Sce_LoadModuleEntry_C05950, c, rt,
                    {fmt, static_cast<uint64_t>(length), args, output}));
            }, [&](R5900Context &c, PS2Runtime &) {
                ::ga2::g_env.ctx = &c;
                for (unsigned tries = 0; tries < 2000000u && served == 0u; ++tries)
                {
                    const int id = static_cast<int32_t>(get32(client + 8u));
                    const auto *sema = id > 0 ? world.runtime.eeScheduler().semaphore(id) : nullptr;
                    if (sema && sema->waiters.size() == 1u)
                    {
                        GA2T_CHECK(get32(rpcEntries + 0x20u) == 0u);
                        GA2T_CHECK(get32(rpcEntries + 0x24u) == 0x200u &&
                                   get32(rpcEntries + 0x28u) == block && get32(rpcEntries + 0x2cu) == 8u);
                        const uint32_t copied = length == 5 ? 5u : 0xfcu;
                        GA2T_CHECK(get32(block) == copied && std::memcmp(mem(block + 8u), "host:module", 12u) == 0);
                        GA2T_CHECK(std::memcmp(mem(block + 0x104u), mem(args), copied) == 0);
                        put32(block, 0x31u);
                        put32(block + 4u, 0x62u);
                        ++served;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                    else ::ga2::abi::spin(64u);
                }
            });
            GA2T_CHECK(served == 1u && result == 0x31 && get32(output) == 0x62u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW264ModulePayload);

    int runW264Game()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        constexpr uint32_t ring = 0x00c50000u, chunk = 0x00c51000u, renderer = 0x00c53000u,
                           entries = 0x00c54000u, allocator = 0x00c55000u, block = 0x00c56000u;
        constexpr uint32_t modes[]{0x2da3c8u, 0x2f6bd8u, 0x2dbf48u, 0x304e58u, 0x2f7cd8u};
        t172test::openPacketState(0x00c58000u);
        t197test::openPacket();
        put32(kData_PacketState_t171 + 4u, 0x00c58000u);
        put32(kData_Obj_Chunks_C04762 + 4u, chunk);
        put32(kData_Obj_Chunks_C04762 + 8u, 100u);
        put32(chunk + 8u, chunk + 0x1000u);
        put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
        put32(kData_AxlBss - 0x370u, renderer);
        for (uint32_t i = 0; i < 0x100u; i += 4u)
            put32(renderer + i, stubAddress(1));
        GA2T_CHECK(env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
        put32(renderer + 0x20u, t197test::kRoom);
        put32(renderer + 0x3cu, stubAddress(2));
        put32(renderer + 0x40u, stubAddress(3));
        put32(kData_Word_7fd7f8_t118, 3u);
        for (uint32_t i = 0; i < 8u; ++i)
        {
            put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
            put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
            put32(modes[GA2_DISC] + 4u * i, i == 2u ? 0x12u : 2u + i);
        }
        const float sine[]{2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
        for (uint32_t i = 0; i < 4u; ++i)
            put32(kData_AxlSinCoefs + 4u * i, floatBitsOf(sine[i]));
        AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), entries, 0x400u, 0x80u);
        put32(kData_Ptr_DisplayListAlloc_t197, allocator);
        put32(allocator, 0x1234abcdu);
        put32(allocator + 4u, stubAddress(0));
        put32(kData_Word_DisplayListTag_t197, 0x44332211u);
        stubs().results[0] = {block, block + 0x2000u};
        stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
        put32(ring, ring);
        put32(ring + 4u, ring);
        std::memset(mem(object), 0x5a, 0x100u);
        env.prepare();
        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        ::ga2::g_env.ctx = &env.ctx;
        invoke<&Game_SetHexagonPanel_C01290>(env, true, kAddr_Game_SetHexagonPanel_C01290,
                                            gptr<void>(object), ring);
        GA2T_CHECK(word(object) == ring && word(object + 8u) == entries + 0x380u &&
                   word(object + 4u) == entries + 0x300u && word(object + 0x9cu) == 0x3f800000u);
        GA2T_CHECK(word(entries + 0x380u + 0x28u) == block &&
                   word(entries + 0x300u + 0x28u) == block + 0x2000u);
        GA2T_CHECK(stubs().served[0] == 2u && env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW264Game);

    int runW264Common()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        // A busy flush in nonblocking mode releases the lock without sending.
        put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
        put32(kData_Word_2cdc18, 1u);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t queue = 0x2ce418u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t queue = 0x2eaa18u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t queue = 0x2cff18u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t queue = 0x2f8b18u;
#else
        constexpr uint32_t queue = 0x2ebad8u;
#endif
        half(queue, 0u);
        env.prepare();
        GA2T_CHECK(static_cast<int32_t>(invoke<&Game_FlushSoundEntry_C04301>(env, true,
                   kAddr_Game_FlushSoundEntry_C04301, uint64_t{0x100000000ull})) == -1);
        GA2T_CHECK(word(kData_Word_SoundLockOwner_t165) == 0xffffffffu && env.preserved());
        text(fmt, "same");
        text(args, "same");
        put32(object, fmt);
        put32(table, args);
        env.prepare();
        GA2T_CHECK(invoke<&Common_StringSlotsDifferent_C06655>(env, true, kAddr_Common_StringSlotsDifferent_C06655,
                   uint64_t{object}, uint64_t{table}) == 0u);
        text(args, "different");
        env.prepare();
        GA2T_CHECK(invoke<&Common_StringSlotsDifferent_C06655>(env, true, kAddr_Common_StringSlotsDifferent_C06655,
                   uint64_t{object}, uint64_t{table}) == 1u);
        env.prepare();
        GA2T_CHECK(invoke<&Common_StringSlotsDifferent_C06655>(env, true, kAddr_Common_StringSlotsDifferent_C06655,
                   uint64_t{0x100000000ull}, uint64_t{0x100000000ull}) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW264Common);
}
GA2_END_DISC_NS
