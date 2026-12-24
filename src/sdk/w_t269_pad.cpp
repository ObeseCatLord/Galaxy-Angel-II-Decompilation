// t269: libpad reads and queries. SDK names from the port's libpad bindings.
#include "ga2gen.h"
#include "ga2/pad_host.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
uint32_t port269(int32_t port, int32_t slot) {
    return kData_PadPorts_t188 + static_cast<uint32_t>(port)*0x70u + static_cast<uint32_t>(slot)*0x1cu;
}
uint64_t dest269(uint32_t address) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
}
}

// orig zettai 0x24a8f8, mugen-1 0x2644f8, mugen-2 0x24c3a8, eigou-1 0x271270, eigou-2 0x265568; cluster C05175
// Read the current DMA block and copy its length to the caller's buffer.
int32_t scePadRead(int32_t port,int32_t slot,gptr<void> destination) {
    if (pad_host::useHost(kAddr_scePadRead))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadRead,port,slot,destination);
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame,0x80u,w114::kS0); w114::save(frame,0x90u,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0;
    (void)scePadGetDmaStr(port,slot,dest269(frame.addr()));
    const uint32_t length=load<uint32_t>(frame.addr()+0x60u);
    (void)Libc_memcpy(destination,gptr<const void>(frame.addr()),length);
    return static_cast<int32_t>(load<uint32_t>(frame.addr()+0x60u));
}

// orig zettai 0x24a970, mugen-1 0x264570, mugen-2 0x24c420, eigou-1 0x2712e8, eigou-2 0x2655e0; cluster C05176
// Return the state byte, with the library's special mode 6 / request 2 mapping.
int32_t scePadGetState(int32_t port,int32_t slot) {
    if (pad_host::useHost(kAddr_scePadGetState))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadGetState,port,slot);
    ::ga2::GuestFrame frame(0x90u); w114::save(frame,0x80u,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0x63;
    (void)scePadGetDmaStr(port,slot,dest269(frame.addr()));
    const uint32_t state=load<uint8_t>(frame.addr()+0x70u);
    if (state==6u && load<uint8_t>(frame.addr()+0x71u)==2u) return 5;
    return static_cast<int32_t>(state);
}

// orig zettai 0x24aad8, mugen-1 0x2646d8, mugen-2 0x24c588, eigou-1 0x271450, eigou-2 0x265748; cluster C05178
// Read the request state from the current DMA half.
int32_t scePadGetReqState(int32_t port,int32_t slot) {
    if (pad_host::useHost(kAddr_scePadGetReqState))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadGetReqState,port,slot);
    ::ga2::GuestFrame frame(0x10u); w114::save(frame,0,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0;
    const auto dma=scePadGetDmaStr(port,slot,0u);
    return load<uint8_t>(dma.addr+0x71u);
}

// orig zettai 0x24ab68, mugen-1 0x264768, mugen-2 0x24c618, eigou-1 0x2714e0, eigou-2 0x2657d8; cluster C05179
// Query one actuator's byte or the actuator count. The two selector registers are full width.
int32_t scePadInfoAct(int32_t port,int32_t slot,int64_t actuator,int64_t mode) {
    if (pad_host::useHost(kAddr_scePadInfoAct))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadInfoAct,port,slot,actuator,mode);
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame,0x80u,w114::kS0); w114::save(frame,0x90u,w114::kS1); w114::save(frame,0xa0u,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0;
    (void)scePadGetDmaStr(port,slot,dest269(frame.addr()));
    if (load<uint8_t>(frame.addr()+0x72u)!=1u || load<uint8_t>(frame.addr()+0x64u)<2u) return 0;
    const uint32_t count=load<uint8_t>(frame.addr()+0x6au);
    if (actuator>=static_cast<int64_t>(count)) return 0;
    if (actuator==-1) return static_cast<int32_t>(count);
    const uint32_t offset=frame.addr()+static_cast<uint32_t>(actuator)*4u;
    if (mode==1) return load<uint8_t>(offset+0x30u);
    if (mode==2) return load<uint8_t>(offset+0x31u);
    if (mode==3) return load<uint8_t>(offset+0x32u);
    if (mode==4) return load<uint8_t>(offset+0x33u);
    return 0;
}

// orig zettai 0x24ad98, mugen-1 0x264998, mugen-2 0x24c848, eigou-1 0x271710, eigou-2 0x265a08; cluster C05180
// Query mode information from the DMA header and its halfword table.
int32_t scePadInfoMode(int32_t port,int32_t slot,int64_t mode,int64_t index) {
    if (pad_host::useHost(kAddr_scePadInfoMode))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadInfoMode,port,slot,mode,index);
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame,0x80u,w114::kS0); w114::save(frame,0x90u,w114::kS1); w114::save(frame,0xa0u,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0;
    (void)scePadGetDmaStr(port,slot,dest269(frame.addr()));
    if (load<uint8_t>(frame.addr()+0x72u)!=1u) return 0;
    const uint32_t id=load<uint8_t>(frame.addr()+0x71u);
    if (id==2u) return 0;
    if (mode==1) {
        const uint32_t current=load<uint8_t>(frame.addr()+0x65u);
        return current==0xf3u ? 0 : static_cast<int32_t>(current>>4);
    }
    const uint32_t type=load<uint8_t>(frame.addr()+0x64u);
    if (type==1u) return 0;
    // Mode 2 joins mode 4 at the table load after scaling the current index.
    if (mode==2) return load<uint16_t>(frame.addr()+0x50u+2u*load<uint8_t>(frame.addr()+0x69u));
    if (mode==3) return load<uint8_t>(frame.addr()+0x69u);
    if (mode!=4) return 0;
    const uint32_t count=load<uint8_t>(frame.addr()+0x68u);
    if (index==-1) return static_cast<int32_t>(count);
    if (index<static_cast<int64_t>(count))
        return load<uint16_t>(frame.addr()+0x50u+static_cast<uint32_t>(index)*2u);
    return 0;
}

// orig zettai 0x24b288, mugen-1 0x264e88, mugen-2 0x24cd38, eigou-1 0x271c00, eigou-2 0x265ef8; cluster C05185
// Return the press mode bit when the port is ready and the header supports it.
int32_t scePadInfoPressMode(int32_t port,int32_t slot) {
    if (pad_host::useHost(kAddr_scePadInfoPressMode))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadInfoPressMode,port,slot);
    ::ga2::GuestFrame frame(0x90u); w114::save(frame,0x80u,w114::kRa);
    if (!load<uint32_t>(port269(port,slot)+0x10u)) return 0;
    (void)scePadGetDmaStr(port,slot,dest269(frame.addr()));
    if (load<uint8_t>(frame.addr()+0x72u)!=1u || load<uint8_t>(frame.addr()+0x64u)<2u) return 0;
    return (load<uint8_t>(frame.addr()+0x66u)&2u) ? 1 : 0;
}
GA2_END_DISC_NS
