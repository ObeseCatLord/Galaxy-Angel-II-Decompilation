// t206: small methods: two wrappers of the text drawers, a ripple model draw, the release and fade-out of a music
// stream object. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxSmall206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x0014d870, mugen-1 0x00150d98, mugen-2 0x0014e0d8, eigou-1 0x00152608, eigou-2 0x001519b0; cluster C01299
// Draws the ripple model the word of self points to. Frame 0x10.
void Common_DrawOwnRippleModel_C01299(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kModel = 0xe6cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModel = 0x970u;
#else
    constexpr uint32_t kModel = 0xe38u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Common_DrawRippleModel_C01275(gptr<void>(load<uint32_t>(self.addr + kModel)));
}

// orig zettai 0x0021a630, mugen-1 0x00233e60, mugen-2 0x0021c0e0, eigou-1 0x00240b60, eigou-2 0x00234ed0; cluster C04443
// Releases the object's stream: its slot (+8), its stream file (+0x14) and, when +0 is not negative, its voice slot and
// that slot's bit of the slot mask. Returns 1, or 0 when +0 is negative. Frame 0x10: s0 at +0, ra at +8.
uint32_t Game_ReleaseMsStream_C04443(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    const int32_t slot = load<int32_t>(object + 8u);
    if (slot >= 0)
    {
        Axl_ReleaseMsSlot_C04414(slot);
        store<uint32_t>(object + 0xcu, 0u);
        store<uint32_t>(object + 0x10u, 0u);
    }
    const uint32_t stream = load<uint32_t>(object + 0x14u);
    if (stream != 0u)
    {
        (void)AxlMsFileClose(sxSmall206(stream));
        store<uint32_t>(object + 0x14u, 0u);
    }
    if (load<int32_t>(object) < 0)
        return 0u;
    (void)C04233(sxSmall206(load<uint32_t>(object)));
    const int32_t id = load<int32_t>(object);
    const uint32_t mask = kData_Table_MsSlotMask_t206;
    if (id >= 0 && id < load<int32_t>(mask + 0x10u))
        store<uint64_t>(mask, load<uint64_t>(mask) & ~(1ull << (static_cast<uint32_t>(id) & 63u)));
    store<uint32_t>(object + 4u, 0u);
    store<uint32_t>(object, 0xffffffffu);
    return 1u;
}

// orig zettai 0x00128388, mugen-1 0x00128918, mugen-2 0x001287a8, eigou-1 0x00128a78, eigou-2 0x00128918; cluster C00694
// Closes the stream file the object holds, if any. Returns the close's result, else 0. Frame 0x10: s0 at +0, ra at +8.
int32_t Game_CloseBgmStream_C00694(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kStream = 0x780cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStream = 0x834cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStream = 0xd84cu;
#else
    constexpr uint32_t kStream = 0xab4cu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t stream = load<uint32_t>(self.addr + kStream);
    if (stream == 0u)
        return 0;
    const int32_t result = AxlMsFileClose(sxSmall206(stream));
    store<uint32_t>(self.addr + kStream, 0u);
    return result;
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00128748; cluster C06709 (zettai only)
// Stops the music over `value` (0 when the object is busy or its flag 4 is set): a positive value starts a fade, unless
// one is already set up (flag bit 0); otherwise the voice is stopped and the stream closed at once. Frame 0x20: s0 at +0,
// s1 at +8, ra at +0x10, f20 at +0x18.
void Game_FadeOutBgm_C06709(gptr<void> self, float value)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t object = self.addr;
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(object + 0x7864u, 0xffffffffu);
    float time = value;
    if (Common_GetWord7844(self) != 0u)
        time = 0.0f;
    const uint32_t flags = load<uint32_t>(object + 0x7878u);
    if ((flags & 4u) != 0u)
        time = 0.0f;
    if (0.0f < time)
    {
        if ((flags & 1u) != 0u)
            return;
        const uint32_t first = load<uint32_t>(object + 0x7848u);
        const uint32_t second = load<uint32_t>(object + 0x784cu);
        store<float>(object + 0x787cu, 0.0f);
        store<float>(object + 0x7880u, time);
        store<uint32_t>(object + 0x7878u, 1u);
        store<uint32_t>(object + 0x7850u, first);
        store<uint32_t>(object + 0x7854u, second);
        store<uint32_t>(object + 0x7858u, 0u);
        store<uint32_t>(object + 0x785cu, 0u);
        return;
    }
    (void)Game_SoundStopVoice_C04230(static_cast<int64_t>(load<int32_t>(object + 0x7810u)));
    store<uint32_t>(object + 0x7840u, 0xffffffffu);
    const uint32_t stream = load<uint32_t>(object + 0x780cu);
    store<uint32_t>(object + 0x7878u, 0u);
    store<uint32_t>(object + 0x7844u, 0u);
    if (stream != 0u)
    {
        (void)AxlMsFileClose(sxSmall206(stream));
        store<uint32_t>(object + 0x780cu, 0u);
    }
}
#endif

