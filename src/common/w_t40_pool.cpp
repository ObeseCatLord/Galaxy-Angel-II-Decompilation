// t40: records taken from fixed pools.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

// orig zettai 0x1214a0, mugen-1 0x1216b8, mugen-2 0x121520, eigou-1 0x1216b8, eigou-2 0x1216b8; cluster C00580
// Takes a 0x80-byte record from the fixed pool object at kData_Obj_C00580_pool (C04825), copies the 0x80 bytes at src into
// it (four 32-byte chunks, each read whole before it is written), clears the words at +0 and +4, sets the type bits of the
// word at +0x10 to 0x60000000 when flag is nonzero (the whole register is tested) or 0x40000000, keeping its bits 4..7,
// clears +0x14 and returns the record (0 when the pool is empty: nothing is written).
gptr<void> Common_NewRecordFromPool_C00580(gptr<void> unk_a0, gptr<const void> src, uint64_t flag)
{
    (void)unk_a0;
    Entry g(kAddr_Common_NewRecordFromPool_C00580, 0x20);
    g.put32(A0, kData_Obj_C00580_pool);
    uint64_t ep = g.call(0x1cu, kAddr_AxlFixedMemPool_Alloc, 0x24u);
    const gptr<void> record = AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_C00580_pool));
    if (!g.resume(ep))
        return gptr<void>(0u);
    if (record.addr == 0u)
    {
        g.put(V0, 0u);
        g.leave(0x120u);
        return record;
    }
    const bool aligned = ((src.addr | record.addr) & 7u) == 0u;
    uint32_t from = src.addr;
    uint32_t to = record.addr;
    for (uint32_t chunk = 0; chunk != 4u; ++chunk, from += 0x20u, to += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0; i != 4u; ++i)
            words[i] = ::ga2::load<uint64_t>(from + 8u * i);
        for (uint32_t i = 0; i != 4u; ++i)
            ::ga2::store<uint64_t>(to + 8u * i, words[i]);
        if (chunk != 3u)
            g.backedge(aligned ? 0xd0u : 0x90u, aligned ? 0xa4u : 0x44u);
    }
    field<uint32_t>(record, 0) = 0u;
    field<uint32_t>(record, 4) = 0u;
    const uint32_t type = flag != 0u ? 0x60000000u : 0x40000000u;
    field<uint32_t>(record, 0x10) = (field<uint32_t>(record, 0x10) & 0xf0u) | type;
    field<uint32_t>(record, 0x14) = 0u;
    g.put32(V0, record.addr);
    g.leave(0x120u);
    return record;
}
GA2_END_DISC_NS
