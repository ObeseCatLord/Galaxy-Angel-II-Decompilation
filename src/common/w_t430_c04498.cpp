#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x2201e0, mugen-1 0x239bd8, mugen-2 0x221c90, eigou-1 0x2468d8, eigou-2 0x23ac48; cluster C04498
// Initialize ASN cursor state, resolve each key against the node list, and install the final entry node.
int32_t C04498(gptr<void> self,gptr<void> input)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u); w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u); w114::save(frame,0x20u,20u); w114::save(frame,0x28u,21u);
    w114::save(frame,0x30u,22u); w114::save(frame,0x38u,23u); w114::save(frame,0x40u,31u);
    const uint32_t base=self.addr, arg=input.addr;
    int32_t count=load<int32_t>(arg);
    if(count<0) {
        const uint32_t start=load<uint32_t>(base+4u);
        store<uint32_t>(base+0x5cu,0xffffffffu); store<uint32_t>(base+0x1cu,0u);
        store<uint32_t>(base+0x10u,start+load<uint32_t>(base+8u));
        store<uint32_t>(base+0x0cu,start); store<uint32_t>(base+0x14u,start);
        store<uint32_t>(base+0x20u,0xffffffffu); store<uint32_t>(base+0x2cu,0u);
        store<uint32_t>(base+0x30u,0u); store<uint32_t>(base+0x60u,0u); store<uint32_t>(base+0x64u,0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Asn_ReleaseAllNodes_C07249(self);
#else
        Asn_ReleaseAllNodes_C04520(self);
#endif
        count=load<int32_t>(arg);
    } else {
        const uint16_t keyCount=load<uint16_t>(arg+6u);
        const int32_t signedValue=load<int16_t>(arg+4u);
        const uint32_t start=load<uint32_t>(base+4u)+load<uint32_t>(arg+0x0cu);
        store<uint32_t>(base+0x20u,static_cast<uint32_t>(count));
        store<uint32_t>(base+0x5cu,static_cast<uint32_t>(signedValue));
        store<uint32_t>(base+0x60u,keyCount);
        store<uint32_t>(base+0x30u,1u);
        store<uint32_t>(base+0x64u,start-static_cast<uint32_t>(keyCount)*4u);
        store<uint32_t>(base+0x1cu,load<uint32_t>(base+4u)+load<uint32_t>(arg+0x10u));
        store<uint32_t>(base+0x0cu,start); store<uint32_t>(base+0x2cu,0u);
    }
    if(count<0) return 1;
    uint32_t record=load<uint32_t>(base+0x1cu);
    const uint32_t sentinel=base+0x34u;
    for(;;) {
        const uint32_t begin=load<uint32_t>(base+4u);
        if(record<begin) {
            constexpr uint32_t file[]{0x2e9688u,0x306e28u,0x2eb328u,0x315698u,0x3082b8u};
            constexpr uint32_t format[]{0x2e93e8u,0x306b20u,0x2eb088u,0x315390u,0x307fb0u};
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],file[GA2_DISC]);
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5],format[GA2_DISC]);
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6],0xaa1u);
            Common_C04477();
        }
        const uint32_t key=record+4u;
        uint32_t match=Libc_strrchr(gptr<const char>(key),'/').addr;
        uint32_t start=match?match+1u:key;
        match=Libc_strrchr(gptr<const char>(key),'.').addr;
        const uint32_t length=match?match-start:Libc_strlen(gptr<const char>(key))-(start-key);
        uint32_t node=load<uint32_t>(base+0x34u), found=0u;
        if(node!=sentinel) {
            for(;;) {
                if(Libc_strncmp(gptr<const uint8_t>(load<uint32_t>(node+8u)+4u),gptr<const uint8_t>(start),length)==0) { found=node; break; }
                node=load<uint32_t>(node);
                if(node==sentinel) break;
            }
        }
        store<uint32_t>(record+0x24u,found?load<uint32_t>(found+8u):0u);
        const uint32_t end=load<uint32_t>(base+4u);
        if(record==end) break;
        record-=load<uint32_t>(record);
    }
    uint32_t current=load<uint32_t>(base+0x1cu);
    if(load<uint32_t>(current+0x24u)!=0u) return 1;
    const gptr<void> created=C04489(self,gptr<const char>(current+4u),0u);
    current=load<uint32_t>(base+0x1cu);
    store<uint32_t>(current+0x24u,load<uint32_t>(created.addr+8u));
    return 1;
}
GA2_END_DISC_NS
