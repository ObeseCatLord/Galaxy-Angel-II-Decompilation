#include "ga2gen.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x2208a0, mugen-1 0x23a2c0, mugen-2 0x222350, eigou-1 0x246fc0, eigou-2 0x23b330; cluster C04507
// Validate the ASN cursor limits and return the computed byte position.
int32_t C04507(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, 16u);
    w114::save(frame, 8u, 17u);
    w114::save(frame, 0x10u, 31u);
    const int32_t count=::ga2::field<int32_t>(self,0x6cu);
    constexpr uint32_t fileA[]={0x2e9548u,0x306ce8u,0x2eb1e8u,0x315558u,0x308178u};
    constexpr uint32_t fileB[]={0x2e9570u,0x306d10u,0x2eb210u,0x315580u,0x3081a0u};
    constexpr uint32_t format[]={0x2e93e8u,0x306b20u,0x2eb088u,0x315390u,0x307fb0u};
    auto report=[&](uint32_t file,uint32_t line)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],file);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5],format[GA2_DISC]);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6],line);
        Common_C04477();
    };
    if(count>0xffff) report(fileA[GA2_DISC],0x9abu);
    if(static_cast<int32_t>(::ga2::field<int32_t>(self,0x70u))>0xffff) report(fileB[GA2_DISC],0x9acu);
    const uint32_t pos = ::ga2::field<uint32_t>(self, 0x70u);
    const int32_t adjusted = static_cast<int32_t>(pos + 31u);
    const int32_t rounded = adjusted < 0 ? static_cast<int32_t>(pos + 62u) : adjusted;
    uint32_t result = (::ga2::field<uint32_t>(self, 0x6cu) + static_cast<uint32_t>(rounded >> 5)) << 2;
    if (::ga2::field<uint32_t>(self, 0x30u) != 0u)
        result += ::ga2::field<uint32_t>(self, 0x0cu) - ::ga2::field<uint32_t>(self, 0x04u);
    return static_cast<int32_t>(result + 20u);
}
GA2_END_DISC_NS
