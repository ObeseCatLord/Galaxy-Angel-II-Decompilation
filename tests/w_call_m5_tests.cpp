#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"
#include "ga2/abi.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kAux = 0x00910000u;
        constexpr uint32_t kDst = 0x00920000u;
        constexpr uint32_t kSp = 0x01fc0000u;
        constexpr uint32_t kRa = 0x001fffc0u;
        uint64_t reg(const R5900Context &c, unsigned n)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n]));
        }
        void set(R5900Context &c, unsigned n, uint64_t v)
        {
            ::ga2::abi::setScalarReg(c.r[n], v);
        }
        uint32_t read32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), sizeof(v));
            return v;
        }
        uint16_t read16(uint32_t a)
        {
            uint16_t v;
            std::memcpy(&v, mem(a), sizeof(v));
            return v;
        }
        uint8_t read8(uint32_t a)
        {
            uint8_t v;
            std::memcpy(&v, mem(a), sizeof(v));
            return v;
        }
        void write32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        void write16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        void write8(uint32_t a, uint8_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        uint32_t materialRoot()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x002cdb80u;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002ea1b0u;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x002cf6a0u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002f82b0u;
#else
            return 0x002eb260u;
#endif
        }
        R5900Context &enter(uint32_t entry)
        {
            auto &c = installContext();
            c = R5900Context{};
            c.pc = entry;
            c.branch_pc = 0x12345678u;
            set(c, 29, kSp);
            set(c, 31, kRa);
            set(c, 16, 0x8877665544332211ull);
            set(c, 17, 0x7766554433221100ull);
            return c;
        }

        void testC03801()
        {
            for (uint64_t mode : {1ull, 2ull, 0x100000002ull})
            {
                installArena();
                write32(materialRoot(), kDst);
                write32(kAux, 0x1234u);
                write32(kAux + 4u, 0x5678u);
                write32(kDst + 0x54u, 0xdead0001u);
                write8(kDst + 0x5cu, 0xddu);
                auto &c = enter(kAddr_Game_C03801);
                set(c, 7, mode);
                set(c, 8, kAux);
                const uint32_t result = Game_C03801(0u, 0u, 0u, mode, gptr<uint32_t>(kAux));
                const bool call = mode == 2u;
                GA2T_CHECK(result == (call ? 3u : 4u));
                GA2T_CHECK(read32(kDst + 0x54u) == (call ? 3u : 0xdead0001u));
                GA2T_CHECK(read32(kDst + 0x58u) == (call ? 0x12345678u : 0u));
                GA2T_CHECK(read8(kDst + 0x5cu) == (call ? 0u : 0xddu));
                GA2T_CHECK(reg(c, 2) == (call ? 3u : 4u));
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 31) == kRa);
                GA2T_CHECK(c.branch_pc == kAddr_Game_C03801 + 0x40u);
            }
        }

        void testC07226()
        {
#if !GA2_DISC_IS(EIGOU_1)
            for (uint32_t event : {1u, 0u})
            {
                for (int64_t mode : {-1, 0, 1})
                {
                    installArena();
                    write32(materialRoot(), kDst);
                    write32(kDst + 0x54u, 0xdead0011u);
                    write32(kDst + 0x58u, 0xdead0012u);
                    auto &c = enter(kAddr_Game_C07226);
                    set(c, 6, event);
                    set(c, 7, static_cast<uint64_t>(mode));
                    const uint32_t result = Game_C07226(0u, 0u, event, mode);
                    const bool call = event == 0u;
#if GA2_DISC_IS(EIGOU_2)
                    const uint32_t selector = mode > 0 ? 9u : 7u;
                    GA2T_CHECK(c.branch_pc == kAddr_Game_C07226 + 0x48u);
#else
                    constexpr uint32_t selector = 7u;
                    GA2T_CHECK(c.branch_pc == kAddr_Game_C07226 + 0x28u);
#endif
                    GA2T_CHECK(result == 3u && reg(c, 2) == 3u);
                    GA2T_CHECK(read32(kDst + 0x54u) == (call ? selector : 0xdead0011u));
                    GA2T_CHECK(read32(kDst + 0x58u) == (call ? 0u : 0xdead0012u));
                    GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 31) == kRa);
                }
            }
