#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Diagnostic583 { uint32_t text, format; };
#if GA2_DISC_IS(ZETTAI)
constexpr Diagnostic583 kDiagnostic583[]{ {0x2e9508u,0x2e93e8u}, {0x2e9448u,0x2e93e8u}, {0x2e9448u,0x2e93e8u} };
#elif GA2_DISC_IS(MUGEN_1)
constexpr Diagnostic583 kDiagnostic583[]{ {0x306ca8u,0x306b20u}, {0x306be8u,0x306b20u}, {0x306be8u,0x306b20u} };
#elif GA2_DISC_IS(MUGEN_2)
constexpr Diagnostic583 kDiagnostic583[]{ {0x2eb1a8u,0x2eb088u}, {0x2eb0e8u,0x2eb088u}, {0x2eb0e8u,0x2eb088u} };
#elif GA2_DISC_IS(EIGOU_1)
constexpr Diagnostic583 kDiagnostic583[]{ {0x315518u,0x315390u}, {0x315458u,0x315390u}, {0x315458u,0x315390u} };
#else
constexpr Diagnostic583 kDiagnostic583[]{ {0x308138u,0x307fb0u}, {0x308078u,0x307fb0u}, {0x308078u,0x307fb0u} };
#endif
void report583(unsigned which,uint32_t line)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],kDiagnostic583[which].text);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5],kDiagnostic583[which].format);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6],line);
    Common_C04477();
}
}

// orig zettai 0x21fbb8, mugen-1 0x2395b0, mugen-2 0x221668, eigou-1 0x2462b0, eigou-2 0x23a620; cluster C04495
// Materialize a VM entry, run its shared VM step, then apply the decoded record and return its status.
int32_t C04495(gptr<void> self,gptr<void> out,uint64_t capacity,uint32_t arg4)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u); w114::save(frame,0x28u,31u);
    const uint32_t flags=load<uint32_t>(self.addr);
    if(load<uint32_t>(self.addr+0x30u)!=1u || (flags&2u)!=0u) return 4;

    const int32_t required=C04507(self);
    const uint64_t required64=static_cast<uint64_t>(static_cast<int64_t>(required));
    if(capacity<required64) return 4;
    if(C04496(self,out,capacity)==0) return 4;

    store<uint32_t>(self.addr,load<uint32_t>(self.addr)|2u);
    const int32_t cursor=load<int32_t>(self.addr+0x5cu);
    if(cursor>=0) {
        const uint32_t context=load<uint32_t>(self.addr+0x1cu);
        const int32_t slotCount=load<int16_t>(context+0x2au);
        const uint32_t slotBase=context+(static_cast<uint32_t>(slotCount)<<2u)+0x30u;
        const uint32_t indexCount=load<uint32_t>(self.addr+0x60u);
        const uint32_t minimum=slotBase+(indexCount<<2u);
        const uint32_t current=load<uint32_t>(self.addr+0x0cu);
        store<uint32_t>(self.addr+0x5cu,0xffffffffu);
        store<uint32_t>(self.addr+0x64u,0u);
        if(current<minimum) report583(0u,0x96cu);
        const uint32_t currentAfterDiagnostic=load<uint32_t>(self.addr+0x0cu);
        const uint32_t countAfterDiagnostic=load<uint32_t>(self.addr+0x60u);
        store<uint32_t>(self.addr+0x24u,arg4);
        store<uint32_t>(self.addr+0x0cu,currentAfterDiagnostic-(countAfterDiagnostic<<2u));
    }

    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5],1u);
    const int32_t vm=C04494(self);
    int32_t status=4;
    if(vm==1) {
        if((load<uint32_t>(self.addr)&4u)==0u) report583(1u,0x986u);
        else status=0;
    } else if(vm==0) {
        status=2;
    } else if(vm==2) {
        status=load<uint32_t>(self.addr+0x2cu)==0x0fu?1:3;
    }
    store<uint32_t>(self.addr,load<uint32_t>(self.addr)&0xfffffff9u);
    if(C04497(self,out)==0) report583(2u,0x99bu);
    return status;
}
GA2_END_DISC_NS
