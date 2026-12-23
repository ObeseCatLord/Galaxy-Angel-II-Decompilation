// t219: read a whole file by name, from the disc or through the file RPC.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int32_t format219(uint32_t buffer, uint32_t format, uint32_t first, uint32_t second)
    {
        return Libc_sprintf_C05663(gptr<char>(buffer), gptr<const char>(format), w219::sx(first), w219::sx(second), 0u,
                                   0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x00247538, mugen-1 0x00261138, mugen-2 0x00248fe8, eigou-1 0x0026dea0, eigou-2 0x002621a8; cluster C05112
// descriptive name: reads the file `path` into `destination` and stores its size. A path without a device is on
// "host0"; a "cdrom0" path has its slashes turned to backslashes, its letters upper-cased (in place) and ";1" appended
// unless it has a version, and is read by sector (not while the drive's status is 1); any other device is opened,
// measured and read through the file RPC. Returns 1 when the whole file was read. Frame 0x1c0: the name at +0, the
// device at +0x100, the found file at +0x140, the read mode at +0x170.
int32_t Common_LoadWholeFile_C05112(gptr<char> path, gptr<void> destination, gptr<int32_t> size)
{
    ::ga2::GuestFrame frame(0x1c0u);
    w114::save(frame, 0x1a8u, w114::kS5);
    w114::save(frame, 0x188u, w114::kS1);
    w114::save(frame, 0x198u, w114::kS3);
    w114::save(frame, 0x1a0u, w114::kS4);
    w114::save(frame, 0x180u, w114::kS0);
    w114::save(frame, 0x190u, w114::kS2);
    w114::save(frame, 0x1b0u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t name = path.addr;
    const uint32_t colon = Libc_StrchrForward_C05633(gptr<const char>(name), 0x3a).addr;
    const uint32_t device = sp + 0x100u;
    bool disc = false;
    if (colon != 0u)
    {
        const uint32_t length = colon - name;
        (void)Libc_strncpy(gptr<char>(device), gptr<const char>(name), length);
        store<uint8_t>(device + length, 0u);
        const uint32_t rest = colon + 1u;
        if (Libc_strcmp(gptr<const char>(device), gptr<const char>(kData_Str_CdDevice_t219)) != 0)
        {
            (void)format219(sp, kData_Str_DevicePathFormat_t219, device, rest);
        }
        else
        {
            const int32_t count = static_cast<int32_t>(Libc_strlen(gptr<const char>(rest)));
            disc = true;
            for (int32_t index = 0; index < count;)
            {
                const uint32_t at = rest + static_cast<uint32_t>(index);
                ++index;
                uint8_t byte = load<uint8_t>(at);
                if (byte == 0x2fu)
                {
                    byte = 0x5cu;
                    store<uint8_t>(at, byte);
                }
                const int32_t letter = static_cast<int8_t>(byte);
                const uint8_t kind = load<uint8_t>(kData_CtypeTable + static_cast<uint32_t>(letter));
                store<uint8_t>(at, static_cast<uint8_t>((kind & 2u) != 0u ? letter - 0x20 : letter));
            }
            const bool versioned = Libc_StrchrForward_C05633(gptr<const char>(name), 0x3b).addr != 0u;
            const uint32_t suffix = versioned ? kData_Str_CdSuffixNone_t219 : kData_Str_CdSuffixVersion_t219;
            (void)format219(sp, kData_Str_CdPathFormat_t219, rest, suffix);
        }
    }
    else
    {
        const uint32_t host = kData_Str_HostDevice_t219;
        const uint16_t high = load<uint16_t>(host + 4u);
        const uint32_t low = load<uint32_t>(host);
        store<uint16_t>(sp + 0x104u, high);
        store<uint32_t>(device, low);
        (void)format219(sp, kData_Str_DevicePathFormat_t219, device, name);
    }

    if (disc)
    {
        if (sceCdStatus() == 1)
            return 0;
        const uint32_t file = sp + 0x140u;
        const int32_t found = Sce_CdSearchFileLayer0_C05206(gptr<void>(file), gptr<const char>(sp));
        const uint32_t bytes = load<uint32_t>(sp + 0x144u);
        if (found == 0)
            return 0;
        const uint32_t lbn = load<uint32_t>(file);
        const uint32_t mode = sp + 0x170u;
        store<uint32_t>(size.addr, bytes);
        store<uint8_t>(mode, 0u);
        store<uint8_t>(mode + 1u, 0u);
        store<uint8_t>(mode + 2u, 0u);
        (void)sceCdRead(lbn, (bytes >> 11) + 1u, destination.addr, gptr<const void>(mode));
        (void)sceCdSync(0u);
        return 1;
    }

    const int32_t file = sceOpen(gptr<const char>(sp), 1u, 0u, 0u, 0u, 0u, 0u, 0u);
    if (file < 0)
        return 0;
    const uint64_t handle = w219::sx(static_cast<uint32_t>(file));
    const int32_t end = sceLseek(handle, 0, 2);
    store<int32_t>(size.addr, end);
    bool read = false;
    if (end >= 0 && sceLseek(handle, 0, 0) >= 0)
    {
        const int32_t count = sceRead(handle, destination, static_cast<int64_t>(load<int32_t>(size.addr)));
        read = count == load<int32_t>(size.addr);
    }
    (void)sceClose(handle);
    return read ? 1 : 0;
}

GA2_END_DISC_NS
