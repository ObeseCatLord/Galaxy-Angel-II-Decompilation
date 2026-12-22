// t184: Axl_BuildGsEnvBlock_C04643. The expected block is composed field by field from the listing, not by the native's
// mask sequence. The frame is 0x50 below the entry sp; its slots 0x10, 0x20, 0x30 and bytes 0x43..0x47 are stale.
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "w_t36_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kSp184 = 0x01f00000u;

        struct Settings
        {
            uint32_t flags, psm, width, height, fbp, fbp2;
            int32_t x, y;
        };
        struct Block
        {
            uint64_t q[5]; // PMODE, SMODE2, DISPFB, DISPLAY, BGCOLOR
        };

        uint64_t field(uint64_t value, unsigned bit, unsigned bits) { return (value & ((1ull << bits) - 1u)) << bit; }

        Block model(const Settings &s, const uint64_t stale[4]) // stale: slots 0x10, 0x20, 0x30, 0x40
        {
            Block b{};
            b.q[0] = (s.flags & 0xeu) == 0xcu ? 0x7f67u : 0x66u;
            b.q[1] = (stale[0] & ~0xfull) | ((s.flags & 2u) ? 0u : 1u) | ((s.flags & 6u) == 4u ? 0u : 2u);

            const uint32_t q = s.width ? (s.width + 0x9ffu) / s.width : 0xffffffffu;
            const uint32_t line = q * s.width;
            const uint32_t mag = s.width ? line / s.width : 0xffffffffu;
            // bits 20..31 and 54..63 survive
            b.q[2] = (stale[1] & 0xffc00000fff00000ull) | field(s.fbp, 0, 9) | field((s.width + 0x3fu) >> 6, 9, 6) |
                     field(s.psm, 15, 5);

            const bool wide = (s.flags & 1u) != 0u, tall = (s.flags & 2u) != 0u;
            const int32_t half = static_cast<int32_t>(line - 0xa00u) / 2;
            int32_t dx = static_cast<int32_t>(static_cast<uint32_t>(s.x) * mag - static_cast<uint32_t>(half) +
                                              (wide ? 0x290u : 0x27cu));
            dx = dx < 0x218 ? 0x218 : dx > (wide ? 0x520 : 0x4f8) ? (wide ? 0x520 : 0x4f8) : dx;
            const int32_t shift = wide ? (tall ? 0x24 : 0x48) : (tall ? 0x19 : 0x32);
            int32_t dy = 0;
            if (s.y >= -shift)
            {
                dy = static_cast<int32_t>(static_cast<uint32_t>(s.y) + static_cast<uint32_t>(shift));
                if (dy > (wide ? 0x90 : 0x64))
                    dy = wide ? 0x90 : 0x64;
            }
            const uint32_t dh = (s.flags & 6u) == 0u ? s.height * 2u - 1u : s.height - 1u;
            // bits 29..31 and 55..63 survive
            b.q[3] = (stale[2] & 0xff800000e0000000ull) | field(static_cast<uint32_t>(dx), 0, 12) |
                     field(static_cast<uint32_t>(dy), 12, 11) | field(mag - 1u, 23, 4) | field(line - 1u, 32, 12) |
                     field(dh, 44, 11);
            b.q[4] = stale[3] & 0xffffffffff000000ull;
            return b;
        }

        void put64(uint32_t p, uint64_t v) { std::memcpy(mem(p), &v, 8); }
        uint64_t get64(uint32_t p)
        {
            uint64_t v;
            std::memcpy(&v, mem(p), 8);
            return v;
        }

        // Runs the native over a frame holding `stale` and compares the whole block with the model.
        bool check(const Settings &s, const uint64_t stale[4], bool throughThunk, PS2Runtime &runtime, R5900Context &c)
        {
            const uint32_t env = kData_GsEnvBlock_7f9640;
            std::memset(mem(env - 0x10u), 0x3c, 0xc0u);
            put32(env + 0x50u, s.flags);
            put32(env + 0x64u, s.psm);
            put32(env + 0x68u, s.width);
            put32(env + 0x6cu, s.height);
            put32(env + 0x70u, s.fbp);
            put32(env + 0x74u, s.fbp2);
            put32(env + 0x90u, static_cast<uint32_t>(s.x));
            put32(env + 0x94u, static_cast<uint32_t>(s.y));
            const uint32_t base = kSp184 - 0x50u;
            std::memset(mem(base - 0x20u), 0x77, 0x90u);
            for (unsigned i = 0; i < 4u; ++i)
                put64(base + 0x10u + i * 0x10u, stale[i]);

            const Block b = model(s, stale);
            set(c, 29u, kSp184);
            set(c, 31u, 0x00401230u);
            if (throughThunk)
            {
                c.pc = kAddr_Axl_BuildGsEnvBlock_C04643;
                ::ga2::abi::callin<&Axl_BuildGsEnvBlock_C04643, 0u>(::ga2::g_arena, &c, &runtime);
                ::ga2::g_env.ctx = &c;
            }
            else
                Axl_BuildGsEnvBlock_C04643();

            bool ok = get(c, 29u) == kSp184;
            if (throughThunk)
                ok = ok && c.pc == 0x00401230u;
            uint64_t want[10];
            for (unsigned i = 0; i < 5u; ++i)
                want[i] = want[i + 5u] = b.q[i];
            if ((s.flags & 0x10u) == 0u) // the second buffer's FBP in the second DISPFB
                want[7] = (want[7] & ~0x1ffull) | (s.fbp2 & 0x1ffu);
            for (unsigned i = 0; i < 10u; ++i)
                ok = ok && get64(env + i * 8u) == want[i];
            // the settings and the bytes around the block are untouched
            ok = ok && get32(env + 0x50u) == s.flags && get32(env + 0x68u) == s.width && get32(env + 0x90u) == static_cast<uint32_t>(s.x);
            ok = ok && get64(env - 8u) == 0x3c3c3c3c3c3c3c3cull && get64(env + 0x98u) == 0x3c3c3c3c3c3c3c3cull;
            // nothing outside the frame on either side
            ok = ok && get64(base - 8u) == 0x7777777777777777ull && get64(kSp184) == 0x7777777777777777ull;
            return ok;
        }
    }

    int runW184GsEnv()
    {
        const int before = counters().failures;
        installArena();
        const ::ga2::Env saved = ::ga2::g_env;
        {
            R5900Context c{};
            RuntimeScope scope(c);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return counters().failures - before;
            ::ga2::g_env.ctx = &c;
            ::ga2::g_env.rdram = ::ga2::g_arena;
            PS2Runtime &rt = scope.runtime;

            const uint64_t stales[][4] = {
                {0u, 0u, 0u, 0u},
                {~0ull, ~0ull, ~0ull, ~0ull},
                {0xa5a5a5a5a5a5a5a5ull, 0x5a5a5a5a5a5a5a5aull, 0xc3c3c3c3c3c3c3c3ull, 0x9696969696969696ull},
                {0x0123456789abcdefull, 0xfedcba9876543210ull, 0x8000000180000001ull, 0x1122334455667788ull}};
            const uint32_t widths[] = {0x280u, 0x200u, 0x140u, 0x2c0u, 1u, 0x9ffu, 0xa00u, 0xa01u, 0x1000u, 0xfffff000u};
            const int32_t xs[] = {0, 5, -5, 200, -200, 0x7fffffff};
            // every limit of the four vertical cases, both sides
            const int32_t ys[] = {0,     -0x49, -0x48, -0x47, 0x47,  0x48,  0x49,  -0x33, -0x32, -0x31,
                                  0x31,  0x32,  0x33,  -0x25, -0x24, -0x23, 0x6b,  0x6c,  0x6d,  -0x1a,
                                  -0x19, -0x18, 0x4a,  0x4b,  0x4c,  100,   -100,  0x7fffffff, static_cast<int32_t>(0x80000000u)};

            // every flag combination of bits 0..4 plus bits above them
            for (uint32_t flags = 0u; flags < 32u; ++flags)
                for (const auto &stale : stales)
                {
                    const Settings s{flags | 0xabc0u, 0x13u, 0x200u, 0x1c0u, 0x8cu, 0x118u, 3, -2};
                    GA2T_CHECK(check(s, stale, false, rt, c));
                }
            for (uint32_t flags = 0u; flags < 4u; ++flags)
                for (const int32_t y : ys)
                {
                    const Settings s{flags, 1u, 0x280u, 0xe0u, 0x46u, 0x8cu, 1, y};
                    GA2T_CHECK(check(s, stales[2], false, rt, c));
                }
            for (const uint32_t width : widths)
                for (const int32_t x : xs)
                    for (uint32_t flags = 0u; flags < 2u; ++flags)
                    {
                        const Settings s{flags, 0xffu, width, 0x1c0u, 0x3ffu, 0x2a5u, x, 7};
                        GA2T_CHECK(check(s, stales[3], false, rt, c));
                    }
            // horizontal limits: width 0x280 has magnification 4 and no spare, so x = 4 * v + base
            for (const int32_t v : {-26, -25, -31, -30, 162, 163, 164, 158, 159, 160})
                for (uint32_t flags = 0u; flags < 2u; ++flags)
                {
                    const Settings s{flags, 0u, 0x280u, 0x1c0u, 0u, 0u, v, 0};
                    GA2T_CHECK(check(s, stales[1], false, rt, c));
                }
            // heights: the sum and the doubling wrap inside the 11-bit field
            for (const uint32_t height : {0u, 1u, 0x400u, 0x401u, 0x7ffu, 0x800u, 0x80000000u})
                for (const uint32_t flags : {0u, 2u, 4u, 6u})
                {
                    const Settings s{flags, 0u, 0x280u, height, 1u, 2u, 0, 0};
                    GA2T_CHECK(check(s, stales[0], false, rt, c));
                }
            // through the call-in thunk
            for (const auto &stale : stales)
            {
                const Settings s{0x0du, 0x0au, 0x200u, 0x100u, 0x11u, 0x22u, 9, 9};
                GA2T_CHECK(check(s, stale, true, rt, c));
            }
            // width 0: break 7 in the delay slot of the branch at +0xc4, then the code goes on with quotient -1
            for (const uint32_t flags : {0u, 1u, 0x13u})
            {
                c.cop0_cause = 0u;
                c.cop0_epc = 0u;
                c.cop0_status = 0x00010001u;
                c.pc = 0x00104000u;
                const Settings s{flags, 5u, 0u, 0x1c0u, 0x11u, 0x22u, 4, 3};
                GA2T_CHECK(check(s, stales[2], false, rt, c));
                GA2T_CHECK(((c.cop0_cause >> 2) & 0x1fu) == 9u && (c.cop0_cause >> 31) == 1u);
                GA2T_CHECK(c.cop0_epc == kAddr_Axl_BuildGsEnvBlock_C04643 + 0xc4u && c.pc == 0x00104000u);
                c.cop0_status = 0x00010001u;
            }
        }
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW184GsEnv);
} // namespace tests
GA2_END_DISC_NS
