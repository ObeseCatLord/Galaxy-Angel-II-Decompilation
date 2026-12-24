// t247: task key insertion, thread stop and GS image wakeups.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/ee.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t237.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kStopState = 0x2b6684u, kStopWord = 0x2b6680u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kStopState = 0x2d2b84u, kStopWord = 0x2d2b80u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStopState = 0x2b8184u, kStopWord = 0x2b8180u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStopState = 0x2e0c04u, kStopWord = 0x2e0c00u;
#else
    constexpr uint32_t kStopState = 0x2d3c04u, kStopWord = 0x2d3c00u;
#endif
}

// orig zettai 0x107370, mugen-1 0x1073d0, mugen-2 0x1073f8, eigou-1 0x1073d0, eigou-2 0x1073d0; cluster C00135
// Insert the key into the tree, returning the first word of the insertion result.
uint32_t Common_C00135(gptr<void> tree, uint32_t key)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x38u, w114::kRa);
    store<uint32_t>(frame.addr(), key);
    (void)Game_InsertUniqueTaskGroupKey_C06110(frame.addr() + 0x20u, tree, gptr<const uint32_t>(frame.addr()));
    const uint32_t result = load<uint32_t>(frame.addr() + 0x20u);
    store<uint32_t>(frame.addr() + 0x10u, result);
    return result;
}

// orig zettai 0x11a5a8, mugen-1 0x11a700, mugen-2 0x11a628, eigou-1 0x11a700, eigou-2 0x11a700; cluster C00482
// Set the stop word and sleep if the state word is zero.
void Common_C00482()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (load<uint32_t>(kStopState) == 0u)
    {
        store<uint32_t>(kStopWord, 1u);
        (void)SleepThread();
    }
}

// orig zettai 0x133fd8, mugen-1 0x134a30, mugen-2 0x134698, eigou-1 0x134b90, eigou-2 0x134a30; cluster C00938
// Store the argument and mark the GS image operation active before waking the thread.
uint32_t Common_C00938(uint32_t arg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    store<uint32_t>(kData_Word_StoreRequest_t237, arg);
    store<uint32_t>(kData_Word_StoreState_t237, 1u);
    (void)iWakeupThread(load<uint32_t>(kData_Word_ThreadId_C00942));
    return 0u;
}

// orig zettai 0x134018, mugen-1 0x134a70, mugen-2 0x1346d8, eigou-1 0x134bd0, eigou-2 0x134a70; cluster C00939
// Wake the GS image thread when state is 1, then enable interrupts as in C00940.
uint32_t Common_C00939()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (load<uint32_t>(kData_Word_StoreStatus_t237) == 1u)
        (void)iWakeupThread(load<uint32_t>(kData_Word_ThreadId_C00942));
    ::ga2::cop0::ei();
    return 0u;
}

// orig zettai 0x134058, mugen-1 0x134ab0, mugen-2 0x134718, eigou-1 0x134c10, eigou-2 0x134ab0; cluster C00940
// Wake the GS image thread when state is 2.
uint32_t Common_C00940()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (load<uint32_t>(kData_Word_StoreStatus_t237) == 2u)
        (void)iWakeupThread(load<uint32_t>(kData_Word_ThreadId_C00942));
    ::ga2::cop0::ei();
    return 0u;
}
GA2_END_DISC_NS
