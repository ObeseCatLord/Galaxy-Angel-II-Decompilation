// t205: small common functions (text, voice manager, BGM manager, scream bank, file text output, display lists).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxc205(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveFloatC205(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
}

// orig zettai 0x00112338, mugen-1 0x001123a0, mugen-2 0x001123b8, eigou-1 0x001123a0, eigou-2 0x001123a0; cluster C00288
// Draws aligned SJIS text without outline or flags (tail call with a3 moved to the text argument). Frame 0x10.
float Common_DrawSjisTextNoOutline_C00288(uint32_t target, int32_t size, uint32_t color, gptr<const uint8_t> text, float x,
                                          float y)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    return Common_DrawAlignedSjisText_C00277(target, size, color, 0u, 0u, text, x, y);
}

// orig zettai 0x00126bd0, mugen-1 0x00126da0, mugen-2 0x00126c50, eigou-1 0x00126f10, eigou-2 0x00126da0; cluster C00656
// Sets the manager's first word to 1 and clears the second, then initialises it (tail call). Frame 0x10.
int32_t Common_VoiceMgrReset_C00656(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        store<uint32_t>(self.addr, 1u);
        store<uint32_t>(self.addr + 4u, 0u);
    }
    return Common_VoiceMgrInit_C00649(self);
}

// orig zettai 0x00128230, mugen-1 0x00128748, mugen-2 0x001285d8, eigou-1 0x001288a8, eigou-2 0x00128748; cluster C00691
// Resets the BGM manager's state words and initialises it (tail call). The offsets differ per disc. Frame 0x10.
void Common_BgmMgrReset_C00691(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kA = 0x7864u, kB = 0x7878u, kC = 0x780cu, kD = 0x7840u, kE = 0x7844u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kA = 0xaba4u, kB = 0xabb8u, kC = 0xab4cu, kD = 0xab80u, kE = 0xab84u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kA = 0x83a4u, kB = 0x83b8u, kC = 0x834cu, kD = 0x8380u, kE = 0x8384u;
#else
    constexpr uint32_t kA = 0xd8a4u, kB = 0xd8b8u, kC = 0xd84cu, kD = 0xd880u, kE = 0xd884u;
#endif
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        const uint32_t object = self.addr;
        store<uint32_t>(object + kA, 0xffffffffu);
        store<uint32_t>(object, 1u);
        store<uint32_t>(object + kB, 0u);
        store<uint32_t>(object + 4u, 0u);
        store<uint32_t>(object + 8u, 0u);
        store<uint32_t>(object + kC, 0u);
        store<uint32_t>(object + kD, 0xffffffffu);
        store<uint32_t>(object + kE, 0u);
    }
    Common_BgmMgrInit_C00683(self);
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x00128e98, mugen-2 0x00128ce0, eigou-1 0x00128ff8, eigou-2 0x00128e98; cluster C00705
// Stops the BGM manager's current tune: with a positive fade time it starts a volume fade (unless one is running),
// otherwise it stops the sound voice, clears the state and closes the stream. A tail word or flag bit 2 forces the
// immediate stop. Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void Common_BgmMgrStop_C00705(gptr<void> self, float fadeTime)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kBase = 0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 0xffffd800u; // -0x2800
#else
    constexpr uint32_t kBase = 0x2d00u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    saveFloatC205(frame, 0x18u, 20);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr + kBase;
    store<uint32_t>(object + 0xaba4u, 0xffffffffu);
    const uint32_t tail = Common_GetTailWord4(self);
    float fade = fadeTime;
    if (tail != 0u)
        fade = 0.0f;
    const uint32_t flags = load<uint32_t>(object + 0xabb8u);
    const uint32_t idle = (flags ^ 1u) & 1u;
    if ((flags & 4u) != 0u)
        fade = 0.0f;
    if (0.0f < fade)
    {
        if (idle == 0u)
            return;
        const uint32_t volume = load<uint32_t>(object + 0xab88u);
        const uint32_t pan = load<uint32_t>(object + 0xab8cu);
        store<uint32_t>(object + 0xabbcu, 0u);
        store<uint32_t>(object + 0xabc0u, ::ga2::bitsOfFloat(fade));
        store<uint32_t>(object + 0xabb8u, 1u);
        store<uint32_t>(object + 0xab90u, volume);
        store<uint32_t>(object + 0xab94u, pan);
        store<uint32_t>(object + 0xab98u, 0u);
        store<uint32_t>(object + 0xab9cu, 0u);
        return;
    }
    (void)Game_SoundStopVoice_C04230(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(object + 0xab50u))));
    store<uint32_t>(object + 0xab80u, 0xffffffffu);
    const uint32_t stream = load<uint32_t>(object + 0xab4cu);
    store<uint32_t>(object + 0xabb8u, 0u);
    store<uint32_t>(object + 0xab84u, 0u);
    if (stream != 0u)
    {
        (void)AxlMsFileClose(sxc205(stream));
        store<uint32_t>(object + 0xab4cu, 0u);
    }
}
#endif

// orig zettai 0x0012d7d8, mugen-1 0x0012e050, mugen-2 0x0012de98, eigou-1 0x0012e1b0, eigou-2 0x0012e050; cluster C00793
// Scream bank command: 0 starts the load (tail call), 2 runs C00797 and clears the first word; every other value
// (compared as 64 bits, signed) does nothing. Frame 0x10: s0 +0, ra +8.
void Common_ScreamBankCommand_C00793(gptr<void> self, int64_t command)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        if (command == 2)
        {
            C00797(self);
            store<uint32_t>(self.addr, 0u);
            return;
        }
        if (command != 0)
            return;
    }
    (void)Common_ScreamBankStartLoad_C00794(self);
}

