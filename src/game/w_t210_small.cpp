// t210: releases, constructors and small per-frame steps of game objects.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx210s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSlgTask210 = 0x001885c0u, kSlgDraw210 = 0x00188930u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSlgTask210 = 0x00195ab0u, kSlgDraw210 = 0x00195f68u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSlgTask210 = 0x0018a060u, kSlgDraw210 = 0x0018a3d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlgTask210 = 0x0019b160u, kSlgDraw210 = 0x0019b618u;
#else
    constexpr uint32_t kSlgTask210 = 0x00196610u, kSlgDraw210 = 0x00196ac8u;
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00153f50, mugen-2 0x00154848; cluster C06773
// descriptive name: releases the save/load scene object (C01343, then the heap) and the node list (C00578 with 3) held by
// two global words, clearing each. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ReleaseSaveLoadGlobals_C06773()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t scene = load<uint32_t>(kData_Word_SaveLoadScene_t210);
    if (scene != 0u)
    {
        Game_ReleaseSaveLoadScene_C01343(gptr<void>(scene));
        (void)C00060(gptr<void>(scene));
        store<uint32_t>(kData_Word_SaveLoadScene_t210, 0u);
    }
    const uint32_t list = load<uint32_t>(kData_Word_SaveLoadList_t210);
    if (list != 0u)
    {
        Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
        store<uint32_t>(kData_Word_SaveLoadList_t210, 0u);
    }
}

// orig zettai 0x00197188, mugen-2 0x00198c28; cluster C06978
// descriptive name: builds a model object from the description number `index` of the game object's table (+0x5b4); the
// matrix, value and float are passed on to C06975 (tail call).
gptr<void> Common_CreateModelObjectByIndex_C06978(int32_t index, gptr<void> matrix, uint32_t value, float f)
{
    const uint32_t table = load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t210) + 0x5b4u);
    const uint32_t desc = load<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
    return Common_CreateModelObjectAt_C06975(gptr<void>(desc), matrix, value, f);
}
#endif

// orig zettai 0x001793e0, mugen-1 0x001840d8, mugen-2 0x0017ae80, eigou-1 0x00187ff8, eigou-2 0x00184bf8; cluster C02039
// descriptive name: copies the matrix at +0x70 into +0x90 of the model object at +0x58 (lq/sq: 16-aligned) and updates
// that model's motion with the frame time. Frame 0x10: ra +0.
void Game_CopyMatrixAndUpdateModel_C02039(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t to = load<uint32_t>(self.addr + 0x58u) + 0x90u;
    const uint32_t from = self.addr + 0x70u;
    const __m128i row0 = ::ga2::load128(from);
    const __m128i row1 = ::ga2::load128(from + 0x10u);
    const __m128i row2 = ::ga2::load128(from + 0x20u);
    const __m128i row3 = ::ga2::load128(from + 0x30u);
    ::ga2::store128(to, row0);
    ::ga2::store128(to + 0x10u, row1);
    ::ga2::store128(to + 0x20u, row2);
    ::ga2::store128(to + 0x30u, row3);
    Common_UpdateModelMotion_C00398(gptr<void>(load<uint32_t>(self.addr + 0x58u)), dt);
}

// orig zettai 0x00201b30, mugen-1 0x0021b218, mugen-2 0x002035d8, eigou-1 0x00227ed0, eigou-2 0x0021c288; cluster C04118
// AdvMode::CRmbChara (RTTI) constructor: the rambling object base with group 0x28, the vtables, the character number at
// +0x74 and cleared members (+0x80 too on mugen-1 and the eigous). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ConstructRmbChara_C04118(gptr<void> self, uint32_t character)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    Game_ConstructRamblingObj_C03857(self, 0x28u);
    const uint32_t o = self.addr;
    store<uint32_t>(o + 0x24u, kData_Vtbl_RmbChara24_t210);
    store<uint32_t>(o + 0x74u, character);
    store<uint32_t>(o + 0x8u, kData_Vtbl_RmbChara8_t210);
    store<uint32_t>(o + 0x84u, 0xffffffffu);
    store<uint32_t>(o + 0x2cu, kData_Vtbl_RmbChara2c_t210);
    store<uint32_t>(o + 0x70u, 0u);
    store<uint32_t>(o + 0x78u, 0u);
    store<uint32_t>(o + 0x7cu, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(o + 0x80u, 0u);
#endif
}

