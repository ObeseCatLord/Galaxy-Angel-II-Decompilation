#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
constexpr uint32_t kAfterOpen[5]={0x00121668u,0x00121880u,0x001216e8u,0x00121880u,0x00121880u};
inline void setRa(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
// orig zettai 0x1215c8, mugen-1 0x1217e0, mugen-2 0x121648, eigou-1 0x1217e0, eigou-2 0x1217e0; cluster C00581
// Concatenate the second path before the first in a 128-byte stack buffer, then dispatch it to OpenGObj.
gptr<void> C00581(gptr<void> list,gptr<const char> first,gptr<const char> second,uint32_t extra,uint32_t key)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame,0x80u,w114::kS0); w114::save(frame,0x88u,w114::kS1);
    w114::save(frame,0x90u,w114::kS2); w114::save(frame,0x98u,w114::kS3);
    w114::save(frame,0xa0u,w114::kS4); w114::save(frame,0xa8u,w114::kS5);
    w114::save(frame,0xb0u,22u); w114::save(frame,0xb8u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t lenFirst=Libc_strlen(first);
    const uint32_t lenSecond=Libc_strlen(second);
    const uint32_t total=lenSecond+lenFirst;
    // addu sign-extends its wrapped 32-bit result before the signed slti comparison.
    if(static_cast<int32_t>(total)>=0x80)
        return gptr<void>(0u);
    const uint32_t sp=frame.addr();
    (void)Libc_memcpy(gptr<void>(sp),gptr<const void>(second.addr),lenSecond);
    (void)Libc_memcpy(gptr<void>(sp+lenSecond),gptr<const void>(first.addr),lenFirst);
    ::ga2::store<uint8_t>(sp+total,0u);
    setRa(kAfterOpen[GA2_DISC]);
    const auto result=C00546(list,gptr<const char>(sp),extra,key);
    setRa(callerRa);
    return result;
}
GA2_END_DISC_NS
