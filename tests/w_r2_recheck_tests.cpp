// Recheck slice r2: extra art-free tests for natives whose dossier showed only the first generated chunk.
// Expected values are worked out by hand from the full instruction listings (a register-level transcription for the
// memory-file seek, literal packet words for the default packet builder).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        uint32_t rd32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(a), 4);
            return v;
        }
        void wr32(uint32_t a, uint32_t v) { std::memcpy(::ga2test::mem(a), &v, 4); }

        int64_t sx32(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

        // C04483 transcribed register by register (a1 = offset, a2 = whence, t0 = size, v1 = position), listing 0x21c1f0.
        struct SeekModel
        {
            uint32_t flags, position;
            uint32_t size;
            int64_t result;
        };

        SeekModel seekModel(uint32_t size, uint32_t position, uint32_t flags, int64_t a1, int64_t a2)
        {
            SeekModel m{flags & 0xfffffffdu, position, size, 0};
            const int64_t t0 = sx32(size);
            if (t0 == 0)
            {
                m.result = -1; // beqz t0 -> jr with v0 = -1
                return m;
            }
            const uint64_t ua1 = static_cast<uint64_t>(a1);
            if (a2 == 1)
            {
                if (a1 >= 0) // bgezl a1
                {
                    const int64_t v1 = sx32(position);
                    const int64_t v0 = sx32(static_cast<uint32_t>(t0) - static_cast<uint32_t>(v1));
                    if (static_cast<uint64_t>(v0) < ua1)
                        m.position = static_cast<uint32_t>(t0);
                    else
                        m.position = static_cast<uint32_t>(v1) + static_cast<uint32_t>(a1);
                }
                else
                {
                    const int64_t v0 = sx32(position);
                    if (v0 < 0)
                        m.position = static_cast<uint32_t>(v0) + static_cast<uint32_t>(a1);
                    else
                    {
                        const int64_t sum = sx32(static_cast<uint32_t>(v0) + static_cast<uint32_t>(a1));
                        m.position = sum < 0 ? 0u : static_cast<uint32_t>(sum);
                    }
                }
            }
            else if (a2 < 2)
            {
                if (a2 == 0)
                {
                    if (a1 < 0)
                        m.position = 0u;
                    else
                        m.position = static_cast<uint32_t>(ua1 < static_cast<uint64_t>(t0) ? ua1 : static_cast<uint64_t>(t0));
                }
            }
            else if (a2 == 2)
            {
                if (a1 > 0)
                    m.position = static_cast<uint32_t>(t0);
                else
                {
                    const int64_t negated = sx32(0u - static_cast<uint32_t>(a1));
                    if (static_cast<uint64_t>(t0) < static_cast<uint64_t>(negated))
                        m.position = 0u;
                    else
                        m.position = static_cast<uint32_t>(t0) + static_cast<uint32_t>(a1);
                }
            }
            return m;
        }

        void testSeekMemFile()
        {
            constexpr uint32_t f = 0xc20000u;
            const uint32_t sizes[] = {0u, 1u, 100u, 0x7fffffffu, 0x80000000u, 0xffffffffu};
            const uint32_t positions[] = {0u, 50u, 99u, 0x7fffffffu, 0x80000000u, 0xfffffff0u};
            const int64_t offsets[] = {INT64_MIN, -0x100000001ll, -0x80000000ll, -0x7fffffffll, -100, -5, -1, 0, 1, 5, 49, 50, 100,
                                       0x7fffffffll, 0x80000000ll, 0xffffffffll, 0x100000000ll, 0x100000005ll, INT64_MAX};
            const int64_t whences[] = {INT64_MIN, -1, 0, 1, 2, 3, 0x100000000ll, 0x100000001ll, 0x100000002ll, INT64_MAX};
            const uint32_t flagWords[] = {0xffffffffu, 0x00000002u};
            for (const uint32_t size : sizes)
                for (const uint32_t position : positions)
                    for (const int64_t offset : offsets)
                        for (const int64_t whence : whences)
                            for (const uint32_t flags : flagWords)
                            {
                                wr32(f + 0xc, flags);
                                wr32(f + 0x14, size);
                                wr32(f + 0x18, position);
                                wr32(f + 0x1c, 0x1234u);
                                const SeekModel want = seekModel(size, position, flags, offset, whence);
                                const int32_t got = Common_SeekMemFile_C04483(gptr<void>(f), offset, whence);
                                GA2T_CHECK(static_cast<int64_t>(got) == want.result);
                                GA2T_CHECK(rd32(f + 0x18) == want.position);
                                GA2T_CHECK(rd32(f + 0xc) == want.flags && rd32(f + 0x14) == size);
                                GA2T_CHECK(rd32(f + 0x1c) == 0xffffffffu);
                            }
        }

#if GA2_DISC_IS(EIGOU_1)
        // C04768 (eigou-1): the four swc1 stores behind the entry NOP happen on every path, from the arguments; the guest
        // entry bookkeeping (v0, pc) is only for a call that arrives at the registered entry pc.
        uint32_t fbits(float v)
        {
            uint32_t b;
            std::memcpy(&b, &v, 4);
            return b;
        }

        void testC04768NonGuestEntry()
        {
            R5900Context local{};
            local.pc = 0x00123456u; // not the function entry
            local.f[12] = 111.0f;   // deliberately different from the arguments
            local.f[13] = 222.0f;
            local.f[14] = 333.0f;
            local.f[15] = 444.0f;
            auto *saved = ::ga2::g_env.ctx;
            ::ga2::g_env.ctx = &local;
            for (uint32_t i = 0; i < 4; ++i)
                wr32(0x529bf0u + i * 4u, 0xdeadbeefu);
            Axl_C04768(1.25f, -2.5f, 4.0f, 8.5f);
            ::ga2::g_env.ctx = saved;
            GA2T_CHECK(rd32(0x529bf0u) == fbits(1.25f));
            GA2T_CHECK(rd32(0x529bf4u) == fbits(-2.5f));
            GA2T_CHECK(rd32(0x529bf8u) == fbits(4.0f));
            GA2T_CHECK(rd32(0x529bfcu) == fbits(8.5f));
            GA2T_CHECK(local.pc == 0x00123456u);
        }
#endif

        // ---------------------------------------------------------------------------------- C04932
        constexpr uint32_t kOutput = 0x00010040u;
        constexpr uint32_t kReturnPc = 0x00100200u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPrefix = 0x007fe0d0u, kMode = 0x002cf7c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPrefix = 0x0051bc10u, kMode = 0x002ebdc8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPrefix = 0x007ffd50u, kMode = 0x002d12c8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPrefix = 0x0052a490u, kMode = 0x002f9ec8u;
#else
        constexpr uint32_t kPrefix = 0x0051d090u, kMode = 0x002ece88u;
#endif
        constexpr uint32_t kFlags = kData_AxlBss + 0x1d90u;

        uint64_t low64(const R5900Context &cpu, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(cpu.r[reg]));
        }
        uint64_t high64(const R5900Context &cpu, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(cpu.r[reg], 8)));
        }

        int32_t mapped(int32_t selector)
        {
            // jump table words read from the five executables: selector 1,2,3,18,19,34,35 reach the stubs with s1 = 0,1,3,2,4,2,5
            switch (selector)
            {
            case 1: return 0;
            case 2: return 1;
            case 3: return 3;
            case 18:
            case 34: return 2;
            case 19: return 4;
            case 35: return 5;
            default: return -1;
            }
        }

        void prepare(R5900Context &cpu, uint32_t output, int32_t selector, uint64_t special)
        {
            cpu = R5900Context{};
            cpu.pc = kAddr_Axl_BuildDefaultPacket_C04932;
            cpu.r[4] = _mm_set_epi64x(0x7123456789abcdefll, static_cast<int64_t>(output));
            cpu.r[5] = _mm_set_epi64x(0x6123456789abcdefll, selector);
            cpu.r[6] = _mm_cvtsi64_si128(static_cast<int64_t>(special));
            cpu.r[16] = _mm_set_epi64x(0x2123456789abcdefll, 0x11112222u);
            cpu.r[17] = _mm_set_epi64x(0x2223456789abcdefll, 0x33334444u);
            cpu.r[18] = _mm_set_epi64x(0x2323456789abcdefll, 0x55556666u);
            cpu.r[19] = _mm_set_epi64x(0x2423456789abcdefll, 0x77778888u);
            cpu.r[20] = _mm_set_epi64x(0x2523456789abcdefll, 0x9999aaaau);
            cpu.r[29] = _mm_cvtsi64_si128(0x0001f000);
            cpu.r[31] = _mm_cvtsi64_si128(kReturnPc);
        }

        void checkSavedRegisters(const R5900Context &cpu)
        {
            GA2T_CHECK(low64(cpu, 16) == 0x11112222u && high64(cpu, 16) == 0x2123456789abcdefull);
            GA2T_CHECK(low64(cpu, 17) == 0x33334444u && high64(cpu, 17) == 0x2223456789abcdefull);
            GA2T_CHECK(low64(cpu, 18) == 0x55556666u && high64(cpu, 18) == 0x2323456789abcdefull);
            GA2T_CHECK(low64(cpu, 19) == 0x77778888u && high64(cpu, 19) == 0x2423456789abcdefull);
            GA2T_CHECK(low64(cpu, 20) == 0x9999aaaau && high64(cpu, 20) == 0x2523456789abcdefull);
            GA2T_CHECK(cpu.pc == kReturnPc && low64(cpu, 29) == 0x1f000u && low64(cpu, 31) == kReturnPc);
        }

        // The listing's invalid route (s1 = -1 from the default stub, or the unsigned range test failing) reaches the
        // epilogue before a2 is looked at: nothing is written, whatever `special` holds.
        void checkInvalidWithSpecial(PS2Runtime &runtime)
        {
            ::ga2::store<int32_t>(kMode, 1);
            for (const int32_t selector : {0, 4, 17, 20, 33, 36, 100, -1, INT32_MIN, INT32_MAX})
                for (const uint64_t special : {1ull, 0x100000000ull, ~0ull})
                {
                    for (uint32_t i = 0; i < 24; ++i)
                        ::ga2::store<uint32_t>(kOutput - 8u + i * 4u, 0xc0dec0deu);
                    for (uint32_t i = 0; i < 4; ++i)
                        ::ga2::store<uint32_t>(kPrefix + i * 4u, 0xa0b0c000u + i);
                    R5900Context cpu{};
                    prepare(cpu, kOutput, selector, special);
                    ::ga2::abi::callin<&Axl_BuildDefaultPacket_C04932, 0u>(::ga2::g_arena, &cpu, &runtime);
                    GA2T_CHECK(low64(cpu, 2) == 0u && low64(cpu, 3) == 1u);
                    GA2T_CHECK(low64(cpu, 5) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(selector) - 1u))));
                    checkSavedRegisters(cpu);
                    for (uint32_t i = 0; i < 24; ++i)
                        GA2T_CHECK(::ga2::load<uint32_t>(kOutput - 8u + i * 4u) == 0xc0dec0deu);
                    for (uint32_t i = 0; i < 4; ++i)
                        GA2T_CHECK(::ga2::load<uint32_t>(kPrefix + i * 4u) == 0xa0b0c000u + i);
                }
        }

        // Default (not mode 5) packet without the prefix: the fall-through path of the listing from the +0xfc block on.
        void checkDefaultModeWithoutPrefix(PS2Runtime &runtime)
        {
            const uint32_t flagValues[] = {0u, 0x89abcdefu, 0xffffffffu, 0x00000207u};
            for (const int32_t mode : {0, 1, 4, 6, -5})
                for (const uint32_t flags : flagValues)
                    for (int32_t selector = 1; selector <= 35; ++selector)
                    {
                        const int32_t code = mapped(selector);
                        if (code < 0)
                            continue;
                        ::ga2::store<uint32_t>(kFlags, flags);
                        ::ga2::store<int32_t>(kMode, mode);
                        for (uint32_t i = 0; i < 24; ++i)
                            ::ga2::store<uint32_t>(kOutput - 8u + i * 4u, 0xc0dec0deu);
                        R5900Context cpu{};
                        prepare(cpu, kOutput, selector, 0u);
                        ::ga2::abi::callin<&Axl_BuildDefaultPacket_C04932, 0u>(::ga2::g_arena, &cpu, &runtime);
                        const uint32_t f = (flags & ~7u) | static_cast<uint32_t>(code);
                        const uint32_t f5 = (f & ~7u) | 5u;
                        const uint32_t want[12] = {0u, (f << 15) | 0x30004000u, 0x412u, 0u, 0u, 0x30000000u, 0x412u, 0u, 0x8000u,
                                                  (f5 << 15) | 0x30004000u, 0x412u, 0u};
                        GA2T_CHECK(low64(cpu, 2) == 12u);
                        checkSavedRegisters(cpu);
                        GA2T_CHECK(::ga2::load<uint32_t>(kOutput - 4u) == 0xc0dec0deu);
                        for (uint32_t i = 0; i < 12; ++i)
                            GA2T_CHECK(::ga2::load<uint32_t>(kOutput + i * 4u) == want[i]);
                        GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 48u) == 0xc0dec0deu);
                    }
        }
    }

    int runWR2RecheckTests()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        testSeekMemFile();
#if GA2_DISC_IS(EIGOU_1)
        testC04768NonGuestEntry();
#endif
        PS2Runtime runtime;
        checkInvalidWithSpecial(runtime);
        checkDefaultModeWithoutPrefix(runtime);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWR2RecheckTests);
} // namespace tests
GA2_END_DISC_NS
