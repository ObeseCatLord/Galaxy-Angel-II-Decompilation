// Synthetic packet, display and callback cases for t253.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t253.h"
#include "w_t162_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kDst253 = 0x00980000u, kChannel253 = 0x00990000u, kAtomic253 = 0x009a0000u;
        constexpr uint32_t blocks253[5] = {0x2cf440u, 0x2eba40u, 0x2d0f40u, 0x2f9b40u, 0x2ecb00u};
        constexpr uint32_t blocks8253[5] = {0x2cf6f0u, 0x2ebcf0u, 0x2d11f0u, 0x2f9df0u, 0x2ecdb0u};
        // C04833: handler, semaphore at handler +4, wait word at handler -8.
        constexpr uint32_t handlers253[5] = {0x2cf778u, 0x2ebd78u, 0x2d1278u, 0x2f9e78u, 0x2ece38u};
        void readOnly253()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }
        void seedPacket253()
        {
            const uint32_t s = kData_StateBlock_7f8d20;
            put32(s, 1u); // no buffer flip
            put32(s + 0x64u, kDst253);
            put32(s + 0x68u, kDst253 - 0x10u);
            put32(s + 0x6cu, 0u);
        }
    }

    int runW253Packets()
    {
        const int before = counters().failures;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                readOnly253();
                put32(0u, 0x40u);
                put32(0x20u, 0x55u);
                put32(0x30u, 0u);
                put32(kData_SceTable10 + 12u, kChannel253);
                env.prepare();
                const uint64_t got = invoke<&Axl_SendDmaTableChannel_C04621>(
                    env, true, kAddr_Axl_SendDmaTableChannel_C04621, uint64_t{10}, 0x70000120u, uint64_t{0});
                GA2T_CHECK(static_cast<uint32_t>(got) == 0x105u && get32(0u) == 0x105u);
                GA2T_CHECK(get32(0x20u) == 0u && get32(0x30u) == 0x80000120u);
            }
        }
        for (unsigned which = 0; which < 3; ++which)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            readOnly253();
            seedPacket253();
            std::memset(mem(kDst253), 0xff, 0x100u);
            env.prepare();
            uint64_t got;
            if (which == 0u)
                got = invoke<&Axl_WritePacketWord3_C04612>(env, true, kAddr_Axl_WritePacketWord3_C04612,
                                                           0x12345678u, 0x81020304u);
            else if (which == 1u)
                got = invoke<&Axl_WritePacketWord4_C04613>(env, true, kAddr_Axl_WritePacketWord4_C04613,
                                                           0x12345678u, 0x81020304u);
            else
                got = invoke<&Axl_WritePacketWords_C04614>(env, true, kAddr_Axl_WritePacketWords_C04614,
                                                            0x81020304u, 0x12345678u);
            const uint32_t low = which == 0u ? 0xb1020304u : which == 1u ? 0xc1020304u : 0x12345678u;
            const uint32_t high = which == 2u ? 0x81020304u : 0x12345678u;
            GA2T_CHECK(got == 1u && get32(kDst253) == low && get32(kDst253 + 4u) == high);
            GA2T_CHECK(get64(kDst253 + 8u) == 0u && get32(kData_StateBlock_7f8d20 + 0x64u) == kDst253 + 0x10u);
            GA2T_CHECK(env.preserved());
        }
        for (uint64_t flag : {0ull, 0x100000000ull})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            readOnly253();
            put32(kData_SceTable10 + 12u, kChannel253);
            put32(kChannel253, 0x40u);
            put32(kChannel253 + 0x20u, 0x55u);
            put32(kChannel253 + 0x30u, 0u);
            env.prepare();
            const uint64_t got = invoke<&Axl_SendDmaTableChannel_C04621>(
                env, true, kAddr_Axl_SendDmaTableChannel_C04621, 3u, 0x70000120u, flag);
            const uint32_t expected = flag ? 0x145u : 0x105u;
            GA2T_CHECK(static_cast<uint32_t>(got) == expected && get32(kChannel253) == expected);
            GA2T_CHECK(get32(kChannel253 + 0x20u) == 0u && get32(kChannel253 + 0x30u) == 0x80000120u);
            GA2T_CHECK(env.preserved());
        }
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                readOnly253();
                put32(0u, 0x40u);
                put32(0x20u, 0x55u);
                put32(0x30u, 0u);
                put32(kData_SceTable10 + 12u, kChannel253);
                env.prepare();
                const uint64_t got = invoke<&Axl_SendDmaTableChannel_C04621>(
                    env, true, kAddr_Axl_SendDmaTableChannel_C04621, 0x100000003ull, 0x70000120u, uint64_t{0});
                GA2T_CHECK(static_cast<uint32_t>(got) == 0x105u && get32(0u) == 0x105u);
                GA2T_CHECK(get32(0x20u) == 0u && get32(0x30u) == 0x80000120u);
            }
        }
        for (unsigned which = 0; which < 3; ++which)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            readOnly253();
            seedPacket253();
            const uint32_t src = which == 2u ? blocks8253[GA2_DISC] : blocks253[GA2_DISC];
            const uint32_t bytes = which == 2u ? 0x80u : 0x60u;
            for (uint32_t i = 0u; i < bytes; ++i)
                *mem(src + i) = static_cast<uint8_t>(i ^ 0xa5u);
            put32(kData_StateBlock_7f8d20 + 0x6cu, kDst253);
            env.prepare();
            uint64_t got;
            if (which == 0u)
                got = invoke<&Axl_CopyBlock6A_C04779>(env, true, kAddr_Axl_CopyBlock6A_C04779);
            else if (which == 1u)
                got = invoke<&Axl_CopyBlock6B_C04780>(env, true, kAddr_Axl_CopyBlock6B_C04780);
            else
                got = invoke<&Axl_CopyBlock8_C04792>(env, true, kAddr_Axl_CopyBlock8_C04792);
            GA2T_CHECK(static_cast<uint32_t>(got) == kDst253);
            GA2T_CHECK(std::memcmp(mem(src), mem(kDst253), bytes) == 0);
            GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x6cu) == kDst253 + bytes);
            GA2T_CHECK(env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW253Packets);

    int runW253Display()
    {
        const int before = counters().failures;
        for (unsigned active = 0; active < 2; ++active)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            readOnly253();
            const uint32_t h = handlers253[GA2_DISC];
            GA2T_CHECK(kData_DisplayFlag_t208 == h && kData_DisplaySema_t208 == h + 4u &&
                       kData_DisplayCount_t208 == h - 8u);
            auto &scheduler = env.scope.runtime.eeScheduler();
            scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
            const int sema = scheduler.createSemaphore(1, 1, 0u, 0u);
            GA2T_CHECK(sema > 0);
            put32(h, active ? 17u : 0xffffffffu);
            put32(h + 4u, static_cast<uint32_t>(sema));
            put32(h - 8u, 0x1234u);
            env.prepare();
            (void)invoke<&Axl_RemoveDisplayHandler_C04833>(env, true, kAddr_Axl_RemoveDisplayHandler_C04833);
            GA2T_CHECK(get32(h) == 0xffffffffu);
            GA2T_CHECK(get32(h + 4u) == (active ? 0xffffffffu : static_cast<uint32_t>(sema)));
            GA2T_CHECK(get32(h - 8u) == (active ? 0u : 0x1234u));
            GA2T_CHECK((scheduler.semaphore(sema) == nullptr) == (active != 0u));
            GA2T_CHECK(env.preserved());
        }
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                readOnly253();
                put32(kAtomic253 + 4u, 0u);
                env.prepare();
                (void)invoke<&AxlAtomicSetRenderCallBack>(env, true, kAddr_AxlAtomicSetRenderCallBack,
                                                         static_cast<uint64_t>(kAtomic253), 0x89abcdefu);
                GA2T_CHECK(get32(kAtomic253 + 4u) == 0x89abcdefu && env.preserved());
                env.prepare();
                const uint64_t got = invoke<&AxlAtomicGetRenderCallBack>(env, true, kAddr_AxlAtomicGetRenderCallBack,
                                                                          static_cast<uint64_t>(kAtomic253));
                GA2T_CHECK(static_cast<uint32_t>(got) == 0x89abcdefu && env.preserved());
            }
        }
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                readOnly253();
                env.prepare();
                (void)invoke<&AxlAtomicSetRenderCallBack>(env, true, kAddr_AxlAtomicSetRenderCallBack,
                                                         0x100000000ull, 0x55667788u);
                GA2T_CHECK(get32(4u) == 0x55667788u);
                env.prepare();
                const uint64_t got = invoke<&AxlAtomicGetRenderCallBack>(env, true, kAddr_AxlAtomicGetRenderCallBack,
                                                                       0x100000000ull);
                GA2T_CHECK(static_cast<uint32_t>(got) == 0x55667788u);
            }
        }
        for (bool setter : {false, true})
        {
            t162test::World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                continue;
            readOnly253();
            const char *fmt = "A %x %x %x %x;";
            t162test::text(kData_Str_ClumpFmt_t157, fmt);
            put32(4u, 0x12345678u);
            w.env.prepare();
            if (setter)
                (void)invoke<&AxlAtomicSetRenderCallBack>(w.env, true, kAddr_AxlAtomicSetRenderCallBack,
                                                         uint64_t{0}, 0x11223344u);
            else
                (void)invoke<&AxlAtomicGetRenderCallBack>(w.env, true, kAddr_AxlAtomicGetRenderCallBack, uint64_t{0});
            GA2T_CHECK(w.lastBreak() == (setter ? kAddr_AxlAtomicSetRenderCallBack + 0x44u
                                                : kAddr_AxlAtomicGetRenderCallBack + 0x3cu));
            GA2T_CHECK(get32(4u) == (setter ? 0x11223344u : 0x12345678u));
            constexpr uint32_t files[5] = {0x2ebcb8u, 0x309458u, 0x2ed958u, 0x317cc8u, 0x30a8e8u};
            constexpr uint32_t exprs[5] = {0x2ebc08u, 0x3093a8u, 0x2ed8a8u, 0x317c18u, 0x30a838u};
            constexpr uint32_t sets[5] = {0x2ebef8u, 0x309698u, 0x2edb98u, 0x317f08u, 0x30ab28u};
            constexpr uint32_t gets[5] = {0x2ebf18u, 0x3096b8u, 0x2edbb8u, 0x317f28u, 0x30ab48u};
            const bool later = GA2_DISC != 0 && GA2_DISC != 2;
            const uint32_t line = (setter ? 0x5b0u : 0x5c0u) + (later ? 3u : 0u);
            GA2T_CHECK(w.out() == t162test::format(fmt, files[GA2_DISC], line,
                                                  setter ? sets[GA2_DISC] : gets[GA2_DISC], exprs[GA2_DISC]));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW253Display);

    int runW253Tex()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        readOnly253();
        seedPacket253();
        const uint32_t state = kData_Obj_ClumpPlg_t161, packet = kData_Tex2Packet_t171;
        put32(state + 4u, 1u);
        put32(state + 0xcu, 2u);
        put32(state + 0x10u, 3u);
        std::memset(mem(packet), 0xff, 0x50u);
        put16(packet, 0u);
        env.prepare();
        const uint64_t got = invoke<&Axl_ResetTex2Regs_C04954>(env, true, kAddr_Axl_ResetTex2Regs_C04954);
        GA2T_CHECK(got == 1u && get32(state + 4u) == 0u && get32(state + 0xcu) == 0u && get32(state + 0x10u) == 0u);
        GA2T_CHECK(get64(packet + 0x20u) == 0u && get64(packet + 0x28u) == 0x16u);
        GA2T_CHECK(get64(packet + 0x30u) == 0u && get64(packet + 0x38u) == 0x17u);
        GA2T_CHECK(get64(packet + 0x40u) == 0u && get32(kData_StateBlock_7f8d20 + 0x64u) == kDst253 + 0x10u);
        GA2T_CHECK(env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW253Tex);
}
GA2_END_DISC_NS
