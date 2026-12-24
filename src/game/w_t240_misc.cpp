// t240: a part overlay swap, a keyed slot flag, the deleting destructor of AdvMode::CMatEffect and a Shift-JIS line length.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t233.h"
#include "ga2/data_addr_wave_t234.h"
#include "ga2/data_addr_wave_t240.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001bf5b8, mugen-1 0x001c3020, mugen-2 0x001c1058, eigou-1 0x001ca5c0, eigou-2 0x001c3bb8; cluster C02964
// Descriptive name: the overlay task in the word +4 is dropped when set (C02959), a new one is created for the owner in
// the word self + 4 * index (read after the drop), stored at +4, and flag 0x20 of the game manager is set. Returns the
// word +4. Frame 0x20: s0 +0, s1 +8, ra +0x10.
gptr<void> Game_ReplacePartOverlay_C02964(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (load<uint32_t>(self.addr + 4u) != 0u)
        Game_DropQueueAndSetBankSource_C02959(self);
    const uint32_t owner = load<uint32_t>(self.addr + (static_cast<uint32_t>(index) << 2));
    const uint32_t overlay = Game_CreatePartOverlay_C02950(gptr<void>(owner), 0u).addr;
    store<uint32_t>(self.addr + 4u, overlay);
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(load<uint32_t>(kData_Ptr_Game_t234)), 0x20u);
    return gptr<void>(load<uint32_t>(self.addr + 4u));
}

// orig zettai 0x001d8860, mugen-1 0x001f0e78, mugen-2 0x001da308, eigou-1 0x001fb168, eigou-2 0x001f1a58; cluster C03472
// Descriptive name: the first of the slot entries (pointer words every 8 bytes from +0x50; 3 on zettai and mugen-2, 4 on
// mugen-1 and eigou-2, 6 on eigou-1) whose sign-extended word +8 equals the whole register `key` gets bit 0 of its object
// (+0x10) set or cleared by C03313. Only mugen-1 and eigou skip a null object. Frame 0x10: ra +0.
void Game_SetSlotObjectBit0ByKey_C03472(gptr<void> self, int64_t key, int64_t set)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSlots = 3u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 6u;
#else
    constexpr uint32_t kSlots = 4u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    for (uint32_t i = 0; i < kSlots; ++i)
    {
        const uint32_t entry = load<uint32_t>(self.addr + 0x50u + 8u * i);
        if (entry == 0u || static_cast<int64_t>(load<int32_t>(entry + 8u)) != key)
            continue;
        const uint32_t object = load<uint32_t>(entry + 0x10u);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        if (object == 0u)
            return;
#endif
        Game_SetBit0ClearWordA0(gptr<void>(object), set);
        return;
    }
}

// orig zettai 0x001da328, mugen-1 0x001f29c8, mugen-2 0x001dbdd0, eigou-1 0x001fcd00, eigou-2 0x001f35a8; cluster C03504
// AdvMode::CMatEffect::vfn_1 (deleting destructor, name from RTTI): the class vtable at +0x18, C03505, the base class
// vtable at +0x18; bit 0 of flags tail-calls C00060(self) (its v0), else v0 is the base vtable address. Frame 0x20:
// s0 +0, s1 +8, ra +0x10.
uint64_t AdvMode_CMatEffect_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        store<uint32_t>(self.addr + 0x18u, kData_Vtbl_CMatEffect_t240);
        Game_ResetMatEffect_C03505(self);
        store<uint32_t>(self.addr + 0x18u, kData_Vtbl_AdvEffectBase_t233);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Vtbl_AdvEffectBase_t233)));
}

// orig zettai 0x001e0a78, mugen-1 0x001f90e0, mugen-2 0x001e2520, eigou-1 0x00203848, eigou-2 0x001f9cc0; cluster C03600
// Descriptive name: the number of bytes before the first NUL or newline of a Shift-JIS text; a lead byte (C00189) takes
// the byte after it with it. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SjisLineLength_C03600(gptr<uint8_t> text)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    uint32_t cursor = text.addr;
    for (;;)
    {
        const int32_t c = load<int8_t>(cursor);
        const int32_t length = static_cast<int32_t>(cursor - text.addr);
        if (c == 0)
            return length;
        if (Sjis_IsLeadByte(static_cast<uint32_t>(c)) != 0u)
        {
            cursor += 2u;
            continue;
        }
        ++cursor;
        if (c == 0xa)
            return length;
    }
}
GA2_END_DISC_NS
