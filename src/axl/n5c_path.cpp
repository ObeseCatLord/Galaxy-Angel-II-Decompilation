// Axl path normalisation for the disc device (N5, group C). Calls Libc_strcpy (native).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x002355b8, mugen-1 0x0024f018, mugen-2 0x00237068, eigou-1 0x0025bd18, eigou-2 0x00250088; cluster 4819
// Writes the device prefix string ("cdrom0:" in the program's rodata at kData_CdromPrefix) to dst, then the path src behind it with
// the "device:" part of src (up to and including a ':' that comes before any '/', '\\' or the end) dropped, every '/' turned into
// '\\', a '\\' inserted when src does not start with a slash, letters a-z upper-cased and ";1" appended unless the name already ends
// in ";1". Returns 1 on success, 0 when size (dst capacity) is below 9 or the result does not fit. The original copies the 8 prefix
// bytes (with the terminating zero) to its stack and strcpy's from there; here the strcpy source is the rodata string itself
// (same bytes: the object is 8 bytes, "cdrom0:" plus the zero).
uint32_t Axl_BuildDiscPath(gptr<char> dst, gptr<const char> src, int32_t size)
{
    uint32_t s0 = src.addr;
    int32_t a1 = *gptr<int8_t>(s0);
    if (a1 != 0x2f && a1 != 0x5c && a1 != 0)
    {
        if (a1 == 0x3a)
        {
            s0 += 1u;
        }
        else
        {
            uint32_t a0 = s0 + 1u;
            for (;;)
            {
                const int32_t v1 = *gptr<int8_t>(a0);
                if (v1 == 0x2f || v1 == 0x5c || v1 == 0)
                    break;
                if (v1 == 0x3a)
                {
                    s0 = a0 + 1u;
                    break;
                }
                a0 += 1u;
            }
        }
    }
    if (static_cast<uint32_t>(size) < 9u)
        return 0u;
    Libc_strcpy(dst, gptr<const char>(kData_CdromPrefix));
    int32_t t0 = 7;
    const int32_t first = *gptr<int8_t>(s0);
    if (first != 0x2f && first != 0x5c)
    {
        if (!(8 < size))
            return 0u;
        *gptr<int8_t>(dst.addr + 7u) = 0x5c;
        t0 = 8;
    }
    const int32_t t1 = size - t0;
    const uint32_t a3 = dst.addr + static_cast<uint32_t>(t0);
    int32_t a2 = 0;
    int32_t a0idx;
    for (;;)
    {
        if (!(a2 < t1))
        {
            a0idx = -1;
            break;
        }
        const int32_t c = *gptr<int8_t>(s0 + static_cast<uint32_t>(a2));
        const int32_t v1 = (c ^ 0x2f) != 0 ? c : 0x5c;
        *gptr<int8_t>(a3 + static_cast<uint32_t>(a2)) = static_cast<int8_t>(v1);
        if (v1 == 0)
        {
            a0idx = a2;
            break;
        }
        a2 += 1;
    }
    if (a0idx < 0)
        return 0u;
    int32_t v1 = t0;
    const int32_t end = v1 + a0idx;
    if (v1 < end)
    {
        for (;;)
        {
            const uint32_t a1p = dst.addr + static_cast<uint32_t>(v1);
            v1 += 1;
            const uint32_t b = *gptr<uint8_t>(a1p);
            if (b - 0x61u < 0x1au)
                *gptr<uint8_t>(a1p) = static_cast<uint8_t>(b - 0x20u);
            if (!(v1 < end))
                break;
        }
    }
    const uint32_t tail = dst.addr + static_cast<uint32_t>(end);
    if (*gptr<int8_t>(tail - 2u) == 0x3b)
    {
        if (*gptr<int8_t>(tail - 1u) == 0x31)
            return 1u;
    }
    if (!(end + 2 < size))
        return 0u;
    *gptr<int8_t>(tail) = 0x3b;
    *gptr<int8_t>(tail + 1u) = 0x31;
    *gptr<int8_t>(tail + 2u) = 0;
    return 1u;
}
GA2_END_DISC_NS
