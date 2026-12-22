// t205: the stream file open/read pair and the multistream file information getter.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t205.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxs205(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void say205(uint32_t format, uint64_t a1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x002473f0, mugen-1 0x00260ff0, mugen-2 0x00248ea0, eigou-1 0x0026dd58, eigou-2 0x00262060; cluster C05111
// Opens the stream file at `path` and seeks to `offset`. A "device:name" path whose device is the CD stream device
// returns 0; another device sets self+0 and is kept, a path without one gets the default device (6 bytes). The
// descriptor goes to self+0x30 and `mode` to self+4. Returns 1, or 0 on failure. The registers the original leaves as
// sceOpen's variable arguments are passed as zero. Frame 0x180: full path +0, device +0x100, s0..s6 +0x140..+0x170.
int32_t Sce_StreamFileOpen_C05111(gptr<void> self, gptr<const char> path, int32_t offset, uint32_t mode)
{
    ::ga2::GuestFrame frame(0x180u);
    w114::save(frame, 0x140u, w114::kS0);
    w114::save(frame, 0x160u, w114::kS4);
    w114::save(frame, 0x148u, w114::kS1);
    w114::save(frame, 0x150u, w114::kS2);
    w114::save(frame, 0x158u, w114::kS3);
    w114::save(frame, 0x168u, w114::kS5);
    w114::save(frame, 0x170u, 22u);
    w114::save(frame, 0x178u, w114::kRa);
    const uint32_t sp = frame.addr(), device = sp + 0x100u, object = self.addr;
    store<uint32_t>(kData_Word_CdStreamError_t205, 0u);
    const uint32_t colon = Libc_StrchrForward_C05633(path, ':').addr;
    if (colon != 0u)
    {
        const uint32_t length = colon - path.addr;
        (void)Libc_strncpy(gptr<char>(device), path, length);
        store<uint8_t>(device + length, 0u);
        if (Libc_strcmp(gptr<const char>(device), gptr<const char>(kData_Str_StreamCdDevice_t205)) == 0)
            return 0;
        store<uint32_t>(object, 1u);
        (void)Libc_sprintf_C05663(gptr<char>(sp), gptr<const char>(kData_Str_StreamPathFormat_t205), sxs205(device),
                                  sxs205(colon + 1u), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    else
    {
        store<uint32_t>(object, 1u);
        const uint16_t high = load<uint16_t>(kData_Str_StreamDefaultDevice_t205 + 4u);
        const uint32_t low = load<uint32_t>(kData_Str_StreamDefaultDevice_t205);
        store<uint16_t>(sp + 0x104u, high);
        store<uint32_t>(device, low);
        (void)Libc_sprintf_C05663(gptr<char>(sp), gptr<const char>(kData_Str_StreamPathFormat_t205), sxs205(device),
                                  sxs205(path.addr), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    const int32_t fd = sceOpen(gptr<const char>(sp), 1u, 0u, 0u, 0u, 0u, 0u, 0u);
    store<uint32_t>(object + 0x30u, static_cast<uint32_t>(fd));
    if (fd < 0)
        return 0;
    store<uint32_t>(object + 4u, mode);
    (void)sceLseek(sxs205(static_cast<uint32_t>(fd)), offset, 0);
    return 1;
}

// orig zettai 0x002478d0, mugen-1 0x002614d0, mugen-2 0x00249380, eigou-1 0x0026e248, eigou-2 0x00262540; cluster C05116
// Reads from the stream: from the CD stream (self+0 zero: size / 2048 sectors, mode 1 only when `mode` is 1; returns
// the bytes read, or -1 on error) or from the file descriptor at self+0x30 (sceRead's result). Frame 0x10.
int32_t Sce_StreamFileRead_C05116(gptr<void> self, gptr<void> buffer, int64_t size, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (load<uint32_t>(self.addr) == 0u)
    {
        const int32_t sectors = static_cast<int32_t>(static_cast<uint32_t>(size)) >> 11;
        const int32_t got = sceCdStRead(static_cast<uint64_t>(static_cast<int64_t>(sectors)), buffer.addr,
                                        mode == 1u ? 1u : 0u, gptr<uint32_t>(kData_Word_CdStreamError_t205));
        if (got < 0)
            return -1;
        if (load<uint32_t>(kData_Word_CdStreamError_t205) != 0u)
            return -1;
        return static_cast<int32_t>(static_cast<uint32_t>(got) << 11);
    }
    return sceRead(sxs205(load<uint32_t>(self.addr + 0x30u)), buffer, size);
}

// orig zettai 0x002197d8, mugen-1 0x00233008, mugen-2 0x0021b288, eigou-1 0x0023fd08, eigou-2 0x00234078; cluster C04428
// Opens `path` and fills the multistream request record `out` from the opened entry: +0 whether it is a disc request
// (stream flag +0x1b0), the file name or the two information words, +0x8c and +0x90 the caller's count and offset
// (without an offset: 0 and the file's size word). Returns 1, or 0 with a message. A handle that names no entry is
// reported and its information is read through a null pointer. Frame 0x40.
int32_t Axl_MsMakeRequest_C04428(gptr<void> out, gptr<const char> path, uint32_t count, uint64_t offset)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t record = out.addr;
    const uint32_t handle = static_cast<uint32_t>(AxlMsFileOpen(path, 2, 0u, 1u));
    uint32_t failure = kData_Str_MsOpenFailed_t205;
    if (handle != 0u)
    {
        const uint32_t state = kData_State_AxlMs_t205;
        const uint32_t slot = handle & 0xffffu;
        uint32_t entry = 0u;
        if (static_cast<int32_t>(slot) < static_cast<int32_t>(load<uint32_t>(state + 0x1acu)))
        {
            const uint32_t candidate = slot * 0xb8u + load<uint32_t>(state + 0x1a8u);
            if (load<uint32_t>(candidate + 0x84u) == handle)
                entry = candidate;
        }
        uint32_t information = 0u;
        if (entry != 0u)
        {
            if (load<uint32_t>(entry + 0x80u) - 3u < 2u)
                information = entry + 0x88u;
        }
        else
        {
            (void)Libc_printf(gptr<const char>(kData_Str_MsErrorHead_t205), sxs205(kData_Str_MsGetInfoName_t205), 0u, 0u,
                              0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            say205(kData_Str_MsNoHandle_t205, sxs205(handle));
        }
        bool filled = true;
        if (load<uint32_t>(state + 0x1b0u) != 0u)
        {
            store<uint32_t>(record, 0u);
            store<uint32_t>(record + 4u, load<uint32_t>(information));
            store<uint32_t>(record + 0x84u, 0u);
        }
        else
        {
            store<uint32_t>(record, 1u);
            if (Libc_strlen(path) < 0x80u)
            {
                (void)Libc_strcpy(gptr<char>(record + 4u), path);
                store<uint32_t>(record + 0x84u, 0u);
            }
            else
            {
                say205(kData_Str_MsGetInfoHandle_t205);
                failure = kData_Str_MsLongName_t205;
                filled = false;
            }
        }
        if (filled)
        {
            store<uint32_t>(record + 0x88u, load<uint32_t>(information + 4u));
            if (offset == 0u)
            {
                store<uint32_t>(record + 0x8cu, 0u);
                store<uint32_t>(record + 0x90u, load<uint32_t>(information + 4u));
            }
            else
            {
                store<uint32_t>(record + 0x90u, static_cast<uint32_t>(offset));
                store<uint32_t>(record + 0x8cu, count);
            }
            (void)AxlMsFileClose(sxs205(handle));
            return 1;
        }
    }
    else
    {
        say205(kData_Str_MsGetInfoHandle_t205);
    }
    say205(failure, sxs205(path.addr));
    if (handle != 0u)
        (void)AxlMsFileClose(sxs205(handle));
    return 0;
}
GA2_END_DISC_NS
