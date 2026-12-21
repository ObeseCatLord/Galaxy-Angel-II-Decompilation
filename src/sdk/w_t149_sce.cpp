// Wave t149, sdk: iReleaseTimerAlarm (C06028, SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t149.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0027ac80, mugen-1 0x00296880, mugen-2 0x0027c740, eigou-1 0x002a3600, eigou-2 0x00297900; cluster C06028
// iReleaseTimerAlarm (SDK symbol database name): the id (a0, whole register) selects the 16 byte alarm entry (low word >> 8) << 4,
// whose word +4 is the counter id (sign extended) and must agree with the id in the low byte; a negative id (the whole register) or
// another byte gives 0x80008002. Otherwise the counter is released with iFreeTimerCounter; a non-zero result is returned. On
// success the entry's word +0 gets the list head word (kData_Word_C06028_Head_t149), the entry becomes the head, its word +4 is
// cleared and 0 is returned.
int32_t iReleaseTimerAlarm(int64_t id)
{
    const uint32_t entry = (static_cast<uint32_t>(id) >> 8) << 4;
    if (id < 0)
        return static_cast<int32_t>(0x80008002u);
    const gptr<void> object(entry);
    if (((static_cast<uint32_t>(id) ^ field<uint32_t>(object, 4)) & 0xffu) != 0u)
        return static_cast<int32_t>(0x80008002u);
    const int32_t result = iFreeTimerCounter(static_cast<int64_t>(static_cast<int32_t>(field<uint32_t>(object, 4))));
    if (result != 0)
        return result;
    const uint32_t head = at<uint32_t>(kData_Word_C06028_Head_t149);
    at<uint32_t>(kData_Word_C06028_Head_t149) = object.addr;
    field<uint32_t>(object, 0) = head;
    field<uint32_t>(object, 4) = 0u;
    return 0;
}
GA2_END_DISC_NS
