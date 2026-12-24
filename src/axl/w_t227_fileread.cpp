// t227: the read request of an open multistream file.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t227.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx227r(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    void print227(uint32_t format, uint64_t a1)
    {
        (void)Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
    // The first line of every message: the function name.
    void header227() { print227(kData_Str_FileReadHeader_t227, static_cast<uint64_t>(sx227r(kData_Str_FileReadFunction_t227))); }
}

// orig zettai 0x00218e30, mugen-1 0x00232660, mugen-2 0x0021a8e0, eigou-1 0x0023f360, eigou-2 0x002336d0; cluster C04424
// Reads from the open file of `handle` (record index in the low half, the record's id must equal the whole register):
// refused with a message when the handle is unknown, the file is reading (state 4) or not open (state not 3), or the
// buffer is not aligned to 64. With another read pending, a non-zero `wait` refuses with that record, zero waits for it.
// Then the stream of the record gets the range (C04250) and the read command 0x7E goes to the stream slot (an assertion
// when it fails); the record becomes reading and pending, the time is kept at +0x1e8, and a zero `wait` waits for the
// read. Returns 1, else 0. Frame 0x50: s0..s7 +0..0x38, ra +0x40.
int32_t AxlMsFileRead(uint64_t handle, uint64_t buffer, uint32_t range0, uint32_t range1, uint64_t wait)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0u; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t system = kData_Obj_MsSystem_t227;
    const uint32_t index = static_cast<uint32_t>(handle & 0xffffu);
    uint32_t record = 0u;
    if (static_cast<int64_t>(index) < sx227r(load<uint32_t>(system + 0x1acu)))
    {
        const uint32_t candidate = load<uint32_t>(system + 0x1a8u) + index * 0xb8u;
        if (static_cast<uint64_t>(sx227r(load<uint32_t>(candidate + 0x84u))) == handle)
            record = candidate;
    }
    if (record == 0u)
    {
        header227();
        print227(kData_Str_FileReadBadHandle_t227, handle);
        return 0;
    }
    const uint32_t state = load<uint32_t>(record + 0x80u);
    if (state == 4u)
    {
        header227();
        print227(kData_Str_FileReadBusy_t227, handle);
        return 0;
    }
    if (state != 3u)
    {
        header227();
        print227(kData_Str_FileReadNotOpen_t227, handle);
        return 0;
    }
    if ((buffer & 0x3fu) != 0u)
    {
        header227();
        print227(kData_Str_FileReadUnaligned_t227, 0u);
        return 0;
    }
    if (static_cast<int32_t>(load<uint32_t>(system + 0x1d0u)) >= 0)
    {
        if (wait != 0u)
        {
            header227();
            const uint32_t pending = load<uint32_t>(system + 0x1d0u);
            const uint32_t records = load<uint32_t>(system + 0x1a8u);
            print227(kData_Str_FileReadPending_t227, static_cast<uint64_t>(sx227r(records + pending * 0xb8u)));
            return 0;
        }
        Game_WaitPendingStreamEntry_C04419();
    }
    const uint32_t stream = index | 0x10000000u;
    (void)Game_SoundCommand29_C04250(stream, range0, range1);
    const int64_t result = Game_SoundStreamWithParameter_C04353(0x7eu, sx227r(load<uint32_t>(system + 0x1b4u)), stream,
                                                                 buffer);
    if (result != sx227r(load<uint32_t>(system + 0x1b4u)))
        trap::assertionFailed({kData_Str_FileReadAssertFormat_t227, kData_Str_FileReadAssertFile_t227, 0x6d8u,
                               kData_Str_FileReadFunction_t227, kData_Str_FileReadAssertExpression_t227},
                              kAddr_AxlMsFileRead + 0x1fcu);
    store<uint32_t>(record + 0xacu, range1);
    store<uint32_t>(record + 0x80u, 4u);
    const uint32_t timer = Axl_GetStateMember98OrNull().addr;
    store<uint32_t>(system + 0x1d0u, index);
    if (timer != 0u)
        store<uint64_t>(system + 0x1e8u, Timer_ReadTicks(gptr<void>(timer)));
    if (wait == 0u)
        Game_WaitPendingStreamEntry_C04419();
    return 1;
}
GA2_END_DISC_NS
