// Wave t160, common: std::vector<std::vector<RevivalUnitParam>>::insert with growth (C06332, eigou-1 only). Name from the
// allocation tags "RA:RevivalUnitParam" / "RA:RevivalPointParam" and common/repalloc.h.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace
{
    uint64_t sx160(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    uint32_t allocate160(uint32_t bytes, uint32_t namePointer)
    {
        const uint32_t name = ::ga2::load<uint32_t>(namePointer);
        return C00022(::ga2::gptr<void>(kData_Heap_C06332_t160), sx160(bytes), 0x10u, ::ga2::gptr<const char>(name),
                      ::ga2::gptr<const char>(kData_Str_File_C06332_t160), 0x7Bu)
            .addr;
    }

    void release160(uint32_t payload)
    {
        C00024(::ga2::gptr<void>(kData_Heap_C06332_t160), ::ga2::gptr<void>(payload), sx160(kData_Str_File_C06332_t160),
               0x86u);
    }

    // Constructs at header + 4 a copy of the 0x28 byte record vector at source + 4 (the header: +4 begin, +8 end, +0xc
    // capacity end).
    void copyRecords160(uint32_t header, uint32_t source, uint32_t slot)
    {
        using ::ga2::load;
        using ::ga2::store;
        const uint32_t end = load<uint32_t>(source + 8u);
        const uint32_t begin = load<uint32_t>(source + 4u);
        const uint32_t eighths = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3);
        const uint32_t count = eighths * 0xCCCCCCCDu;
        store<uint32_t>(header + 4u, 0u);
        store<uint32_t>(header + 8u, 0u);
        store<uint32_t>(header + 0xCu, 0u);
        const uint32_t data = count != 0u ? allocate160(eighths << 3, kData_Ptr_UnitTag_C06332_t160) : 0u;
        store<uint32_t>(header + 4u, data);
        store<uint32_t>(header + 8u, data);
        store<uint32_t>(header + 0xCu, data + count * 0x28u);
        store<uint32_t>(slot, data);
        const uint32_t last = load<uint32_t>(source + 8u);
        const uint32_t first = load<uint32_t>(source + 4u);
        const uint64_t made = Game_CopyRecords40_C06363(sx160(first), sx160(last), sx160(data));
        store<uint32_t>(header + 8u, static_cast<uint32_t>(made));
    }
}

// orig eigou-1 0x002b1e88; cluster C06332
// vector {+4 begin, +8 end, +0xc capacity end} of 0x10 byte record vectors: inserts a copy of *value before position. With
// room the last element is copy-constructed at end, [position, end - 1) moves up by assignment and a temporary copy of value
// is assigned at position, then destroyed. When full, the capacity doubles (1 from empty): the new block gets [begin,
// position), the copy of value and [position, end), and the old records and block are released. The destructor walks over
// the records have no effect and are not written. Frame 0xb0: word +0x10, temporary +0x20, word +0x40, s0..s7 +0x60..+0x98,
// ra +0xa0.
void Common_InsertRevivalVector_C06332(::ga2::gptr<void> self, uint64_t position, ::ga2::gptr<void> value)
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0xB0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x60u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xA0u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t vector = self.addr;
    const uint32_t source = value.addr;
    const uint32_t at = static_cast<uint32_t>(position);
    const uint32_t end = load<uint32_t>(vector + 8u);
    if (end != load<uint32_t>(vector + 0xCu))
    {
        if (end != 0u)
            copyRecords160(end, end - 0x10u, sp + 0x10u);
        store<uint32_t>(vector + 8u, (end != 0u ? load<uint32_t>(vector + 8u) : 0u) + 0x10u);

        const uint32_t temporary = sp + 0x20u;
        copyRecords160(temporary, source, sp + 0x10u);
        const uint32_t grown = load<uint32_t>(vector + 8u);
        uint32_t from = grown - 0x20u;
        int32_t left = static_cast<int32_t>(from - at) >> 4;
        uint32_t to = grown - 0x10u;
        if (left > 0)
        {
            to -= 0x10u;
            for (;;)
            {
                from -= 0x10u;
                --left;
                Common_AssignRecordVector40_C06339(sx160(to), sx160(from));
                if (left <= 0)
                    break;
                to -= 0x10u;
            }
        }
        Common_AssignRecordVector40_C06339(position, sx160(temporary));
        const uint32_t first = load<uint32_t>(sp + 0x24u);
        store<uint32_t>(sp + 0x10u, first);
        const uint32_t data = load<uint32_t>(temporary + 4u);
        if (data != 0u)
            release160(data);
        return;
    }

    const uint32_t begin = load<uint32_t>(vector + 4u);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 4);
    const uint32_t capacity = size != 0u ? size << 1 : 1u;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    if (capacity != 0u)
    {
        bytes = capacity << 4;
        block = allocate160(bytes, kData_Ptr_PointTag_C06332_t160);
    }
    const uint32_t old = load<uint32_t>(vector + 4u);
    store<uint32_t>(sp + 0x40u, block);
    const uint64_t middle = Game_CopyRevivalUnitParamVectors_C06340(sx160(old), position, sx160(block));
    const uint32_t made = static_cast<uint32_t>(middle);
    if (middle != 0u)
        copyRecords160(made, source, sp + 0x10u);
    const uint32_t next = made + 0x10u;
    const uint32_t finish = load<uint32_t>(vector + 8u);
    store<uint32_t>(sp + 0x40u, next);
    const uint64_t newEnd = Game_CopyRevivalUnitParamVectors_C06340(position, sx160(finish), sx160(next));

    uint32_t element = load<uint32_t>(vector + 4u);
    const uint32_t stop = load<uint32_t>(vector + 8u);
    store<uint32_t>(sp + 0x40u, element);
    if (element != stop)
    {
        do
        {
            store<uint32_t>(sp + 0x10u, load<uint32_t>(element + 4u));
            const uint32_t data = load<uint32_t>(element + 4u);
            if (data != 0u)
                release160(data);
            element += 0x10u;
        } while (element != stop);
    }
    const uint32_t storage = load<uint32_t>(vector + 4u);
    if (storage != 0u)
        release160(storage);
    store<uint32_t>(vector + 8u, static_cast<uint32_t>(newEnd));
    store<uint32_t>(vector + 0xCu, block + bytes);
    store<uint32_t>(vector + 4u, block);
}
#endif
GA2_END_DISC_NS
