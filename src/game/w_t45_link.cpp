// Wave t45, game: the link distance check of the entry object (cluster C02726; mugen-1, eigou-1 and eigou-2 only).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t45.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001baec8, eigou-1 0x001c0930, eigou-2 0x001bba60; cluster C02726
// descriptive name: the entry object is the pointer kData_GlobalObjPtr_C02726. Without it, when its Game_GetWord2F4 is not 2 or 3
// or it has no link (+0x340, +0x360 on eigou-1), the word +0x190 of self becomes -1 and 0 is returned. Otherwise the word
// +0x190 of self becomes 3 and the distance between the positions at +0x190 of the link and of the object is measured on VU0
// (vsqrt); a distance below 0 or above 2500.0 returns 0. Else Common_RandomNext31 picks bit 0 of the pair of the table
// kData_Tbl_C02726 that is copied (two words) to +0x198 and +0x1a0 of self, and 1 is returned. vf4, vf5, Q and $t9 are left
// as the original leaves them.
uint32_t Game_PickRandomOffsetNearLink_C02726(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffLink = 0x360u;
#else
    constexpr uint32_t kOffLink = 0x340u;
#endif
    const gptr<void> obj(at<uint32_t>(kData_GlobalObjPtr_C02726));
    if (obj.addr == 0u)
    {
        field<int32_t>(self, 0x190) = -1;
        return 0u;
    }
    const uint32_t kind = Game_GetWord2F4(obj);
    if (kind != 2u && kind != 3u)
    {
        field<int32_t>(self, 0x190) = -1;
        return 0u;
    }
    const uint32_t link = field<uint32_t>(obj, kOffLink);
    if (link == 0u)
    {
        field<int32_t>(self, 0x190) = -1;
        return 0u;
    }
    field<int32_t>(self, 0x190) = 3;
    vu::Vec vf4 = vu::lqc2(link + 0x190u);
    const vu::Vec vf5 = vu::lqc2(obj.addr + 0x190u);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
    const float q = vu::sqrt(vu::lane<vu::x>(vf4));
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::setQ(q);
    if (auto *ctx = ::ga2::g_env.ctx)
        ::ga2::abi::setScalarReg(ctx->r[25], static_cast<int64_t>(static_cast<int32_t>(vu::bits(q))));
    if (q < 0.0f)
        return 0u;
    if (::ga2::floatFromBits(0x451c4000u) < q) // 2500.0f
        return 0u;
    const uint32_t r = Common_RandomNext31();
    const uint32_t pair = kData_Tbl_C02726 + ((r & 1u) << 3);
    field<uint32_t>(self, 0x198) = at<uint32_t>(pair);
    field<uint32_t>(self, 0x1a0) = at<uint32_t>(pair + 4u);
    return 1u;
}
#endif
GA2_END_DISC_NS
