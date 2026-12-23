// t215: small functions: release of a voice manager, close of a sound file, two voice requests of the Scream bank,
// and the music fade-out of an event. Descriptive names unless said otherwise.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t215.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx215s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00126d00, mugen-1 0x00126ed0, mugen-2 0x00126d80, eigou-1 0x00126f90, eigou-2 0x00126ed0; cluster C00658
// Activates all slots of the object, releases its four streams (0x48 bytes apart) and clears its records. Returns the
// last call's result. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint32_t Game_ReleaseVoiceManager_C00658(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kStreams = 0xf4u;
#else
    constexpr uint32_t kStreams = 0xccu;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    Common_ActivateAllSlots(self);
    uint32_t stream = self.addr + kStreams;
    for (int32_t left = 3; left >= 0; --left)
    {
        (void)Game_ReleaseMsStream_C04443(gptr<void>(stream));
        stream += 0x48u;
    }
    return C00662(self);
}

// orig zettai 0x002477c0, mugen-1 0x002613c0, mugen-2 0x00249270, eigou-1 0x0026e128, eigou-2 0x00262430; cluster C05113
// Closes a sound source: the word +0 selects a CD stream (stop the stream, then send the RPC word +0x2c; eigou-1 omits
// the RPC while a global word is set) or a file descriptor at +0x30. Returns 1. Frame 0x10: s0 +0, ra +8.
int32_t Game_CloseSoundSource_C05113(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t s = self.addr;
    if (load<uint32_t>(s) == 0u)
    {
        (void)Game_CdStreamStop_C05228();
        (void)sceCdStStop();
#if GA2_DISC_IS(EIGOU_1)
        if (load<uint32_t>(kData_Word_StreamStopSuppress_t215) == 0u)
#endif
            (void)Sce_RpcCallWordForward_C05931(load<uint32_t>(s + 0x2cu));
    }
    else
        (void)sceClose(sx215s(load<uint32_t>(s + 0x30u)));
    return 1;
}

// orig zettai 0x0012e138, mugen-1 0x0012e9b0, mugen-2 0x0012e7f8, eigou-1 0x0012eb10, eigou-2 0x0012e9b0; cluster C00805
// Starts the sound of a voice entry (state 3 or 4 at +8, bit 3 of the flags clear): marks it (flag bits 3 and 7, +0xc
// cleared), sends the Scream command 0x1D with the entry's words, the callback and the entry as user data, then clears
// +0x24. The first argument is not used. Returns what the original leaves in v0. Frame 0x10: s0 +0, ra +8.
int32_t Game_StartVoiceEntry_C00805(uint32_t unusedA0, gptr<void> entry)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallback = 0x0012f238u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallback = 0x0012f8f8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x0012fc10u;
#else
    constexpr uint32_t kCallback = 0x0012fab0u;
#endif
    (void)unusedA0;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t e = entry.addr;
    const uint32_t busy = load<uint32_t>(e) & 8u;
    if (busy != 0u)
        return static_cast<int32_t>(busy);
    if (load<uint32_t>(e + 8u) != 4u && load<uint32_t>(e + 8u) != 3u)
        return 3;
    const uint32_t flags = load<uint32_t>(e) | 8u;
    const uint32_t index = load<uint32_t>(e + 0x18u);
    const uint32_t second = load<uint32_t>(e + 0x24u);
    store<uint32_t>(e, flags);
    const uint32_t third = load<uint32_t>(e + 0x14u);
    const uint32_t fifth = load<uint32_t>(e + 0x1cu);
    const uint32_t marked = load<uint32_t>(e) | 0x80u;
    const uint32_t sixth = load<uint32_t>(e + 0x20u);
    store<uint32_t>(e, marked);
    store<uint32_t>(e + 0xcu, 0u);
    const uint32_t first = load<uint32_t>(e + 4u);
    const uint32_t volume = load<uint32_t>(kData_Table_ScreamGroupVolume_t215 + (index << 2u));
    const int32_t result = Sce_ScreamCommand1D_C05438(first, second, third, volume, fifth, sixth, kCallback,
                                                      static_cast<uint64_t>(e));
    store<uint32_t>(e + 0x24u, 0u);
    return result;
}

