#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
constexpr uint32_t kAfterC00539[5] = {0x0011f780u,0x0011f998u,0x0011f800u,0x0011f998u,0x0011f998u};
constexpr uint32_t kAfterC00541[5] = {0x0011f7b8u,0x0011f9d0u,0x0011f838u,0x0011f9d0u,0x0011f9d0u};
inline void setRa(uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value); }
constexpr uint32_t kEntry[5] = {0x0011f698u,0x0011f8b0u,0x0011f718u,0x0011f8b0u,0x0011f8b0u};
constexpr uint32_t kManagerSlot[5] = {0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kDiagnostic[5] = {0x002da328u,0x002f6b38u,0x002dbea8u,0x00304db8u,0x002f7c38u};
constexpr uint32_t kSuffix[5][5] = {
    {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
    {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
    {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
    {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
    {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}
};
}

// orig zettai 0x11f698, mugen-1 0x11f8b0, mugen-2 0x11f718, eigou-1 0x11f8b0, eigou-2 0x11f8b0; cluster C00546
// Split a resource path and dispatch only the supported resource suffixes to the matching list constructor.
gptr<void> C00546(gptr<void> list, gptr<const char> path, uint32_t extra, uint32_t key)
{
    ::ga2::GuestFrame frame(0x130u);
    w114::save(frame,0x100u,w114::kS0); w114::save(frame,0x108u,w114::kS1);
    w114::save(frame,0x110u,w114::kS2); w114::save(frame,0x118u,w114::kS3);
    w114::save(frame,0x120u,w114::kS4); w114::save(frame,0x128u,w114::kRa);
    const uint32_t d=GA2_DISC;
    const uint64_t callerRa=w114::reg(w114::kRa);
    if (::ga2::load<uint32_t>(kManagerSlot[d]) == 0u) {
        const uint32_t t=kDiagnostic[d];
        (void)Libc_printf(gptr<const char>(t),t-0x98u,0x7d2u,t-0x10u,t+0x20u,0,0,0,0,0,0,0,0,0,0,0);
        (void)Libc_printf(gptr<const char>(t+0x50u),0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
        (void)Libc_printf(gptr<const char>(t+0x78u),0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
        trap::breakAt(kEntry[d]+0x78u,kEntry[d]+0x74u);
        return gptr<void>(0u);
    }
    const uint32_t sp=frame.addr();
    const uint32_t name=sp;
    const uint32_t ext=sp+0x80u;
    if (!Axl_SplitPathParts(path,gptr<char>(0u),gptr<char>(0u),gptr<char>(name),gptr<char>(ext),gptr<char>(0u),0x80))
        return gptr<void>(0u);
    const int32_t first=Libc_strcasecmp(gptr<const char>(kSuffix[d][0]),gptr<const char>(ext));
    if (first == 0 || Libc_strcasecmp(gptr<const char>(kSuffix[d][1]),gptr<const char>(ext)) == 0) {
        setRa(kAfterC00539[d]);
        const auto result=C00539(list,path,name,extra,key);
        setRa(callerRa);
        return result;
    }
    if (Libc_strcasecmp(gptr<const char>(kSuffix[d][2]),gptr<const char>(ext)) == 0) {
        setRa(kAfterC00541[d]);
        const auto result=C00541(list,gptr<void>(path.addr),gptr<const char>(name),extra,key,0u);
        setRa(callerRa);
        return result;
    }
    // The final two comparisons only distinguish unsupported suffixes; both paths return null.
    if (Libc_strcasecmp(gptr<const char>(kSuffix[d][3]),gptr<const char>(ext)) != 0)
        (void)Libc_strcasecmp(gptr<const char>(kSuffix[d][4]),gptr<const char>(ext));
    return gptr<void>(0u);
}
GA2_END_DISC_NS
