// Wave t183, sdk: two thread starts built on the CreateThread parameter block.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

// orig zettai 0x0025a4d0, mugen-1 0x002740d0, mugen-2 0x0025bf80, eigou-1 0x00280e50, eigou-2 0x00275140; cluster C05366
// Descriptive name: creates the thread (stack of 0x800 bytes, priority 0x68) whose entry precedes this function and starts
// it. Returns its id, or -1 when it cannot be created.
int32_t Sce_StartC05366Thread_C05366()
{
    constexpr uint32_t entries[]{0x0025a468u, 0x00274068u, 0x0025bf18u, 0x00280de8u, 0x002750d8u};
    constexpr uint32_t stacks[]{0x0082a790u, 0x005482d0u, 0x0082c410u, 0x00556b50u, 0x00549750u};
    constexpr uint32_t globalPointers[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t param = frame.addr();
    t115::spill(frame, 0x30u, 16);
    t115::spill(frame, 0x40u, 31);
    ::ga2::store<uint32_t>(param + 4u, entries[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 8u, stacks[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 0xcu, 0x800u);
    ::ga2::store<uint32_t>(param + 0x14u, 0x68u);
    ::ga2::store<uint32_t>(param + 0x10u, globalPointers[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 0x20u, kData_Name_C05366Thread_t183);
    const int32_t thread = CreateThread(sx(param));
    if (thread < 0)
        return -1;
    (void)StartThread(sx(static_cast<uint32_t>(thread)), 0u);
    return thread;
}

// orig zettai 0x002704f8, mugen-1 0x0028c0f8, mugen-2 0x00271fb8, eigou-1 0x00298e78, eigou-2 0x0028d178; cluster C05822
// SDK libkernel InitThread (by its code): unless the thread id word is already positive, creates the semaphore and the
// thread (priority 0), starts it with a two-word argument block and raises the caller to priority 1. Returns the id, or -1
// when the id word was positive or a kernel object cannot be created.
int32_t InitThread()
{
    constexpr uint32_t entries[]{0x00270420u, 0x0028c020u, 0x00271ee0u, 0x00298da0u, 0x0028d0a0u};
    constexpr uint32_t stacks[]{0x0082fca0u, 0x0054d7e0u, 0x00831920u, 0x0055c060u, 0x0054ec60u};
    constexpr uint32_t globalPointers[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t param = frame.addr();
    t115::spill(frame, 0x50u, 16);
    t115::spill(frame, 0x80u, 31);
    t115::spill(frame, 0x70u, 18);
    t115::spill(frame, 0x60u, 17);
    if (static_cast<int32_t>(at<uint32_t>(kData_Word_InitThreadId_t183)) > 0)
        return -1;
    const uint32_t semaphoreParam = param + 0x30u;
    ::ga2::store<uint32_t>(param + 0x34u, 0xffu);
    ::ga2::store<uint32_t>(param + 0x38u, 0u);
    ::ga2::store<uint32_t>(param + 0x44u, kData_Name_InitThread_t183);
    const int32_t semaphore = CreateSema(sx(semaphoreParam));
    at<uint32_t>(kData_Word_InitThreadSema_t183) = static_cast<uint32_t>(semaphore); // delay slot
    if (semaphore < 0)
        return -1;
    ::ga2::store<uint32_t>(param + 4u, entries[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 8u, stacks[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 0xcu, 0x400u);
    ::ga2::store<uint32_t>(param + 0x10u, globalPointers[GA2_DISC]);
    ::ga2::store<uint32_t>(param + 0x20u, kData_Name_InitThread_t183);
    ::ga2::store<uint32_t>(param + 0x14u, 0u);
    const int32_t thread = CreateThread(sx(param));
    at<uint32_t>(kData_Word_InitThreadId_t183) = static_cast<uint32_t>(thread); // delay slot
    if (thread < 0)
    {
        (void)DeleteSema(sx(at<uint32_t>(kData_Word_InitThreadSema_t183)));
        return -1;
    }
    at<uint32_t>(kData_Buf_InitThreadArgs_t183) = 0u;
    at<uint32_t>(kData_Buf_InitThreadArgs_t183 + 4u) = 0u;
    (void)StartThread(sx(static_cast<uint32_t>(thread)), sx(kData_Buf_InitThreadArgs_t183));
    const int32_t current = GetThreadId();
    (void)ChangeThreadPriority(sx(static_cast<uint32_t>(current)), 1u);
    return static_cast<int32_t>(at<uint32_t>(kData_Word_InitThreadId_t183));
}
GA2_END_DISC_NS
