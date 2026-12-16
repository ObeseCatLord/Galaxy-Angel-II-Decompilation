// Wave t34: the resource database object of the adventure mode (AdvMode::CResourceDB) and the chapter-flow vectors.
// Names are descriptive; vtbl_AdvMode__CResourceDB, RA_CharResPair and RA_ChapFlowData are Ghidra / program symbols
// (the vtable label and the two allocation-name strings the original passes to the allocator).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t34.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    inline uint64_t sx(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The original's empty element loop over [begin, end) in 0x24 byte steps: v0 = begin; unless begin == end, v0 += 0x24 until
    // v0 == end (32-bit register, no memory access; it does not terminate when end is not reachable, as in the original).
    // Returns the final register value (begin when the range is empty).
    inline uint32_t walkRange24(uint32_t begin, uint32_t end)
    {
        uint32_t cursor = begin;
        if (begin == end)
            return cursor;
        do
            cursor += 0x24u;
        while (cursor != end);
        return cursor;
    }

    // One of the three vector-reserve blocks of C03256: the vector of 0x24 byte records whose begin / end / capacity-end words
    // are at self + base + 4, + 8 and + 0xC. The wanted capacity is a whole 64-bit register: sltu against the current capacity (the
    // count of records between begin and capacity-end, a 32-bit multiply by the inverse of 9), the allocation size only uses its low 32 bits.
    void reserveRecords24(gptr<void> self, uint32_t base, uint64_t wanted)
    {
        const uint32_t oldBegin = field<uint32_t>(self, base + 4u);
        const uint32_t oldCapacityEnd = field<uint32_t>(self, base + 0xCu);
        const uint32_t capacity = static_cast<uint32_t>(static_cast<int32_t>(oldCapacityEnd - oldBegin) >> 2) * 0x38E38E39u;
        if (!(sx(capacity) < wanted))
            return;
        const uint32_t oldEnd = field<uint32_t>(self, base + 8u);
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(oldEnd - oldBegin) >> 2) * 0x38E38E39u;
        const uint32_t low = static_cast<uint32_t>(wanted);
        uint32_t newBegin = 0u;
        uint32_t shifted = 0u;
        if (wanted != 0u)
        {
            shifted = low << 3;
            newBegin = C00022(gptr<void>(kData_RepallocHeap_C03880), sx((shifted + low) << 2), 0x10u,
                              gptr<const char>(::ga2::at<uint32_t>(kData_RepallocName_C03256)),
                              gptr<const char>(kData_RepallocFile_C03256), 0x7Bu)
                           .addr;
        }
        Game_UninitCopyRecords24_C06549(sx(oldBegin), sx(oldEnd), sx(newBegin));
        const uint32_t begin = field<uint32_t>(self, base + 4u);
        (void)walkRange24(begin, field<uint32_t>(self, base + 8u)); // the original's empty destructor loop (v0 = final pointer)
        if (begin != 0u)
            (void)C00024(gptr<void>(kData_RepallocHeap_C03880), gptr<void>(begin), kData_RepallocFile_C03256, 0x86u);
        const uint32_t newCapacityEnd = newBegin + ((shifted + low) << 2);
        const uint32_t newEnd = newBegin + (((count << 3) + count) << 2);
        field<uint32_t>(self, base + 0xCu) = newCapacityEnd;
        field<uint32_t>(self, base + 8u) = newEnd;
        field<uint32_t>(self, base + 4u) = newBegin;
        // v0 / v1 as the listing leaves them after the stores: v0 = new end, v1 = new capacity end
        if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_ReserveChapFlowVectors_C03256)
        {
            ctx->r[2] = _mm_set_epi64x(0, static_cast<int64_t>(sx(newEnd)));
            ctx->r[3] = _mm_set_epi64x(0, static_cast<int64_t>(sx(newCapacityEnd)));
        }
    }
}

