// Standalone short leaves with fully bounded guest effects.
#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t get(unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
    }
    void put(unsigned r, uint64_t v)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v);
    }
    void word(unsigned r, uint32_t v)
    {
        put(r, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
    }
    void ret(R5900Context &c, uint32_t branch)
    {
        c.branch_pc = branch;
        c.pc = static_cast<uint32_t>(get(31));
        c.in_delay_slot = false;
    }
    R5900Context *direct(uint32_t pc)
    {
        auto *c = ::ga2::g_env.ctx;
        return c && c->pc == pc ? c : nullptr;
    }
}

// orig zettai 0x001d4088, mugen-1 0x001ec2b8, mugen-2 0x001d5b28, eigou-1 0x001f62a8, eigou-2 0x001ece98; cluster C03363
// Returns one in the JR delay slot.
uint32_t Game_C03363()
{
    if (auto *c = direct(kAddr_Game_C03363))
    {
        word(2, 1u);
        ret(*c, kAddr_Game_C03363);
    }
    return 1u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001601f8, eigou-1 0x001622b0, eigou-2 0x00160c30; cluster C01568
// Writes the five documented byte fields and returns through the final store delay slot.
void Game_C01568(gptr<void> self)
{
    field<uint8_t>(self, 6u) = 3u;
    field<uint8_t>(self, 2u) = 1u;
    field<uint8_t>(self, 1u) = 1u;
    field<uint8_t>(self, 4u) = 3u;
    field<uint8_t>(self, 5u) = 3u;
    if (auto *c = direct(kAddr_Game_C01568))
    {
        word(2, 3u);
        word(3, 1u);
        ret(*c, kAddr_Game_C01568 + 0x18u);
    }
}
#endif

// orig zettai 0x0015a718, mugen-1 0x001610d0, mugen-2 0x0015c1b8, eigou-1 0x00163118, eigou-2 0x00161b48; cluster C01610
// Sets or clears the indexed bit in the 32-bit-word flag array at self+0x100.
void Game_C01610(gptr<void> self, uint32_t index, uint64_t enabled)
{
    auto *c = direct(kAddr_Game_C01610);
    const uint64_t t0 = c ? get(5u) : static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(index)));
    const uint64_t t1 = c ? get(4u) : static_cast<uint64_t>(self.addr);
    const uint64_t flag = c ? get(6u) : enabled;
    const uint32_t t0Low = static_cast<uint32_t>(t0);
    const uint32_t a1 = t0Low + 31u;
    const bool signed64Negative = static_cast<int64_t>(t0) < 0;
    const uint32_t v1BeforeShift = signed64Negative ? a1 : t0Low;
    const int32_t shifted = static_cast<int32_t>(v1BeforeShift) >> 5;
    const uint32_t scaled = static_cast<uint32_t>(shifted) << 2;
    const uint32_t byteOffset = scaled + 0x100u;
    const uint32_t address = static_cast<uint32_t>(t1) + byteOffset;
    const uint32_t bit = 1u << (t0Low & 31u);
    uint32_t old = field<uint32_t>(gptr<void>(address), 0u);
    const uint32_t updated = flag ? old | bit : old & ~bit;
    if (flag)
        field<uint32_t>(gptr<void>(address), 0u) = old | bit;
    else
        field<uint32_t>(gptr<void>(address), 0u) = old & ~bit;

    if (c)
    {
        put(8u, t0);                    // daddu t0,a1,zero preserves the full incoming register
        put(9u, t1);                    // daddu t1,a0,zero
        word(5u, a1);                   // addiu a1,t0,0x1f (word result, sign-extended)
        put(2u, signed64Negative ? 1u : 0u); // slti t0,zero is a signed 64-bit comparison
        word(3u, byteOffset);           // sra/sll/addiu address offset from the low word
        word(4u, address);              // addu a0,t1,v1
        if (flag)
        {
            word(2u, updated);
            word(3u, bit);
            ret(*c, kAddr_Game_C01610 + 0x3cu);
        }
        else
        {
            word(2u, ~bit);
            word(3u, updated);
            ret(*c, kAddr_Game_C01610 + 0x5cu);
        }
    }
}

