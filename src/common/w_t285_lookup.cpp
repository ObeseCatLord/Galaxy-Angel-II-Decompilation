// File size lookup through the named, cached, path and memory-stick entries.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    constexpr uint32_t msEnabled285[] = {0x2b64d8u, 0x2d29d8u, 0x2b7fd8u, 0x2e0a58u, 0x2d3a58u};
}

// orig zettai 0x1085f0, mugen-1 0x108650, mugen-2 0x108678, eigou-1 0x108650, eigou-2 0x108650; cluster C00153
// Return the first positive stored size, or open the normalized path on the memory stick.
int32_t C00153(gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x830u);
    w114::save(frame, 0x810u, w114::kS0);
    w114::save(frame, 0x818u, w114::kS1);
    w114::save(frame, 0x820u, w114::kRa);
    const auto normalized = frame.ptr<char>(0x10u);
    (void)Sjis_NormalizePath(normalized, path, 0x400);
    const gptr<const char> name(normalized.addr);
    if (Sjis_EndsWithPathSeparator(name) != 0u)
        return -1;
    int32_t size = Common_GetNamedEntrySize(name);
    if (size > 0)
        return size;
    size = Common_FcacheGetSize(name);
    if (size > 0)
        return size;
    if (Common_GetPathEntryInfo(name, frame.ptr<uint32_t>(8u)) != 0u)
        return load<int32_t>(frame.addr() + 8u);
    if (load<uint32_t>(msEnabled285[GA2_DISC]) == 0u)
        return -1;

    const auto msName = frame.ptr<char>(0x410u);
    (void)Sjis_NormalizePath(msName, name, 0x400);
    if (Sjis_EndsWithPathSeparator(gptr<const char>(msName.addr)) != 0u)
        return -1;
    Common_WaitFileRequests_C00167();
    const int32_t handle = Common_FindOrOpenMsFile_C00147(gptr<const char>(msName.addr), 0, gptr<uint32_t>(0u));
    if (handle == 0)
        return -1;
    const uint32_t bytes = AxlMsFileGetSize(static_cast<uint32_t>(handle));
    for (uint32_t i = 0; i < 16u; ++i)
        if (load<uint32_t>(kData_Table_MsNames_t237 + 0x84u*i + 0x80u) == static_cast<uint32_t>(handle))
            return static_cast<int32_t>(bytes);
    (void)AxlMsFileClose(static_cast<uint32_t>(handle));
    return static_cast<int32_t>(bytes);
}
GA2_END_DISC_NS
