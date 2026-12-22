// t170: C00944 (flag wait then WakeupThread), C04572 (DMA handler), C00066 (matrix to quaternion), C05277 (_ch4dma).
//
// Runtime register behaviour used here (ps2_memory.cpp): a D_STAT write clears the status bits written as one; a D9_CHCR
// or D4_CHCR write without STR, and D4 MADR/QWC writes, are stored and read back; a D4_CHCR start (0x101) is stored with
// STR set while the IPU asks for no data, so MADR and QWC stay as written.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t82.h"
#include "w_t170_support.h"

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kEie = 0x00010000u;
        constexpr uint32_t kObj = 0x00900000u;
    }

    // ---------------------------------------------------------------- C00944
    int runW170AwaitFlag()
    {
        const int before = counters().failures;
        // flag already clear: no wait; as a guest entry and as a C++ call, with thread ids the kernel rejects
        for (const bool guest : {true, false})
        {
            for (const uint32_t id : {0u, 0x80000000u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                env.prepare();
                put32(kData_Flag_C00944, 0u);
                put32(kData_Id_C00944, id);
                const uint64_t got = invoke<&Common_AwaitFlagWakeThread_C00944>(env, guest, kAddr_Common_AwaitFlagWakeThread_C00944);
                // the runtime's answers: id 0 is illegal (-406), an id no thread has is unknown (-407)
                GA2T_CHECK(static_cast<int64_t>(got) == (id == 0u ? -406 : -407));
                GA2T_CHECK(get32(kData_Flag_C00944) == 2u);
                GA2T_CHECK(get32(kData_Id_C00944) == 0xffffffffu);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        }
        // flag clear at entry, and flag cleared by another thread while the native waits
        for (const bool waits : {false, true})
        {
            t170::World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            put32(kData_Flag_C00944, waits ? 1u : 0u);
            int target = 0;
            bool done = false, sawWait = false;
            uint64_t result = 1u;
            const auto makeTarget = [&](R5900Context &ctx, PS2Runtime &rt) {
                EeThreadCreateParams params{};
                params.entry = 0x002bfac0u;
                params.stack = 0x01d00000u;
                params.stackSize = 0x4000u;
                params.priority = 127;
                target = rt.eeScheduler().createThread(params);
                rt.eeScheduler().startThread(target, 0u, ctx, false);
                put32(kData_Id_C00944, static_cast<uint32_t>(target));
            };
            // a time slice can end inside spin(): the dispatcher then re-enters by ctx->pc, the native's entry, which on
            // the real runtime is in the function table (the installed native)
            world.runtime.registerFunction(kAddr_Common_AwaitFlagWakeThread_C00944,
                                           &::ga2::abi::callin<&Common_AwaitFlagWakeThread_C00944, 0u>);
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    makeTarget(ctx, rt);
                    result = t170::enter<&Common_AwaitFlagWakeThread_C00944>(kAddr_Common_AwaitFlagWakeThread_C00944, ctx, rt, {});
                    done = true;
                    GA2T_CHECK(rt.eeScheduler().thread(target)->wakeupCount == 1u);
                    GA2T_CHECK(ctx.pc == t170::kReturnTo);
                },
                [&](R5900Context &, PS2Runtime &) {
                    if (!waits)
                        return;
                    sawWait = !done && get32(kData_Flag_C00944) == 1u && get32(kData_Id_C00944) == static_cast<uint32_t>(target);
                    put32(kData_Flag_C00944, 0u);
                },
                1);
            GA2T_CHECK(done);
            GA2T_CHECK(sawWait == waits);
            GA2T_CHECK(result == 0u);
            GA2T_CHECK(get32(kData_Flag_C00944) == 2u);
            GA2T_CHECK(get32(kData_Id_C00944) == 0xffffffffu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170AwaitFlag);

    // ---------------------------------------------------------------- C04572
    int runW170DmaHandler()
    {
        const int before = counters().failures;
        constexpr uint32_t kChcr9 = 0x1000d400u;
        for (const bool guest : {true, false})
        {
            // the word in RAM and in a DMA channel register, with and without bit 0x800
            for (const uint32_t word : {0x00000000u, 0x00000800u, 0xfffff7ffu, 0x70000844u})
            {
                for (const bool hardware : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    env.prepare();
                    env.ctx.cop0_status = 0x401u;
                    const uint32_t value = hardware ? word & ~0x100u : word;
                    const uint32_t reg = hardware ? kChcr9 : kObj + 0x100u;
                    if (hardware)
                        env.scope.runtime.memory().writeIORegister(reg, value);
                    else
                        put32(reg, value);
                    put32(kObj, reg);
                    put64(kObj + 0x10u, 0x00000000ffffffffull);
                    const uint64_t got = invoke<&Common_DmaTagInterrupt_C04572>(env, guest, kAddr_Common_DmaTagInterrupt_C04572,
                                                                                uint32_t{9}, gptr<void>(kObj));
                    GA2T_CHECK(got == 0u);
                    GA2T_CHECK(get64(kObj + 0x10u) == ((value & 0x800u) != 0u ? 0x100000000ull : 0xffffffffull));
                    GA2T_CHECK((hardware ? env.scope.runtime.memory().readIORegister(reg) : get32(reg)) == value);
                    GA2T_CHECK(get32(kObj) == reg);
                    GA2T_CHECK(env.ctx.cop0_status == (0x401u | kEie));
                    if (guest)
                        GA2T_CHECK(env.preserved());
                }
            }
            // the word is the low half of the count: the count is written first, then the word over it
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            env.prepare();
            put32(kObj, kObj + 0x10u);
            put64(kObj + 0x10u, 0x1111111100000900ull);
            (void)invoke<&Common_DmaTagInterrupt_C04572>(env, guest, kAddr_Common_DmaTagInterrupt_C04572, uint32_t{9},
                                                         gptr<void>(kObj));
            GA2T_CHECK(get64(kObj + 0x10u) == 0x1111111100000900ull);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170DmaHandler);

    // ---------------------------------------------------------------- C00066
    namespace
    {
        // The listing on an image of floats: 32 words at kObj, the matrix at word 8, the output at word `out`.
        void modelQuat(float *mem, unsigned out)
        {
            float *const m = mem + 8;
            const float d0 = m[0], d1 = m[5], d2 = m[10];
            float t = d0 + d1;
            t = t + d2;
            t = t + m[15];
            if (1.0f <= t)
            {
                const float root = std::sqrt(std::fabs(t));
                const float twice = root + root;
                const float w = root * 0.5f;
                const auto quot = [twice](float a) {
                    return twice == 0.0f ? (std::signbit(a) != std::signbit(twice) ? -FLT_MAX : FLT_MAX) : a / twice;
                };
                float a = m[6], b = m[9];
                mem[out + 0] = quot(a - b);
                a = m[2];
                b = m[8];
                mem[out + 1] = quot(b - a);
                a = m[4];
                b = m[1];
                mem[out + 3] = w;
                mem[out + 2] = quot(b - a);
                return;
            }
            float high = d0 < d1 ? d1 : d0;
            high = high < d2 ? d2 : high;
            unsigned i = 0;
            if (d0 != high)
                i = m[5] == high ? 1u : m[10] == high ? 2u : 0u;
            const unsigned j = (i + 1u) % 3u, k = (i + 2u) % 3u;
            const auto div = [](float a, float b) {
                return b == 0.0f ? (std::signbit(a) != std::signbit(b) ? -FLT_MAX : FLT_MAX) : a / b;
            };
            float v = m[i * 5] - m[j * 5];
            v = v - m[k * 5];
            v = v + 1.0f;
            v = std::sqrt(std::fabs(v));
            v = v * 0.5f;
            mem[out + i] = v;
            const float scaled = v * 4.0f;
            float a = m[4 * i + j], b = m[4 * j + i];
            mem[out + j] = div(a + b, scaled);
            a = m[4 * i + k];
            b = m[4 * k + i];
            float s = mem[out + i] * 4.0f;
            mem[out + k] = div(a + b, s);
            a = m[4 * j + k];
            b = m[4 * k + j];
            s = mem[out + i] * 4.0f;
            mem[out + 3] = div(a - b, s);
        }

        constexpr unsigned kImage = 32u;
        void checkQuat(const float (&matrix)[16], unsigned out, bool guest)
        {
            float image[kImage];
            for (unsigned n = 0; n < kImage; ++n)
                image[n] = 100.0f + static_cast<float>(n);
            std::memcpy(image + 8, matrix, sizeof(matrix));
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memcpy(::ga2test::mem(kObj), image, sizeof(image));
            (void)invoke<&Common_MatrixToQuaternion_C00066>(env, guest, kAddr_Common_MatrixToQuaternion_C00066,
                                                            gptr<float>(kObj + out * 4u), gptr<const float>(kObj + 32u));
            modelQuat(image, out);
            GA2T_CHECK(std::memcmp(::ga2test::mem(kObj), image, sizeof(image)) == 0);
            if (guest)
                GA2T_CHECK(env.preserved());
        }
    }

    int runW170Quaternion()
    {
        const int before = counters().failures;
        // diagonals that take each arm: trace above and exactly at 1, each element largest, ties, a negative and a zero
        // argument of the square root; the last element completes the trace
        const float diagonals[][4] = {
            {1.0f, 1.0f, 1.0f, 1.0f},   {0.25f, 0.25f, 0.25f, 0.25f}, {0.9f, -0.5f, -0.3f, 0.1f},
            {-0.5f, 0.9f, -0.3f, 0.1f}, {-0.5f, -0.3f, 0.9f, 0.1f},   {0.5f, 0.5f, -0.9f, 0.1f},
            {-0.9f, 0.5f, 0.5f, 0.1f},  {0.5f, -0.9f, 0.5f, 0.1f},    {5.0f, 5.0f, 5.0f, -100.0f},
            {1.0f, 1.0f, 1.0f, -100.0f}, {-3.0f, -2.0f, -1.0f, 0.0f}, {-1.0f, -1.0f, -1.0f, 1.0f},
        };
        Rng rng(170);
        for (const auto &d : diagonals)
        {
            float m[16];
            for (unsigned n = 0; n < 16; ++n)
                m[n] = (static_cast<float>(rng.below(20001u)) - 10000.0f) / 7000.0f;
            m[0] = d[0];
            m[5] = d[1];
            m[10] = d[2];
            m[15] = d[3];
            for (const bool guest : {true, false})
            {
                checkQuat(m, 0u, guest);  // separate
                checkQuat(m, 8u, guest);  // out over the first row
                checkQuat(m, 13u, guest); // out over the second row and its diagonal
                checkQuat(m, 17u, guest); // out in the third row
            }
        }
        for (unsigned n = 0; n < 200u; ++n)
        {
            float m[16];
            for (float &v : m)
                v = (static_cast<float>(rng.below(20001u)) - 10000.0f) / 9973.0f;
            checkQuat(m, n % 2u ? 0u : 9u + n % 7u, n % 3u == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170Quaternion);

    // ---------------------------------------------------------------- C05277
    int runW170Ch4Dma()
    {
        const int before = counters().failures;
        constexpr uint32_t kDStat = 0x1000e010u, kChcr = 0x1000b400u, kMadr = 0x1000b410u, kQwc = 0x1000b420u;
        for (const bool guest : {true, false})
        {
            for (const uint32_t left : {0u, 1u, 0xfffeu, 0xffffu, 0x10000u, 0x30000u, 0x80000000u, 0xffffffffu})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                env.prepare();
                env.ctx.cop0_status = 0x401u;
                auto &memory = env.scope.runtime.memory();
                memory.completeDmacChannel(kChcr, 4u);
                memory.completeDmacChannel(0x1000a000u, 2u);
                GA2T_CHECK((memory.readIORegister(kDStat) & 0x3ffu) == 0x14u);
                memory.writeIORegister(kMadr, 0x11111110u);
                memory.writeIORegister(kQwc, 0x2222u);
                const uint32_t address = 0x01234560u;
                put32(kObj, left);
                put32(kObj + 4u, address);
                const uint64_t got =
                    invoke<&Sce_Ch4dma_C05277>(env, guest, kAddr_Sce_Ch4dma_C05277, uint32_t{4}, gptr<uint32_t>(kObj));
                GA2T_CHECK(got == (left == 0u ? 1u : 0u));
                GA2T_CHECK((memory.readIORegister(kDStat) & 0x3ffu) == 0x04u); // channel 4 only is acknowledged
                if (left == 0u)
                {
                    GA2T_CHECK(memory.readIORegister(kMadr) == 0x11111110u);
                    GA2T_CHECK(memory.readIORegister(kQwc) == 0x2222u);
                    GA2T_CHECK(memory.readIORegister(kChcr) == 0u);
                    GA2T_CHECK(get32(kObj) == 0u && get32(kObj + 4u) == address);
                }
                else
                {
                    const bool small = left <= 0xffffu;
                    GA2T_CHECK(memory.readIORegister(kMadr) == address);
                    GA2T_CHECK(memory.readIORegister(kQwc) == (small ? left : 0xffffu));
                    GA2T_CHECK(memory.readIORegister(kChcr) == 0x101u);
                    GA2T_CHECK(get32(kObj) == (small ? 0u : left - 0xffffu));
                    GA2T_CHECK(get32(kObj + 4u) == (small ? address : 0x01334550u));
                }
                GA2T_CHECK(env.ctx.cop0_status == (0x401u | kEie));
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        }
        // the next address wraps inside the low 28 bits
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
        {
            env.prepare();
            put32(kObj, 0x10000u);
            put32(kObj + 4u, 0xfffffff0u);
            (void)invoke<&Sce_Ch4dma_C05277>(env, false, kAddr_Sce_Ch4dma_C05277, uint32_t{4}, gptr<uint32_t>(kObj));
            GA2T_CHECK(get32(kObj) == 1u && get32(kObj + 4u) == 0x000fffe0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170Ch4Dma);
    // ---------------------------------------------------------------- C04608
    // GS_CSR (0x12001000): bit 1 is FINISH, write one to clear; bit 3 VSINT likewise.
    int runW170GsFinish()
    {
        const int before = counters().failures;
        constexpr uint32_t kCount = 0x00901000u;
        const uint32_t state = kData_Obj_Gs_C04608;
        for (const bool guest : {true, false})
        {
            struct Case
            {
                uint32_t held, stamp;
                uint64_t csr;
                bool stored;
            };
            for (const Case &c : {Case{0u, 0u, 0x2u, true}, Case{0u, 0x7fffffffu, 0x2002u | 0x8u, true}, Case{0u, 5u, 0x8u, false},
                                  Case{1u, 0u, 0x2u, false}, Case{0x80000000u, 0u, 0x2u, false},
                                  Case{0u, 0xffffffffu, 0x2u, false}, Case{0u, 0x80000000u, 0x2u, false}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                env.prepare();
                env.ctx.cop0_status = 0x401u;
                put32(state + 0x48u, c.held);
                put32(state + 0x94u, c.stamp);
                put32(state + 0x98u + 0x04u, kCount); // the timer object: count "register" in RAM, +0x18 negative
                put32(state + 0x98u + 0x18u, 0xffffffffu);
                put32(kCount, 0x80000010u);
                put64(state + 0xb8u, 0x0000000100000000ull);
                put64(state + 0xc8u, 0x5555u);
                env.scope.runtime.memory().gs().csr.store(c.csr);
                const uint64_t got = invoke<&Axl_GsFinishHandler_C04608>(env, guest, kAddr_Axl_GsFinishHandler_C04608);
                GA2T_CHECK(got == 0u);
                GA2T_CHECK(get64(state + 0xc8u) == (c.stored ? 0x80000010ull - 0x100000000ull : 0x5555ull));
                GA2T_CHECK(env.scope.runtime.memory().gs().csr.load() == (c.stored ? c.csr & ~0x2ull : c.csr));
                GA2T_CHECK(get64(state + 0xb8u) == 0x100000000ull);
                GA2T_CHECK(env.ctx.cop0_status == (0x401u | kEie));
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170GsFinish);

    // ---------------------------------------------------------------- C05369
    namespace
    {
        // The table of mceEncEcc (C05367): bit 7 is the byte's parity, bits 0..2 and 4..6 the parities of the bit positions
        // whose index has bit x clear or set. With it one flipped data bit is repaired (-1) and one flipped ECC bit is -2.
        void seedEcc170()
        {
            for (uint32_t b = 0; b < 256u; ++b)
            {
                uint32_t entry = static_cast<uint32_t>(__builtin_parity(b)) << 7;
                for (uint32_t x = 0; x < 3u; ++x)
                {
                    uint32_t set = 0u, clear = 0u;
                    for (uint32_t k = 0; k < 8u; ++k)
                        ((k >> x) & 1u ? set : clear) |= 1u << k;
                    entry |= static_cast<uint32_t>(__builtin_parity(b & set)) << (4u + x);
                    entry |= static_cast<uint32_t>(__builtin_parity(b & clear)) << x;
                }
                *::ga2test::mem(kData_Table_C05367_t82 + b) = static_cast<uint8_t>(entry);
            }
        }
    }

    int runW170DecEccAll()
    {
        const int before = counters().failures;
        constexpr uint32_t kData = 0x00800000u, kEcc = 0x00802000u;
        constexpr unsigned kBlocks = 5u;
        uint8_t data[kBlocks * 128u], ecc[kBlocks * 3u];
        Rng rng(5369u);
        for (uint8_t &b : data)
            b = static_cast<uint8_t>(rng.next());
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            seedEcc170();
            std::memcpy(::ga2test::mem(kData), data, sizeof(data));
            for (unsigned n = 0; n < kBlocks; ++n)
                Sce_mceEncEcc_C05367(gptr<const uint8_t>(kData + n * 128u), gptr<uint8_t>(kEcc + n * 3u));
            std::memcpy(ecc, ::ga2test::mem(kEcc), sizeof(ecc));
        }
        struct Case
        {
            int64_t size;
            int flipData; // bit of the data block array flipped, -1 none
            int flipEcc;  // bit of the ECC array flipped, -1 none
            int32_t result;
            bool repaired;
        };
        const Case cases[] = {
            {640, -1, -1, 0, false},
            {0, 3, -1, 0, false},                       // no blocks: the damage is not seen
            {127, 3, -1, 0, false},
            {-127, 3, -1, 0, false},                    // rounds toward zero
            {-128, 3, -1, 0, false},                    // -1 blocks
            {128, 3, -1, -1, true},                     // one block, repaired
            {640, 2 * 1024 + 77, -1, -1, true},         // third block
            {640, 4 * 1024 + 1023, -1, -1, true},       // last bit of the last block
            {639, 4 * 1024, -1, 0, false},              // four blocks: the fifth is not checked
            {640, -1, 24 + 5, -2, false},               // stored ECC of block 1
            {640, 3 * 1024 + 9, 2 * 24 + 1, -2, false}, // the first bad block ends the run
            {0x100000000ll, 3, -1, 0, false},           // the low word is used: no blocks
            {0x100000080ll, 3, -1, -1, true},
            {-0x100000000ll + 640, 3, -1, -1, true},    // negative as 64 bit: low word 640 + 0x7f, five blocks
            {0x80000000ll, 3, -1, 0, false},            // positive as 64 bit, a negative block count
            {0xffffff81ll, 3, -1, 0, false},
        };
        for (const bool guest : {true, false})
        {
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                env.prepare();
                seedEcc170();
                uint8_t *const d = ::ga2test::mem(kData);
                uint8_t *const e = ::ga2test::mem(kEcc);
                std::memcpy(d, data, sizeof(data));
                std::memcpy(e, ecc, sizeof(ecc));
                if (c.flipData >= 0)
                    d[c.flipData / 8] ^= static_cast<uint8_t>(1u << (c.flipData % 8));
                if (c.flipEcc >= 0)
                    e[c.flipEcc / 8] ^= static_cast<uint8_t>(1u << (c.flipEcc % 8));
                uint8_t expected[sizeof(data)];
                std::memcpy(expected, d, sizeof(data));
                if (c.repaired)
                    std::memcpy(expected, data, sizeof(data));
                const uint64_t got = invoke<&Sce_mceDecEccAll_C05369>(env, guest, kAddr_Sce_mceDecEccAll_C05369, c.size,
                                                                      gptr<uint8_t>(kData), gptr<const uint8_t>(kEcc));
                GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(c.result)));
                GA2T_CHECK(std::memcmp(d, expected, sizeof(data)) == 0);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170DecEccAll);
    // ---------------------------------------------------------------- C00749
    int runW170ViewMatrix()
    {
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00900000u, kEye = 0x00900100u, kTarget = 0x00900200u, kRefBasis = 0x00900300u,
                           kRefRoll = 0x00900400u, kRefDir = 0x00900500u, kRefUp = 0x00900510u;
        Rng rng(749u);
        const auto random = [&rng] { return (static_cast<float>(rng.below(20001u)) - 10000.0f) / 977.0f; };
        const auto identity = [](uint32_t at) {
            for (uint32_t r = 0; r < 4u; ++r)
                for (uint32_t c = 0; c < 4u; ++c)
                    put32(at + r * 0x10u + c * 4u, r == c ? 0x3f800000u : 0u);
        };
        for (unsigned round = 0; round < 40u; ++round)
        {
            const bool guest = round % 2u == 0u;
            const unsigned alias = (round / 2u) % 3u; // 0: separate, 1: eye is out, 2: target is out
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            const uint32_t eyeAt = alias == 1u ? kOut : kEye, targetAt = alias == 2u ? kOut : kTarget;
            float eye[4], target[4];
            for (unsigned i = 0; i < 4u; ++i)
            {
                eye[i] = random();
                target[i] = random();
            }
            const float angle = round < 2u ? 0.0f : random() / 4.0f;
            std::memcpy(::ga2test::mem(eyeAt), eye, 16);
            std::memcpy(::ga2test::mem(targetAt), target, 16);
            // the references from the two callees, run first
            env.prepare();
            const auto vf0 = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.vu0_vf[0] = vf0;
            for (unsigned i = 0; i < 4u; ++i)
            {
                const float d = target[i] - eye[i];
                std::memcpy(::ga2test::mem(kRefDir + i * 4u), &d, 4);
            }
            put32(kRefUp, 0u);
            put32(kRefUp + 4u, 0x3f800000u);
            put32(kRefUp + 8u, 0u);
            put32(kRefUp + 12u, 0u);
            identity(kRefBasis);
            identity(kRefRoll);
            env.ctx.pc = 0x00400100u;
            Vu0_BuildOrthonormalBasis_C00750(kRefBasis, gptr<float>(kRefDir), kRefUp);
            sceVu0RotMatrixZ(gptr<float>(kRefRoll), gptr<float>(kRefRoll), angle);
            float basis[4][4], roll[4][4], product[4][4], want[4][4];
            std::memcpy(basis, ::ga2test::mem(kRefBasis), 64);
            std::memcpy(roll, ::ga2test::mem(kRefRoll), 64);
            const auto times = [](const float (&rows)[4][4], const float (&v)[4], float (&out)[4]) {
                for (unsigned l = 0; l < 4u; ++l)
                {
                    float acc = rows[0][l] * v[0];
                    acc = acc + rows[1][l] * v[1];
                    acc = acc + rows[2][l] * v[2];
                    out[l] = acc + rows[3][l] * v[3];
                }
            };
            const float unit[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
            for (unsigned r = 0; r < 4u; ++r)
                times(unit, roll[r], product[r]);
            for (unsigned r = 0; r < 4u; ++r)
                times(product, basis[r], want[r]);
            const float lastRow[4] = {want[3][0], want[3][1], want[3][2], want[3][3]};
            for (unsigned r = 0; r < 3u; ++r)
                for (unsigned c = r + 1u; c < 3u; ++c)
                {
                    const float t = want[r][c];
                    want[r][c] = want[c][r];
                    want[c][r] = t;
                }
            const float *const eyeWords = alias == 1u ? &want[0][0] : eye;
            const float x = eyeWords[0], y = eyeWords[1], z = eyeWords[2];
            want[3][0] = x;
            want[3][1] = y;
            want[3][2] = z;

            env.prepare();
            env.ctx.vu0_vf[0] = vf0;
            (void)invoke<&Vu0_BuildRolledViewMatrix_C00749>(env, guest, kAddr_Vu0_BuildRolledViewMatrix_C00749,
                                                            static_cast<uint64_t>(kOut), gptr<float>(eyeAt),
                                                            gptr<float>(targetAt), angle);
            GA2T_CHECK(std::memcmp(::ga2test::mem(kOut), want, 64) == 0);
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[8], basis[3], 16) == 0);
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[9], lastRow, 16) == 0);
            for (unsigned r = 0; r < 4u; ++r)
                GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[4u + r], product[r], 16) == 0);
            GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 29u)) == kStack);
            if (guest)
            {
                GA2T_CHECK(env.ctx.pc == kReturn);
                GA2T_CHECK(get(env.ctx, 31u) == kReturn);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170ViewMatrix);
    // ---------------------------------------------------------------- C02666
    namespace
    {
        struct Matrix170
        {
            float r[4][4];
        };
        // row i of the result = rows[0] * v[i].x + rows[1] * v[i].y + rows[2] * v[i].z + rows[3] * v[i].w, left to right
        Matrix170 product170(const Matrix170 &rows, const Matrix170 &v)
        {
            Matrix170 out{};
            for (unsigned i = 0; i < 4u; ++i)
                for (unsigned l = 0; l < 4u; ++l)
                {
                    float acc = rows.r[0][l] * v.r[i][0];
                    acc = acc + rows.r[1][l] * v.r[i][1];
                    acc = acc + rows.r[2][l] * v.r[i][2];
                    out.r[i][l] = acc + rows.r[3][l] * v.r[i][3];
                }
            return out;
        }
        // transposed rotation; the fourth column is the zero of row 3's xyz; row 3 = (-(columns . t), t.w)
        Matrix170 inverse170(const Matrix170 &m)
        {
            Matrix170 out{};
            for (unsigned c = 0; c < 3u; ++c)
            {
                for (unsigned l = 0; l < 3u; ++l)
                    out.r[c][l] = m.r[l][c];
                out.r[c][3] = m.r[3][c] - m.r[3][c];
            }
            for (unsigned l = 0; l < 3u; ++l)
            {
                float acc = out.r[0][l] * m.r[3][0];
                acc = acc + out.r[1][l] * m.r[3][1];
                acc = acc + out.r[2][l] * m.r[3][2];
                out.r[3][l] = (m.r[3][l] - m.r[3][l]) - acc;
            }
            out.r[3][3] = m.r[3][3];
            return out;
        }
    }

    int runW170CockpitCamera()
    {
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00900000u, kView = 0x00910000u, kSelf = 0x00920000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndex = 0x5fcu, kMount = 0x870u, kMode = 0x720u, kTable = 0x178u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kIndex = 0x554u, kMount = 0x780u, kMode = 0x648u, kTable = 0x178u;
#else
        constexpr uint32_t kIndex = 0x544u, kMount = 0x710u, kMode = 0x5ecu, kTable = 0x174u;
#endif
        Rng rng(2666u);
        const auto random = [&rng] { return (static_cast<float>(rng.below(20001u)) - 10000.0f) / 1009.0f; };
        const int32_t modes[] = {7, 0, 6, 8, -7, 0x107};
        for (unsigned round = 0; round < 36u; ++round)
        {
            const bool guest = round % 2u == 0u;
            const int32_t mode = modes[(round / 2u) % 6u];
            const int32_t index = static_cast<int32_t>(round % 3u);
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                continue;
            Matrix170 mount{}, local{};
            float position[4];
            for (auto &row : mount.r)
                for (float &v : row)
                    v = random();
            for (auto &row : local.r)
                for (float &v : row)
                    v = random();
            for (float &v : position)
                v = random();
            put32(kData_Ptr_Scene_C02666, kHolder);
            put32(kHolder + kIndex, static_cast<uint32_t>(index));
            put32(kHolder + kTable + static_cast<uint32_t>(index) * 4u, kView);
            put32(kView + kMode, static_cast<uint32_t>(mode));
            std::memcpy(::ga2test::mem(kView + kMount), &mount, 64);
            std::memcpy(::ga2test::mem(kSelf + 0xd0u), &local, 64);
            std::memcpy(::ga2test::mem(kSelf), position, 16);

            Matrix170 first = inverse170(product170(mount, local));
            if (mode == 7)
                for (unsigned l = 0; l < 3u; ++l)
                    first.r[3][l] = 0.0f;
            Matrix170 move{};
            for (unsigned i = 0; i < 4u; ++i)
                move.r[i][i] = 1.0f;
            for (unsigned l = 0; l < 3u; ++l)
                move.r[3][l] = move.r[3][l] + position[l] * -1.0f;
            const Matrix170 view = product170(first, move);
            const Matrix170 inverse = inverse170(view);

            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            (void)invoke<&CCockpitViewCamera_vfn_3>(env, guest, kAddr_CCockpitViewCamera_vfn_3, gptr<void>(kSelf));
            GA2T_CHECK(std::memcmp(::ga2test::mem(kSelf + 0x20u), &view, 64) == 0);
            GA2T_CHECK(std::memcmp(::ga2test::mem(kSelf + 0x60u), &inverse, 64) == 0);
            GA2T_CHECK(std::memcmp(::ga2test::mem(kSelf), position, 16) == 0);
            GA2T_CHECK(std::memcmp(::ga2test::mem(kSelf + 0xd0u), &local, 64) == 0);
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[6], inverse.r[0], 16) == 0);
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[4], inverse.r[3], 16) == 0);
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[5], view.r[3], 16) == 0);
            GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 29u)) == kStack);
            if (guest)
            {
                GA2T_CHECK(env.ctx.pc == kReturn);
                GA2T_CHECK(get(env.ctx, 31u) == kReturn);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170CockpitCamera);
}
GA2_END_DISC_NS
