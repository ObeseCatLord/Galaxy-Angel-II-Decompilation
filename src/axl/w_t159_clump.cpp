// Wave t159, axl: the clump accessors of axl_clump.c (names from their assertion strings) and the plug-in selector
// AxlPlgSetPlugInID (name from its warning string).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t159_assert.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // __LINE__ of the program's assertions (mugen-1, eigou-1 and eigou-2 have a newer axl_clump.c).
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t kLineAtomicNull = 0x498u, kLineAtomicIndex = 0x499u;
#else
    constexpr uint64_t kLineAtomicNull = 0x49Bu, kLineAtomicIndex = 0x49Cu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t kLineRender = 0x52Du, kLineRestruct = 0x69Au;
#else
    constexpr uint64_t kLineRender = 0x530u, kLineRestruct = 0x69Du;
#endif

    uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    uint64_t sext(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The frames' search: the first of `count` 0xc0 byte records from `frames` whose word +0 equals `key`, else 0. The first
    // record is compared before the count is looked at.
    uint32_t findFrame(uint32_t frames, uint64_t count, uint32_t key)
    {
        uint32_t record = frames;
        if (key == word(record))
            return record;
        for (uint64_t i = 1u;; i = sext(static_cast<uint32_t>(i) + 1u))
        {
            const bool more = i < count;
            record += 0xC0u;
            if (!more)
                return 0u;
            if (key == word(record))
                return record;
        }
    }
}

// orig zettai 0x239720, mugen-1 0x2531a0, mugen-2 0x23b1d0, eigou-1 0x25fea0, eigou-2 0x254210; cluster C04853
// AxlClumpGetAtomic: asserts that the clump exists and that index (64-bit unsigned compare) is below the atomic count at +0x1c,
// then returns the atomic array (+0x18) plus index times the atomic stride.
::ga2::gptr<void> AxlClumpGetAtomic(uint64_t clump, uint64_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (clump == 0u)
        t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineAtomicNull,
                              kData_Str_ClumpGetAtomic_t159, kData_Str_ClumpNotNull_t159, kAddr_AxlClumpGetAtomic + 0x44u);
    if (!(index < sext(word(self + 0x1Cu))))
        t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineAtomicIndex,
                              kData_Str_ClumpGetAtomic_t159, kData_Str_ClumpIndex_t159, kAddr_AxlClumpGetAtomic + 0x80u);
    const uint32_t atomics = word(self + 0x18u);
    const uint32_t stride = word(kData_Word_AtomicStride_t159);
    return gptr<void>(atomics + stride * static_cast<uint32_t>(index));
}

// orig zettai 0x239450, mugen-1 0x252ed0, mugen-2 0x23af00, eigou-1 0x25fbd0, eigou-2 0x253f40; cluster C04849
// AxlClumpRender: calls the function at +4 of every atomic of the clump with the atomic, with AxlClumpGetAtomic inlined (its
// assertions are repeated on every turn); the count is read again after each call.
void AxlClumpRender(uint64_t clump)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (clump == 0u)
        t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineRender,
                              kData_Str_ClumpRender_t159, kData_Str_ClumpNotNull_t159, kAddr_AxlClumpRender + 0x58u);
    uint32_t count = word(self + 0x1Cu);
    if (count == 0u)
        return;
    uint64_t index = 0u;
    do
    {
        if (clump == 0u)
        {
            t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineAtomicNull,
                                  kData_Str_ClumpGetAtomic_t159, kData_Str_ClumpNotNull_t159, kAddr_AxlClumpRender + 0xA0u);
            count = word(self + 0x1Cu);
        }
        if (!(index < sext(count)))
            t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineAtomicIndex,
                                  kData_Str_ClumpGetAtomic_t159, kData_Str_ClumpIndex_t159, kAddr_AxlClumpRender + 0xD0u);
        const uint32_t stride = word(kData_Word_AtomicStride_t159);
        const uint32_t atomic = word(self + 0x18u) + stride * static_cast<uint32_t>(index);
        const uint32_t render = word(atomic + 4u);
        index = sext(static_cast<uint32_t>(index) + 1u);
        ::ga2::call<void(gptr<void>)>(render, gptr<void>(atomic));
        count = word(self + 0x1Cu);
    } while (index < sext(count));
}