// orig zettai 0x00111628, mugen-1 0x00111690, mugen-2 0x001116a8, eigou-1 0x00111690, eigou-2 0x00111690; cluster C00279
// Formatted aligned text: vsnprintf of the variable arguments (t0..t3, f14..f19 stored as the original stores them) into
// a 0x400 byte frame buffer, cut at 0x3ff, drawn at (x, y). Returns the drawer's result. Frame 0x470.
float Common_PrintAlignedText_C00279(uint32_t target, int32_t size, uint32_t color, gptr<const char> format, uint64_t a4,
                                     uint64_t a5, uint64_t a6, uint64_t a7, float x, float y, float f14, float f15,
                                     float f16, float f17, float f18, float f19)
{
    ::ga2::GuestFrame frame(0x470u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x400u, w114::kS0);
    w114::save(frame, 0x408u, w114::kS1);
    w114::save(frame, 0x410u, w114::kS2);
    w114::save(frame, 0x418u, w114::kRa);
    store<float>(sp + 0x428u, ::ga2::g_env.ctx->f[21]);
    store<float>(sp + 0x420u, ::ga2::g_env.ctx->f[20]);
    store<uint64_t>(sp + 0x450u, a4);
    store<uint64_t>(sp + 0x458u, a5);
    store<uint64_t>(sp + 0x460u, a6);
    store<uint64_t>(sp + 0x468u, a7);
    store<float>(sp + 0x438u, f14);
    store<float>(sp + 0x43cu, f15);
    store<float>(sp + 0x440u, f16);
    store<float>(sp + 0x444u, f17);
    store<float>(sp + 0x448u, f18);
    store<float>(sp + 0x44cu, f19);
    (void)Libc_vsnprintf(gptr<char>(sp), 0x3ffu, format, gptr<void>(sp + 0x450u));
    store<uint8_t>(sp + 0x3ffu, 0u);
    return Common_DrawAlignedSjisText_C00277(target, size, color, 0u, 0u, gptr<const uint8_t>(sp), x, y);
}

// orig zettai 0x00112358, mugen-1 0x001123c0, mugen-2 0x001123d8, eigou-1 0x001123c0, eigou-2 0x001123c0; cluster C00289
// Text at (x, y) with an advance of size - 4: a tail jump to the drawer (ra saved and restored in a 0x10 byte frame
// before it). The cluster's other bytes are two helpers the entry does not reach.
float Common_DrawSjisTextNarrow_C00289(uint32_t id, int32_t size, uint32_t color, gptr<const uint8_t> text, float x,
                                       float y)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
    }
    return Common_DrawSjisText_C00278(id, size, static_cast<int32_t>(static_cast<uint32_t>(size) - 4u), color, text, x, y);
}
GA2_END_DISC_NS