// orig zettai 0x0012e3a0, mugen-1 0x0012ec18, mugen-2 0x0012ea60, eigou-1 0x0012ed78, eigou-2 0x0012ec18; cluster C00807
// Releases the voice entry the word at `slot` points to. A busy entry (flag bit 3) is flagged (bits 0 and 4); then
// `detach` != 0 (the whole register) only drops the reference, else the entry is queued again (tail call to the pool
// acquire with the entry's words). An entry with a sound at +4 has it stopped (Scream command 0x11) and goes to state
// 5. Otherwise, with `detach`, an idle entry goes to state 5 and is moved from the free list to the active list (at
// most 0x100). Returns 1 when `detach` is 0 and the entry was not busy, else 0 (or the acquire's result).
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_ReleaseVoiceEntry_C00807(gptr<void> mgr, gptr<void> slot, uint64_t detach)
{
    uint32_t a2, a3, t0, t1, t2;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t s = slot.addr;
        const uint32_t e = load<uint32_t>(s);
        if (e == 0u)
            return 0;
        if ((load<uint32_t>(e) & 8u) != 0u)
        {
            store<uint32_t>(e, load<uint32_t>(e) | 1u);
            store<uint32_t>(e, load<uint32_t>(e) | 0x10u);
            if (detach != 0u)
            {
                store<uint32_t>(s, 0u);
                return 0;
            }
            t2 = load<uint32_t>(e + 0x20u);
            a2 = load<uint32_t>(e + 0x10u);
            a3 = load<uint32_t>(e + 0x14u);
            t0 = load<uint32_t>(e + 0x18u);
            t1 = load<uint32_t>(e + 0x1cu);
        }
        else if (load<uint32_t>(e + 4u) != 0u)
        {
            (void)Sce_ScreamCommand11_C05412(load<uint32_t>(e + 4u));
            const uint32_t object = load<uint32_t>(s);
            store<uint32_t>(object + 4u, 0u);
            store<uint32_t>(object + 8u, 5u);
            if (detach == 0u)
                return 1;
            const uint32_t flags = load<uint32_t>(object);
            store<uint32_t>(s, 0u);
            store<uint32_t>(object, flags | 0x10u);
            return 0;
        }
        else
        {
            if (detach == 0u)
                return 1;
            store<uint32_t>(e + 8u, 5u);
            if ((load<uint32_t>(e) & 0x100u) != 0u)
            {
                store<uint32_t>(e, load<uint32_t>(e) | 0x10u);
                store<uint32_t>(s, 0u);
                return 0;
            }
            const uint32_t lists = kData_Obj_VoiceEntryLists_t215;
            const uint32_t active = load<uint32_t>(lists + 4u);
            if (active != 0u && load<uint32_t>(lists + 0x18u) != 0x100u)
            {
                const uint32_t sentinel = lists + 0xcu;
                const uint32_t node = load<uint32_t>(sentinel);
                uint32_t taken = 0u;
                if (node != sentinel)
                {
                    store<uint32_t>(sentinel, load<uint32_t>(node));
                    store<uint32_t>(load<uint32_t>(node) + 4u, sentinel);
                    taken = node;
                }
                if (taken != 0u)
                {
                    store<uint32_t>(taken + 4u, active);
                    store<uint32_t>(taken + 8u, e);
                    const uint32_t next = load<uint32_t>(active);
                    const uint32_t count = load<uint32_t>(lists + 0x18u);
                    store<uint32_t>(taken, next);
                    const uint32_t behind = load<uint32_t>(active);
                    store<uint32_t>(lists + 0x18u, count + 1u);
                    store<uint32_t>(behind + 4u, taken);
                    store<uint32_t>(active, taken);
                }
            }
            store<uint32_t>(s, 0u);
            return 0;
        }
    }
    return Common_PoolAcquireEntry(mgr, slot, a2, a3, t0, t1, t2);
}

// orig zettai 0x00153758, mugen-1 0x00157678, mugen-2 0x00154048, eigou-1 0x00159628, eigou-2 0x001584e8; cluster C01364
// Event 4 (the whole register) fades the background music out over half a second. The first two arguments are not
// used. Frame 0x10: ra +0.
void Game_FadeBgmOnEvent_C01364(uint32_t unusedA0, uint32_t unusedA1, uint64_t event)
{
    (void)unusedA0;
    (void)unusedA1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (event == 4u)
    {
        const gptr<void> manager(load<uint32_t>(kData_Word_BgmManager_t215));
#if GA2_DISC_IS(ZETTAI)
        Game_FadeOutBgm_C06709(manager, 0.5f);
#else // C06709 is zettai's own; the other discs call the music manager's stop
        Common_BgmMgrStop_C00705(manager, 0.5f);
#endif
    }
}
GA2_END_DISC_NS
