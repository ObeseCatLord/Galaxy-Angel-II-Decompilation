// t237: one step of the asynchronous file request queue of common/fileio.c (C00155).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t kNameRecords237 = 16u, kNameStride237 = 0x84u, kNameHandle237 = 0x80u;

    uint64_t sx237f(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Closes a handle (not 0) unless one of the name records holds it.
    void closeUnlisted237(uint32_t handle)
    {
        if (handle == 0u)
            return;
        for (uint32_t i = 0; i < kNameRecords237; ++i)
        {
            if (load<uint32_t>(kData_Table_MsNames_t237 + kNameHandle237 + i * kNameStride237) == handle)
                return;
        }
        (void)AxlMsFileClose(sx237f(handle));
    }

    // Looks the request's name up: every record is compared except the first free one. `found` receives 1 and the
    // record's handle is returned, else `found` receives 0.
    uint32_t lookUpName237(uint32_t name, uint32_t found)
    {
        int32_t freeRecord = -1;
        for (uint32_t i = 0; i < kNameRecords237; ++i)
        {
            const uint32_t record = kData_Table_MsNames_t237 + i * kNameStride237;
            if (freeRecord == -1 && load<int8_t>(record) == 0)
            {
                freeRecord = static_cast<int32_t>(i);
                continue;
            }
            if (Libc_strcmp(gptr<const char>(record), gptr<const char>(name)) == 0)
            {
                store<uint32_t>(found, 1u);
                return load<uint32_t>(record + kNameHandle237);
            }
        }
        store<uint32_t>(found, 0u);
        return 0u;
    }

    // Takes the current request off the queue and appends it to the finished list (word +0xb8 is the link).
    void retire237()
    {
        const uint32_t queue = kData_Obj_FileQueue_t237;
        uint32_t current = 0u;
        const uint32_t count = load<uint32_t>(queue);
        if (count != 0u)
        {
            current = load<uint32_t>(queue + 4u);
            store<uint32_t>(queue, count - 1u);
            if (count - 1u == 0u)
            {
                store<uint32_t>(queue + 8u, 0u);
                store<uint32_t>(queue + 4u, 0u);
            }
            else
                store<uint32_t>(queue + 4u, load<uint32_t>(current + 0xb8u));
        }
        store<uint32_t>(current + 0xb8u, 0u);
        const uint32_t done = kData_Obj_FileDone_t237;
        const uint32_t finished = load<uint32_t>(done);
        if (finished == 0u)
        {
            store<uint32_t>(done + 8u, current);
            store<uint32_t>(done + 4u, current);
        }
        else
        {
            store<uint32_t>(load<uint32_t>(done + 8u) + 0xb8u, current);
            store<uint32_t>(done + 8u, current);
        }
        store<uint32_t>(done, finished + 1u);
    }

    // Calls the request's function (+8), if it has one, with the event of its state: 0 opened size (state 6), 1 progress
    // (states 1 to 5), 2 cancelled (state 7), 3 failed (any other); a1 the size, the progress or 0, a2 the word at +0xc,
    // a3 the function itself.
    void notify237(uint32_t request)
    {
        const uint32_t function = load<uint32_t>(request + 8u);
        if (function == 0u)
            return;
        const int32_t state = load<int32_t>(request + 4u);
        int32_t event = 3;
        uint32_t value = 0u;
        const uint32_t user = load<uint32_t>(request + 0xcu);
        if (state == 6)
        {
            event = 0;
            value = load<uint32_t>(request + 0xa0u);
        }
        else if (state == 7)
        {
            event = 2;
            value = load<uint32_t>(request + 0xa8u);
        }
        else if (state >= 1 && state < 6)
        {
            event = 1;
            value = load<uint32_t>(request + 0xa8u);
        }
        ::ga2::call<void(int32_t, uint32_t, uint32_t, uint32_t)>(function, event, value, user, function);
    }

    // State 3: cancels, or (when the file system is not busy) reads the request's buffer range: +0xb4 (+0xa4 bytes) for a
    // compressed request, else +0xb0 (+0xa0 bytes).
    void startRead237(uint32_t request)
    {
        if (load<uint32_t>(request + 0xacu) != 0u)
        {
            const uint32_t handle = load<uint32_t>(request + 0x98u);
            store<uint32_t>(request + 4u, 7u);
            closeUnlisted237(handle);
            retire237();
            return;
        }
        if ((Common_NonNegativeMask2() & 2) != 0)
            return;
        uint32_t buffer = load<uint32_t>(request + 0xb4u);
        uint32_t size = 0u;
        if (buffer != 0u)
            size = load<uint32_t>(request + 0xa4u);
        else
        {
            size = load<uint32_t>(request + 0xa0u);
            buffer = load<uint32_t>(request + 0xb0u);
        }
        const uint32_t handle = load<uint32_t>(request + 0x98u);
        const uint32_t range = load<uint32_t>(request + 0x9cu);
        bool started = true;
        if (size != 0u)
        {
            (void)Sce_InvalidateDataCacheRange(sx237f(buffer), sx237f(buffer + size - 1u));
            started = AxlMsFileRead(sx237f(handle), sx237f(buffer), range, size, 1u) != 0;
        }
        if (started)
        {
            store<uint32_t>(request + 4u, 4u);
            return;
        }
        const uint32_t failed = load<uint32_t>(request + 0x98u);
        store<uint32_t>(request + 4u, 8u);
        closeUnlisted237(failed);
        retire237();
    }
}

