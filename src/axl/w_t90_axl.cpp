// Wave t90, axl area: C04454, the completion of a pending sound stream entry. Name is descriptive (no symbol).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0021ab98, mugen-1 0x002343c8, mugen-2 0x0021c648, eigou-1 0x002410c8, eigou-2 0x00235438; cluster C04454
// descriptive name: with the signed pending index at kData_State_7f6400_t90 + 0x1d0 not negative, the stream information of the
// stream number at +0x1b4 (Game_SoundGetStreamInfo_C04258 into a 0x80 byte frame record) is fetched; when its byte +0x11 is 0 the
// entry (0xb8 bytes, from the array pointer at +0x1a8, at that index) gets: the elapsed time of the state block's timer
// (Axl_GetStateMember98OrNull; skipped when there is none) = Timer_ConvertTicksFolded(ticks - the doubleword at +0x1e8, clock bits
// of Axl_GetLow2BitsOfIndirectWord) as a float in its word +0xb4; then in every case its word +0x80 = 3 and the pending index = -1.
// UNVERIFIED: C04258 leaves the record's +0x11 stale for a stream number out of range (the original reads whatever is on its stack).
void Axl_CompletePendingStreamEntry_C04454()
{
    constexpr uint32_t kBase = kData_State_7f6400_t90;
    const int32_t pending = at<int32_t>(kBase + 0x1D0u);
    if (pending < 0)
        return;
    ::ga2::GuestFrame frame(0x80u);
    (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(at<int32_t>(kBase + 0x1B4u)), gptr<void>(frame.addr()));
    if (field<uint8_t>(gptr<void>(frame.addr()), 0x11) != 0u)
        return;
    const int32_t index = at<int32_t>(kBase + 0x1D0u);
    const uint32_t entry = at<uint32_t>(kBase + 0x1A8u) + static_cast<uint32_t>(index) * 0xB8u;
    const gptr<void> timer = Axl_GetStateMember98OrNull();
    if (timer.addr != 0u)
    {
        const uint64_t ticks = Timer_ReadTicks(timer);
        const uint64_t elapsed = ticks - at<uint64_t>(kBase + 0x1E8u);
        const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(timer);
        field<float>(gptr<void>(entry), 0xB4) = Timer_ConvertTicksFolded(elapsed, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(mode))));
    }
    field<uint32_t>(gptr<void>(entry), 0x80) = 3u;
    at<int32_t>(kBase + 0x1D0u) = -1;
}
GA2_END_DISC_NS
