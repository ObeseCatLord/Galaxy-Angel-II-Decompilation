// Axl multistream queue setup (N6, group F): the queue control block and its free list of entries, and the audio init
// that calls it.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0023d230, mugen-1 0x00256cb0, mugen-2 0x0023ece0, eigou-1 0x002639b0, eigou-2 0x00257d20; cluster 4919
// Initialises a queue control block q (words +0 buffer, +4 zero, +8 count, +0xc size, +0x10 and +0x14 entry sizes,
// +0x18 shift, two empty circular list heads at +0x1c and +0x24, tail words +0x20 and +0x28) and links `count` entries
// of the buffer (stride +0x14; each entry's word +8 = (1 << (shift & 31)) | index, +4 the previous tail, +0 the head) into
// the list at +0x1c. Descriptive name. The divisions use (align ? align : 4), except the entry size at +0x10, which
// divides by align itself: a zero align raises the divide trap after the first four stores and leaves +0x10 zero.
// The stores and reloads of the loop are in the original's order (the entries may alias the block).
void Axl_InitMsQueue(gptr<void> q, gptr<void> buffer, uint32_t size, uint32_t count, uint32_t align, uint32_t shift)
{
    const uint32_t a = align != 0u ? align : 4u;
    field<uint32_t>(q, 0x0) = buffer.addr;
    field<uint32_t>(q, 0x4) = 0;
    field<uint32_t>(q, 0x8) = count;
    field<uint32_t>(q, 0xc) = size;
    if (align == 0u)
        trap::breakAt(kAddr_Axl_InitMsQueue + 0x3cu, kAddr_Axl_InitMsQueue + 0x38u);
    const uint32_t header = (a + 0xbu) / a;
    const uint32_t units = (size + a - 1u) / a + header;
    const uint32_t stride = units * a;
    const uint32_t entryBytes = (align != 0u ? (align + 0xbu) / align : 0xffffffffu) * align;
    field<uint32_t>(q, 0x10) = entryBytes;
    field<uint32_t>(q, 0x14) = stride;
    field<uint32_t>(q, 0x18) = shift;
    uint32_t v = q.addr + 0x24u;
    at<uint32_t>(v) = v;
    field<uint32_t>(q, 0x28) = v;
    v = q.addr + 0x1cu;
    at<uint32_t>(v) = v;
    field<uint32_t>(q, 0x20) = v;
    if (count == 0u)
        return;
    const uint32_t head = v; // a2
    uint32_t index = 0;
    do
    {
        const uint32_t step = field<uint32_t>(q, 0x14);
        const uint32_t sh = field<uint32_t>(q, 0x18);
        const uint32_t entry = step * index + buffer.addr;
        at<uint32_t>(entry + 0x8u) = (1u << (sh & 31u)) | index;
        const uint32_t tail = field<uint32_t>(q, 0x20);
        at<uint32_t>(entry + 0x4u) = tail;
        at<uint32_t>(entry + 0x0u) = head;
        at<uint32_t>(field<uint32_t>(q, 0x20)) = entry;
        ++index;
        field<uint32_t>(q, 0x20) = entry;
    } while (index < count);
}

// orig zettai 0x0021a750, mugen-1 0x00233f80, mugen-2 0x0021c200, eigou-1 0x00240c80, eigou-2 0x00234ff0; cluster 4445
// AxlMsAudioInit (assert string of the program, multistream/axl_ms.c line 0x956): computes the storage the audio queue needs
// (Axl_QueueStorageBytes(0x124, 0x20, 4) = 0x2600, which the original asserts is at most 0x2600: always true) and
// initialises the audio file-open queue (kData_MsAudioQueue_7f65f0, buffer kData_MsAudioQueueBuffer_7f6620) with
// Axl_InitMsQueue(queue, buffer, 0x124, 0x20, 4, 10), a tail call. The assertion cannot fire with these constants; its arm
// (the report, a second message with the two sizes, a third, then `break`) is kept.
void AxlMsAudioInit()
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t bytes = static_cast<uint32_t>(Axl_QueueStorageBytes(0x124u, 0x20u, 4u));
    if (!(bytes < 0x2601u))
    {
        const auto word = [](uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); };
        const auto print = [](uint32_t format, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0) {
            (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        };
        print(kData_Str_MsAudioAssertFormat_fp, word(kData_Str_MsAssertFile_fp), 0x956u, word(kData_Str_MsAudioInitFunction_fp),
              word(kData_Str_MsAudioInitExpression_fp));
        print(kData_Str_MsAudioSizeMessage_fp, 0x2600u, word(bytes), 0u, 0u);
        print(kData_Str_MsAudioNewline_fp, 0u, 0u, 0u, 0u);
        trap::breakAt(kAddr_AxlMsAudioInit + 0x74u);
    }
    Axl_InitMsQueue(gptr<void>(kData_MsAudioQueue_7f65f0), gptr<void>(kData_MsAudioQueueBuffer_7f6620), 0x124u, 0x20u, 4u, 10u);
}

GA2_END_DISC_NS
