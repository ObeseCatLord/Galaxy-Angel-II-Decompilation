// orig zettai 0x2470c8, mugen-1 0x260cc8, mugen-2 0x248b78, eigou-1 0x26da08, eigou-2 0x261d38; cluster C05109
// Opens a file for streaming. A path of the form "disc device:name" is turned into the disc's own form (backslashes,
// upper case, a version suffix) and streamed with the CD stream calls; anything else is opened as a plain file.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t208_support.h"
#include "ga2/data_addr.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    void formatC05109(uint32_t to, uint32_t format, uint32_t first, uint32_t second)
    {
        (void)Libc_sprintf_C05663(gptr<char>(to), gptr<const char>(format), w208::sx(first), w208::sx(second), 0u, 0u, 0u,
                                  0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// The stream object: +0 0 for a disc stream and 1 for a file, +4 the length, +8 the disc file record (+0xc its size),
// +0x2c the IOP buffer, +0x30 the file descriptor. eigou-1 takes the IOP buffer from a program word when that is set.
// Returns 1, or 0 when the drive is busy (status 1), the name is not found or the file cannot be opened or sought.
// Frame 0x180: the path to use +0, the device name +0x100, the CD stream mode +0x140, s0..s4 +0x150, ra +0x178.
int32_t Common_OpenStreamFile_C05109(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x180u);
    w208::saveRegisters(frame, 5u, 0x178u, 0x150u);
    const uint32_t sp = frame.addr();
    const uint32_t stream = self.addr;
    w208::sw(kData_CdStreamError_t208, 0u);
    const uint32_t colon = Libc_StrchrForward_C05633(path, 0x3a).addr;
    const uint32_t device = sp + 0x100u;
    if (colon != 0u)
    {
        const uint32_t length = colon - path.addr;
        (void)Libc_strncpy(gptr<char>(device), path, length);
        ::ga2::store<uint8_t>(device + length, 0u);
        const int32_t differs = Libc_strcmp(gptr<const char>(device), gptr<const char>(kData_StrDeviceCd_t208));
        const uint32_t name = colon + 1u;
        if (differs == 0)
        {
            const int32_t size = static_cast<int32_t>(Libc_strlen(gptr<const char>(name)));
            w208::sw(stream, 0u);
            for (int32_t i = 0; i < size; ++i)
            {
                const uint32_t at = name + static_cast<uint32_t>(i);
                const int8_t raw = ::ga2::load<int8_t>(at);
                uint32_t byte = ::ga2::load<uint8_t>(at);
                if (raw == 0x2f)
                {
                    ::ga2::store<uint8_t>(at, 0x5cu);
                    byte = 0x5cu;
                }
                const int32_t value = static_cast<int8_t>(byte);
                const bool lower = (::ga2::load<uint8_t>(kData_CtypeTable + static_cast<uint32_t>(value)) & 2u) != 0u;
                ::ga2::store<uint8_t>(at, static_cast<uint8_t>(lower ? value - 0x20 : value));
            }
            const uint32_t version = Libc_StrchrForward_C05633(path, 0x3b).addr;
            formatC05109(sp, kData_FmtDisc_t208, name,
                         version != 0u ? kData_StrSuffixVersion_t208 : kData_StrSuffixNoVersion_t208);
        }
        else
        {
            w208::sw(stream, 1u);
            formatC05109(sp, kData_FmtDevice_t208, device, name);
        }
    }
    else
    {
        w208::sw(stream, 1u);
        const uint32_t head = w208::lw(kData_StrDefaultDevice_t208);
        const uint16_t tail = ::ga2::load<uint16_t>(kData_StrDefaultDevice_t208 + 4u);
        w208::sw(device, head);
        ::ga2::store<uint16_t>(device + 4u, tail);
        formatC05109(sp, kData_FmtDevice_t208, device, path.addr);
    }
    if (w208::lw(stream) == 0u)
    {
        if (sceCdStatus() == 1)
            return 0;
#if GA2_DISC_IS(EIGOU_1)
        uint32_t buffer = w208::lw(kData_CdStreamRing_t208);
        if (buffer == 0u)
            buffer = sceSifAllocIopHeap_C05928(0x28100u);
#else
        const uint32_t buffer = sceSifAllocIopHeap_C05928(0x28010u);
#endif
        w208::sw(stream + 0x2cu, buffer);
        (void)sceCdStInit(0x50u, 5u, ((buffer + 0xfu) >> 4u) << 4u);
        if (Sce_CdSearchFileLayer0_C05206(w208::ptr(stream + 8u), gptr<const char>(sp)) == 0)
            return 0;
        const uint32_t size = w208::lw(stream + 0xcu);
        ::ga2::store<uint8_t>(sp + 0x140u, 0u);
        w208::sw(stream + 4u, size);
        ::ga2::store<uint8_t>(sp + 0x141u, 0u);
        const uint32_t sector = w208::lw(stream + 8u);
        ::ga2::store<uint8_t>(sp + 0x142u, 0u);
        (void)sceCdStStart(sector, sp + 0x140u);
        return 1;
    }
    // the open call is variadic: its mode and further arguments are what the registers hold here
    const int32_t fd = sceOpen(gptr<const char>(sp), 1u, w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u),
                               w114::reg(10u), w114::reg(11u));
    w208::sw(stream + 0x30u, static_cast<uint32_t>(fd));
    if (fd < 0)
        return 0;
    const int32_t length = sceLseek(static_cast<uint64_t>(static_cast<int64_t>(fd)), 0, 2);
    w208::sw(stream + 4u, static_cast<uint32_t>(length));
    if (length >= 0 && sceLseek(w208::sx(w208::lw(stream + 0x30u)), 0, 0) >= 0)
        return 1;
    (void)sceClose(w208::sx(w208::lw(stream + 0x30u)));
    return 0;
}
GA2_END_DISC_NS
