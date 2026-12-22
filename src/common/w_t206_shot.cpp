// t206: saves a region of video memory to a 24-bit BMP file on the host. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxShot206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    int16_t half206(uint32_t value) { return static_cast<int16_t>(static_cast<uint16_t>(value)); }

    void sayShot206(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u,
                    uint64_t t1 = 0u, uint64_t t2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, t1, t2, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }

    // A 5 bit channel widened to 8 bits.
    uint8_t wide206(uint32_t c) { return static_cast<uint8_t>((c << 3) | (c >> 2)); }
}

// orig zettai 0x002288d8, mugen-1 0x00242330, mugen-2 0x0022a388, eigou-1 0x0024f030, eigou-2 0x002433a0; cluster C04656
// Reads the width x height region at sbp (pixel format psm: 2 and 10 are 16 bit, 0 and 1 are read as 24 bit) into the
// work buffer, builds a BMP header and the pixels behind it and writes the file named after a running number. Returns 0
// for another format, a work buffer smaller than needed or a failed image store, else 1 (also when the file cannot be
// opened). Frame 0x1d0: the store image packet at +0, the name at +0x70, sbp at +0x170, buffer at +0x174, the file size
// at +0x178, s0..s7 at +0x180..+0x1b8, fp at +0x1c0, ra at +0x1c8.
int32_t Game_SaveScreenShot_C04656(uint32_t sbp, uint32_t width, uint32_t height, uint64_t psm, uint32_t buffer,
                                   uint64_t bufferSize)
{
    ::ga2::GuestFrame frame(0x1d0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x1c0u, 30u);
    w114::save(frame, 0x1a8u, w114::kS5);
    w114::save(frame, 0x1b8u, 23u);
    w114::save(frame, 0x180u, w114::kS0);
    w114::save(frame, 0x188u, w114::kS1);
    w114::save(frame, 0x190u, w114::kS2);
    w114::save(frame, 0x198u, w114::kS3);
    w114::save(frame, 0x1a0u, w114::kS4);
    w114::save(frame, 0x1b0u, 22u);
    w114::save(frame, 0x1c8u, w114::kRa);
    store<uint32_t>(sp + 0x170u, sbp);
    store<uint32_t>(sp + 0x174u, buffer);

    const bool half = psm == 2u || psm == 10u;
    if (!half && psm >= 2u)
        return 0;
    const uint32_t kind = half ? static_cast<uint32_t>(psm) : 1u;
    const uint32_t pixels = width * height;
    const uint32_t imageBytes = half ? pixels << 1 : pixels * 3u;
    const uint32_t rowWords = (width * 3u + 3u) >> 2;
    const uint32_t need = (((imageBytes + 0x3fu) >> 6) + ((((rowWords * height) << 2) + 0x75u) >> 6)) << 6;
    if (bufferSize < sxShot206(need))
        return 0;
    const uint32_t out = buffer + (((imageBytes + 0x3fu) >> 6) << 6);

    (void)sceGsSyncPath(0u);
    (void)sceGsSetDefStoreImage(gptr<void>(sp), half206(sbp), static_cast<int16_t>(static_cast<int32_t>(width << 10) >> 16),
                                half206(kind), 0, 0, half206(width), half206(height));
    (void)FlushCache(0u);
    if (sceGsExecStoreImage(sp, load<uint32_t>(sp + 0x174u)) != 0)
    {
        sayShot206(kData_Str_ShotWarnFmt_t206, sxShot206(kData_Str_ShotExecFailedA_t206));
        sayShot206(kData_Str_ShotExecFailedB_t206);
        return 0;
    }
    (void)sceGsSyncPath(0u);
    (void)FlushCache(0u);
    (void)Libc_memset(gptr<void>(out), 0, 0x36u);

    const uint32_t dataBytes = (rowWords * height) << 2;
    const uint32_t fileBytes = dataBytes + 0x36u;
    store<uint32_t>(sp + 0x178u, fileBytes);
    const auto put = [out](uint32_t offset, uint32_t value) {
        store<uint16_t>(out + offset, static_cast<uint16_t>(value));
    };
    put(0x00u, 0x4d42u);
    put(0x04u, fileBytes >> 16);
    put(0x02u, load<uint32_t>(sp + 0x178u));
    put(0x0au, 0x36u);
    put(0x0cu, 0u);
    put(0x0eu, 0x28u);
    put(0x10u, 0u);
    put(0x14u, width >> 16);
    put(0x12u, width);
    put(0x18u, height >> 16);
    put(0x16u, height);
    put(0x1cu, 0x18u);
    put(0x1au, 1u);
    put(0x20u, 0u);
    put(0x1eu, 0u);
    put(0x24u, dataBytes >> 16);
    put(0x22u, dataBytes);

    uint32_t at = 0x36u;
    int32_t row = static_cast<int32_t>(height - 1u);
    if (kind == 10u || kind == 2u)
    {
        const uint32_t rowBytes = width * 3u;
        const uint32_t pad = (((rowBytes + 3u) >> 2) << 2) - rowBytes;
        uint32_t index = static_cast<uint32_t>(row) * width;
        for (; row >= 0; --row)
        {
            uint32_t source = load<uint32_t>(sp + 0x174u) + (index << 1);
            if (static_cast<int32_t>(width) > 0)
            {
                uint32_t left = width;
                do
                {
                    const uint32_t first = load<uint16_t>(source);
                    store<uint8_t>(out + at, wide206((first >> 10) & 0x1fu));
                    const uint32_t second = load<uint16_t>(source);
                    store<uint8_t>(out + at + 1u, wide206((second >> 5) & 0x1fu));
                    const uint32_t third = load<uint8_t>(source);
                    source += 2u;
                    store<uint8_t>(out + at + 2u, wide206(third & 0x1fu));
                    at += 3u;
                } while (--left != 0u);
            }
            at += pad;
            index -= width;
        }
    }
    else
    {
        for (; row >= 0; --row)
        {
            uint32_t source = load<uint32_t>(sp + 0x174u) + (width * static_cast<uint32_t>(row)) * 3u;
            if (width != 0u)
            {
                uint32_t done = 0u;
                do
                {
                    store<uint8_t>(out + at, load<uint8_t>(source + 2u));
                    store<uint8_t>(out + at + 1u, load<uint8_t>(source + 1u));
                    store<uint8_t>(out + at + 2u, load<uint8_t>(source));
                    at += 3u;
                    ++done;
                    source += 3u;
                } while (done < width);
            }
        }
    }

    const uint32_t name = sp + 0x70u;
    const uint32_t number = load<uint32_t>(kData_Word_ShotCounter_t206);
    store<uint32_t>(kData_Word_ShotCounter_t206, number + 1u);
    (void)Libc_sprintf_C05663(gptr<char>(name), gptr<const char>(kData_Str_ShotNameFmt_t206),
                              sxShot206(kData_Str_ShotPrefix_t206), sxShot206(number), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    sayShot206(kData_Str_ShotInfo_t206, sxShot206(name), sxShot206(load<uint32_t>(sp + 0x170u)), sxShot206(width),
               sxShot206(height), psm, sxShot206(load<uint32_t>(sp + 0x178u)));
    const int32_t fd = sceOpen(gptr<const char>(name), 0x602u, 0u, 0u, 0u, 0u, 0u, 0u);
    if (fd == -1)
    {
        sayShot206(kData_Str_ShotWarnFmt_t206, sxShot206(kData_Str_ShotOpenFailed_t206));
        sayShot206(kData_Str_ShotOpenPath_t206, sxShot206(name));
    }
    else
    {
        const uint64_t handle = static_cast<uint64_t>(static_cast<int64_t>(fd));
        (void)FlushCache(0u);
        (void)sceWrite(handle, gptr<const void>(out), static_cast<int32_t>(load<uint32_t>(sp + 0x178u)));
        (void)sceClose(handle);
    }
    sayShot206(kData_Str_ShotDone_t206);
    return 1;
}
GA2_END_DISC_NS
