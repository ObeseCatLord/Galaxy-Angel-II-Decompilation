// t201: AxlMsFileOpen (multistream/axl_ms.c; the name comes from the assertion strings of the program).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t201.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxm201(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void say201(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
    void error201(uint32_t message)
    {
        say201(kData_Str_AxlMsErrHead_t201, sxm201(kData_Str_AxlMsOpenName_t201));
        say201(message);
    }
}

// orig zettai 0x002185b0, mugen-1 0x00231de0, mugen-2 0x0021a060, eigou-1 0x0023eae0, eigou-2 0x00232e50; cluster C04420
// AxlMsFileOpen(path, mode, noWait, unchecked): takes a free stream entry (0xb8 bytes, state word +0x80 = 0), builds the
// path (mode 1 disc, else host; 2 = the default mode), and starts the stream. A file that is still opening is refused
// when noWait is set and completed otherwise. Returns the entry's handle (+0x84) or 0. Frame 0x230: path at +0, stream
// ids at +0x100 and +0x1c0, stream information at +0x120 and +0x170.
int32_t AxlMsFileOpen(gptr<const char> path, int64_t mode, uint64_t noWait, uint64_t unchecked)
{
    ::ga2::GuestFrame frame(0x230u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x1e0u, w114::kS0);
    w114::save(frame, 0x1f0u, w114::kS2);
    w114::save(frame, 0x1f8u, w114::kS3);
    w114::save(frame, 0x208u, w114::kS5);
    w114::save(frame, 0x210u, 22u);
    w114::save(frame, 0x218u, 23u);
    w114::save(frame, 0x1e8u, w114::kS1);
    w114::save(frame, 0x200u, w114::kS4);
    w114::save(frame, 0x220u, 30u);
    w114::save(frame, 0x228u, w114::kRa);

    const uint32_t state = kData_State_AxlMs_t201;
    const uint32_t current = state + 0x1ccu;
    if (load<int32_t>(current) >= 0)
    {
        if (noWait != 0u)
        {
            say201(kData_Str_AxlMsErrHead_t201, sxm201(kData_Str_AxlMsOpenName_t201));
            const uint32_t index = load<uint32_t>(current);
            const uint32_t entries = load<uint32_t>(state + 0x1a8u);
            say201(kData_Str_AxlMsOpenBusy_t201, sxm201(entries + index * 0xb8u));
            return 0;
        }
        do
        {
            (void)Game_C04835();
            const int32_t index = load<int32_t>(current);
            if (index < 0)
                break;
            const uint32_t entry = load<uint32_t>(state + 0x1a8u) + static_cast<uint32_t>(index) * 0xb8u;
            const uint8_t done = Common_CopyWords6(gptr<void>(sp + 0x100u));
            if (done == load<uint8_t>(entry + 0xa8u))
            {
                (void)Game_StartStreamRequest_C04418(gptr<const void>(sp + 0x100u));
                store<uint32_t>(current, 0xffffffffu);
            }
        } while (load<int32_t>(current) >= 0);
    }

    uint32_t entry = 0u;
    {
        const int32_t count = load<int32_t>(state + 0x1acu);
        if (count > 0)
        {
            uint32_t candidate = load<uint32_t>(state + 0x1a8u);
            for (int32_t i = 0; i < count; ++i, candidate += 0xb8u)
                if (load<uint32_t>(candidate + 0x80u) == 0u)
                {
                    entry = candidate;
                    break;
                }
        }
    }
    if (entry == 0u)
    {
        error201(kData_Str_AxlMsNoSlot_t201);
        return 0;
    }
    if (mode == 2)
        mode = load<int32_t>(state + 0x1b0u);
    const uint32_t built = mode == 1 ? Axl_BuildDiscPath(gptr<char>(sp), path, 0x100)
                                     : Axl_BuildHostPath_C04820(gptr<void>(sp), path, 0x100u);
    if (built == 0u)
    {
        error201(kData_Str_AxlMsBadPath_t201);
        return 0;
    }
    if (unchecked == 0u)
    {
        (void)Game_SoundGetStreamInfo_C04258(load<int32_t>(state + 0x1b4u), gptr<void>(sp + 0x120u));
        if ((load<uint32_t>(sp + 0x124u) & 0x00ff00ffu) != 0u)
        {
            error201(kData_Str_AxlMsCdBusy_t201);
            return 0;
        }
    }
    store<uint32_t>(entry + 0xa4u, static_cast<uint32_t>(mode));
    store<uint8_t>(entry + 0xa9u, 0u);
    (void)Libc_strncpy(gptr<char>(entry), path, 0x80u);
    store<uint8_t>(entry + 0x7fu, 0u);
    const uint16_t slot = load<uint16_t>(entry + 0x84u);
    store<uint32_t>(entry + 0x80u, 2u);
    store<uint32_t>(current, slot);
    store<uint32_t>(entry + 0xb4u, 0u);
    store<uint32_t>(entry + 0xacu, 0u);
    const gptr<void> timer = Axl_GetStateMember98OrNull();
    if (timer.addr != 0u)
        store<uint64_t>(state + 0x1e0u, Timer_ReadTicks(timer));
    if (noWait != 0u)
    {
        store<uint8_t>(entry + 0xa8u, static_cast<uint8_t>(Game_SoundCommand1D_C04246(gptr<const char>(sp))));
        return load<int32_t>(entry + 0x84u);
    }

    for (;;)
    {
        (void)Game_SoundGetStreamInfo_C04258(load<int32_t>(state + 0x1b4u), gptr<void>(sp + 0x170u));
        if ((load<uint32_t>(sp + 0x174u) & 0x00ff00ffu) != 0u)
        {
            if (unchecked == 0u)
                break;
            (void)Game_C04835();
            (void)Game_SoundResetStep_C04262();
            (void)Game_SoundFlushIOPCommand_C04241(0u);
            continue;
        }
        store<uint8_t>(entry + 0xa8u, static_cast<uint8_t>(Game_SoundCommand1D_C04246(gptr<const char>(sp))));
        const uint32_t handle = Axl_GetGlobalWord_2cdc5c();
        (void)Game_SoundCommand9_C04231(static_cast<int32_t>(handle), 0u);
        const int32_t flushed = Game_SoundFlushIOPCommand_C04241(0u);
        const uint8_t done = Common_CopyWords6(gptr<void>(sp + 0x1c0u));
        if (done == load<uint8_t>(entry + 0xa8u))
        {
            if (Game_StartStreamRequest_C04418(gptr<const void>(sp + 0x1c0u)) != 0)
            {
                store<uint32_t>(current, 0xffffffffu);
                return load<int32_t>(entry + 0x84u);
            }
            say201(kData_Str_AxlMsStartFail_t201, sxm201(entry));
        }
        else
        {
            say201(kData_Str_AxlMsAssertHead_t201, sxm201(kData_Str_AxlMsAssertFile_t201), 0x4ffu,
                   sxm201(kData_Str_AxlMsOpenName_t201), sxm201(kData_Str_AxlMsAssertExpr_t201));
            const uint8_t stored = load<uint8_t>(entry + 0xa8u);
            say201(kData_Str_AxlMsMismatch_t201, done, stored, static_cast<uint64_t>(static_cast<int64_t>(flushed)));
            say201(kData_Str_AxlMsAssertTail_t201);
            trap::breakAt(kAddr_AxlMsFileOpen + 0x3acu);
        }
        if (unchecked == 0u)
            break;
        (void)Game_C04835();
    }

    store<uint32_t>(entry + 0x80u, 0u);
    store<uint32_t>(current, 0xffffffffu);
    const uint32_t handle = load<uint32_t>(entry + 0x84u);
    uint32_t serial = handle >> 16;
    serial = serial != 0xffffu ? serial + 1u : 1u;
    store<uint32_t>(entry + 0x84u, (serial << 16) | (handle & 0xffffu));
    return 0;
}
GA2_END_DISC_NS
