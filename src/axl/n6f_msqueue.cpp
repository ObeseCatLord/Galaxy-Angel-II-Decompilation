// Axl multistream queue setup (N6, fast-path natives, group F): the queue control block and its free list of entries, and
// the audio init that calls it. The recompiled original runs the declined call.
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // C04919 for an alignment word `align` that is not zero (its predicate: align == 0 is the original's divide trap).
    void queueInitBody(gptr<void> q, uint32_t buffer, uint32_t size, uint32_t count, uint32_t align, uint32_t shift)
    {
        const uint32_t a = align; // the original uses (align ? align : 4), and align is nonzero here
        const uint32_t t3 = (a + 0xbu) / a;
        field<uint32_t>(q, 0x0) = buffer;
        field<uint32_t>(q, 0x4) = 0;
        field<uint32_t>(q, 0x8) = count;
        field<uint32_t>(q, 0xc) = size;
        const uint32_t entryBytes = ((a + 0xbu) / a) * a;
        const uint32_t v0 = ((size + a - 1u) / a + t3) * a;
        field<uint32_t>(q, 0x10) = entryBytes;
        field<uint32_t>(q, 0x14) = v0;
        field<uint32_t>(q, 0x18) = shift;
        uint32_t v = q.addr + 0x24u;
        field<uint32_t>(gptr<void>(v), 0) = v;
        field<uint32_t>(q, 0x28) = v;
        v = q.addr + 0x1cu;
        field<uint32_t>(gptr<void>(v), 0) = v;
        field<uint32_t>(q, 0x20) = v;
        if (count == 0u)
            return;
        const uint32_t head = v; // a2
        uint32_t index = 0;
        uint32_t entry;
        do
        {
            const uint32_t stride = field<uint32_t>(q, 0x14);
            const uint32_t sh = field<uint32_t>(q, 0x18);
            entry = stride * index + buffer;
            field<uint32_t>(gptr<void>(entry), 0x8) = (1u << (sh & 31u)) | index;
            const uint32_t tail = field<uint32_t>(q, 0x20);
            field<uint32_t>(gptr<void>(entry), 0x4) = tail;
            field<uint32_t>(gptr<void>(entry), 0x0) = head;
            field<uint32_t>(gptr<void>(field<uint32_t>(q, 0x20)), 0) = entry;
            ++index;
            field<uint32_t>(q, 0x20) = entry;
        } while (index < count);
    }

    // Would C04919 decline (or touch a non-RAM address) with these arguments? Decided from the arguments and constants only.
    bool queueInitDeclines(uint32_t q, uint32_t buffer, uint32_t size, uint32_t count, uint32_t align)
    {
        if (align == 0u)
            return true; // UNVERIFIED: the divide-by-zero trap (after the first four stores of the original)
        if (Ps2IsSpecialAddress(q) || Ps2IsSpecialAddress(q + 0x2fu))
            return true; // UNVERIFIED: not RAM
        if (count != 0u)
        {
            const uint32_t a = align;
            const uint32_t stride = ((size + a - 1u) / a + (a + 0xbu) / a) * a;
            const uint64_t span = static_cast<uint64_t>(stride) * count + 0x10u;
            if (span >= 0x2000000u || Ps2IsSpecialAddress(buffer) || Ps2IsSpecialAddress(buffer + static_cast<uint32_t>(span)))
                return true; // UNVERIFIED: not RAM
        }
        return false;
    }
} // namespace

// orig zettai 0x0023d230, mugen-1 0x00256cb0, mugen-2 0x0023ece0, eigou-1 0x002639b0, eigou-2 0x00257d20; cluster 4919
// Initialises a queue control block q (words +0 buffer, +4 zero, +8 count, +0xc size, +0x10 and +0x14 entry sizes,
// +0x18 shift, two empty circular list heads at +0x1c and +0x24, tail words +0x20 and +0x28) and links `count` entries
// of the buffer (stride +0x14; each entry's word +8 = (1 << (shift & 31)) | index, +4 the previous tail, +0 the head) into
// the list at +0x1c. Descriptive name. Decline condition: align == 0 (the divide trap `break 0, 7`, reached after four
// stores; UNVERIFIED). Hoisting: the condition depends on an argument only, so it is tested at entry before any store.
// A non-RAM block or buffer also declines. The stores and reloads of the loop are in the original's order (the
// entries may alias the block).
void Axl_InitMsQueue(gptr<void> q, gptr<void> buffer, uint32_t size, uint32_t count, uint32_t align, uint32_t shift)
{
    if (queueInitDeclines(q.addr, buffer.addr, size, count, align))
        ::ga2::decline("divide trap (break 7) or pointer not RAM"); // UNVERIFIED
    queueInitBody(q, buffer.addr, size, count, align, shift);
}

// orig zettai 0x0021a750, mugen-1 0x00233f80, mugen-2 0x0021c200, eigou-1 0x00240c80, eigou-2 0x00234ff0; cluster 4445
// AxlMsAudioInit (assert string of the program, multistream/axl_ms.c line 0x956): computes the storage the audio queue needs
// (Axl_QueueStorageBytes(0x124, 0x20, 4) = 0x2600, which the original asserts is at most 0x2600: always true) and
// initialises the audio file-open queue (kData_MsAudioQueue_7f65f0, buffer kData_MsAudioQueueBuffer_7f6620) with
// Axl_InitMsQueue(queue, buffer, 0x124, 0x20, 4, 10), a tail call. The assert cannot fire (constants), so the only decline
// is Axl_InitMsQueue's (never for these arguments except a non-RAM address). It calls the queue init through its predicate
// and body (same file), as the callee is a fast-path native.
void AxlMsAudioInit()
{
    if (queueInitDeclines(kData_MsAudioQueue_7f65f0, kData_MsAudioQueueBuffer_7f6620, 0x124u, 0x20u, 4u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    queueInitBody(gptr<void>(kData_MsAudioQueue_7f65f0), kData_MsAudioQueueBuffer_7f6620, 0x124u, 0x20u, 4u, 10u);
}

GA2_END_DISC_NS
