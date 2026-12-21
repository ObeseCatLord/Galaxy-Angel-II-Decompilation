// t144, sdk: ReleaseTimerAlarm (C06027), the release counterpart of SetTimerAlarm (C06025, src/sdk/w_t131_sce.cpp), and _request_end
// (C05867).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t144.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x27abd8, mugen-1 0x2967d8, mugen-2 0x27c698, eigou-1 0x2a3558, eigou-2 0x297858; cluster C06027
// SDK symbol database name ReleaseTimerAlarm. `id` (the whole register) is a record handle: the record is the 16 byte entry at
// (low word >> 8) << 4 (32-bit shift results), valid when the id is not negative (bit 63) and its low byte equals the low byte of
// the record's word +4 (the counter). DIntr runs first (its result, non-zero when interrupts were enabled, decides the EIntr at the
// end). Invalid: 0x80008002. Valid: FreeTimerCounter(the record's word +4, sign-extended), the record is pushed on the free list
// word kData_Word_836500_t144 (+0 = the old head), its word +4 is cleared and the result is 0. The frame is 0x40 bytes (s0 at 0,
// s1 at 0x10, s2 at 0x20, ra at 0x30); the callees run below it.
int32_t ReleaseTimerAlarm(int64_t id)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t record = (static_cast<uint32_t>(id) >> 8) << 4; // srl / sll: s1
    const int32_t wasEnabled = DIntr();
    if (id < 0 || ((static_cast<uint64_t>(id) ^ static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(record + 4u)))) & 0xffu) != 0u)
    {
        if (wasEnabled != 0)
            (void)EIntr();
        return static_cast<int32_t>(0x80008002u);
    }
    (void)FreeTimerCounter(static_cast<int64_t>(at<int32_t>(record + 4u)));
    const uint32_t head = at<uint32_t>(kData_Word_836500_t144);
    at<uint32_t>(kData_Word_836500_t144) = record;
    at<uint32_t>(record) = head;
    at<uint32_t>(record + 4u) = 0u;
    if (wasEnabled != 0)
        (void)EIntr();
    return 0;
}

// orig zettai 0x272da8, mugen-1 0x28e9a8, mugen-2 0x274868, eigou-1 0x29b728, eigou-2 0x28fa28; cluster C05867
// SDK symbol database name _request_end. `self` (a0) is a request record: the status word at +0x20, the request block at +0x1c.
// With the status 0x8000000A (compared as the sign-extended register) and a callback in the block (+0x1c), the callback is called
// with the block's argument (+0x20) under the block's gp (+0x18); the block pointer is read again afterwards. With 0x80000009 the
// block gets the record's words +0x24 and +0x28 (to its +0x24 and +0x14); any other status skips both. Then, when the block's
// word +8 (the semaphore id) is not negative, iSignalSema(id); C05864 releases the object the block's word +0 names and that word is
// cleared. The original's frame is 0x40 bytes (s0 at 0, s1 at 0x10, s2 at 0x20, ra at 0x30); s0 holds the caller's gp meanwhile.
void _request_end(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t record = self.addr;
    const int64_t status = static_cast<int64_t>(at<int32_t>(record + 0x20u));
    uint32_t block = at<uint32_t>(record + 0x1Cu);
    if (status == static_cast<int64_t>(static_cast<int32_t>(0x8000000Au)))
    {
        const uint32_t callback = at<uint32_t>(block + 0x1Cu);
        if (callback != 0u)
        {
            const uint32_t callbackGp = at<uint32_t>(block + 0x18u);
            const int32_t argument = at<int32_t>(block + 0x20u);
            {
                ::ga2::GpScope gp(callbackGp);
                ::ga2::call<void(int32_t)>(callback, argument);
            }
            block = at<uint32_t>(record + 0x1Cu);
        }
    }
    else if (status == static_cast<int64_t>(static_cast<int32_t>(0x80000009u)))
    {
        at<uint32_t>(block + 0x24u) = at<uint32_t>(record + 0x24u);
        at<uint32_t>(block + 0x14u) = at<uint32_t>(record + 0x28u);
    }
    const int32_t semaphore = at<int32_t>(block + 8u);
    if (semaphore >= 0)
        (void)iSignalSema(static_cast<uint64_t>(static_cast<int64_t>(semaphore)));
    Sce_ClearWord18AndBit0At10(gptr<void>(at<uint32_t>(block)));
    at<uint32_t>(block) = 0u;
}
GA2_END_DISC_NS
