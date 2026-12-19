// t118: small routines of the game area that call a vtable slot of an object (C01096).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "ga2/fpu.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0013f158, mugen-1 0x00141398, mugen-2 0x0013fd08, eigou-1 0x00140fa8, eigou-2 0x001421c8; cluster C01096
// Descriptive name. For i = 0 and 1: the object word at (global table pointer) + 8 + 4 * i (kData_Ptr_Array_2bceac), when
// set, has slot 0x30 (adjusted this at +0x30, function at +0x34) of the vtable at its +0x18 called with f12 = i * 640.0 -
// (float at self + 0x18) (single precision, cvt.s.w then mul.s then sub.s) and f13 = 0.0. The table pointer is read again for
// every i. The original keeps 640.0 (0x44200000) in f20 and saves the caller's f20 in the frame.
void Game_CallPairSlot30_C01096(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    auto *ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    t115::spillFloat(frame, 0x20u, 20u);
    const float savedF20 = ctx->f[20];
    ctx->f[20] = std::bit_cast<float>(0x44200000u);
    for (int32_t i = 0; i < 2; ++i)
    {
        const uint32_t object = ::ga2::at<uint32_t>(::ga2::at<uint32_t>(kData_Ptr_Array_2bceac) + static_cast<uint32_t>(i) * 4u + 8u);
        if (object == 0u)
            continue;
        const float scroll = ::ga2::field<float>(self, 0x18u);
        const float position = static_cast<float>(i) * ctx->f[20] - scroll;
        const t115::Slot slot = t115::slotIn(object, ::ga2::at<uint32_t>(object + 0x18u) + 0x30u);
        ::ga2::call<void(gptr<void>, float, float)>(slot.function, gptr<void>(slot.self), position, 0.0f);
    }
    ctx->f[20] = savedF20;
}

namespace
{
    // The listing of C03816 and C03817 share this part: the lazily created RA handle table object (0x144c bytes from C00059, set up
    // by C00077, stored in kData_Word_2b64c0_t118) and event mode object (C00059, constructor C03716, stored in
    // kData_Word_2d4814_t118; size 0xf8 on zettai and mugen-2, 0x100 on mugen-1 and eigou-2, 0x138 on eigou-1), then the node
    // HandleTable_GetValue gives for word idx `wordIndex` (C03724) of the event mode object (C03816, C03817 and C03769).
    uint32_t eventModeNode(uint32_t wordIndex)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kEventModeSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t kEventModeSize = 0x100u;
#else
        constexpr uint64_t kEventModeSize = 0xf8u;
#endif
        uint32_t table = ::ga2::at<uint32_t>(kData_Word_2b64c0_t118);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            ::ga2::at<uint32_t>(kData_Word_2b64c0_t118) = table;
        }
        uint32_t eventMode = ::ga2::at<uint32_t>(kData_Word_2d4814_t118);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(kEventModeSize);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            ::ga2::at<uint32_t>(kData_Word_2d4814_t118) = eventMode;
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), wordIndex);
        return HandleTable_GetValue(gptr<void>(table), handle);
    }
}

// orig zettai 0x001ee7b0, mugen-1 0x002077e0, mugen-2 0x001f0268, eigou-1 0x00213b00, eigou-2 0x00208520; cluster C03817
// Descriptive name. Creates the RA handle table object (0x144c bytes from C00059, set up by C00077, stored in
// kData_Word_2b64c0_t118) when its word is 0 and the event mode object (C00059, constructor C03716, stored in
// kData_Word_2d4814_t118; the sizes are in eventModeNode) when that word is 0,
// then releases the finished slots (C03489) of the node the table gives for the handle word 2 of the event mode object
// (C03724 idx 2, HandleTable_GetValue). Returns 0. The original's a0 is not read; its frame is 0x20 with s0, s1, s2 and ra.
int32_t Game_ReleaseEventModeSlots_C03817()
{
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    const uint32_t node = eventModeNode(2u);
    Game_ReleaseFinishedSlots16_C03489(gptr<void>(node));
    return 0;
}

