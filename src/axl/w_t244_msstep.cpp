// t244: advance a multistream request through its open, read and information states.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t244.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t wordStep244(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    int32_t printStep244(uint32_t format, uint64_t a1)
    {
        return Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                           0.0f, 0.0f);
    }

    // Return the information address of the entry, or report the invalid handle. The first
    // lookup uses the last printf result as its load base on the invalid-handle path.
    uint32_t infoStep244(uint32_t handle, bool first)
    {
        const uint32_t state = kData_State_AxlMs_t205;
        const uint32_t index = handle & 0xffffu;
        if (static_cast<int32_t>(index) < load<int32_t>(state + 0x1acu))
        {
            const uint32_t entry = load<uint32_t>(state + 0x1a8u) + index * 0xb8u;
            if (load<uint32_t>(entry + 0x84u) == handle)
                return load<uint32_t>(entry + 0x80u) - 3u < 2u ? entry + 0x88u : 0u;
        }
        (void)printStep244(kData_Str_MsErrorHead_t205, wordStep244(kData_Str_MsFileGetInfoName_fp));
        const int32_t printed = printStep244(kData_Str_MsNoHandle_t205, wordStep244(handle));
        return first ? static_cast<uint32_t>(printed) : 0u;
    }
}

// orig zettai 0x00219190, mugen-1 0x002329c0, mugen-2 0x0021ac40, eigou-1 0x0023f6c0, eigou-2 0x00233a30; cluster C04426
// The table at kData_MsStepTable_t244 dispatches states 0..7. The result is also
// written to the request record at +0x9c as 1 (in progress), 2 (done) or 3 (failed).
uint32_t Axl_MsStepRequest_C04426(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0u; i < 5u; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x28u, w114::kRa);

    const uint32_t obj = self.addr;
    uint32_t result = load<uint32_t>(obj + 4u);
    const uint32_t out = load<uint32_t>(obj + 0x10u);
    const uint32_t state = kData_State_AxlMs_t205;
    const bool canOpen = load<int32_t>(state + 0x1ccu) < 0;
    const bool readPending = load<int32_t>(state + 0x1d0u) >= 0;
    uint32_t target = 0x40cu;
    if (result < 8u)
        target = load<uint32_t>(kData_MsStepTable_t244 + result * 4u) - kAddr_Axl_MsStepRequest_C04426;

    switch (target)
    {
    case 0x78u:
        if (canOpen)
        {
            const uint32_t handle = static_cast<uint32_t>(
                AxlMsFileOpen(gptr<const char>(obj + 0x14u), static_cast<int32_t>(load<uint32_t>(obj + 8u)), 1u, 0u));
            store<uint32_t>(obj + 0xcu, handle);
            if (handle != 0u)
                store<uint32_t>(obj + 4u, 1u);
            result = load<uint32_t>(obj + 4u);
        }
        break;

    case 0xb0u:
    {
        const uint32_t handle = load<uint32_t>(obj + 0xcu);
        const uint32_t status = AxlMsFileGetStatus(handle);
        if (status == 2u)
        {
            if (load<uint32_t>(obj + 0x98u) == 0u)
            {
                const uint32_t info = infoStep244(handle, true);
                store<uint32_t>(obj + 0x94u, 0u);
                store<uint32_t>(obj + 0x98u, load<uint32_t>(info + 4u));
            }
            if (wordStep244(load<uint32_t>(out + 0x98u)) < wordStep244(load<uint32_t>(obj + 0x98u)))
            {
                (void)printStep244(kData_Str_MsGetInfoHandle_t205, 0u);
                (void)printStep244(kData_MsStepOpenMessage_t244, wordStep244(obj + 0x14u));
                store<uint32_t>(obj + 4u, 7u);
                result = 7u;
                break;
            }
            store<uint32_t>(obj + 4u, 2u);
            result = 2u;
        }
        else
        {
            if (status == 3u)
            {
                (void)AxlMsFileClose(wordStep244(handle));
                store<uint32_t>(obj + 0xcu, 0u);
                result = (load<uint32_t>(obj) & 1u) != 0u ? 0u : 7u;
                store<uint32_t>(obj + 4u, result);
            }
            break;
        }
    }
        [[fallthrough]];

    case 0x1f8u:
        if (!readPending)
        {
            const uint32_t handle = load<uint32_t>(obj + 0xcu);
            const uint32_t buffer = load<uint32_t>(out + 0x94u);
            const uint32_t offset = load<uint32_t>(obj + 0x94u);
            const uint32_t size = load<uint32_t>(obj + 0x98u);
            if (AxlMsFileRead(wordStep244(handle), wordStep244(buffer), offset, size, 1u) != 0)
            {
                store<uint32_t>(obj + 4u, 3u);
                result = 3u;
                break;
            }
        }
        result = load<uint32_t>(obj + 4u);
        break;

    case 0x230u:
    {
        const uint32_t handle = load<uint32_t>(obj + 0xcu);
        if (AxlMsFileGetStatus(handle) == 4u)
        {
            result = load<uint32_t>(obj + 4u);
            break;
        }
        (void)AxlMsFileClose(wordStep244(handle));
        store<uint32_t>(obj + 0xcu, 0u);
        store<uint32_t>(obj + 4u, 4u);
        result = 4u;
    }
        [[fallthrough]];

    case 0x254u:
        if (canOpen)
        {
            const uint32_t handle = static_cast<uint32_t>(
                AxlMsFileOpen(gptr<const char>(obj + 0x9cu), static_cast<int32_t>(load<uint32_t>(obj + 8u)), 1u, 0u));
            store<uint32_t>(obj + 0xcu, handle);
            if (handle != 0u)
            {
                store<uint32_t>(obj + 4u, 5u);
                result = 5u;
                break;
            }
        }
        result = load<uint32_t>(obj + 4u);
        break;

    case 0x290u:
    {
        const uint32_t handle = load<uint32_t>(obj + 0xcu);
        const uint32_t status = AxlMsFileGetStatus(handle);
        if (status == 2u)
        {
            const uint32_t info = infoStep244(handle, false);
            if (load<uint32_t>(obj + 8u) == 0u)
            {
                store<uint32_t>(out, 1u);
                (void)Libc_strcpy(gptr<char>(out + 4u), gptr<const char>(obj + 0x9cu));
            }
            else
            {
                store<uint32_t>(out, 0u);
                store<uint32_t>(out + 4u, load<uint32_t>(info));
            }
            store<uint32_t>(out + 0x84u, 0u);
            store<uint32_t>(out + 0x88u, load<uint32_t>(info + 4u));
            const uint32_t size = load<uint32_t>(obj + 0x120u);
            if (size == 0u)
            {
                store<uint32_t>(out + 0x8cu, 0u);
                store<uint32_t>(out + 0x90u, load<uint32_t>(info + 4u));
            }
            else
            {
                store<uint32_t>(out + 0x8cu, load<uint32_t>(obj + 0x11cu));
                store<uint32_t>(out + 0x90u, size);
            }
            (void)AxlMsFileClose(wordStep244(handle));
            store<uint32_t>(obj + 4u, 6u);
            result = 6u;
        }
        else if (status == 3u)
        {
            (void)AxlMsFileClose(wordStep244(handle));
            store<uint32_t>(obj + 0xcu, 0u);
            result = (load<uint32_t>(obj) & 1u) != 0u ? 4u : 7u;
            store<uint32_t>(obj + 4u, result);
        }
        else
            result = load<uint32_t>(obj + 4u);
        break;
    }

    default:
        break;
    }
    store<uint32_t>(out + 0x9cu, result == 6u ? 2u : result == 7u ? 3u : 1u);
    return result;
}
GA2_END_DISC_NS
