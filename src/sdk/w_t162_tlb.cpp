// Wave t162, sdk: SetTLBHandler.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x27b190, mugen-1 0x296d90, mugen-2 0x27cc50, eigou-1 0x2a3b10, eigou-2 0x297e10; cluster C06043
// SetTLBHandler (SDK symbol database match): stores the argument's low word and installs the refill handler stub for the
// causes 1..3 through SetVTLBRefillHandler; returns the whole argument. The cluster's words after the `jr ra` are a second
// entry that nothing in the program references; they are not part of this function.
uint64_t SetTLBHandler(uint64_t handler)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kStub = 0x0027b6c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kStub = 0x002972c0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStub = 0x0027d180u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStub = 0x002a4040u;
#else
    constexpr uint32_t kStub = 0x00298340u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::at<uint32_t>(kData_TlbHandlerArg_t162) = static_cast<uint32_t>(handler);
    SetVTLBRefillHandler(1u, kStub);
    SetVTLBRefillHandler(2u, kStub);
    SetVTLBRefillHandler(3u, kStub);
    return handler;
}
GA2_END_DISC_NS
