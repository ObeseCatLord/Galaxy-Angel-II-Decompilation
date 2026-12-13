// Functions of the game proper that apply one of the Cg_ setters (common library) to the objects of a list: the object keeps
// the list's begin and end pointers at +4 and +8 (one word per object pointer) and reaches the Cg manager through the global
// pointer kData_GamePtr_2cca6c (manager at +0x460, +0x500 on eigou-1). Only mugen-1, eigou-1 and eigou-2 have these
// functions. Each pass re-reads the list end, the global pointer and the fields the way the original does, because the
// setter is a call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffMgr = 0x500;
#else
    constexpr uint32_t kOffMgr = 0x460;
#endif

    // The Cg manager: the word at kOffMgr of the object the global pointer names.
    gptr<void> cgManager()
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        return gptr<void>(field<uint32_t>(game, kOffMgr));
    }
}

// orig mugen-1 0x001633c0, eigou-1 0x00165408, eigou-2 0x00163e38; cluster 1633
// Sets (flag != 0) or clears bit 0 of the word at +0x1c, then calls Cg_SetVisible once per list entry with that bit as the
// flag; the object is always the one the index word at +0x10 selects from the current list begin (every pass).
void Game_SetCgListVisible(gptr<void> self, int32_t flag)
{
    if (flag != 0)
        field<uint32_t>(self, 0x1C) = field<uint32_t>(self, 0x1C) | 1u;
    else
        field<uint32_t>(self, 0x1C) = field<uint32_t>(self, 0x1C) & 0xfffffffeu;
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    uint32_t base = cur;
    for (;;)
    {
        const uint32_t idx = field<uint32_t>(self, 0x10);
        cur = cur + 4u;
        const gptr<void> mgr = cgManager();
        const uint32_t bit = field<uint32_t>(self, 0x1C) & 1u;
        const gptr<void> obj(field<uint32_t>(gptr<void>(base + idx * 4u), 0));
        Cg_SetVisible(mgr, obj, static_cast<int32_t>(bit));
        if (cur == field<uint32_t>(self, 8))
            break;
        base = field<uint32_t>(self, 4);
    }
}

// orig mugen-1 0x00163458, eigou-1 0x001654a0, eigou-2 0x00163ed0; cluster 1634
// For every list entry: Cg_SetPosition(x - float at +0x14, y - float at +0x18, manager, entry).
void Game_SetCgListPositions(gptr<void> self, float x, float y)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const float f12 = x - field<float>(self, 0x14);
        const float f13 = y - field<float>(self, 0x18);
        const gptr<void> mgr = cgManager();
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        cur = cur + 4u;
        Cg_SetPosition(f12, f13, mgr, obj);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig mugen-1 0x001634e8, eigou-1 0x00165530, eigou-2 0x00163f60; cluster 1635
// For every list entry: Cg_SetFloats54(0.0, 0.0, value, manager, entry).
void Game_SetCgListFloats54(gptr<void> self, float value)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    const float zero = 0.0f; // mtc1 $zero
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        cur = cur + 4u;
        Cg_SetFloats54(zero, zero, value, mgr, obj);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig mugen-1 0x00163608, eigou-1 0x00165650, eigou-2 0x00164080; cluster 1637
// Cg_GetColor(manager, the entry the index word at +0x10 selects from the list begin at +4, out); returns its result.
uint32_t Game_GetCgListColor(gptr<void> self, gptr<uint8_t> out)
{
    const gptr<void> mgr = cgManager();
    const uint32_t idx = field<uint32_t>(self, 0x10);
    const uint32_t begin = field<uint32_t>(self, 4);
    const gptr<void> obj(field<uint32_t>(gptr<void>(begin + idx * 4u), 0));
    return Cg_GetColor(mgr, obj, out);
}

// orig mugen-1 0x00163648, eigou-1 0x00165690, eigou-2 0x001640c0; cluster 1638
// For every list entry: Cg_SetColorBytes(manager, entry, rgba). (The original spills rgba through an unaligned stack copy.)
void Game_SetCgListColor(gptr<void> self, uint32_t rgba)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        cur = cur + 4u;
        Cg_SetColorBytes(mgr, obj, rgba);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig mugen-1 0x00192878, eigou-1 0x00197f00, eigou-2 0x001933d8; cluster 2220
// When the word at +0x16c is 10 (0x14 on eigou-1): the float at +0x6e0 (+0x7c0 on eigou-1). Otherwise: the float at +0x24 of
// the object the word at +0x20 of the record Common_CurrentRecordWord4(word at +0x68c (+0x76c on eigou-1)) names.
// The guest entry publishes the saved return address and the registers passed through the record lookup JAL.
float Game_GetFloatByState16C(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14, kOffA = 0x7C0, kOffB = 0x76C;
#else
    constexpr uint32_t kState = 0xA, kOffA = 0x6E0, kOffB = 0x68C;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_GetFloatByState16C;
    if (!ctx || ctx->pc != entry)
#endif
    {
        if (field<uint32_t>(self, 0x16C) == kState)
            return field<float>(self, kOffA);
        const auto handle = field<uint32_t>(self, kOffB);
        const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(handle));
        const uint32_t obj = field<uint32_t>(gptr<void>(rec), 0x20);
        return field<float>(gptr<void>(obj), 0x24);
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto word = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    uint32_t frame = static_cast<uint32_t>(low(29)) - 0x10u;
    put(29, word(frame));
    ::ga2::store<uint64_t>(frame, low(31));
    const uint32_t state = field<uint32_t>(self, 0x16C);
    put(2, word(state ^ kState));
    if (state == kState)
    {
        ctx->pc = entry + 0x14u;
        ctx->branch_pc = entry + 0x10u;
        ctx->in_delay_slot = true;
        ctx->f[0] = field<float>(self, kOffA);
    }
    else
    {
        put(31, entry + 0x20u);
        ctx->pc = entry + 0x1cu;
        ctx->branch_pc = entry + 0x18u;
        ctx->in_delay_slot = true;
        put(4, word(field<uint32_t>(self, kOffB)));
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Common_CurrentRecordWord4;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(static_cast<uint32_t>(low(4))));
        ctx->pc = entry + 0x20u;
        const uint32_t obj = field<uint32_t>(gptr<void>(rec), 0x20);
        put(3, word(obj));
        ctx->pc = entry + 0x24u;
        ctx->f[0] = field<float>(gptr<void>(obj), 0x24);
        frame = static_cast<uint32_t>(low(29));
    }
    ctx->pc = entry + 0x28u;
    ctx->in_delay_slot = false;
    const uint64_t savedRa = ::ga2::load<uint64_t>(frame);
    put(31, savedRa);
    put(29, word(frame + 0x10u));
    ctx->branch_pc = entry + 0x2cu;
    ctx->pc = static_cast<uint32_t>(savedRa);
    return ctx->f[0];
#endif
}
GA2_END_DISC_NS
