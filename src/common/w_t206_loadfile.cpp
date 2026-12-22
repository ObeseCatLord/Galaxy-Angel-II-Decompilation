// t206: reads the head of a file named with a device prefix, from the disc or through the file service. Descriptive
// names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxLoad206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void format206(uint32_t out, uint32_t format, uint32_t first, uint32_t second)
    {
        (void)Libc_sprintf_C05663(gptr<char>(out), gptr<const char>(format), sxLoad206(first), sxLoad206(second), 0u, 0u,
                                  0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x00247950, mugen-1 0x00261550, mugen-2 0x00249400, eigou-1 0x0026e2c8, eigou-2 0x002625c0; cluster C05117
// The path without a ':' gets the default device prefix. For "cdrom0" the rest is upper cased with '\' separators and
// gets ";1" (none when the path has a ';'), and the file's first sector is read to `dest` with its size stored to
// `size`; returns 0 when the drive status is 1 or the file is not found. Any other device: 8 bytes are read to `dest`
// through the file service; returns 0 when open, seek or read fails. Else 1. Frame 0x1c0: the path at +0, the device
// at +0x100, the disc file record at +0x140, the read mode at +0x170, s0..s5 at +0x180..+0x1a8, ra at +0x1b0.
int32_t Common_ReadFileHead_C05117(gptr<const char> path, uint32_t dest, gptr<uint32_t> size)
{
    ::ga2::GuestFrame frame(0x1c0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x1a0u, w114::kS4);
    w114::save(frame, 0x188u, w114::kS1);
    w114::save(frame, 0x198u, w114::kS3);
    w114::save(frame, 0x1a8u, w114::kS5);
    w114::save(frame, 0x180u, w114::kS0);
    w114::save(frame, 0x190u, w114::kS2);
    w114::save(frame, 0x1b0u, w114::kRa);

    const uint32_t device = sp + 0x100u;
    bool disc = false;
    const uint32_t colon = Libc_StrchrForward_C05633(path, ':').addr;
    if (colon == 0u)
    {
        const uint16_t tail = load<uint16_t>(kData_Str_LoadDevice_t206 + 4u);
        const uint32_t head = load<uint32_t>(kData_Str_LoadDevice_t206);
        store<uint16_t>(device + 4u, tail);
        store<uint32_t>(device, head);
        format206(sp, kData_Str_LoadFmtJoin_t206, device, path.addr);
    }
    else
    {
        const uint32_t length = colon - path.addr;
        (void)Libc_strncpy(gptr<char>(device), path, length);
        store<uint8_t>(device + length, 0u);
        const uint32_t rest = colon + 1u;
        if (Libc_strcmp(gptr<const char>(device), gptr<const char>(kData_Str_LoadCdrom_t206)) != 0)
        {
            format206(sp, kData_Str_LoadFmtJoin_t206, device, rest);
        }
        else
        {
            disc = true;
            const int32_t count = static_cast<int32_t>(Libc_strlen(gptr<const char>(rest)));
            for (int32_t i = 0; i < count; ++i)
            {
                const uint32_t at = rest + static_cast<uint32_t>(i);
                int32_t ch = load<int8_t>(at);
                if (ch == '/')
                {
                    store<uint8_t>(at, static_cast<uint8_t>('\\'));
                    ch = '\\';
                }
                const bool lower = (load<uint8_t>(kData_CtypeTable + static_cast<uint32_t>(ch)) & 2u) != 0u;
                store<uint8_t>(at, static_cast<uint8_t>(lower ? ch - 0x20 : ch));
            }
            const uint32_t version = Libc_StrchrForward_C05633(path, ';').addr != 0u ? kData_Str_LoadVersionNone_t206
                                                                                     : kData_Str_LoadVersion_t206;
            format206(sp, kData_Str_LoadFmtCd_t206, rest, version);
        }
    }

    if (disc)
    {
        if (sceCdStatus() == 1)
            return 0;
        if (Sce_CdSearchFileLayer0_C05206(gptr<void>(sp + 0x140u), gptr<const char>(sp)) == 0)
            return 0;
        const uint32_t bytes = load<uint32_t>(sp + 0x144u);
        const uint32_t lbn = load<uint32_t>(sp + 0x140u);
        store<uint32_t>(size.addr, bytes);
        store<uint8_t>(sp + 0x170u, 0u);
        store<uint8_t>(sp + 0x171u, 0u);
        store<uint8_t>(sp + 0x172u, 0u);
        (void)sceCdRead(lbn, 1u, dest, gptr<const void>(sp + 0x170u));
        (void)sceCdSync(0u);
        return 1;
    }
    const int32_t fd = sceOpen(gptr<const char>(sp), 1u, 0u, 0u, 0u, 0u, 0u, 0u);
    if (fd < 0)
        return 0;
    const uint64_t handle = static_cast<uint64_t>(static_cast<int64_t>(fd));
    if (sceLseek(handle, 0, 0) < 0 || sceRead(handle, gptr<void>(dest), 8) != 8)
    {
        (void)sceClose(handle);
        return 0;
    }
    (void)sceClose(handle);
    return 1;
}
GA2_END_DISC_NS
