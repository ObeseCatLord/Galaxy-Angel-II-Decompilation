// t129, common: C00390 (the per-entry callbacks of a list of registered records) and C04405 (the counted allocation hook).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t129.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1162e0, mugen-1 0x1163a8, mugen-2 0x116360, eigou-1 0x1163a8, eigou-2 0x1163a8; cluster C00390
// Descriptive name. Sets the word at +0x14 to 1 and stores the second argument (the low word) at +0x34, then walks the array of
// record pointers between the words at +4 and +8 (the end is re-read after every callback): a record whose word +0x18 is not zero
// is called with (self, record +4, 2, record +8, record +0x1c, record +0x20) through ga2::call (jalr; the result is ignored).
// a0 passes on unchanged, so it is a u64. Frame 0x20: s0 at 0, s1 at 8, ra at 0x10.
void Common_CallEntryCallbacks_C00390(uint64_t self, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const gptr<void> object(static_cast<uint32_t>(self));
    field<uint32_t>(object, 0x14u) = 1u;
    uint32_t cursor = field<uint32_t>(object, 4u);
    uint32_t end = field<uint32_t>(object, 8u);
    field<uint32_t>(object, 0x34u) = value;
    if (cursor == end)
        return;
    for (;;)
    {
        const gptr<void> record(at<uint32_t>(cursor));
        const uint32_t callback = field<uint32_t>(record, 0x18u);
        cursor += 4u;
        if (callback != 0u)
        {
            const uint64_t a1 = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(record, 4u)));
            const uint64_t a3 = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(record, 8u)));
            const uint64_t t0 = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(record, 0x1cu)));
            const uint64_t t1 = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(record, 0x20u)));
            ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(callback, self, a1, 2u, a3, t0, t1);
        }
        end = field<uint32_t>(object, 8u);
        if (cursor == end)
            break;
    }
}

// orig zettai 0x2173e0, mugen-1 0x230c10, mugen-2 0x218e90, eigou-1 0x23d910, eigou-2 0x231c80; cluster C04405
// Descriptive name. Increments the counter word (kData_Word_Counter_2ce410_t129), then calls the hook function pointer that sits
// 8 bytes before it with the two arguments unchanged (jalr, ga2::call; whole registers), or, when the hook is null, tail-calls
// Libc_Memalign(a0, a1) after the frame is released (the original's jump). Returns the callee's v0 (the memalign result is
// the sign-extended address). Frame 0x10: ra at 0 (stored before the counter is touched; the tail call leaves it in dead stack).
uint64_t Common_CountedAllocate_C04405(uint64_t a0, uint64_t a1)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
        at<uint32_t>(kData_Word_Counter_2ce410_t129) = at<uint32_t>(kData_Word_Counter_2ce410_t129) + 1u;
        const uint32_t hook = at<uint32_t>(kData_Ptr_Hook_2ce408_t129);
        if (hook != 0u)
            return ::ga2::call<uint64_t(uint64_t, uint64_t)>(hook, a0, a1);
    }
    const gptr<void> block = Libc_Memalign(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(block.addr)));
}
GA2_END_DISC_NS