// orig zettai 0x001bf4c8, mugen-1 0x001c2f50, mugen-2 0x001c0f68, eigou-1 0x001ca4f0, eigou-2 0x001c3ae8; cluster C02962
// descriptive name: deleting destructor: drops the queue of the word +4 (C02959), releases the Cg node at +0 (owner:
// C06823 of the game object on zettai and mugen-2, its word +0x460 on mugen-1 and eigou-2, +0x500 on eigou-1) and clears
// it; with bit 0 of flags tail-calls C00060(self), else returns 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t Game_ReleaseQueueAndNode_C02962(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        if (load<uint32_t>(self.addr + 4u) != 0u)
            Game_DropQueueAndSetBankSource_C02959(self);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (load<uint32_t>(self.addr) != 0u)
        {
            const uint32_t owner = Game_GetWord458(gptr<void>(load<uint32_t>(kData_Ptr_Game_t210)));
            Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(load<uint32_t>(self.addr)));
            store<uint32_t>(self.addr, 0u);
        }
#else
        const uint32_t node = load<uint32_t>(self.addr);
        if (node != 0u)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOwner = 0x500u;
#else
            constexpr uint32_t kOwner = 0x460u;
#endif
            const uint32_t owner = load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t210) + kOwner);
            Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
            store<uint32_t>(self.addr, 0u);
        }
#endif
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00188790, mugen-1 0x00195d90, mugen-2 0x0018a230, eigou-1 0x0019b440, eigou-2 0x001968f0; cluster C02263
// descriptive name: allocates and constructs a task object (0x160 bytes, group 0x8a) with its vtables and draw function
// and the word `value` at +0x68; counts it. Mugen-1 and the eigous also set +0x70 to -1. Frame 0x30: s0 +0, s1 +8,
// s2 +0x10, s3 +0x18, ra +0x20.
gptr<void> Game_NewSlgSlotObject_C02263(uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x8au, sx210s(kSlgTask210), 0u);
    const uint32_t count = load<uint32_t>(kData_Word_ObjSerial_t210);
    store<uint32_t>(object + 0x24u, kData_Vtbl_SlgObj24_t210);
    store<uint32_t>(object + 0x8u, kData_Vtbl_SlgObj8_t210);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_SlgObj2c_t210);
    store<uint32_t>(kData_Word_ObjSerial_t210, count + 1u);
    store<uint32_t>(object + 0x50u, kSlgDraw210);
    store<uint32_t>(object + 0x68u, value);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(object + 0x70u, 0xffffffffu);
#endif
    store<uint32_t>(object + 0x6cu, 7u);
    store<uint32_t>(object + 0x64u, 0u);
    return gptr<void>(object);
}

