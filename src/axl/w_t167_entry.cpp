// Wave t167, axl: registration in the plug-in entry table (count at +4, entry pointers from +8; C04729 searches it) and the
// reset of that table with its built-in entry. An entry is {key, ..., init callback +0x14, select callback +0x18}.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t167.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store167(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    uint64_t sx167(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // Appends the entry to the table, gives it its plug-in cursors and runs its init callback.
    void append(uint32_t table, uint64_t entry)
    {
        const uint32_t self = static_cast<uint32_t>(entry);
        const uint32_t count = load167(table + 4u);
        store167(table + 4u, count + 1u);
        store167(table + (count << 2) + 8u, self);
        AxlClumpSetPlugInOption(entry);
        ::ga2::call<void()>(load167(self + 0x14u));
    }
}

// orig zettai 0x22f8e8, mugen-1 0x249340, mugen-2 0x231398, eigou-1 0x256040, eigou-2 0x24a3b0; cluster C04728
// descriptive name: appends entry unless the table already holds 16 (signed compare) or an entry with the same key.
void Axl_RegisterEntry_C04728(uint64_t entry)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t table = kData_EntryTable_7fb780;
    if (static_cast<int32_t>(load167(table + 4u)) >= 0x10)
        return;
    if (Axl_FindEntryByFirstWord(static_cast<int32_t>(load167(static_cast<uint32_t>(entry)))).addr != 0u)
        return;
    append(table, entry);
}

// orig zettai 0x22f270, mugen-1 0x248cc8, mugen-2 0x230d20, eigou-1 0x2559c8, eigou-2 0x249d38; cluster C04722
// descriptive name: empties the table, registers the built-in entry, selects it (word +0 of the table) and writes the fixed
// tag words of the nine 0x10-byte blocks that follow in the table's storage.
void Axl_ResetEntryTable_C04722()
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, w114::kRa);
    const uint32_t table = kData_EntryTable_7fb780;
    const uint32_t builtin = kData_ClumpDesc_t167;

    store167(table, 0u);
    const uint32_t key = load167(builtin);
    store167(table + 0x4cu, 1u);
    store167(table + 4u, 0u);
    store167(table + 0x48u, 0u);
    if (Axl_FindEntryByFirstWord(static_cast<int32_t>(key)).addr == 0u)
        append(table, sx167(builtin));

    bool select = load167(table + 0x4cu) != 0u;
    if (!select)
    {
        const uint32_t current = load167(table);
        const uint32_t wanted = load167(builtin);
        select = load167(current) != wanted;
    }
    if (select)
    {
        store167(table, builtin);
        store167(table + 0x4cu, 0u);
        ::ga2::call<void()>(load167(builtin + 0x18u));
    }

    const uint32_t a0 = table + 0x50u, v1 = table + 0xb0u, a1 = table + 0x190u, a2 = table + 0x1f0u;
    const uint32_t t0 = table + 0x250u, t1 = table + 0x280u, t2 = table + 0x2e0u, t4 = table + 0x2b0u;
    const uint32_t t5 = table + 0x340u;
    constexpr uint32_t kCnt = 0x10000000u;
    store167(a0 + 0xcu, 0x6c04000cu);
    store167(v1 + 0xcu, 0x6c0c0000u);
    store167(a1 + 0xcu, 0x6c040010u);
    store167(a2 + 0xcu, 0x6c040014u);
    store167(t0 + 0xcu, 0x6c010018u);
    store167(t1 + 0xcu, 0x6c010019u);
    store167(t2 + 0xcu, 0x6c04001cu);
    store167(t4 + 0xcu, 0x6c01001au);
    store167(v1, 0x1000000cu);
    store167(t2, 0x10000004u);
    store167(t5, 0x10000001u);
    store167(a0, 0x10000004u);
    store167(a0 + 4u, 0u);
    store167(a0 + 8u, kCnt);
    store167(v1 + 4u, 0u);
    store167(v1 + 8u, kCnt);
    for (const uint32_t block : {a1, a2})
    {
        store167(block, 0x10000004u);
        store167(block + 4u, 0u);
        store167(block + 8u, kCnt);
    }
    for (const uint32_t block : {t0, t1})
    {
        store167(block, 0x10000001u);
        store167(block + 4u, 0u);
        store167(block + 8u, kCnt);
    }
    store167(t2 + 4u, 0u);
    store167(t2 + 8u, kCnt);
    store167(t4, 0x10000001u);
    store167(t4 + 4u, 0u);
    store167(t4 + 8u, kCnt);
    store167(t5 + 4u, 0u);
    store167(t5 + 0xcu, 0x6c0103ffu);
    store167(t5 + 8u, kCnt);
}
GA2_END_DISC_NS
