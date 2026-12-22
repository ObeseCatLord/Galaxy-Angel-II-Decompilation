// t198: two routines of the multistream file streaming (names from the error strings: AxlMsFileAbortRead and
// AxlMsFileOpenLogicalFileInfo). A stream entry is 0xb8 bytes; the state block holds the array at +0x1a8 and the count at
// +0x1ac.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx198(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print198(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x0021a388, mugen-1 0x00233bb8, mugen-2 0x0021be38, eigou-1 0x002408b8, eigou-2 0x00234c28; cluster C04441
// AxlMsFileAbortRead: the entry of the handle (index = low 16 bits, entry word +0x84 = the handle, whole register). An
// unknown handle prints two messages and gives 0. In state 4 (+0x80) the stream voice is stopped, bit 0 of +0xa9 is set,
// the current tick is kept at +0xa0, the state becomes 3 and 1 is returned; else 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundAbortFileRead_C04441(uint64_t handle)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t state = kData_MsState_t162;
    const uint32_t index = static_cast<uint32_t>(handle) & 0xffffu;
    uint32_t entry = 0u;
    if (static_cast<int32_t>(index) < load<int32_t>(state + 0x1acu))
    {
        const uint32_t candidate = index * 0xb8u + load<uint32_t>(state + 0x1a8u);
        if (sx198(load<uint32_t>(candidate + 0x84u)) == handle)
            entry = candidate;
    }
    if (entry == 0u)
    {
        print198(kData_Str_ErrFmtMs_t162, sx198(kData_Str_MsAbortRead_t198));
        print198(kData_Str_NoHandle_t162, handle);
        return 0;
    }
    if (load<int32_t>(entry + 0x80u) != 4)
        return 0;
    (void)Game_SoundStopVoice_C04230(static_cast<int64_t>(load<int32_t>(state + 0x1b4u)));
    store<uint8_t>(entry + 0xa9u, static_cast<uint8_t>(load<uint8_t>(entry + 0xa9u) | 1u));
    const uint32_t now = Common_GetGlobalWord_2cdc60();
    store<uint32_t>(entry + 0xa0u, now);
    store<uint32_t>(entry + 0x80u, 3u);
    return 1;
}

// orig zettai 0x002189e0, mugen-1 0x00232210, mugen-2 0x0021a490, eigou-1 0x0023ef10, eigou-2 0x00233280; cluster C04421
// AxlMsFileOpenLogicalFileInfo: takes the first free entry (state word +0x80 = 0) and opens the request `info` (+0 flags,
// +4 sector or name, +0x84 and +0x88 two words) on the IOP: bit 0 of the flags clear sends command 0x1e with the sector,
// set sends it empty, builds the host path of the name at +4 and sends command 0x22. Returns the entry's handle word
// +0x84; no free entry prints two messages and gives 0. Frame 0x120: the path at +0, s0 +0x100, s1 +0x108, s2 +0x110,
// ra +0x118.
int32_t Game_SoundOpenLogicalFile_C04421(gptr<uint32_t> info)
{
    ::ga2::GuestFrame frame(0x120u);
    w114::save(frame, 0x108, w114::kS1);
    w114::save(frame, 0x100, w114::kS0);
    w114::save(frame, 0x110, w114::kS2);
    w114::save(frame, 0x118, w114::kRa);
    const uint32_t state = kData_MsState_t162;
    const uint32_t request = info.addr;
    const int32_t count = load<int32_t>(state + 0x1acu);
    uint32_t entry = 0u;
    if (count > 0)
    {
        uint32_t at = load<uint32_t>(state + 0x1a8u);
        for (int32_t i = 0; i < count; ++i, at += 0xb8u)
            if (load<uint32_t>(at + 0x80u) == 0u)
            {
                entry = at;
                break;
            }
    }
    if (entry == 0u)
    {
        print198(kData_Str_ErrFmtMs_t162, sx198(kData_Str_MsOpenLogical_t198));
        print198(kData_Str_MsOpenedMax_t198);
        return 0;
    }
    const uint32_t flags = load<uint32_t>(request);
    const uint32_t id = static_cast<uint32_t>(load<uint16_t>(entry + 0x84u)) | 0x10000000u;
    if ((flags & 1u) != 0u)
    {
        const uint32_t last = load<uint32_t>(request + 0x84u);
        const uint32_t second = load<uint32_t>(request + 0x88u);
        (void)Game_SoundCommand1E_C04247(id, 0u, second, 0u, last);
        (void)Axl_BuildHostPath_C04820(gptr<void>(frame.addr()), gptr<const char>(request + 4u), 0x100u);
        (void)C04249(id, gptr<const char>(frame.addr()));
        store<uint32_t>(entry + 0x88u, 0u);
        const uint32_t word = load<uint32_t>(request + 0x88u);
        store<uint32_t>(entry + 0x90u, 0u);
        store<uint32_t>(entry + 0x8cu, word);
    }
    else
    {
        const uint32_t first = load<uint32_t>(request + 4u);
        const uint32_t second = load<uint32_t>(request + 0x88u);
        const uint32_t last = load<uint32_t>(request + 0x84u);
        (void)Game_SoundCommand1E_C04247(id, first, second, 1u, last);
        store<uint32_t>(entry + 0x88u, load<uint32_t>(request + 4u));
        const uint32_t word = load<uint32_t>(request + 0x88u);
        store<uint32_t>(entry + 0x90u, 1u);
        store<uint32_t>(entry + 0x8cu, word);
    }
    store<uint32_t>(entry + 0x94u, 0u);
    store<uint32_t>(entry + 0x98u, 0u);
    store<uint32_t>(entry + 0x9cu, 0u);
    // the 16 byte name, two unaligned doubleword loads before the two stores
    const uint64_t low = load<uint64_t>(kData_Str_MsLogicalName_t198);
    const uint64_t high = load<uint64_t>(kData_Str_MsLogicalName_t198 + 8u);
    store<uint64_t>(entry, low);
    store<uint64_t>(entry + 8u, high);
    store<uint32_t>(entry + 0x80u, 3u);
    store<uint32_t>(entry + 0xacu, 0u);
    store<uint32_t>(entry + 0xb4u, 0u);
    return static_cast<int32_t>(load<uint32_t>(entry + 0x84u));
}
GA2_END_DISC_NS
