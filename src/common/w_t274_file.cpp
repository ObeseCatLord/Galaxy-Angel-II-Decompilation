// t274: file request cancellation, service waits and the Scream poll wrapper.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t237.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void waitFiles274()
    {
        while (Common_GlobalKindIsOther() != 0u || (Common_NonNegativeMask2() & 2) != 0)
        {
            (void)Game_C04835();
            Axl_MsService_C04415();
            Common_StepFileRequest_C00155();
        }
    }

    // Remove a request from the active list if present, then append it to the done list.
    void cancelFile274(uint32_t request, uint64_t fourth)
    {
        const uint32_t queue = kData_Obj_FileQueue_t237, done = kData_Obj_FileDone_t237;
        uint32_t previous = 0u, current = 0u;
        const uint32_t count = load<uint32_t>(queue);
        if (count != 0u)
        {
            current = load<uint32_t>(queue + 4u);
            while (current != 0u && current != request)
            {
                previous = current;
                current = load<uint32_t>(current + 0xb8u);
            }
        }
        if (current != 0u && current == request)
        {
            const uint32_t next = load<uint32_t>(request + 0xb8u);
            if (previous != 0u)
                store<uint32_t>(previous + 0xb8u, next);
            else
                store<uint32_t>(queue + 4u, next);
            if (load<uint32_t>(queue + 8u) == request)
                store<uint32_t>(queue + 8u, previous);
            store<uint32_t>(queue, count - 1u);
            store<uint32_t>(request + 4u, 7u);
            store<uint32_t>(request + 0xb8u, 0u);
            const uint32_t finished = load<uint32_t>(done);
            if (finished == 0u)
                store<uint32_t>(done + 4u, request);
            else
                store<uint32_t>(load<uint32_t>(done + 8u) + 0xb8u, request);
            store<uint32_t>(done + 8u, request);
            store<uint32_t>(done, finished + 1u);
        }
        const uint32_t callback = load<uint32_t>(request + 8u);
        if (callback != 0u)
            ::ga2::call<void(uint32_t, uint32_t, uint32_t, uint64_t)>(
                callback, 2u, 0u, load<uint32_t>(request + 0xcu), fourth);
    }
}

// orig zettai 0x107878, mugen-1 0x1078d8, mugen-2 0x107900, eigou-1 0x1078d8, eigou-2 0x1078d8; cluster C00147
// Look up a name in the sixteen records, or open it and optionally register its handle.
int32_t Common_FindOrOpenMsFile_C00147(gptr<const char> name, int32_t create, gptr<uint32_t> found)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x58u, w114::kRa);
    w114::save(frame, 0x50u, 30u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + i * 8u, w114::kS0 + i);
    store<int32_t>(frame.addr() + 4u, -1);
    store<int32_t>(frame.addr() + 8u, create);
    const uint32_t table = kData_Table_MsNames_t237;
    int32_t free = -1;
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t entry = table + i * 0x84u;
        if (free == -1 && load<int8_t>(entry) == 0)
        {
            free = static_cast<int32_t>(i);
            continue;
        }
        if (Libc_strcmp(gptr<const char>(entry), name) == 0)
        {
            store<uint32_t>(frame.addr(), 1u);
            const uint32_t handle = load<uint32_t>(entry + 0x80u);
            if (found.addr != 0u)
                store<uint32_t>(found.addr, 1u);
            return static_cast<int32_t>(handle);
        }
    }
    store<uint32_t>(frame.addr(), 0u);
    store<int32_t>(frame.addr() + 4u, free);
    if (found.addr != 0u)
        store<uint32_t>(found.addr, 0u);
    while ((Common_NonNegativeMask2() & 1) != 0)
    {
        (void)Game_C04835();
        Axl_MsService_C04415();
    }
    const int32_t handle = AxlMsFileOpen(name, 2, 0u, 1u);
    if (handle != 0 && create != 0 && free >= 0)
    {
        const uint32_t entry = table + static_cast<uint32_t>(free) * 0x84u;
        (void)Libc_strncpy(gptr<char>(entry), name, 0x7fu);
        store<uint8_t>(entry + 0x7fu, 0u);
        store<int32_t>(entry + 0x80u, handle);
    }
    return handle;
}

// orig zettai 0x108738, mugen-1 0x108798, mugen-2 0x1087c0, eigou-1 0x108798, eigou-2 0x108798; cluster C00154
// Cancel a request by identifier; a negative identifier first drains the requests behind the current one.
int32_t Common_CancelFileRequest_C00154(int32_t id)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, i * 8u, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t queue = kData_Obj_FileQueue_t237;
    uint64_t fourth = w114::reg(7u);
    uint32_t request = load<uint32_t>(queue + 4u);
    if (id < 0)
    {
        while (request != 0u)
        {
            const uint32_t next = load<uint32_t>(request + 0xb8u);
            if (next == 0u)
                break;
            cancelFile274(next, fourth);
            request = load<uint32_t>(queue + 4u);
        }
    }
    else
    {
        const uint32_t index = static_cast<uint32_t>(id) & 0xffffu;
        if (index >= 0x20u)
            return 2;
        if (request != 0u && load<int32_t>(request) == id)
        {
            const uint32_t state = load<uint32_t>(request + 4u);
            fourth = 1u;
            if (state != 1u && state != 5u)
            {
                store<uint32_t>(request + 0xacu, 1u);
                waitFiles274();
                return 0;
            }
        }
        const uint32_t entry = kData_Pool_4e7108 + index * 0xbcu;
        if (load<int32_t>(entry) != id)
            return 2;
        request = entry;
        const uint32_t state = load<uint32_t>(request + 4u);
        if (state != 1u && state != 5u)
            return 0;
    }
    const uint32_t state = load<uint32_t>(request + 4u);
    if (state != 1u && state != 5u)
        return 0;
    cancelFile274(request, fourth);
    return 0;
}

// orig zettai 0x109c50, mugen-1 0x109cb0, mugen-2 0x109cd0, eigou-1 0x109cb0, eigou-2 0x109cb0; cluster C00163
// Service file requests while the global kind or the second nonnegative flag requires it.
void Common_WaitFileRequests_C00163()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    waitFiles274();
}

// orig zettai 0x109d98, mugen-1 0x109df8, mugen-2 0x109e18, eigou-1 0x109df8, eigou-2 0x109df8; cluster C00167
// The second file service wait entry uses the same condition and service order.
void Common_WaitFileRequests_C00167()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    waitFiles274();
}

// orig zettai 0x1229f8, mugen-1 0x122c10, mugen-2 0x122a78, eigou-1 0x122c10, eigou-2 0x122c10; cluster C00621
// Service multistreams, restore the caller's frame, then poll Scream callbacks.
int32_t Common_ServiceAndPoll_C00621()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        Axl_MsService_C04415();
    }
    return Sce_ScreamPollCallbacks_C05375();
}
GA2_END_DISC_NS