// orig zettai 0x1cb578, mugen-1 0x1e3080, mugen-2 0x1cd018, eigou-1 0x1ecfc0, eigou-2 0x1e3c60; cluster C03221
// Constructor of AdvMode::CResourceDB: vtbl at +0, an empty ring node (0x18 bytes from the default heap, allocation name
// RA_CharResPair) at +8 with byte +0x10 = 0 and +0xC = 0, five CFixString<30> records of 0x38 bytes from +0x14 (words +0x24 ..
// +0x30 of each record cleared except the string itself), two triples of zero words at +0x130 and +0x140, and +0x14C = +0x150 = 0.
void Game_InitAdvModeResourceDB_C03221(gptr<void> self)
{
    field<uint32_t>(self, 0) = kData_Vtbl_AdvModeCResourceDB_C03221;
    field<uint32_t>(self, 8) = 0u;
    const gptr<void> node = C00022(gptr<void>(kData_RepallocHeap_C03880), 0x18u, 0x10u,
                                   gptr<const char>(::ga2::at<uint32_t>(kData_RepallocName_C03221)),
                                   gptr<const char>(kData_RepallocFile_C03221), 0x7Bu);
    const uint8_t zeroByte = 0u; // the byte the original stored at sp + 0x30 before the call and reads back
    field<uint32_t>(self, 8) = node.addr;
    field<uint8_t>(self, 0x10) = zeroByte;
    field<uint32_t>(node, 4) = 0u;
    field<uint32_t>(node, 0) = 0u;
    const uint32_t head = field<uint32_t>(self, 8);
    field<uint32_t>(self, 0xC) = 0u;
    field<uint32_t>(gptr<void>(head), 8) = head;
    const uint32_t second = field<uint32_t>(self, 8);
    field<uint32_t>(gptr<void>(second), 0xC) = second;
    uint32_t record = self.addr + 0x14u;
    for (int32_t counter = 4; counter != -1; --counter)
    {
        Common_FixString30_Init(gptr<void>(record));
        field<uint32_t>(gptr<void>(record), 0x34) = 0u;
        field<uint32_t>(gptr<void>(record), 0x2C) = 0u;
        field<uint32_t>(gptr<void>(record), 0x30) = 0u;
        record += 0x38u;
    }
    uint32_t triple = self.addr + 0x12Cu;
    for (int32_t counter = 1; counter != -1; --counter)
    {
        field<uint32_t>(gptr<void>(triple), 4) = 0u;
        field<uint32_t>(gptr<void>(triple), 8) = 0u;
        field<uint32_t>(gptr<void>(triple), 0xC) = 0u;
        triple += 0x10u;
    }
    field<uint32_t>(self, 0x150) = 0u;
    field<uint32_t>(self, 0x14C) = 0u;
}

// orig zettai 0x1cc798, mugen-1 0x1e42a0, mugen-2 0x1ce238, eigou-1 0x1ee1e0, eigou-2 0x1e4e80; cluster C03256
// Reserves capacity in three vectors of 0x24 byte records at +0xC / +0x10 / +0x14, +0x1C / +0x20 / +0x24 and +0x2C / +0x30 /
// +0x34 (begin, end, capacity end) for a1, a2 and a3 records (full 64-bit registers): when the current capacity is smaller the
// records are copied (C06549) into a new block (C00022, allocation name RA_ChapFlowData; none for a zero request), the old block is
// released (C00024) and the three words are rewritten.
void Game_ReserveChapFlowVectors_C03256(gptr<void> self, uint64_t first, uint64_t second, uint64_t third)
{
    reserveRecords24(self, 8u, first);
    reserveRecords24(self, 0x18u, second);
    reserveRecords24(self, 0x28u, third);
}

