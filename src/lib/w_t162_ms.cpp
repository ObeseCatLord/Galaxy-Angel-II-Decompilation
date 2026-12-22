// Wave t162, lib: two routines of the multistream SPU streaming state (zettai 0x7f6400).
#include "ga2gen.h"

#include "axl/w_t162_assert.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x219098, mugen-1 0x2328c8, mugen-2 0x21ab48, eigou-1 0x23f5c8, eigou-2 0x233938; cluster C04425
// descriptive name (the error names AxlMsFileIsReading): looks up the stream entry of the handle (index = low 16 bits, entry
// word +0x84 = the handle). Unknown handle: two messages, 0. Entry state +0x80 == 4: 1. State 3: reads the stream info and,
// when bit 0 of the byte +0xa9 is set, returns 1 once the global word is at least the word +0xa0 plus 2. Else 0.
int32_t Game_SoundIsFileReading_C04425(uint64_t handle)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t state = kData_MsState_t162;
    const uint32_t index = static_cast<uint32_t>(handle) & 0xffffu;
    uint32_t entry = 0u;
    if (static_cast<int32_t>(index) < at<int32_t>(state + 0x1acu))
    {
        const uint32_t candidate = index * 0xb8u + at<uint32_t>(state + 0x1a8u);
        if (w162::sx(at<uint32_t>(candidate + 0x84u)) == handle)
            entry = candidate;
    }
    if (entry == 0u)
    {
        w162::print(kData_Str_ErrFmtMs_t162, w162::sx(kData_Str_MsIsReading_t162));
        w162::print(kData_Str_NoHandle_t162, handle);
        return 0;
    }
    const int32_t mode = at<int32_t>(entry + 0x80u);
    if (mode == 4)
        return 1;
    if (mode != 3)
        return 0;
    Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(at<int32_t>(state + 0x1b4u)), gptr<void>(frame.addr()));
    if ((at<uint8_t>(entry + 0xa9u) & 1u) == 0u)
        return 0;
    const uint32_t start = at<uint32_t>(entry + 0xa0u); // delay slot of the call
    const uint32_t now = Common_GetGlobalWord_2cdc60();
    return now >= start + 2u ? 1 : 0;
}

// orig zettai 0x21acf8, mugen-1 0x234528, mugen-2 0x21c7a8, eigou-1 0x241228, eigou-2 0x235598; cluster C04455
// descriptive name (the messages): takes a free SPU channel (bit of the 64 bit mask +8, below the count +0x14) and reserves
// size + 0x40 bytes of the buffer. Records the start (+0x24 + 4 * channel) and size (+0xe4 + 4 * channel), writes the start
// to *addressOut and the channel to *channelOut, returns 1. No buffer room or no free channel: two messages, 0. The words of
// the cluster after the `jr ra` are a second entry that nothing references.
int32_t Common_AllocSpuChannel_C04455(int32_t size, gptr<int32_t> channelOut, gptr<uint32_t> addressOut)
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t state = kData_MsState_t162;
    const uint32_t bytes = static_cast<uint32_t>(size);
    const uint32_t used = at<uint32_t>(state + 0x20u);
    const uint32_t need = used + bytes + 0x40u;
    const uint32_t limit = at<uint32_t>(state + 0x18u) + at<uint32_t>(state + 0x1cu);
    if (limit < need)
    {
        w162::print(kData_Str_Error_t162);
        w162::print(kData_Str_NoSpuBuffer_t162);
        return 0;
    }
    const int32_t count = at<int32_t>(state + 0x14u);
    if (count > 0)
    {
        const uint64_t mask = at<uint64_t>(state + 8u);
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t shift = static_cast<uint32_t>(i) & 63u; // dsrlv / dsllv use six bits
            if (((mask >> shift) & 1u) != 0u)
                continue;
            const uint32_t offset = static_cast<uint32_t>(i) << 2;
            at<uint32_t>(state + 0x24u + offset) = used;
            at<uint32_t>(state + 0xe4u + offset) = bytes;
            at<uint64_t>(state + 8u) = mask | (uint64_t{1} << shift);
            at<uint32_t>(addressOut.addr) = at<uint32_t>(state + 0x20u);
            at<uint32_t>(state + 0x20u) = at<uint32_t>(state + 0x20u) + bytes + 0x40u;
            at<int32_t>(channelOut.addr) = i;
            return 1;
        }
    }
    w162::print(kData_Str_Error_t162);
    w162::print(kData_Str_NoSpuChannel_t162);
    return 0;
}
GA2_END_DISC_NS