// orig mugen-1 0x001bb480, eigou-1 0x001c0ee8, eigou-2 0x001bc018; cluster C02730
// Copies the per-disc 16-byte template, stores vf0, then writes 1.0f in its y lane.
#if GA2_DISC_IS(MUGEN_1)
void Game_C02730(gptr<void> self)
{
    constexpr uint32_t global = 0x002e9ad8u;
#elif GA2_DISC_IS(EIGOU_1)
void Game_C02730(gptr<void> self)
{
    constexpr uint32_t global = 0x002f7b88u;
#elif GA2_DISC_IS(EIGOU_2)
void Game_C02730(gptr<void> self)
{
    constexpr uint32_t global = 0x002eab88u;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t templateAddress = field<uint32_t>(gptr<void>(global), 0u) + 0x190u;
    const __m128i templateVector = ::ga2::load128(templateAddress);
    ::ga2::store128(self.addr + 0x1c0u, templateVector);
    ::ga2::vu0::sqc2(self.addr + 0x1b0u, ::ga2::vu0::reg(0));
    field<uint32_t>(self, 0x1b4u) = 0x3f800000u;
    if (auto *c = direct(kAddr_Game_C02730))
    {
        word(3, self.addr + 0x1b0u);
        word(5, self.addr + 0x1c0u);
        word(2, templateAddress);
        c->r[25] = templateVector;
        word(1, 0x3f800000u);
        c->f[0] = 1.0f;
        ret(*c, kAddr_Game_C02730 + 0x28u);
    }
}
#endif

// orig mugen-1 0x001d0b80, eigou-1 0x001d82c8, eigou-2 0x001d1718; cluster C03083
// Computes the selected vector subtraction; the zero flag path includes the template-vector addition first.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_C03083(gptr<void> out, gptr<void> self)
{
    auto *c = ::ga2::g_env.ctx;
    const bool useFastPath = field<int32_t>(self, 0x58u) != 0;
    const uint32_t point = self.addr + 0x40u;
    if (c)
    {
        word(2, field<uint32_t>(self, 0x58u));
        word(6, point);
        word(3, point);
        c->branch_pc = kAddr_Game_C03083 + 8u;
        c->in_delay_slot = false;
    }
    if (useFastPath)
    {
        const auto left = ::ga2::vu0::lqc2(point);
        const auto right = ::ga2::vu0::lqc2(self.addr);
        ::ga2::vu0::set(4, ::ga2::vu0::sub<::ga2::vu0::XYZW>(::ga2::vu0::reg(4), left, right));
        ::ga2::vu0::set(5, right);
        ::ga2::vu0::sqc2(out.addr, ::ga2::vu0::reg(4));
    }
    else
    {
        const uint32_t templateAddress = field<uint32_t>(self, 0x2cu) + 0x190u;
        const auto base = ::ga2::vu0::lqc2(templateAddress);
        const auto pointVector = ::ga2::vu0::lqc2(point);
        ::ga2::vu0::set(4, ::ga2::vu0::add<::ga2::vu0::XYZW>(::ga2::vu0::reg(4), base, pointVector));
        ::ga2::vu0::set(5, pointVector);
        ::ga2::vu0::sqc2(out.addr, ::ga2::vu0::reg(4));
        const auto resultVector = ::ga2::vu0::lqc2(out.addr);
        const auto selfVector = ::ga2::vu0::lqc2(self.addr);
        ::ga2::vu0::set(4, ::ga2::vu0::sub<::ga2::vu0::XYZW>(resultVector, resultVector, selfVector));
        ::ga2::vu0::set(5, selfVector);
        ::ga2::vu0::sqc2(out.addr, ::ga2::vu0::reg(4));
        if (c)
            word(2, templateAddress);
    }
    if (c)
    {
        ret(*c, kAddr_Game_C03083 + 8u);
    }
}
#endif

// orig zettai 0x0017c2b0, mugen-1 0x00186fd0, mugen-2 0x0017dd50, eigou-1 0x0018aef8, eigou-2 0x00187af0; cluster C02094
// Initializes the per-disc state fields and chooses 0x35 or 0x36 from the bound comparison.
void Game_C02094(float value, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t global = GA2_DISC_IS(ZETTAI) ? 0x002cd168u : 0x002cec88u;
    constexpr uint32_t flag = 0x9b0u, zeroFlag = 0x9b4u, lower = 0x9bcu, upper = 0x9c0u, result = 0x5ecu;
    constexpr uint32_t lui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t global = GA2_DISC_IS(MUGEN_1) ? 0x002e96f0u : 0x002ea7a0u;
    constexpr uint32_t flag = 0xaa0u, zeroFlag = 0xaa4u, lower = 0xaacu, upper = 0xab0u, result = 0x648u;
    constexpr uint32_t lui = 0x002f0000u;
#else
    constexpr uint32_t global = 0x002f77a0u;
    constexpr uint32_t flag = 0xba0u, zeroFlag = 0xba4u, lower = 0xbacu, upper = 0xbb0u, result = 0x720u;
    constexpr uint32_t lui = 0x002f0000u;
#endif
    const float lowValue = field<float>(gptr<void>(global), 0u);
    const float highValue = field<float>(gptr<void>(global + 4u), 0u);
    field<uint32_t>(self, zeroFlag) = 0u;
    field<uint32_t>(self, flag) = 1u;
    field<float>(self, lower) = lowValue;
    field<float>(self, upper) = highValue;
    const bool lessEqual = value <= highValue;
    const uint32_t code = lessEqual ? 0x36u : 0x35u;
    field<uint32_t>(self, result) = code;
    if (auto *c = direct(kAddr_Game_C02094))
    {
        word(2, code);
        word(3, lui);
        c->f[0] = lowValue;
        c->f[1] = highValue;
        c->fcr31 = lessEqual ? (c->fcr31 | 0x800000u) : (c->fcr31 & ~0x800000u);
        ret(*c, kAddr_Game_C02094 + (lessEqual ? 0x30u : 0x3cu));
    }
}

// orig eigou-1 0x002b83c8; cluster C06437
// Empty vtable leaf: JR ra has no delay-slot instruction or guest-state write.
#if GA2_DISC_IS(EIGOU_1)
void CUnit_vfn_8(gptr<void>)
{
    if (auto *c = direct(kAddr_CUnit_vfn_8))
    {
        c->pc = static_cast<uint32_t>(get(31));
        c->in_delay_slot = false;
    }
}
#endif

GA2_END_DISC_NS
