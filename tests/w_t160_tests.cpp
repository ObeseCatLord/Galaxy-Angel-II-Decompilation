// t160: cos / sin wrappers, sceSifResetIop / sceSifSyncIop, AxlPktSetCurrentPointer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t154.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t61.h"
#include "ga2/data_addr_wave_t66.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t21.h"
#include "ps2_runtime.h"
#include "w_strtod_env.h"
#include "w_t160_support.h"

#include <cmath>
#include <cstdio>

namespace ps2_stubs
{
    bool writeIopSifRegister(uint32_t reg, uint32_t value);
}

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t160test;

    namespace
    {
        // The SIF registers are process state: register 4 (boot status; writes only clear or set bits) and the two the reset
        // writes are put back.
        struct SifRegs
        {
            uint32_t boot, main, ms;
            SifRegs()
                : boot(static_cast<uint32_t>(sceSifGetReg(4u))),
                  main(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull))),
                  ms(static_cast<uint32_t>(sceSifGetReg(0xffffffff80000002ull)))
            {
            }
            static void setBoot(uint32_t value)
            {
                sceSifSetReg(4u, 0xffffffffu);
                ps2_stubs::writeIopSifRegister(4u, value);
            }
            ~SifRegs()
            {
                setBoot(boot);
                sceSifSetReg(0xffffffff80000000ull, main);
                sceSifSetReg(0xffffffff80000002ull, ms);
            }
        };

        constexpr uint32_t kRecords = 0x00920000u, kArgument = 0x00921000u;

        // One record in the builtin table and one in the other, each calling its own stub.
        void seedRecords()
        {
            put32(kData_Table_C06031, stubAddress(0));
            put32(kData_Table_C06031 + 4u, 0x111u);
            put32(kRecords, stubAddress(1));
            put32(kRecords + 4u, 0x222u);
            put32(kData_Ptr_C06031, kRecords);
            put32(kData_Ptr_C06031 + 4u, 1u);
        }

        bool records(unsigned first, unsigned second, uint64_t argument)
        {
            const auto &seen = stubs().seen;
            return seen.size() == 2u && seen[0].stub == first && seen[1].stub == second && seen[0].a0 == argument &&
                   seen[1].a0 == argument && seen[0].a1 == (first == 0u ? 0x111u : 0x222u) &&
                   seen[1].a1 == (second == 0u ? 0x111u : 0x222u);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // fdlibm's constants (e_rem_pio2.c, k_rem_pio2.c, k_sin.c, k_cos.c) at the slots the natives read.
        void seedTrig()
        {
            const uint64_t slots[15]{0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull, 0x3BA3198A2E037073ull,
                                     0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull, 0x3BA3198A2E037073ull,
                                     0x3FE45F306DC9C883ull, 0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull,
                                     0x3BA3198A2E037073ull, 0x3BA3198A2E000000ull, 0x397B839A252049C1ull};
            const uint32_t at[15]{kData_Dbl_C05487_00, kData_Dbl_C05487_01, kData_Dbl_C05487_02, kData_Dbl_C05487_03,
                                  kData_Dbl_C05487_04, kData_Dbl_C05487_05, kData_Dbl_C05487_06, kData_Dbl_C05487_07,
                                  kData_Dbl_C05487_08, kData_Dbl_C05487_09, kData_Dbl_C05487_10, kData_Dbl_C05487_11,
                                  kData_Dbl_C05487_12, kData_Dbl_C05487_13, kData_Dbl_C05487_14};
            for (unsigned i = 0; i < 15u; ++i)
                put64(at[i], slots[i]);
            const uint32_t npio2[32]{
                0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C, 0x4025FDBB, 0x402921FB,
                0x402C463A, 0x402F6A7A, 0x4031475C, 0x4032D97C, 0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB,
                0x403AB41B, 0x403C463A, 0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x404147AC, 0x4042106C, 0x4042D97C,
                0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB, 0x404858EB, 0x404921FB};
            for (unsigned i = 0; i < 32u; ++i)
                put32(kData_Tbl_Npio2Hw_C05487 + 4u * i, npio2[i]);
            const uint32_t twoOverPi[66]{
                0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB,
                0xC561B7, 0x246E3A, 0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5,
                0x2EBB44, 0x84E99C, 0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8,
                0x97FFDE, 0x05980F, 0xEF2F11, 0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D,
                0x7527BA, 0xC7EBE5, 0xF17B3D, 0x0739F7, 0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B,
                0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E, 0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880,
                0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B};
            for (unsigned i = 0; i < 66u; ++i)
                put32(kData_Tbl_Ipio2_C05487 + 4u * i, twoOverPi[i]);
            const uint32_t initJk[4]{2u, 3u, 4u, 6u};
            for (unsigned i = 0; i < 4u; ++i)
                put32(kData_Tbl_InitJkDouble + 4u * i, initJk[i]);
            const uint64_t pio2[8]{0x3FF921FB40000000ull, 0x3E74442D00000000ull, 0x3CF8469880000000ull,
                                   0x3B78CC5160000000ull, 0x39F01B8380000000ull, 0x387A252040000000ull,
                                   0x36E3822280000000ull, 0x3569F31D00000000ull};
            for (unsigned i = 0; i < 8u; ++i)
                put64(kData_Tbl_PIo2Double + 8u * i, pio2[i]);
            put64(kData_Val_FloorHuge, 0x7e37e43c8800759cull);
            put64(kData_Val_ScalbnTiny, 0x01a56e1fc2f8f359ull);
            put64(kData_Val_ScalbnHuge, 0x7e37e43c8800759cull);

            const double sine[7]{1.58969099521155010221e-10, -2.50507602534068634195e-08, 2.75573137070700676789e-06,
                                 -1.98412698298579493134e-04, 8.33333333332248946124e-03, -1.66666666666666324348e-01,
                                 -1.66666666666666324348e-01};
            const uint32_t sineAt[7]{kData_Dbl_KernelSin0_t108, kData_Dbl_KernelSin1_t108, kData_Dbl_KernelSin2_t108,
                                     kData_Dbl_KernelSin3_t108, kData_Dbl_KernelSin4_t108, kData_Dbl_KernelSin5_t108,
                                     kData_Dbl_KernelSin6_t108};
            for (unsigned i = 0; i < 7u; ++i)
                put64(sineAt[i], strtodenv::bits(sine[i]));
            const double cosine[6]{4.16666666666666019037e-02, -1.38888888888741095749e-03, 2.48015872894767294178e-05,
                                   -2.75573143513906633035e-07, 2.08757232129817482790e-09, -1.13596475577881948265e-11};
            const uint32_t cosineAt[6]{kData_Dbl_KernelCos_C1_t154, kData_Dbl_KernelCos_C2_t154, kData_Dbl_KernelCos_C3_t154,
                                       kData_Dbl_KernelCos_C4_t154, kData_Dbl_KernelCos_C5_t154, kData_Dbl_KernelCos_C6_t154};
            for (unsigned i = 0; i < 6u; ++i)
                put64(cosineAt[i], strtodenv::bits(cosine[i]));
        }
#endif
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // The expected value is assembled from the listing's cases over the kernels and __ieee754_rem_pio2, which have their own
    // tests; each case is also compared with the host's sine / cosine to catch a wrong kernel or sign.
    int runW160Trig()
    {
        const int before = counters().failures;
        const double inputs[]{0.0,    0.5,   -0.5,  0.78539816, -0.7853981,  0.7854,  1.0,   2.3,    3.9,    5.5,   -1.0,
                              -2.3,   -3.9,  -5.5,  100.0,      1e6,         -1e22,   INFINITY, -INFINITY, NAN};
        for (const bool sine : {false, true})
            for (const double x : inputs)
                for (const bool guest : {false, true})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        return counters().failures - before;
                    strtodenv::seedDivisionTables();
                    seedTrig();
                    w.env.prepare();
                    const uint64_t bits = strtodenv::bits(x);
                    const uint32_t high = static_cast<uint32_t>(bits >> 32) & 0x7fffffffu;
                    uint64_t expected;
                    if (high <= 0x3fe921fbu)
                        expected = sine ? Libc_kernel_sin(bits, 0u, 0) : Libc_kernel_cos(bits, 0u);
                    else if (high >= 0x7ff00000u)
                        expected = Libgcc_subdf3(bits, bits);
                    else
                    {
                        const uint32_t y = 0x00930000u;
                        const int32_t n = Libc_ieee754_rem_pio2(bits, gptr<uint64_t>(y));
                        uint64_t y0, y1;
                        std::memcpy(&y0, mem(y), 8);
                        std::memcpy(&y1, mem(y + 8u), 8);
                        const uint64_t s = Libc_kernel_sin(y0, y1, 1);
                        const uint64_t c = Libc_kernel_cos(y0, y1);
                        const uint64_t ns = Libgcc_subdf3(0u, s), nc = Libgcc_subdf3(0u, c);
                        const uint64_t cosTable[]{c, ns, nc, s};
                        const uint64_t sinTable[]{s, c, ns, nc};
                        expected = sine ? sinTable[n & 3] : cosTable[n & 3];
                    }
                    w.env.prepare();
                    const uint64_t got = sine ? invoke<&Libc_sin>(w.env, guest, kAddr_Libc_sin, bits)
                                              : invoke<&Libc_cos>(w.env, guest, kAddr_Libc_cos, bits);
                    GA2T_CHECK(got == expected);
                    GA2T_CHECK(!guest || w.env.preserved());
                    GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                    if (std::isfinite(x) && std::fabs(x) < 1000.0)
                    {
                        double value;
                        std::memcpy(&value, &got, 8);
                        GA2T_CHECK(std::fabs(value - (sine ? std::sin(x) : std::cos(x))) < 1e-9);
                    }
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Trig);
#endif

    int runW160SifSync()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
            for (const uint32_t boot : {0u, 0x00020000u, 0xfffbffffu, 0x00040000u, 0xffffffffu})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                w.env.prepare();
                const SifRegs regs;
                SifRegs::setBoot(boot);
                seedRecords();
                put32(kData_Word_2d251c, 0x55u);
                w.env.prepare();
                const uint64_t got = invoke<&sceSifSyncIop>(w.env, guest, kAddr_sceSifSyncIop);
                const bool ready = (boot & 0x40000u) != 0u;
                GA2T_CHECK(got == (ready ? 1u : 0u));
                GA2T_CHECK(get32(kData_Word_2d251c) == (ready ? 0u : 0x55u));
                GA2T_CHECK(ready ? records(0u, 1u, 1u) : stubs().seen.empty());
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160SifSync);

    int runW160SifReset()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *argument;
            int32_t mode;
            uint32_t destination;
            bool queued;
        };
        const Case cases[]{{"rom0:UDNL cdrom0:\\IOPRP.IMG;1", 0, 0x00001000u, true},
                           {"", -1, 0x00001000u, true},
                           {"a\x80z", 0x12345678, 0x00002000u, true},
                           {"ab", 7, 0x40000000u, false}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                w.env.prepare();
                const SifRegs regs;
                SifRegs::setBoot(0xffffffffu);
                sceSifSetReg(0xffffffff80000000ull, c.destination);
                sceSifSetReg(0xffffffff80000002ull, 0x99u);
                seedRecords();
                const uint32_t packet = kData_SifResetPacket_t160;
                std::memset(mem(packet), 0xEE, 0x80u);
                put64(packet, 0xEEEEEEEEEEEEEEEEull);
                putString(kArgument, c.argument);
                const uint32_t length = static_cast<uint32_t>(std::strlen(c.argument));
                w.env.prepare();
                const uint64_t got = invoke<&sceSifResetIop>(w.env, guest, kAddr_sceSifResetIop, gptr<const char>(kArgument),
                                                             c.mode);
                GA2T_CHECK(got == (c.queued ? 1u : 0u));
                GA2T_CHECK(records(1u, 0u, 0u));
                uint8_t expected[0x80];
                std::memset(expected, 0xEE, sizeof expected);
                const uint32_t zero = 0u, command = 0x80000003u, mode = static_cast<uint32_t>(c.mode);
                expected[0] = 0x68u;
                expected[1] = expected[2] = expected[3] = 0u;
                std::memcpy(expected + 4, &zero, 4); // +4 is cleared before the doubleword is read
                std::memcpy(expected + 8, &command, 4);
                std::memcpy(expected + 0x10, &length, 4);
                std::memcpy(expected + 0x14, &mode, 4);
                std::memcpy(expected + 0x18, c.argument, length);
                GA2T_CHECK(std::memcmp(mem(packet), expected, sizeof expected) == 0);
                // the descriptor at the frame base
                const uint32_t frame = kStack - 0x40u;
                GA2T_CHECK(get32(frame) == packet && get32(frame + 4u) == c.destination);
                GA2T_CHECK(get32(frame + 8u) == 0x68u && get32(frame + 0xCu) == 0x44u);
                const uint32_t boot = static_cast<uint32_t>(sceSifGetReg(4u));
                const uint32_t main = static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull));
                const uint32_t ms = static_cast<uint32_t>(sceSifGetReg(0xffffffff80000002ull));
                if (c.queued)
                {
                    GA2T_CHECK((boot & 0x00070000u) == 0u);
                    GA2T_CHECK(main == 0u && ms == 0u);
                }
                else
                {
                    GA2T_CHECK(boot == 0xfffbffffu);
                    GA2T_CHECK(main == c.destination && ms == 0x99u);
                }
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160SifReset);

    int runW160PacketPointer()
    {
        const int before = counters().failures;
        constexpr uint32_t kRecord = 0x00940000u;
        const uint32_t state = kData_AxlState_t160;
        for (const bool guest : {false, true})
            // 0: state bit set, 1: record initialised, 2: the assertion (pointer 0), 3: record already claimed (result 0)
            for (const int arm : {0, 1, 2, 3})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                seedPrintf();
                putString(kData_Str_AssertFormat_C04602_t160, "%s|%d|%s|%s");
                putString(kData_Str_AssertFile_C04602_t160, "file");
                putString(kData_Str_AssertFunction_C04602_t160, "function");
                putString(kData_Str_AssertExpression_C04602_t160, "expression");
                const uint32_t pointer = arm == 2 ? 0u : kRecord;
                put32(state, arm == 0 ? 0x81u : 0x80u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(state + 0x60u + 4u * i, 0x1000u + i);
                    put32(state + 0x70u + 4u * i, 0x2000u + i);
                }
                put32(kData_Word_2cf780, arm >= 2 ? 0x1234u : 0u);
                w.env.prepare();
                const uint64_t got =
                    invoke<&AxlPktSetCurrentPointer>(w.env, guest, kAddr_AxlPktSetCurrentPointer, gptr<void>(pointer));
                if (arm == 0)
                {
                    GA2T_CHECK(got == 0u);
                    GA2T_CHECK(get32(state) == 0x81u && get32(state + 0x60u) == 0x1000u && get32(state + 0x70u) == 0x2000u);
                }
                else
                {
                    GA2T_CHECK(got == 1u);
                    GA2T_CHECK(get32(state) == 0x81u);
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(get32(state + 0x70u + 4u * i) == 0x1000u + i);
                    GA2T_CHECK(get32(state + 0x60u) == pointer);
                    GA2T_CHECK(get32(state + 0x68u) == 0u && get32(state + 0x6Cu) == 0u);
                    GA2T_CHECK(get32(state + 0x64u) == (arm == 1 ? kRecord + 0x20u : 0u));
                }
                if (arm == 2)
                {
                    GA2T_CHECK(printed() == "file|1136|function|expression");
                    GA2T_CHECK(brokeAt(w.env.ctx, kAddr_AxlPktSetCurrentPointer + 0xA4u));
                }
                else
                {
                    GA2T_CHECK(printed().empty() && w.env.ctx.cop0_epc == 0u);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160PacketPointer);
} // namespace tests
GA2_END_DISC_NS