// orig zettai 0x001f5138, mugen-1 0x0020e578, mugen-2 0x001f6bf0, eigou-1 0x0021aba0, eigou-2 0x0020f2d8; cluster C03922
// descriptive name: updates the four clump entries at +4 and the sixteen rambling objects at +0x18 that are set.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20.
void Game_UpdateRamblingEntries_C03922(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t entry = load<uint32_t>(self.addr + 4u + 4u * i);
        if (entry != 0u)
            (void)Game_UpdateClumpAt_C03691(gptr<void>(entry));
    }
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t entry = load<uint32_t>(self.addr + 0x18u + 4u * i);
        if (entry != 0u)
            Game_UpdateRamblingObj_C03913(gptr<void>(entry), dt);
    }
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001416d8, mugen-1 0x001439f8, mugen-2 0x00142118, eigou-2 0x00144658; cluster C06738
// descriptive name: releases what an omake scene holds: the sub scene at +0x108 (C06735 with 3), the block at +0x10c with
// its two pool nodes at +0x44, the Cg nodes at +0x14 and +0x98 (owner +4) and the 22 pool nodes at +0x9c.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Game_ReleaseOmakeHoldings_C06738(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t sub = load<uint32_t>(self.addr + 0x108u);
    if (sub != 0u)
        (void)Game_DestroyOmakeScene_C06735(gptr<void>(sub), 3u);
    const uint32_t block = load<uint32_t>(self.addr + 0x10cu);
    if (block != 0u)
    {
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t node = load<uint32_t>(block + 0x44u + 4u * i);
            if (node != 0u)
                Common_ReleasePoolNode_C00195(sx210s(node));
        }
        (void)C00060(gptr<void>(block));
    }
    {
        const uint32_t owner = load<uint32_t>(self.addr + 4u);
        const uint32_t node = load<uint32_t>(self.addr + 0x14u);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    {
        const uint32_t owner = load<uint32_t>(self.addr + 4u);
        const uint32_t node = load<uint32_t>(self.addr + 0x98u);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    for (uint32_t i = 0; i < 22u; ++i)
        Common_ReleasePoolNode_C00195(sx210s(load<uint32_t>(self.addr + 0x9cu + 4u * i)));
}
#endif

// orig zettai 0x00189d38, mugen-1 0x00197368, mugen-2 0x0018b7d8, eigou-1 0x0019ca18, eigou-2 0x00197ec8; cluster C02300
// descriptive name: sets +0xd0 of the model object at +0x60 to 1 or 0 by the game state (C06822 on zettai and mugen-2; the
// game object's word +0x450, +0x4f0 on eigou-1, elsewhere) and updates its motion.
// Frame 0x20 (zettai, mugen-2: s0 +0, ra +8, f20 +0x10), else 0x10 (ra +0).
void Game_SetModelStateAndUpdate_C02300(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t state = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Game_t210)));
#else
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x4f0u;
#else
    constexpr uint32_t kState = 0x450u;
#endif
    const uint32_t state = load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t210) + kState);
#endif
    const uint32_t model = load<uint32_t>(self.addr + 0x60u);
    store<uint32_t>(model + 0xd0u, state != 0u ? 1u : 0u);
    Common_UpdateModelMotion_C00398(gptr<void>(model), dt);
}

