// Wave t116, game: the creation of the effect object of an event-mode slot (C03487).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(int32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(word)); }
    uint32_t &word(uint32_t address) { return field<uint32_t>(gptr<void>(address), 0); }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEventSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kEventSize = 0x100u;
#else
    constexpr uint32_t kEventSize = 0xf8u;
#endif

    // The two lazily created globals; returns the handle table. (The listing repeats this block in the `kind` below 100 path.)
    uint32_t ensureHandleTable()
    {
        uint32_t table = word(kData_Ptr_C03487_Handles);
        if (table == 0u)
        {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            word(kData_Ptr_C03487_Handles) = table;
        }
        return table;
    }
    uint32_t ensureEventObject()
    {
        uint32_t object = word(kData_Ptr_C03487_Event);
        if (object == 0u)
        {
            object = C00059(kEventSize).addr;
            AdvMode_CEventMode_CEventMode(gptr<void>(object));
            word(kData_Ptr_C03487_Event) = object;
        }
        return object;
    }
}

// orig zettai 0x001d9538, mugen-1 0x001f1bd8, mugen-2 0x001dafe0, eigou-1 0x001fbf10, eigou-2 0x001f27b8; cluster C03487
// Descriptive name (the sibling of Game_CreateSlotEffect_C03488 for the event mode). `index` (unsigned whole register) must be
// below 0x10. The RA handle table (global kData_Ptr_C03487_Handles, 0x144c bytes, C00077) and the event mode object (global
// kData_Ptr_C03487_Event, kEventSize bytes: 0xf8, 0x100 on mugen-1 and eigou-2, 0x138 on eigou-1; constructor C03716) are created when missing; the value object the table resolves for
// Game_GetTableWord14(event, 1) must contain a slot with the id `key` (Game_FindSlotIndexByWord8 not negative), else nothing more
// happens. Kind 200 (whole register) also stops here. Otherwise the old object of slot `index` is released
// (Game_ReleaseSlotObject_C03493) and by `kind` (signed whole register): 100 and above: entry kind - 100 (32-bit difference) of the
// 0x100 byte records at the vector (+0x1a0 / +0x1a4) builds a particle effect (Game_InitParticleEffect_C03509(0.0, 0.0, object, self,
// record, 0x514, key), the floats come from two zeroed frame words through CVT.S.W); 0 .. 99: entry `kind` of the word vector (+0x190 /
// +0x194), after the globals are ensured again, gets its pair of ints from Game_CopyPairOfMatchingSlot_C03477 (the value object,
// key, the entry's word +4, the two frame words +0 / +4) and builds a 0x28 byte object with ShortB3_C03503(object, self, entry,
// 0x514, key, float(first), float(second)); the slot word (+0x4c + 4 index) takes the object and the 16-byte record at self + 0x80 +
// 0x10 index gets byte +0xc = index, byte +0xd = 0, halfword +0xe = kind and the key at +0x10. An index outside the vector (unsigned
// compare) or a negative offset returns without creating anything. v0 is not meaningful. Frame 0x60: s0..s7 at +0x10.. +0x48, fp at
// +0x50, ra at +0x58, the words +0 and +4 are the pair for C03477.
void Game_CreateEventSlotEffect_C03487(gptr<void> self, uint64_t index, int64_t kind, uint64_t key)
{
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x50u, gpr(30));
    ::ga2::store<uint64_t>(frame.addr() + 0x58u, gpr(31));
    if (index >= 0x10u)
        return;
    uint32_t table = ensureHandleTable();
    uint32_t event = ensureEventObject();
    {
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 1u);
        const uint32_t value = HandleTable_GetValue(gptr<void>(table), handle);
        if (Game_FindSlotIndexByWord8(gptr<void>(value), static_cast<int32_t>(key)) < 0)
            return;
    }
    if (kind == 0xc8)
        return;
    Game_ReleaseSlotObject_C03493(self, static_cast<int32_t>(index));
    const uint32_t slot = static_cast<uint32_t>(index) * 4u + self.addr + 0x4cu; // s0
    if (kind >= 0x64)
    {
        const int32_t offset = static_cast<int32_t>(static_cast<uint32_t>(kind) - 0x64u); // s3
        if (offset < 0)
            return;
        const uint32_t vector = self.addr + 0x19cu; // s2
        const int32_t count = static_cast<int32_t>(word(vector + 8u) - word(vector + 4u)) >> 8;
        if (!(widen(offset) < widen(count)))
            return;
        word(frame.addr() + 4u) = 0u;
        word(frame.addr()) = 0u;
        const gptr<void> object = C00059(0x2cu);
        const float x = static_cast<float>(static_cast<int32_t>(word(frame.addr())));
        const float y = static_cast<float>(static_cast<int32_t>(word(frame.addr() + 4u)));
        const uint32_t record = word(vector + 4u) + (static_cast<uint32_t>(offset) << 8);
        Game_InitParticleEffect_C03509(x, y, object, self, gptr<void>(record), 0x514u, static_cast<uint32_t>(key));
        word(slot) = object.addr;
    }
    else
    {
        if (kind < 0)
            return;
        const uint32_t vector = self.addr + 0x18cu; // s3
        const int32_t count = static_cast<int32_t>(word(vector + 8u) - word(vector + 4u)) >> 2;
        if (!(static_cast<uint64_t>(kind) < widen(count)))
            return;
        table = ensureHandleTable();
        event = ensureEventObject();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 1u);
        const uint32_t value = HandleTable_GetValue(gptr<void>(table), handle);
        const uint32_t entryPointer = word(vector + 4u) + (static_cast<uint32_t>(kind) << 2);
        (void)Game_CopyPairOfMatchingSlot_C03477(gptr<void>(value), key, widen(static_cast<int32_t>(word(word(entryPointer) + 4u))),
                                                 gptr<void>(frame.addr()), gptr<void>(frame.addr() + 4u));
        const gptr<void> object = C00059(0x28u);
        const float x = static_cast<float>(static_cast<int32_t>(word(frame.addr())));
        const float y = static_cast<float>(static_cast<int32_t>(word(frame.addr() + 4u)));
        const uint32_t entry = word(word(vector + 4u) + (static_cast<uint32_t>(kind) << 2));
        ShortB3_C03503(object, self.addr, entry, 0x514u, static_cast<uint32_t>(key), x, y);
        word(slot) = object.addr;
    }
    const gptr<void> record(self.addr + (static_cast<uint32_t>(index) << 4) + 0x80u);
    field<uint16_t>(record, 0xe) = static_cast<uint16_t>(kind);
    field<uint8_t>(record, 0xc) = static_cast<uint8_t>(index);
    field<uint8_t>(record, 0xd) = 0u;
    field<uint32_t>(record, 0x10) = static_cast<uint32_t>(key);
}

GA2_END_DISC_NS
