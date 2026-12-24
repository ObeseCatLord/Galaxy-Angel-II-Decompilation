#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t201.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sx267(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void format267(uint32_t dst, uint32_t fmt, uint32_t a, uint32_t b)
    {
        (void)Libc_sprintf_C05663(gptr<char>(dst), gptr<const char>(fmt), sx267(a), sx267(b),
                                  0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x1277b8, mugen-1 0x1279c0, mugen-2 0x127850, eigou-1 0x127b08, eigou-2 0x1279c0; cluster C00684
// common/bgmmgr.cpp: format the two names, resolve the source, and request the stream.
// The file string at +0, formats at +0x18/+0x28 and allocation name at +0x38
// are adjacent in each disc's bgmmgr data.
int32_t Common_RequestBgmStream_C00684(gptr<void> self, gptr<const char> first, gptr<const char> second)
{
    ::ga2::GuestFrame frame(0x160u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x110u + 8u * i, 16u + i);
    w114::save(frame, 0x150u, 30u);
    w114::save(frame, 0x158u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t name = sp + 0x10u, source = sp + 0x90u;
    const uint32_t file = kData_Str_BgmFile_t201;
    format267(name, file + 0x18u, second.addr, first.addr);
    format267(source, file + 0x28u, second.addr, first.addr);

    uint32_t count = 0u, offset = 0u;
    if (Common_GetPathEntryInfo(gptr<const char>(source), gptr<uint32_t>(sp)) != 0u &&
        load<uint32_t>(sp + 0xcu) == 0u)
    {
        (void)Libc_strcpy(gptr<char>(source), gptr<const char>(load<uint32_t>(sp)));
        count = load<uint32_t>(sp + 4u);
        offset = load<uint32_t>(sp + 8u);
    }
    else
        (void)Common_C00626();

    const int32_t size = Common_GetNamedEntrySize(gptr<const char>(name));
    if (size > 0)
    {
        const gptr<void> heap(kData_Obj_Heap_t201);
        const gptr<void> data = C00023(heap, static_cast<uint32_t>(size), 0x10u,
                                      gptr<const char>(file + 0x38u), gptr<const char>(file), 0xa1u);
        (void)Common_ReadNamedEntry(gptr<const char>(name), gptr<uint8_t>(data.addr), size);
        const int32_t result = Axl_MsRequestLoad_C04449(self, gptr<const void>(data.addr),
            static_cast<uint32_t>(size), gptr<const char>(source), sx267(count), sx267(offset), 0u);
        (void)C00024(heap, data, sx267(file), 0xb0u);
        return result != 0 ? 1 : 0;
    }

    uint32_t start = 0u, length = 0u;
    if (Common_GetPathEntryInfo(gptr<const char>(name), gptr<uint32_t>(sp)) != 0u &&
        load<uint32_t>(sp + 0xcu) == 0u)
    {
        (void)Libc_strcpy(gptr<char>(name), gptr<const char>(load<uint32_t>(sp)));
        start = load<uint32_t>(sp + 4u);
        length = load<uint32_t>(sp + 8u);
    }
    const int32_t result = Axl_MsRequestRange_C04448(self, gptr<const char>(name), sx267(start),
        sx267(length), gptr<const char>(source), sx267(count), sx267(offset), 0u);
    return result != 0 ? 1 : 0;
}
GA2_END_DISC_NS
