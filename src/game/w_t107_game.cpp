// Wave t107, game: the initializer of an object that owns a large buffer and a 0x44 byte record.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // The buffer size: 0x100000 on every disc but eigou-1 (lui 0x8 there).
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBufferSize = 0x00080000u;
#else
    constexpr uint32_t kBufferSize = 0x00100000u;
#endif

    // The address of the code at entry + 0x68 of cluster C04019 (the second pass of its routine; C04019 has no names row, so the
    // address is the listing's lui/addiu pair, checked against db/clusters.tsv: C04019 starts at 0x1fc3e8 / 0x215998 / 0x1fde90 /
    // 0x222310 / 0x2166f8). It is passed as a plain word, never called from here.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallback = 0x001fc450u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCallback = 0x00215a00u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallback = 0x001fdef8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x00222378u;
#else
    constexpr uint32_t kCallback = 0x00216760u;
#endif
}

// orig zettai 0x001fc388, mugen-1 0x00215938, mugen-2 0x001fde30, eigou-1 0x002222b0, eigou-2 0x00216698; cluster C04018
// descriptive name: clears the word at +0x10, allocates the buffer with C00061 (word +8), allocates the 0x44 byte record with
// C00059 (word +4), initializes the record with C04526 over the buffer, and stores the callback address and the object into the
// record (C04527, the record pointer is read again from +4).
void Game_InitBufferRecordOwner_C04018(gptr<void> self)
{
    field<uint32_t>(self, 0x10u) = 0u;
    const gptr<void> buffer = C00061(kBufferSize);
    field<uint32_t>(self, 8u) = buffer.addr;
    const gptr<void> record = C00059(0x44u);
    const uint32_t bufferWord = field<uint32_t>(self, 8u);
    field<uint32_t>(self, 4u) = record.addr;
    (void)Common_InitLinkedRecord_C04526(record, bufferWord, kBufferSize);
    Unknown_StoreTwoWords_C04527(gptr<void>(field<uint32_t>(self, 4u)), kCallback, self.addr);
}
GA2_END_DISC_NS