// orig zettai 0x0018a738, mugen-1 0x00197ce8, mugen-2 0x0018c1d8, eigou-1 0x0019d398, eigou-2 0x00198848; cluster C02308
// descriptive name: draws the sprite (a3) when the unit record (t0 + 0x60) is shown (+0x2c == 5), has a target (+0x40)
// and the condition number `kind` (8..40) holds for its state (+0x3c) and the target's counters. a0 and a1 are not used.
// The eigous test other counters. Frame 0x10: ra +0.
void Game_DrawSpriteOnCondition_C02308(uint64_t unused0, uint64_t unused1, uint32_t kind, gptr<void> sprite,
                                       gptr<void> self)
{
    (void)unused0;
    (void)unused1;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCounterA = 0x998u, kCounterB = 0x990u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounterA = 0xb78u, kCounterB = 0xb70u;
#else
    constexpr uint32_t kCounterA = 0xa78u, kCounterB = 0xa70u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t record = self.addr + 0x60u;
    if (load<uint32_t>(record + 0x2cu) != 5u)
        return;
    const uint32_t target = load<uint32_t>(record + 0x40u);
    if (target == 0u)
        return;
    if (kind - 8u >= 0x21u)
        return;
    const auto state = [&] { return load<uint32_t>(record + 0x3cu); };
    const auto counter = [&](uint32_t offset) { return load<int32_t>(target + offset); };
    bool draw = false;
    switch (kind)
    {
    case 8u:
    case 9u:
        draw = state() == 0u;
        break;
    case 33u:
    case 37u:
        draw = state() == 1u;
        break;
    case 34u:
    case 38u:
        draw = state() == 2u;
        break;
    case 35u:
        draw = state() == 3u && counter(kCounterA) > 0;
        break;
    case 36u:
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        draw = state() == 4u && (load<uint32_t>(target + 0x170u) == 3u || counter(kCounterB) > 0);
#else
        draw = state() == 4u && counter(kCounterB) > 0;
#endif
        break;
    case 39u:
        draw = state() == 3u && counter(kCounterA) < 0x5f;
        break;
    case 40u:
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        draw = state() == 4u && (load<uint32_t>(target + 0x170u) == 3u || counter(kCounterB) < 0x5f);
#else
        draw = state() == 4u && counter(kCounterB) < 0x5f;
#endif
        break;
    default:
        break;
    }
    if (draw)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001bb130, mugen-1 0x001bcc78, mugen-2 0x001bcbd0, eigou-1 0x001c27a0, eigou-2 0x001bd810; cluster C02764
// Draws one sprite of the remaining-time display (kinds 2..7: the digits of minutes, seconds and hundredths of the time
// left, each digit selects the reference stored at self +0x84; any other kind draws the sprite as it is), unless the
// display is off.
void Game_DrawRemainingTimeDigit_C02764(uint64_t unused0, uint64_t unused1, uint32_t kind, gptr<void> sprite, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBlocked = 0x600u, kShown = 0x5fcu, kStart = 0x604u, kEnd = 0x608u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlocked = 0xb98u, kShown = 0xb94u, kStart = 0xb9cu, kEnd = 0xba0u;
#else
    constexpr uint32_t kBlocked = 0xa8cu, kShown = 0xa88u, kStart = 0xa90u, kEnd = 0xa94u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);

    uint32_t game = load<uint32_t>(kData_Ptr_Game_t210);
    if (load<uint32_t>(game + kBlocked) != 0u || load<uint32_t>(game + kShown) == 0u)
        return;
    if (Game_TestWord700Bit2(gptr<void>(game)) != 0u)
        return;
    game = load<uint32_t>(kData_Ptr_Game_t210);
    const float start = load<float>(game + kStart);
    float left = load<float>(game + kEnd) - start;
    if (left < 0.0f)
        left = 0.0f;

    const uint32_t part = kind - 2u;
    if (part < 6u)
    {
        int32_t digit;
        if (part == 0u)
            digit = ::ga2::cvtWS(::ga2::fdivS(left, 60.0f)) / 10;
        else if (part == 1u)
        {
            const float minutes = ::ga2::fdivS(left, 60.0f);
            const float tens = ::ga2::fdivS(minutes, 10.0f);
            digit = ::ga2::cvtWS(minutes) - ::ga2::cvtWS(tens) * 10;
        }
        else if (part == 2u)
            digit = (::ga2::cvtWS(left) % 60) / 10;
        else if (part == 3u)
            digit = (::ga2::cvtWS(left) % 60) % 10;
        else
        {
            const float fraction = left - static_cast<float>(::ga2::cvtWS(left));
            if (part == 4u)
                digit = ::ga2::cvtWS(fraction * 10.0f);
            else
            {
                const float tenths = fraction * 10.0f;
                const float hundredths = fraction * 100.0f;
                const uint32_t above = static_cast<uint32_t>(::ga2::cvtWS(tenths)) * 10u;
                digit = ::ga2::cvtWS(hundredths - static_cast<float>(static_cast<int32_t>(above)));
            }
        }
        const uint32_t entry = self.addr + 0x84u + static_cast<uint32_t>(digit) * 4u;
        (void)Common_ReplaceReference_C00617(unused0, unused1, sx210s(load<uint32_t>(entry)));
    }
    Common_DrawSpriteObject_C00527(sprite);
}
GA2_END_DISC_NS
