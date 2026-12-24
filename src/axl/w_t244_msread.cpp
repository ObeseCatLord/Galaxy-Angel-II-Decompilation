// t244: read a range of a multistream file.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t244.h"
#include "ga2/data_addr_wave_t205.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t word244(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print244(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }
}

// orig zettai 0x002195e8, mugen-1 0x00232e18, mugen-2 0x0021b098, eigou-1 0x0023fb18, eigou-2 0x00233e88; cluster C04427
// Open the path, read into self+0x94 and close the handle. A zero count reads the whole file; otherwise
// the low words of offset and count specify the range. The read result is not tested.
int32_t Axl_MsReadRequest_C04427(gptr<void> self, gptr<const char> path, uint64_t offset, uint64_t count)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0u; i < 7u; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x38u, w114::kRa);

    if (count != 0u && word244(load<uint32_t>(self.addr + 0x98u)) < count)
        return 0;

    const uint32_t handle = static_cast<uint32_t>(AxlMsFileOpen(path, 2, 0u, 1u));
    if (handle == 0u)
    {
        print244(kData_Str_MsGetInfoHandle_t205);
        print244(kData_Str_MsOpenFailed_t205, word244(path.addr));
        return 0;
    }

    const uint32_t state = kData_State_AxlMs_t205;
    const uint32_t index = handle & 0xffffu;
    uint32_t entry = 0u;
    if (static_cast<int32_t>(index) < load<int32_t>(state + 0x1acu))
    {
        const uint32_t candidate = load<uint32_t>(state + 0x1a8u) + index * 0xb8u;
        if (load<uint32_t>(candidate + 0x84u) == handle)
            entry = candidate;
    }
    uint32_t size = 0u;
    if (entry == 0u)
    {
        print244(kData_Str_MsErrorHead_t205, word244(kData_Str_MsFileGetSizeName_fp));
        print244(kData_Str_MsNoHandle_t205, word244(handle));
    }
    else if (load<uint32_t>(entry + 0x80u) - 3u < 2u)
        size = load<uint32_t>(entry + 0x8cu);

    if (count == 0u)
    {
        if (word244(load<uint32_t>(self.addr + 0x98u)) < word244(size))
        {
            (void)AxlMsFileClose(word244(handle));
            return 0;
        }
        (void)AxlMsFileRead(word244(handle), word244(load<uint32_t>(self.addr + 0x94u)), 0u, size, 0u);
    }
    else
    {
        const uint32_t end = static_cast<uint32_t>(offset + count);
        if (word244(size) < word244(end))
        {
            print244(kData_Str_MsGetInfoHandle_t205);
            print244(kData_MsReadRangeMessage_t244, word244(path.addr), word244(end), word244(size));
            (void)AxlMsFileClose(word244(handle));
            return 0;
        }
        (void)AxlMsFileRead(word244(handle), word244(load<uint32_t>(self.addr + 0x94u)),
                            static_cast<uint32_t>(offset), static_cast<uint32_t>(count), 0u);
    }
    (void)AxlMsFileClose(word244(handle));
    return 1;
}
GA2_END_DISC_NS