// orig zettai 0x00108ae8, mugen-1 0x00108b48, mugen-2 0x00108b70, eigou-1 0x00108b48, eigou-2 0x00108b48; cluster C00155
// One step of the current file request. Its state (+4): 1 open the file (or take the handle of a name record), 2 have
// the name registered, 3 start the read, 4 wait for it and unpack, 5 finish; 6 done, 7 cancelled, 8 failed. A finished,
// cancelled or failed request moves to the finished list, and the request's function is told after every step but the
// ones that give up early. Frame 0x70: the found flag +0 (copy) and +8, the handle +4, the unpacked size +0xc, s0..fp
// +0x20..+0x60, ra +0x68. The listing's progress branches of state 4 cannot be reached (the flag they test is 0).
void Common_StepFileRequest_C00155()
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x20u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x60u, 30u);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t request = load<uint32_t>(kData_Ptr_FileStream_t237);
    if (request == 0u)
        return;
    switch (load<uint32_t>(request + 4u))
    {
    case 1u:
    {
        if ((Common_NonNegativeMask2() & 1) != 0)
            break;
        const uint32_t name = request + 0x10u;
        uint32_t handle = lookUpName237(name, sp + 8u);
        store<uint32_t>(sp, load<uint32_t>(sp + 8u));
        const bool found = load<uint32_t>(sp + 8u) != 0u;
        if (found)
            store<uint32_t>(sp + 4u, handle);
        else
        {
            handle = static_cast<uint32_t>(AxlMsFileOpen(gptr<const char>(name), 2, 1u, 0u));
            store<uint32_t>(sp + 4u, handle);
        }
        if (!found && handle == 0u)
        {
            if (load<uint32_t>(request + 0x94u) != 0u)
                break;
            store<uint32_t>(request + 4u, 8u);
            retire237();
        }
        else if (load<uint32_t>(sp) != 0u)
        {
            const uint32_t size = load<uint32_t>(request + 0xa0u);
            store<uint32_t>(request + 0x98u, load<uint32_t>(sp + 4u));
            store<uint32_t>(request + 4u, 3u);
            if (size == 0u)
                store<uint32_t>(request + 0xa0u, AxlMsFileGetSize(load<uint32_t>(sp + 4u)));
        }
        else
        {
            const uint32_t opened = load<uint32_t>(sp + 4u);
            store<uint32_t>(request + 4u, 2u);
            store<uint32_t>(request + 0x98u, opened);
        }
        break;
    }
    case 2u:
    {
        store<uint32_t>(sp + 4u, load<uint32_t>(request + 0x98u));
        const int32_t registered = Common_RegisterMsFileName_C00148(
            gptr<const char>(request + 0x10u), load<int32_t>(request + 0x90u), gptr<uint32_t>(sp + 4u));
        if (registered != 1)
        {
            if (registered == 0)
                break;
            if (load<uint32_t>(request + 0xacu) != 0u)
            {
                store<uint32_t>(request + 4u, 7u);
                retire237();
            }
            else if (load<uint32_t>(request + 0x94u) == 0u)
            {
                store<uint32_t>(request + 4u, 8u);
                retire237();
            }
            else
                store<uint32_t>(request + 4u, 1u);
            break;
        }
        if (load<uint32_t>(request + 0xacu) != 0u)
        {
            store<uint32_t>(request + 4u, 7u);
            closeUnlisted237(load<uint32_t>(sp + 4u));
            retire237();
            break;
        }
        const uint32_t handle = load<uint32_t>(sp + 4u);
        const uint32_t size = load<uint32_t>(request + 0xa0u);
        store<uint32_t>(request + 0x98u, handle);
        if (size == 0u)
            store<uint32_t>(request + 0xa0u, AxlMsFileGetSize(load<uint32_t>(sp + 4u)));
        store<uint32_t>(request + 4u, 3u);
        startRead237(request);
        break;
    }
    case 3u:
        startRead237(request);
        break;
    case 4u:
    {
        if ((AxlMsFileGetStatus(load<uint32_t>(request + 0x98u)) ^ 4u) == 0u)
        {
            // still reading: the progress is 0 divided by the compressed size, or 0 without one
            store<uint32_t>(request + 0xa8u, 0u);
            break;
        }
        if (load<uint32_t>(request + 0xacu) != 0u)
        {
            const uint32_t handle = load<uint32_t>(request + 0x98u);
            store<uint32_t>(request + 4u, 7u);
            closeUnlisted237(handle);
            retire237();
            break;
        }
        const uint32_t size = load<uint32_t>(request + 0xa0u);
        const int32_t packed = load<int32_t>(request + 0xa4u);
        store<uint32_t>(request + 4u, 6u);
        store<uint32_t>(request + 0xa8u, size);
        if (packed > 0)
        {
            const gptr<uint8_t> out(load<uint32_t>(request + 0xb0u));
            const gptr<const char> in(load<uint32_t>(request + 0xb4u));
            store<uint32_t>(sp + 0xcu, size);
            (void)Arz_Decompress(out, gptr<int32_t>(sp + 0xcu), in, packed);
            (void)C00024(gptr<void>(kData_Heap_Default_t237), gptr<void>(load<uint32_t>(request + 0xb4u)),
                         kData_Str_FileIoFile_t237, 0x623u);
            store<uint32_t>(request + 0xb4u, 0u);
        }
        closeUnlisted237(load<uint32_t>(request + 0x98u));
        retire237();
        break;
    }
    case 5u:
        store<uint32_t>(request + 4u, 6u);
        retire237();
        break;
    default:
        break;
    }
    notify237(request);
}
GA2_END_DISC_NS
