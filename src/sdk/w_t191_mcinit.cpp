// Wave t191, sceMcInit's routine.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t id191(uint32_t address) { return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(address))); }
    void say191(uint32_t format)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    // deletes both semaphores and marks them absent
    void deleteBoth191()
    {
        (void)DeleteSema(id191(kData_Word_McSemaphore_t191));
        const uint64_t timer = id191(kData_Word_McTimerSemaphore_t191);
        store<uint32_t>(kData_Word_McSemaphore_t191, 0xffffffffu);
        (void)DeleteSema(timer);
        store<uint32_t>(kData_Word_McTimerSemaphore_t191, 0xffffffffu);
    }
}

// orig zettai 0x00258b68, mugen-1 0x00272768, mugen-2 0x0025a618, eigou-1 0x0027f4e8, eigou-2 0x002737d8; cluster C05342
// The libmc initialisation: creates the two semaphores once, takes a pending result, binds RPC server 0x80000400 (waits
// 10 ms a try, 0x200 tries), starts the thread, asks the server its versions (function 0xfe) and checks them. v0 is the
// reply's first word, or -101 (semaphore or thread), -91 (no server, call failed), -120 / -121 (server or module too
// old). A refused bind hangs, as the original does. Frame 0x90: ninth argument +0, semaphore parameter +0x10, s0 +0x30.
int32_t Sce_McInit_C05342()
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x50, w114::kS2);
    w114::save(frame, 0x40, w114::kS1);
    w114::save(frame, 0x80, w114::kRa);
    w114::save(frame, 0x70, w114::kS4);
    w114::save(frame, 0x60, w114::kS3);
    w114::save(frame, 0x30, w114::kS0);

    if (load<int32_t>(kData_Word_McSemaphore_t191) < 0)
    {
        const uint32_t param = sp + 0x10u;
        store<uint32_t>(sp + 0x18u, 1u);
        store<uint32_t>(sp + 0x24u, kData_Str_McSemaName_t191);
        store<uint32_t>(sp + 0x14u, 1u);
        const int32_t first = CreateSema(param);
        store<int32_t>(kData_Word_McSemaphore_t191, first);
        if (first == -1)
            return -0x65;
        store<uint32_t>(sp + 0x14u, 1u);
        store<uint32_t>(sp + 0x18u, 0u);
        store<uint32_t>(sp + 0x24u, kData_Str_McTimerName_t191);
        const int32_t second = CreateSema(param);
        store<int32_t>(kData_Word_McTimerSemaphore_t191, second);
        if (second == -1)
        {
            (void)DeleteSema(id191(kData_Word_McSemaphore_t191));
            store<int32_t>(kData_Word_McSemaphore_t191, second);
            return -0x65;
        }
    }

    (void)Sce_TakePendingResult_C05352(0u, 0u, 0u);
    (void)WaitSema(id191(kData_Word_McSemaphore_t191));
    (void)sceSifInitRpc_C05861();

    const uint32_t client = kData_Sif_McClient_t191;
    int32_t tries = 0;
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x80000400u, 0u) < 0)
        {
            say191(kData_Str_McBindError_t191);
            for (;;)
                ::ga2::abi::spin();
        }
        if (load<uint32_t>(client + 0x24u) != 0u)
            break;
        ++tries;
        (void)DelayThread(10000u);
        if (!(tries < 0x200))
        {
            say191(kData_Str_McBindTimeout_t191);
            return -0x5b;
        }
    }

    const int32_t thread = Sce_StartC05366Thread_C05366();
    store<int32_t>(kData_Word_McThread_t191, thread);
    if (thread < 0)
    {
        deleteBoth191();
        return -0x65;
    }
    const uint32_t reply = kData_Buf_McReceive_t191;
    store<uint32_t>(sp, 0u);
    if (sceSifCallRpc(gptr<void>(client), 0xfeu, 0u, kData_Buf_McSend_t191, 0x30, reply, 0xc, 0u, 0u) < 0)
    {
        store<uint32_t>(client + 0x24u, 0u);
        deleteBoth191();
        return -0x5b;
    }
    if (load<int32_t>(reply + 4u) < 0x20a)
    {
        say191(kData_Str_McServerOld_t191);
        const uint64_t command = id191(kData_Word_McSemaphore_t191);
        store<uint32_t>(client + 0x24u, 0u);
        (void)DeleteSema(command);
        const uint64_t timer = id191(kData_Word_McTimerSemaphore_t191);
        store<uint32_t>(kData_Word_McSemaphore_t191, 0xffffffffu);
        (void)DeleteSema(timer);
        store<uint32_t>(kData_Word_McTimerSemaphore_t191, 0xffffffffu);
        return -0x78;
    }
    if (load<int32_t>(reply + 8u) < 0x20e)
    {
        say191(kData_Str_McModuleOld_t191);
        const uint64_t command = id191(kData_Word_McSemaphore_t191);
        store<uint32_t>(client + 0x24u, 0u);
        (void)DeleteSema(command);
        const uint64_t timer = id191(kData_Word_McTimerSemaphore_t191);
        store<uint32_t>(kData_Word_McSemaphore_t191, 0xffffffffu);
        (void)DeleteSema(timer);
        store<uint32_t>(kData_Word_McTimerSemaphore_t191, 0xffffffffu);
        return -0x79;
    }
    (void)SignalSema(id191(kData_Word_McSemaphore_t191));
    return load<int32_t>(reply);
}
GA2_END_DISC_NS