#endif
        }

        void testC03884()
        {
            for (uint32_t active : {0u, 1u})
            {
                installArena();
                write32(kSelf + 4u, kAux);
                write32(kSelf + 8u, active);
                write32(kAux + 4u, kAux + 0x100u);
                write32(kAux + 8u, 0xaaaaaaaa);
                write32(kAux + 0xcu, 0xbbbbbbbb);
                write32(kAux + 0x100u + 8u, 0u);
                write32(kAux + 0x100u + 0xcu, 0u); // finite one-node release chain.
                auto &c = enter(kAddr_Game_C03884);
                set(c, 4, kSelf);
                Game_C03884(gptr<void>(kSelf));
                GA2T_CHECK(read32(kSelf + 8u) == 0u);
                GA2T_CHECK(read32(kAux + 8u) == (active ? kAux : 0xaaaaaaaa));
                GA2T_CHECK(read32(kAux + 4u) == (active ? 0u : kAux + 0x100u));
                GA2T_CHECK(read32(kAux + 0xcu) == (active ? kAux : 0xbbbbbbbb));
                GA2T_CHECK(uint32_t(reg(c, 16)) == 0x44332211u && reg(c, 31) == kRa);
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp);
                GA2T_CHECK(c.branch_pc == kAddr_Game_C03884 + 0x4cu);
            }
        }

        void testC03512()
        {
            for (uint32_t active : {0u, 1u})
            {
                for (float dt : {-0.5f, 0.0f, 0.5f})
                {
                    installArena();
                    write32(kSelf + 0x20u, active ? kAux : 0u);
                    write32(kSelf + 0x24u, 0xdead0024u);
                    write32(kSelf + 0x28u, 0xdead0028u);
                    write32(kAux + 0x0cu, 0u);
                    auto &c = enter(kAddr_Game_C03512);
                    c.f[12] = dt;
                    set(c, 4, kSelf);
                    const uint32_t result = Game_C03512(gptr<void>(kSelf), dt);
                    const bool advance = active && dt > 0.0f;
                    const bool release = active && dt <= 0.0f;
                    GA2T_CHECK(result == (advance ? 1u : 0u) && reg(c, 2) == result);
                    GA2T_CHECK(read32(kSelf + 0x20u) == (release ? 0u : active ? kAux : 0u));
                    GA2T_CHECK(read32(kSelf + 0x24u) == (advance ? 0u : 0xdead0024u));
                    GA2T_CHECK(read32(kSelf + 0x28u) == (advance ? std::bit_cast<uint32_t>(dt) : 0xdead0028u));
                    if (active)
                        GA2T_CHECK((c.fcr31 & (1u << 23)) != 0u ? dt <= 0.0f : dt > 0.0f);
                    else
                        GA2T_CHECK((c.fcr31 & (1u << 23)) == 0u);
                    GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 31) == kRa);
                    GA2T_CHECK(c.branch_pc == kAddr_Game_C03512 + 0x50u);
                }
            }
        }

        void testC04032()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t byteOffset = 0x57u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t byteOffset = 0x73u;
#else
            constexpr uint32_t byteOffset = 0x63u;
#endif
            for (uint32_t count : {0u, 1u, 2u, 3u})
            {
                for (uint16_t type : {1u, 2u})
                {
                    installArena();
                    write32(kSelf + 4u, kDst);
                    write32(kDst + 0x18u, count);
                    const uint32_t sentinel = kDst + 0x10u;
                    const uint32_t node0 = kAux, node1 = kAux + 0x100u, node2 = kAux + 0x200u;
                    write32(sentinel, count ? node0 : sentinel);
                    write32(sentinel + 4u, count == 3u ? node2 : count == 2u ? node1 : count ? node0 : sentinel);
                    if (count)
                    {
                        write32(node0, count >= 2u ? node1 : sentinel);
                        write32(node0 + 4u, sentinel);
                        write16(node0 + 0xau, count == 1u ? type : 1u);
                    }
                    if (count == 2u)
                    {
                        write32(node1, sentinel); write32(node1 + 4u, node0);
                        write16(node1 + 0xau, type);
                    }
                    if (count == 3u)
                    {
                        write32(node1, node2); write32(node1 + 4u, node0);
                        write16(node1 + 0xau, 1u);
                        write32(node2, sentinel); write32(node2 + 4u, node1);
                        write16(node2 + 0xau, type);
                    }
                    const uint32_t selected = count == 3u ? node2 : count == 2u ? node1 : node0;
                    write8(selected + byteOffset, 0xacu);
                    auto &c = enter(kAddr_Game_C04032);
                    set(c, 4, kSelf); set(c, 5, 0x1abu);
                    Game_C04032(gptr<void>(kSelf), 0x1abu);
                    const bool write = count != 0u && type == 2u;
                    GA2T_CHECK(read8(selected + byteOffset) == (write ? 0xabu : 0xacu));
                    GA2T_CHECK(uint32_t(reg(c, 16)) == 0x44332211u && uint32_t(reg(c, 17)) == 0x33221100u);
                    GA2T_CHECK(uint32_t(reg(c, 4)) == (count ? selected : kDst));
                    if (count)
                    {
                        const uint32_t expectedIndex = (count >> 1u) < (count - 1u) ? (count - (count - 1u)) - 1u : count - 1u;
                        GA2T_CHECK(uint32_t(reg(c, 5)) == expectedIndex);
                        GA2T_CHECK(uint32_t(reg(c, 6)) == sentinel);
                    }
                    GA2T_CHECK(reg(c, 31) == kRa && uint32_t(reg(c, 29)) == kSp);
                    GA2T_CHECK(c.branch_pc == kAddr_Game_C04032 + 0x50u);
                }
            }
        }
    }

    int runCallM5()
    {
        const int before = counters().failures;
        const auto previous = ::ga2::g_env;
        auto *previousArena = ::ga2::g_arena;
        installArena();
        auto &initial = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial, ::ga2::g_arena);
        ::ga2::g_env.runtime = &runtime;
        testC03801(); testC07226(); testC03884(); testC03512(); testC04032();
        ::ga2::g_env = previous;
        ::ga2::g_arena = previousArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallM5);
}
GA2_END_DISC_NS
