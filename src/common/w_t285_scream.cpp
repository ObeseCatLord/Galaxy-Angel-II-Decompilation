// Scream bank state transitions and service waits.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t callbacks285[] = {0x12d708u, 0x12df80u, 0x12ddc8u, 0x12e0e0u, 0x12df80u};
    bool pending285(uint32_t state) { return state == 1u || state == 2u || state == 4u; }
    void wait285(uint32_t entry)
    {
        while (pending285(load<uint32_t>(entry)))
        {
            Common_StepFileRequest_C00155();
            Common_WaitFileRequests_C00163();
            (void)Sce_ScreamPollCallbacks_C05375();
            ::ga2::abi::spin(8u);
        }
    }
}

// orig zettai 0x12d508, mugen-1 0x12dd80, mugen-2 0x12dbc8, eigou-1 0x12dee0, eigou-2 0x12dd80; cluster C00788
// Submit a ready bank entry, optionally servicing requests until it leaves the pending states.
uint32_t C00788(gptr<void> entries, int32_t index, uint64_t async)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i) w114::save(frame, 8u*i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t entry = Common_GetElem284(entries, index).addr;
    if (entry == 0u || load<uint32_t>(entry) != 3u)
        return 0u;
    const uint32_t value = load<uint32_t>(entry + 4u);
    store<uint32_t>(entry + 0xcu, 0u);
    store<uint32_t>(entry + 4u, 0u);
    const uint32_t buffer = load<uint32_t>(entry + 0x14u);
    if (buffer != 0u)
    {
        (void)C00062(gptr<void>(buffer));
        store<uint32_t>(entry + 0x14u, 0u);
    }
    store<uint32_t>(entry, 4u);
    (void)Sce_ScreamCommand4_C05391(value, callbacks285[GA2_DISC], 0x1000000000000000ull | entry);
    if (async == 0u)
        wait285(entry);
    return 1u;
}

// orig zettai 0x12d9f8, mugen-1 0x12e270, mugen-2 0x12e0b8, eigou-1 0x12e3d0, eigou-2 0x12e270; cluster C00798
// Service file and Scream callbacks while the entry is pending.
void C00798(gptr<void> entry)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    wait285(entry.addr);
}
GA2_END_DISC_NS
