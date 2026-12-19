// t124, common: C00946, the sync of the pending record of the save-slot table (gap range screambank_to_qcol, the object of C00950).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t124.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void setWord(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }
}

// orig zettai 0x001345d0, mugen-1 0x00135028, mugen-2 0x00134c90, eigou-1 0x00135188, eigou-2 0x00135028; cluster C00946
// descriptive name (the "icon.sys" string and the 0x39 state word are save-slot names, owner common). Phase 1: when the record index
// of the state record (+0x114, signed) is in [0, count): its record (0x30 bytes at the table pointer) gets memcpy(record +0x20,
// base +0x1e8, base +0x1d8) and +0x24 = base +0x1d8, +0x28 &= -4, +0x2c = 2, and the callback at base +0x1f8 is called when set (jalr:
// a0 = 0, a1 = the index, a2 = base +0x1fc). The index is then set to -1. Phase 2, the first stage that finds a difference stores
// state +0xc (the name), +0x10c (buffer) and +0x110 (value) with Common_StoreNameInSlot_C00968(name, value), sets the state word to
// 0x39 and returns: (1) the name at base +1 when Common_FindWordByName gives anything but 0 (buffer 0, value 0), (2) the nine bytes
// at the "icon.sys" string unless the lookup gives 0x3c4 (buffer = the pending buffer, value 0x3c4), (3) the name at base +0x15c unless
// the lookup equals base +0x1c0 (buffer = base +0x1bc, value = base +0x1c0), (4) the name at base +0x20 unless it equals base +0x1d4
// (buffer = base +0x1e0, value = base +0x1d4). Phase 3: for each of the base +0x1dc records (names at the record start) the same
// test against base +0x1d8 (buffer = base +0x1e8): the first difference stores the index to +0x114 and ends with the state word =
// the state record's word +0. Without any difference the state word is the state record's word +0. v0 is not meaningful.
// Frame 0x50: s0 .. s7 at +0 .. +0x38, fp +0x40, ra +0x48.
void Common_SyncSaveSlotRecord_C00946()
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(30));
    ::ga2::store<uint64_t>(frame.addr() + 0x48u, gpr(31));
    const uint32_t state = kData_Rec_C00946_State_t124; // s2 / s0
    const uint32_t base = kData_Obj_C00946_Base_t124;   // s1
    const uint32_t tableWord = kData_Ptr_C00946_Records_t124;
    const uint32_t stateWord = kData_Word_C00946_State_t124;
    const uint32_t name = state + 0xcu;

    const int32_t index = field<int32_t>(gptr<void>(state), 0x114);
    if (index >= 0 && index < field<int32_t>(gptr<void>(kData_Word_C00946_Count_t124), 0))
    {
        const uint32_t record = static_cast<uint32_t>(index) * 0x30u + word(tableWord, 0);
        (void)Libc_memcpy(gptr<void>(word(record, 0x20)), gptr<const void>(word(base, 0x1e8)), word(base, 0x1d8));
        const uint32_t table = word(tableWord, 0); // a0
        const uint32_t size = word(base, 0x1d8);
        const uint32_t callback = word(base, 0x1f8);
        setWord(word(state, 0x114) * 0x30u + table, 0x24, size);
        const uint32_t second = word(state, 0x114) * 0x30u + table;
        setWord(second, 0x28, word(second, 0x28) & 0xfffffffcu);
        const uint32_t again = word(state, 0x114); // a1
        setWord(again * 0x30u + table, 0x2c, 2u);
        if (callback != 0u)
        {
            const uint32_t argument = word(base, 0x1fc);
            ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, 0u, widen(again), widen(argument));
        }
    }
    setWord(state, 0x114, 0xffffffffu);

    // The update every stage ends with: the name copied to state +0xc (strcpy, or the nine bytes of the "icon.sys" string), the buffer
    // and the value stored to +0x10c / +0x110, Common_StoreNameInSlot_C00968(name, value) and the state word 0x39.
    const auto update = [&](uint32_t nameAddr, uint32_t buffer, uint32_t value, bool nineBytes) {
        if (nineBytes)
        {
            for (uint32_t i = 0; i < 9u; ++i)
                field<uint8_t>(gptr<void>(name), i) = field<uint8_t>(gptr<void>(nameAddr), i);
        }
        else
            (void)Libc_strcpy(gptr<char>(name), gptr<const char>(nameAddr));
        setWord(state, 0x10c, buffer);
        setWord(state, 0x110, value);
        Common_StoreNameInSlot_C00968(gptr<const char>(nameAddr), value);
        setWord(stateWord, 0, 0x39u);
    };

    // (1) the name at base + 1: any answer but 0 updates
    if (Common_FindWordByName(gptr<const char>(base + 1u)) != 0)
    {
        update(base + 1u, 0u, 0u, false);
        return;
    }
    // (2) the "icon.sys" string: an answer other than 0x3c4 (or a negative one) updates; the whole nine bytes are copied
    {
        const int32_t found = Common_FindWordByName(gptr<const char>(kData_Str_C00946_IconSys_t124));
        if (found < 0 || found != 0x3c4)
        {
            update(kData_Str_C00946_IconSys_t124, kData_Buf_C00946_Pending_t124, 0x3c4u, true);
            return;
        }
    }
    // (3) the name at base + 0x15c against the value at base + 0x1c0 (buffer base + 0x1bc); (4) base + 0x20 against base + 0x1d4
    // (buffer base + 0x1e0). Both words are read before the lookup.
    {
        const uint32_t buffer = word(base, 0x1bc);
        const uint32_t value = word(base, 0x1c0);
        const int32_t found = Common_FindWordByName(gptr<const char>(base + 0x15cu));
        if (found < 0 || found != static_cast<int32_t>(value))
        {
            update(base + 0x15cu, buffer, value, false);
            return;
        }
    }
    {
        const uint32_t buffer = word(base, 0x1e0);
        const uint32_t value = word(base, 0x1d4);
        const int32_t found = Common_FindWordByName(gptr<const char>(base + 0x20u));
        if (found < 0 || found != static_cast<int32_t>(value))
        {
            update(base + 0x20u, buffer, value, false);
            return;
        }
    }
    // (5) the records: the same test of every record's name against base +0x1d8 (buffer base +0x1e8); the first difference
    // stores its index to state +0x114 and ends with the state word = the state record's word +0 (as without a difference).
    if (field<int32_t>(gptr<void>(base), 0x1dc) > 0)
    {
        int32_t index2 = 0;
        uint32_t offset = 0u;
        do
        {
            const uint32_t table = word(tableWord, 0);
            const uint32_t value = word(base, 0x1d8);
            const uint32_t recordAddr = table + offset;
            offset += 0x30u;
            const uint32_t buffer = word(base, 0x1e8);
            const int32_t found = Common_FindWordByName(gptr<const char>(recordAddr));
            if (found < 0 || found != static_cast<int32_t>(value))
            {
                update(recordAddr, buffer, value, false);
                setWord(state, 0x114, static_cast<uint32_t>(index2));
                setWord(stateWord, 0, word(state, 0));
                return;
            }
            ++index2;
        } while (index2 < field<int32_t>(gptr<void>(base), 0x1dc));
    }
    setWord(stateWord, 0, word(state, 0));
}

GA2_END_DISC_NS