// orig zettai 0x239580, mugen-1 0x253000, mugen-2 0x23b030, eigou-1 0x25fd00, eigou-2 0x254070; cluster C04850
// AxlFrameRestruct: turns the ids of `count` 0xc0 byte frames into pointers (id +0xc -> +0x10, +0x1c -> +0x20, +0x14 -> +0x18;
// 0 when no frame has the id at +0) and returns the first frame that has no +0x10 frame.
::ga2::gptr<void> AxlFrameRestruct(uint64_t frames, uint64_t count)
{
    ::ga2::GuestFrame guest(0x20u);
    const uint32_t first = static_cast<uint32_t>(frames);
    uint32_t root = 0u;
    if (frames == 0u)
        t159::assertionFailed(kData_Str_ClumpAssert_t159, kData_Str_ClumpFile_t159, kLineRestruct,
                              kData_Str_FrameRestruct_t159, kData_Str_FrameTop_t159, kAddr_AxlFrameRestruct + 0x4Cu);
    if (count == 0u)
        return gptr<void>(root);
    uint32_t frame = first;
    uint64_t done = 0u;
    do
    {
        ::ga2::store<uint32_t>(frame + 0x10u, 0u);
        uint32_t found = findFrame(first, count, word(frame + 0xCu));
        if (found != 0u)
            ::ga2::store<uint32_t>(frame + 0x10u, found);
        const uint32_t parent = word(frame + 0x10u);
        const uint32_t candidate = root != 0u ? root : frame;
        ::ga2::store<uint32_t>(frame + 0x20u, 0u);
        if (parent == 0u)
            root = candidate;
        found = findFrame(first, count, word(frame + 0x1Cu));
        if (found != 0u)
            ::ga2::store<uint32_t>(frame + 0x20u, found);
        ::ga2::store<uint32_t>(frame + 0x18u, 0u);
        found = findFrame(first, count, word(frame + 0x14u));
        if (found != 0u)
            ::ga2::store<uint32_t>(frame + 0x18u, found);
        done = sext(static_cast<uint32_t>(done) + 1u);
        frame += 0xC0u;
    } while (done < count);
    return gptr<void>(root);
}

// orig zettai 0x22f818, mugen-1 0x249270, mugen-2 0x2312c8, eigou-1 0x255f70, eigou-2 0x24a2e0; cluster C04726
// AxlPlgSetPlugInID: finds the plug-in whose word +0 is `id` in the table (+4 count, +8 entries); unless it is already the
// current one (+0) and the flag +0x4c is clear, makes it current, clears the flag and calls its function at +0x18 (with the
// entry; a1 and a2 are the table and the index the listing leaves there). Warns when there is none.
void AxlPlgSetPlugInID(uint64_t id)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t table = kData_PlugInTable_t159;
    if (static_cast<int32_t>(word(table + 4u)) > 0)
    {
        uint32_t slot = table + 8u;
        int32_t index = 0;
        do
        {
            const uint32_t entry = word(slot);
            slot += 4u;
            if (sext(word(entry)) == id)
            {
                if (word(table + 0x4Cu) == 0u && sext(word(word(table))) == id)
                    return;
                ::ga2::store<uint32_t>(table, entry);
                ::ga2::store<uint32_t>(table + 0x4Cu, 0u);
                ::ga2::call<void(gptr<void>, gptr<void>, int32_t)>(word(entry + 0x18u), gptr<void>(entry), gptr<void>(table),
                                                                   index);
                return;
            }
            index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
        } while (index < static_cast<int32_t>(word(table + 4u)));
    }
    Libc_printf(gptr<const char>(kData_Str_PlgWarning_t159), kData_Str_PlgSetPlugInID_t159, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f,
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    Libc_printf(gptr<const char>(kData_Str_PlgNotFound_t159), id, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 0.0f);
}
GA2_END_DISC_NS