// orig zettai 0x001ee6b0, mugen-1 0x002076e0, mugen-2 0x001f0168, eigou-1 0x00213a00, eigou-2 0x00208420; cluster C03816
// Descriptive name. a3 selects the mode (a0..a2 are not read): when the low word of a3 is not 1 or 2 the result is 4 and nothing
// else happens. Otherwise f20 is 0.0, or for a3 not less than 2 (signed, whole register) the int word at t0 + 4 converted to
// float and divided by 1000.0 (0x447a0000); s3 is the word at t0. Then the same lazy creation as C03817 (RA handle table,
// event mode object), and Game_ReleaseSlotObject_C03493(node the table gives for word 2 of the event mode object, s3) is
// called with f12 = f20 (the callee does not take it, but the virtual functions it calls see it). Returns 0. The original keeps
// the value in f20 (saving the caller's f20 in the frame, 0x30 bytes with s0..s3, ra, f20).
int32_t Game_ReleaseEventModeSlot_C03816(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t mode, gptr<void> data)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x30u);
    auto *const ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 31u);
    t115::spillFloat(frame, 0x28u, 20u);
    if (t115::word(static_cast<uint32_t>(mode) - 1u) >= 2u) // addiu -1, sltiu 2 on the sign-extended word
        return 4;
    const float savedF20 = ctx->f[20];
    float seconds = 0.0f;
    const uint32_t index = ::ga2::field<uint32_t>(data, 0u);
    if (!(static_cast<int64_t>(mode) < 2))
        seconds = ::ga2::fdivS(static_cast<float>(::ga2::field<int32_t>(data, 4u)), std::bit_cast<float>(0x447a0000u));
    ctx->f[20] = seconds;
    const uint32_t node = eventModeNode(2u);
    ctx->f[12] = seconds;
    Game_ReleaseSlotObject_C03493(gptr<void>(node), static_cast<int32_t>(index));
    ctx->f[20] = savedF20;
    return 0;
}

// orig mugen-1 0x00204788, eigou-1 0x00210708, eigou-2 0x002053f0; cluster C03769 (no zettai or mugen-2 code)
// Descriptive name. a3 (a0..a2 are not read) selects the mode: a low word of 2 or 3 else the result is 4 and nothing else
// happens. t0 points at three words: the key (negative values kept as they are, others masked to 16 bits), the kind (compared as
// a word with 1 and 2) and a flag. `fast` is 0 for a whole-register a3 below 3, else 1 when the flag word is not zero. Then, per
// kind, the node of the event mode object's word 1 (lazy creation as C03817, the node looked up again for the second call) gets
// Game_ForwardBit1ToEntryByKey_C03475(node, key, on, fast) and Game_ForwardBit4ToSlotChild_C03476(node, key, on, fast) with
// (on of C03475, on of C03476) = (1, 0) for kind 1, (0, 1) for kind 2 and (0, 0) otherwise. Returns 0. Frame 0x40 with s0..s5 and ra.
int32_t Game_ForwardEventModeBits_C03769(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t mode, gptr<void> data)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 31u);
    if (t115::word(static_cast<uint32_t>(mode) - 2u) >= 2u)
        return 4;
    uint64_t key = t115::word(::ga2::field<uint32_t>(data, 0u)); // s2
    const uint32_t kind = ::ga2::field<uint32_t>(data, 4u);
    int64_t fast = 0;
    if (key < 0x8000000000000000ull)
        key &= 0xffffull;
    if (!(static_cast<int64_t>(mode) < 3))
        fast = ::ga2::field<uint32_t>(data, 8u) != 0u ? 1 : 0;
    const int64_t onFirst = t115::word(kind) == 1u ? 1 : 0;
    const int64_t onSecond = t115::word(kind) == 2u ? 1 : 0;
    Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(eventModeNode(1u)), static_cast<int64_t>(key), onFirst, fast);
    Game_ForwardBit4ToSlotChild_C03476(gptr<void>(eventModeNode(1u)), static_cast<int64_t>(key), onSecond, fast);
    return 0;
}
GA2_END_DISC_NS
