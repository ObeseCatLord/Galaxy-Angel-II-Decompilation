#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
constexpr uint32_t kGamePointer[5]={0x002cca6cu,0x002e8fbcu,0x002ce58cu,0x002f7070u,0x002ea06cu};
constexpr uint32_t kListOffset[5]={0x460u,0x460u,0x460u,0x500u,0x460u};
constexpr uint32_t kAfterOpen[5]={0u,0x001c3008u,0u,0x001ca5a8u,0x001c3ba0u};
inline void setRa(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1c2fd0, eigou-1 0x1ca570, eigou-2 0x1c3b68; cluster C02963
// Open a resource with key 0x17d4 and store the returned object at output[index].
void C02963(gptr<void> output,gptr<const char> path,uint32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t game=::ga2::load<uint32_t>(kGamePointer[GA2_DISC]);
    const uint32_t list=::ga2::load<uint32_t>(game+kListOffset[GA2_DISC]);
    setRa(kAfterOpen[GA2_DISC]);
    const auto result=C00546(gptr<void>(list),path,0u,0x17d4u);
    setRa(callerRa);
    ::ga2::store<uint32_t>(output.addr+(index<<2u),result.addr);
}
#endif
GA2_END_DISC_NS