// orig zettai 0x168738, mugen-1 0x173120, mugen-2 0x16a1d8, eigou-1 0x176eb8, eigou-2 0x173c40; cluster C01806
// Constructor of the texture pair database: clears +4, +8, +0xC, +0xB8, +0x144, +0x148 and +0x150, allocates the 0x18 byte ring
// node (default heap, allocation name RA_TexPair) at +0x150 with byte +0x158 = 0 and +0x154 = 0, makes it an empty ring, then
// clears three 0x38 byte slots: +0x10/+0x14/+0x18 (and the same triple at +0x48 and +0x80) and +0x2C (+0x64, +0x9C), and stores
// 0x100 | slot number at +0x1C (+0x54, +0x8C).
void Game_InitTexPairList_C01806(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    field<uint32_t>(self, 0xB8) = 0u;
    field<uint32_t>(self, 0x144) = 0u;
    field<uint32_t>(self, 0x148) = 0u;
    field<uint32_t>(self, 0x150) = 0u;
    const gptr<void> node = C00022(gptr<void>(kData_RepallocHeap_C03880), 0x18u, 0x10u,
                                   gptr<const char>(::ga2::at<uint32_t>(kData_RepallocName_C01806)),
                                   gptr<const char>(kData_RepallocFile_C01806), 0x7Bu);
    const uint8_t zeroByte = 0u; // the byte the original stored at sp + 0x20 before the call and reads back
    field<uint32_t>(self, 0x154) = 0u;
    field<uint32_t>(self, 0x150) = node.addr;
    field<uint8_t>(self, 0x158) = zeroByte;
    field<uint32_t>(node, 4) = 0u;
    field<uint32_t>(node, 0) = 0u;
    const uint32_t head = field<uint32_t>(self, 0x150);
    field<uint32_t>(gptr<void>(head), 8) = head;
    const uint32_t second = field<uint32_t>(self, 0x150);
    field<uint32_t>(gptr<void>(second), 0xC) = second;
    uint32_t slot = self.addr + 0x1Cu;
    uint32_t offset = 0u;
    for (uint32_t number = 0; number < 3u; ++number)
    {
        const uint32_t base = offset + 0x10u;
        offset += 0x38u;
        field<uint32_t>(self, 8u + base) = 0u;
        field<uint32_t>(self, 4u + base) = 0u;
        field<uint32_t>(gptr<void>(slot), 0) = number | 0x100u;
        field<uint32_t>(gptr<void>(slot), 0x10) = 0u;
        slot += 0x38u;
        field<uint32_t>(self, base) = 0u;
    }
}

// orig zettai 0x1cce70, mugen-1 0x1e4978, mugen-2 0x1ce910, eigou-1 0x1ee8b8, eigou-2 0x1e5558; cluster C03258
// Destructor of the chapter-flow record array of C03256 (begin +4, end +8, 0x38 byte records): for every record the blocks
// of its three record vectors (word +0x2C, +0x1C and +0xC, in that order) are released to the default heap (C00024) when
// non-null; then the record array itself; bit 0 of flags: C00060(self) and its result. Otherwise the original's v0 is the
// flag test (0). (The original steps a pointer through each vector in an empty loop, as in C03256.)
uint64_t Game_DestroyChapFlowDB_C03258(gptr<void> self, uint32_t flags)
{
    const uint32_t end = field<uint32_t>(self, 8);
    uint32_t record = field<uint32_t>(self, 4);
    if (record != end)
    {
        do
        {
            for (uint32_t vector : {0x2Cu, 0x1Cu, 0xCu})
            {
                (void)walkRange24(field<uint32_t>(gptr<void>(record), vector), field<uint32_t>(gptr<void>(record), vector + 4u));
                const uint32_t block = field<uint32_t>(gptr<void>(record), vector);
                if (block != 0u)
                    (void)C00024(gptr<void>(kData_RepallocHeap_C03880), gptr<void>(block), kData_RepallocFile_C03256, 0x86u);
            }
            record += 0x38u;
        } while (record != end);
    }
    const uint32_t array = field<uint32_t>(self, 4);
    if (array != 0u)
        (void)C00024(gptr<void>(kData_RepallocHeap_C03880), gptr<void>(array), kData_RepallocFile_C03256, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

GA2_END_DISC_NS
