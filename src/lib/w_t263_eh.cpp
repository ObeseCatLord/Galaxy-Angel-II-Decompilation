#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/abi.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x260340, mugen-1 0x27bea8, mugen-2 0x261df0, eigou-1 0x288c28, eigou-2 0x27cf18; cluster C05527
// SDK __get_dynamic_handler_chain: call the shared exception context function and add 4.
uint32_t Libgcc_GetDynamicHandlerChain_C05527()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t target = ::ga2::load<uint32_t>(kData_Word_EhInfoFn_t111);
    return ::ga2::call<uint32_t()>(target) + 4u;
}

// orig zettai 0x263d00, mugen-1 0x27f908, mugen-2 0x2657b0, eigou-1 0x28c688, eigou-2 0x280978; cluster C05589
// SDK __cp_exception_info: follow the active exception pointer and skip its two header words.
uint32_t Libc_CpExceptionInfo_C05589()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return ::ga2::load<uint32_t>(Libc_GetEhInfo_C05520()) + 8u;
}

GA2_END_DISC_NS
