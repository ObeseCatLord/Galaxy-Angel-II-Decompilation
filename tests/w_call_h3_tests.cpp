#include "ga2/field.h"
#include "ga2gen.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include <array>
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
namespace
{
constexpr uint32_t kSelf = 0x00900000u, kSrc = 0x00b00000u, kDst = 0x00c00000u, kRet = 0x00102000u;
void set(unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v);
}
uint64_t get(unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
}
void prep(uint32_t pc)
{
    auto &c = installContext();
    c = R5900Context{};
    c.pc = pc;
    c.branch_pc = 0xdeadbeefu;
    c.r[31] = _mm_set_epi64x(0x8877665544332211ll, kRet);
    set(29, 0xf00000u);
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kCount = 0x9cu, kOff = 0x65au;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kCount = 0xc8u, kOff = 0x686u;
#else
constexpr uint32_t kCount = 0xa0u, kOff = 0x65eu;
#endif
void seedTail()
{
    const uint32_t aligned = kSelf + (kOff & ~3u);
    ::ga2::at<uint32_t>(aligned) = 0xfff00000u;
    ::ga2::at<uint32_t>(aligned + 4) = 0xfff28123u;
    ::ga2::at<uint32_t>(aligned + 8) = 0x80007fffu;
}
void seedSource()
{
    ::ga2::at<uint32_t>(kSrc) = 0x8123fff0u;
    ::ga2::at<uint32_t>(kSrc + 4) = 0x8124fff2u;
    ::ga2::at<uint32_t>(kSrc + 8) = 0x8125fff4u;
    ::ga2::at<uint32_t>(kSrc + 12) = 0x8126fff6u;
}
} // namespace
int runCallH3()
{
    const int before = counters().failures;
    installArena();
    {
        prep(kAddr_Axl_C04700);
        set(5, 65);
        set(6, 129);
        const uint32_t got = Axl_C04700(0, 65, 129);
        GA2T_CHECK(got == 6u);
        GA2T_CHECK(static_cast<uint32_t>(get(2)) == 6u);
        GA2T_CHECK(::ga2::g_env.ctx->branch_pc == kAddr_Axl_C04700 + 0x20u);
    }
    {
        prep(kAddr_Game_C06607);
        ::ga2::at<uint32_t>(kSelf + 0x24) = 0x80001234u;
        Game_C06607(::ga2::gptr<void>(kSelf), 0x76543210u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(static_cast<uint32_t>(get(2)) == 0x80001234u);
#else
        GA2T_CHECK(::ga2::at<uint32_t>(kSelf + 0x7c) == 0x76543210u);
#endif
        GA2T_CHECK(::ga2::g_env.ctx->branch_pc == kAddr_Game_C06607);
    }
    {
        prep(kAddr_Game_C03622);
        ::ga2::at<int32_t>(kSelf + kCount) = 3;
        seedTail();
        set(4, kSelf);
        set(5, kDst);
        Game_C03622(::ga2::gptr<void>(kSelf), ::ga2::gptr<int32_t>(kDst));
        GA2T_CHECK(::ga2::at<int32_t>(kDst) == static_cast<int16_t>(0xfff0u));
        GA2T_CHECK(::ga2::at<int32_t>(kDst + 4) == static_cast<int16_t>(0x8123u));
        GA2T_CHECK(::ga2::at<int32_t>(kDst + 8) == static_cast<int16_t>(0xfff2u));
        GA2T_CHECK(static_cast<uint32_t>(get(5)) == kDst + 12u && static_cast<uint32_t>(get(6)) == 3u);
        prep(kAddr_Game_C03622);
        ::ga2::at<int32_t>(kSelf + kCount) = -1;
        set(3, 0x12345678u);
        set(4, kSelf);
        set(5, kDst);
        Game_C03622(::ga2::gptr<void>(kSelf), ::ga2::gptr<int32_t>(kDst));
        GA2T_CHECK(get(2) == 0xffffffffffffffffull && get(3) == 0x12345678u && get(6) == 0u);
        GA2T_CHECK(::ga2::g_env.ctx->branch_pc == kAddr_Game_C03622 + 4u);
    }
    {
        prep(kAddr_Game_C03623);
        ::ga2::at<int32_t>(kSelf + kCount) = 4;
        seedSource();
        set(4, kSelf);
        set(5, kSrc);
        Game_C03623(::ga2::gptr<void>(kSelf), ::ga2::gptr<const uint16_t>(kSrc));
        GA2T_CHECK(::ga2::at<uint16_t>(kSelf + kOff) == 0xfff0u);
        GA2T_CHECK(::ga2::at<uint16_t>(kSelf + kOff + 2) == 0xfff2u);
        GA2T_CHECK(static_cast<uint32_t>(get(5)) == kSrc + 16u && static_cast<uint32_t>(get(4)) == kSelf + kOff + 8u);
        prep(kAddr_Game_C03623);
        ::ga2::at<int32_t>(kSelf + kCount) = 0;
        set(4, kSelf);
        set(5, kSrc);
        Game_C03623(::ga2::gptr<void>(kSelf), ::ga2::gptr<const uint16_t>(kSrc));
        GA2T_CHECK(get(3) == 0u && get(4) == kSelf && ::ga2::g_env.ctx->branch_pc == 0xdeadbeefu);
    }
    {
        prep(kAddr_Sce_kCopy_C05977);
        for (unsigned j = 0; j < 16; j += 4)
            ::ga2::at<uint32_t>(kSrc + j) = 0x10203040u + j;
        set(4, kDst);
        set(5, kSrc);
        set(6, 7);
        const auto result = Sce_kCopy_C05977(::ga2::gptr<uint8_t>(kDst), ::ga2::gptr<const uint8_t>(kSrc), 7);
        GA2T_CHECK(result == 0u);
        GA2T_CHECK(::ga2::at<uint32_t>(kDst) == ::ga2::at<uint32_t>(kSrc));
        GA2T_CHECK(::ga2::at<uint16_t>(kDst + 4) == ::ga2::at<uint16_t>(kSrc + 4));
        GA2T_CHECK(::ga2::at<uint8_t>(kDst + 6) == ::ga2::at<uint8_t>(kSrc + 6));
        GA2T_CHECK(::ga2::g_env.ctx->branch_pc == kAddr_Sce_kCopy_C05977 + 0x28u);
        prep(kAddr_Sce_kCopy_C05977);
        ::ga2::at<uint32_t>(kDst) = 0xfeedfaceu;
        set(4, kDst);
        set(5, kSrc);
        set(6, 0);
        const auto zero = Sce_kCopy_C05977(::ga2::gptr<uint8_t>(kDst), ::ga2::gptr<const uint8_t>(kSrc), 0);
        GA2T_CHECK(zero == 0u && ::ga2::at<uint32_t>(kDst) == 0xfeedfaceu && get(7) == 0u && get(2) == 0u);
        GA2T_CHECK(::ga2::g_env.ctx->branch_pc == kAddr_Sce_kCopy_C05977 + 0x28u);
    }
#if GA2_DISC_IS(EIGOU_1)
    {
        prep(kAddr_Axl_C04768);
        auto *c = ::ga2::g_env.ctx;
        c->f[12] = 1.25f;
        c->f[13] = -2.5f;
        c->f[14] = 4.0f;
        c->f[15] = 8.5f;
        Axl_C04768(1.25f, -2.5f, 4.0f, 8.5f);
        GA2T_CHECK(::ga2::at<uint32_t>(0x529bf0u) == std::bit_cast<uint32_t>(1.25f));
        GA2T_CHECK(::ga2::at<uint32_t>(0x529bf4u) == std::bit_cast<uint32_t>(-2.5f));
        GA2T_CHECK(::ga2::at<uint32_t>(0x529bf8u) == std::bit_cast<uint32_t>(4.0f));
        GA2T_CHECK(::ga2::at<uint32_t>(0x529bfcu) == std::bit_cast<uint32_t>(8.5f));
    }
#endif
    return counters().failures - before;
}
GA2T_REGISTER(runCallH3);
} // namespace tests
GA2_END_DISC_NS