// orig zettai 0x00109df0, mugen-1 0x00109e50, mugen-2 0x00109e70, eigou-1 0x00109e50, eigou-2 0x00109e50; cluster C00168
// Writes `text` to the file of the descriptor word (writing back the data cache over it first), then writes the
// string the next word points at (tail call). Does nothing when the descriptor is negative and returns it.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Common_WriteTextAndSuffix_C00168(gptr<const char> text)
{
    const uint32_t descriptor = kData_Word_TextFd_t205;
    uint32_t handle, suffix, length;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
        const int32_t fd = static_cast<int32_t>(load<uint32_t>(descriptor));
        if (fd < 0)
            return fd;
        const uint32_t count = Libc_strlen(text);
        (void)Sce_WriteBackDataCacheRange_C05809(sxc205(text.addr), sxc205(text.addr + count));
        (void)sceWrite(sxc205(load<uint32_t>(descriptor)), gptr<const void>(text.addr), static_cast<int64_t>(count));
        handle = load<uint32_t>(descriptor);
        suffix = load<uint32_t>(descriptor + 4u);
        length = Libc_strlen(gptr<const char>(suffix));
    }
    return sceWrite(sxc205(handle), gptr<const void>(suffix), static_cast<int64_t>(length));
}

// orig zettai 0x00121690, mugen-1 0x001218a8, mugen-2 0x00121710, eigou-1 0x001218a8, eigou-2 0x001218a8; cluster C00582
// Adds a rectangle of four 12-byte points (x, y, color) from (x0, y0) to (x1, y1) to the sorted display list, kind 5.
// Frame 0x70: points +0, s0 +0x30, s1 +0x38, s2 +0x40, ra +0x48, f20..f23 +0x50..+0x68.
gptr<void> Common_AddDisplayRect_C00582(gptr<void> list, uint32_t color, uint64_t value, float x0, float y0, float x1,
                                        float y1)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    saveFloatC205(frame, 0x68u, 23);
    saveFloatC205(frame, 0x60u, 22);
    saveFloatC205(frame, 0x58u, 21);
    saveFloatC205(frame, 0x50u, 20);
    w114::save(frame, 0x48u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t bx0 = ::ga2::bitsOfFloat(x0), by0 = ::ga2::bitsOfFloat(y0);
    const uint32_t bx1 = ::ga2::bitsOfFloat(x1), by1 = ::ga2::bitsOfFloat(y1);
    (void)Libc_memset(gptr<void>(sp), 0, 0xcu);
    store<uint32_t>(sp, bx0);
    store<uint32_t>(sp + 0x4u, by0);
    (void)Libc_memset(gptr<void>(sp + 0xcu), 0, 0xcu);
    store<uint32_t>(sp + 0xcu, bx0);
    store<uint32_t>(sp + 0x10u, by1);
    (void)Libc_memset(gptr<void>(sp + 0x18u), 0, 0xcu);
    store<uint32_t>(sp + 0x1cu, by0);
    store<uint32_t>(sp + 0x18u, bx1);
    (void)Libc_memset(gptr<void>(sp + 0x24u), 0, 0xcu);
    store<uint32_t>(sp + 0x24u, bx1);
    store<uint32_t>(sp + 0x28u, by1);
    for (uint32_t i = 0; i < 4u; ++i)
        store<uint32_t>(sp + 8u + i * 0xcu, color);
    return Common_InsertSortedDisplayList_C00548(list, 5, 4, gptr<const void>(sp), value);
}

// orig zettai 0x00120620, mugen-1 0x00120838, mugen-2 0x001206a0, eigou-1 0x00120838, eigou-2 0x00120838; cluster C00557
// Draws every record of the circular list `list` whose flag word (+0x10) has bits 29 and 30 set, with the Z state off
// while drawing and restored from entry 0 afterwards. The position lives in the frame (the list head at +0 and +8, the
// current record at +4) and is read again after each draw. Frame 0x30: s0 +0x20, ra +0x28.
void Common_DrawSpriteList_C00557(gptr<void> list)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t sp = frame.addr(), head = list.addr;
    store<uint32_t>(sp + 8u, head);
    const uint32_t first = load<uint32_t>(head);
    store<uint32_t>(sp, head);
    store<uint32_t>(sp + 4u, first);
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x18u), gptr<uint32_t>(sp + 0x14u));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    uint32_t current = load<uint32_t>(sp + 4u);
    uint32_t end = load<uint32_t>(sp + 8u);
    while (current != end && current != 0u)
    {
        if ((load<uint32_t>(current + 0x10u) & 0x60000000u) == 0x60000000u)
        {
            Common_DrawSpriteRecord_C00529(gptr<void>(current), head);
            current = load<uint32_t>(sp + 4u);
            end = load<uint32_t>(sp + 8u);
        }
        if (current != end)
        {
            current = load<uint32_t>(current);
            store<uint32_t>(sp + 4u, current);
        }
    }
    (void)Gs_SetZStateContext(0u, load<uint32_t>(sp + 0x10u), load<uint32_t>(sp + 0x18u), load<uint32_t>(sp + 0x14u));
}
GA2_END_DISC_NS
