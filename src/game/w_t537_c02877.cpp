#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t slots537[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
}

// orig zettai 0x1bdcc0, mugen-1 0x1c0e98, mugen-2 0x1bf760, eigou-1 0x1c8110, eigou-2 0x1c1a30; cluster C02877
// Lazily creates the shared framework, then broadcasts the selected indexed byte through the sibling virtual slot.
uint32_t C02877(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kRa);
    uint32_t framework=load<uint32_t>(slots537[GA2_DISC]);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slots537[GA2_DISC],framework);
    }
    const gptr<void> element=Common_ElementAddr50(gptr<void>(framework),0);
    if(element.addr!=0u) {
        // The broadcast saves these live caller registers in its own guest frame.
        auto &regs = ::ga2::g_env.ctx->r;
        const auto s0=regs[16], s1=regs[17], s2=regs[18], ra=regs[31];
        ::ga2::abi::setScalarReg(regs[16], element.addr);
        ::ga2::abi::setScalarReg(regs[17], slots537[GA2_DISC]);
        ::ga2::abi::setScalarReg(regs[18], self.addr);
        ::ga2::abi::setScalarReg(regs[31], kAddr_C02877 + (GA2_FAMILY_IS(A) ? 0x74u : 0x80u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const int32_t index=Common_GetIndexedByte2(self,0u);
        Common_BroadcastTableWord_C00368(element,index);
#else
#if GA2_DISC_IS(EIGOU_1)
        const int32_t index=Common_GetIndexedByte2B(self,0u);
#else
        const int32_t index=Common_GetIndexedByte2(self,0u);
#endif
        if(index<0x27) Common_BroadcastTableWord_C00368(element,index);
#endif
        regs[16]=s0; regs[17]=s1; regs[18]=s2; regs[31]=ra;
    }
    return 0u;
}
GA2_END_DISC_NS
