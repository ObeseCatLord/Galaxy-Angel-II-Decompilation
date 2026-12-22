// Wave t161, sdk: functions that wait on the kernel or test COP0 Status: C05812 (Status.IE inverted), C05036 (stores the IPU
// feed's written end under its semaphore), C05082 (free spans of a ring under its semaphore), C05826 (DelayThread) and C05029
// (refills the to-IPU DMA chain). Names are descriptive except DelayThread (SDK symbol database).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // lw / addiu results are sign-extended into the 64-bit argument register
    uint64_t sx161(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // the IPU feed state's fields lie four bytes later on eigou-1
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFeedShift161 = 4u;
#else
    constexpr uint32_t kFeedShift161 = 0u;
#endif
    constexpr uint32_t kFeedData161 = kData_Obj_IpuFeed_t161 + 0x68u + kFeedShift161;
    constexpr uint32_t kFeedLimit161 = kData_Obj_IpuFeed_t161 + 0x6cu + kFeedShift161;
    constexpr uint32_t kFeedEnd161 = kData_Obj_IpuFeed_t161 + 0x70u + kFeedShift161;
    constexpr uint32_t kFeedCursor161 = kData_Obj_IpuFeed_t161 + 0x74u + kFeedShift161;
}

// orig zettai 0x002701f0, mugen-1 0x0028bdf0, mugen-2 0x00271cb0, eigou-1 0x00298b70, eigou-2 0x0028ce70; cluster C05812
// Descriptive name: 1 when COP0 Status bit 0 (IE) is clear, else 0.
int32_t Sce_StatusIeClear_C05812()
{
    return static_cast<int32_t>((::ga2::cop0::status() ^ 1u) & 1u);
}

// orig zettai 0x002447e8, mugen-1 0x0025e3e8, mugen-2 0x00246298, eigou-1 0x0026b0f0, eigou-2 0x0025f458; cluster C05036
// Descriptive name: waits on the IPU feed semaphore, stores a0 as the feed's written end, and tail-calls SignalSema (the
// semaphore word is read again). Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SetIpuFeedEnd_C05036(uint32_t end)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        (void)WaitSema(sx161(load<uint32_t>(kData_Word_IpuFeedSema_t161)));
    }
    const uint32_t semaphore = load<uint32_t>(kData_Word_IpuFeedSema_t161);
    store<uint32_t>(kFeedEnd161, end);
    return SignalSema(sx161(semaphore));
}

// orig zettai 0x00246390, mugen-1 0x0025ff90, mugen-2 0x00247e40, eigou-1 0x0026ccd0, eigou-2 0x00261000; cluster C05082
// Descriptive name: under the semaphore self +0x40, splits the free room of the ring at self (+0 base, +8 blocks of 0x400,
// +0xc, +0x10, +0x14 positions, +0x18 size) into at most two spans: (*first, *firstSize) from the write position and
// (*second, *secondSize) from the base. The write position is (((+0xc) + (+0x10)) << 10) + (+0x14), modulo +0x18 (`break 0, 7`
// on a zero size; the code goes on with HI = the dividend); the room is (((+8) - (+0x10)) << 10) - 0x800 - (+0x14). Tail call of
// SignalSema. Frame 0x30: s0 .. s4 at +0 .. +0x20, ra at +0x28.
int32_t Game_GetRingSpans_C05082(gptr<void> self, gptr<uint32_t> first, gptr<uint32_t> firstSize, gptr<uint32_t> second,
                                 gptr<uint32_t> secondSize)
{
    constexpr uint32_t kTrapBranch = 0x58u; // beql at zettai 0x2463e8 (entry 0x246390)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x28, w114::kRa);
        (void)WaitSema(sx161(field<uint32_t>(self, 0x40u)));
        const uint32_t block = field<uint32_t>(self, 0xcu);
        const uint32_t tail = field<uint32_t>(self, 0x10u);
        const uint32_t offset = field<uint32_t>(self, 0x14u);
        const uint32_t size = field<uint32_t>(self, 0x18u);
        const uint32_t blocks = field<uint32_t>(self, 0x8u);
        const int32_t position = static_cast<int32_t>(((block + tail) << 10) + offset);
        int32_t remainder = position;
        if (size == 0u)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                const uint32_t branch = kAddr_Game_GetRingSpans_C05082 + kTrapBranch;
                ctx->lo = position < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(position));
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = branch;
                ctx->pc = branch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
        }
        else if (size == 0xffffffffu && position == std::numeric_limits<int32_t>::min())
            remainder = 0;
        else
            remainder = position % static_cast<int32_t>(size);
        const uint32_t rem = static_cast<uint32_t>(remainder);
        const uint32_t room = ((blocks - tail) << 10) - 0x800u - offset;
        const uint32_t toEnd = size - rem;
        if (static_cast<int32_t>(toEnd) < static_cast<int32_t>(room))
        {
            store<uint32_t>(firstSize.addr, toEnd);
            const uint32_t base = field<uint32_t>(self, 0x0u);
            const uint32_t length = field<uint32_t>(self, 0x18u);
            store<uint32_t>(first.addr, base + rem);
            store<uint32_t>(second.addr, base);
            store<uint32_t>(secondSize.addr, room - (length - rem));
        }
        else
        {
            const uint32_t base = field<uint32_t>(self, 0x0u);
            store<uint32_t>(firstSize.addr, room);
            store<uint32_t>(secondSize.addr, 0u);
            store<uint32_t>(first.addr, base + rem);
            store<uint32_t>(second.addr, 0u);
        }
    }
    return SignalSema(sx161(field<uint32_t>(self, 0x40u)));
}

// orig zettai 0x00270798, mugen-1 0x0028c398, mugen-2 0x00272258, eigou-1 0x00299118, eigou-2 0x0028d418; cluster C05826
// DelayThread (SDK symbol database match). With COP0 Status.EIE clear: 0x80008008. Else a semaphore (max 1, count 0, option the
// name string) from the 0x20 bytes at the frame base, an alarm after the bus clock ticks of `microseconds` whose handler
// (_DelayThreadHandler) signals it, WaitSema, DeleteSema, 0. A failed CreateSema gives 0x80008003; a failed SetTimerAlarm
// deletes the semaphore and returns its error. Frame 0x50: semaphore parameter +0, s0 +0x20, s1 +0x30, ra +0x40.
int32_t DelayThread(uint64_t microseconds)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kName = 0x005033c0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kName = 0x004e7490u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kName = 0x00511c30u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kName = 0x00504850u;
#else
    constexpr uint32_t kName = 0x004e57f0u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30, w114::kS1);
    w114::save(frame, 0x40, w114::kRa);
    w114::save(frame, 0x20, w114::kS0);
    if ((::ga2::cop0::status() & 0x10000u) == 0u)
        return static_cast<int32_t>(0x80008008u);
    store<uint32_t>(frame.addr() + 0x4u, 1u);
    store<uint32_t>(frame.addr() + 0x14u, kName);
    store<uint32_t>(frame.addr() + 0x8u, 0u);
    const int32_t semaphore = CreateSema(sx161(frame.addr()));
    if (semaphore < 0)
        return static_cast<int32_t>(0x80008003u);
    const uint64_t ticks = Sce_SecUsecToBusClockTicks_C06021(0u, microseconds);
    const int32_t alarm = SetTimerAlarm(ticks, kAddr__DelayThreadHandler, static_cast<uint32_t>(semaphore));
    if (alarm < 0)
    {
        (void)DeleteSema(static_cast<uint64_t>(static_cast<int64_t>(semaphore)));
        return alarm;
    }
    (void)WaitSema(static_cast<uint64_t>(static_cast<int64_t>(semaphore)));
    (void)DeleteSema(static_cast<uint64_t>(static_cast<int64_t>(semaphore)));
    return 0;
}

// orig zettai 0x00244338, mugen-1 0x0025df38, mugen-2 0x00245de8, eigou-1 0x0026ac40, eigou-2 0x0025efa8; cluster C05029
// Descriptive name: unless the to-IPU channel (D4_CHCR bit 8) is busy, takes under the feed semaphore the quadwords between the
// cursor and the written end (rounded up when the end is the limit), advances the cursor (at most to the limit), builds up to
// 33 DMA tags of at most 0xfff4 quadwords (`cnt` id 3 while more follow, `refe` id 0 last) in the tag buffer through its
// uncached view, clears D4_QWC and D4_MADR, sets D4_TADR and starts the chain (tail call Dma_WriteToIpuChcr 0x30000105).
// Frame 0x50: s0 .. s7 at +0 .. +0x38, ra at +0x40, popped before the tail call.
void Game_StartIpuFeedDma_C05029()
{
    if ((load<uint32_t>(0x1000b400u) & 0x100u) != 0u)
        return;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x28, w114::kS5);
        w114::save(frame, 0x30, 22u);
        w114::save(frame, 0x38, 23u);
        w114::save(frame, 0x40, w114::kRa);
        (void)WaitSema(sx161(load<uint32_t>(kData_Word_IpuFeedSema_t161)));
        const uint32_t cursor = load<uint32_t>(kFeedCursor161);
        const uint32_t end = load<uint32_t>(kFeedEnd161);
        uint32_t tag = (kData_Buf_IpuTags_t161 & 0x0fffffffu) | 0x20000000u;
        const uint32_t data = load<uint32_t>(kFeedData161);
        const uint32_t bytes = end - cursor;
        const uint32_t limit = load<uint32_t>(kFeedLimit161);
        const uint32_t biased = static_cast<int32_t>(bytes) < 0 ? bytes + 0xfu : bytes;
        uint32_t source = data + cursor;
        int32_t qwords = static_cast<int32_t>(biased) >> 4;
        if (end == limit)
        {
            const uint32_t rest = bytes - (static_cast<uint32_t>(qwords) << 4);
            qwords += 0 < static_cast<int32_t>(rest) ? 1 : 0;
        }
        (void)SignalSema(sx161(load<uint32_t>(kData_Word_IpuFeedSema_t161)));
        if (qwords <= 0)
            return;
        const uint32_t advanced = load<uint32_t>(kFeedCursor161) + (static_cast<uint32_t>(qwords) << 4);
        uint32_t next = load<uint32_t>(kFeedLimit161);
        if (!(static_cast<int32_t>(next) < static_cast<int32_t>(advanced)))
            next = advanced;
        store<uint32_t>(kFeedCursor161, next);
        for (int32_t turn = 0; turn < 0x21; ++turn)
        {
            int32_t count = qwords;
            uint32_t id = 0u;
            if (0xfff4 < qwords)
            {
                count = 0xfff4;
                id = 3u;
            }
            const uint32_t at = tag;
            tag += 0x10u;
            Dma_PackTagAddrIdQwc(gptr<uint64_t>(at), source & 0x0fffffffu, id, static_cast<uint32_t>(count));
            qwords -= count;
            source += static_cast<uint32_t>(count) << 4;
            if (!(qwords > 0))
                break;
        }
        store<uint32_t>(0x1000b420u, 0u);
        store<uint32_t>(0x1000b410u, 0u);
        store<uint32_t>(0x1000b430u, kData_Buf_IpuTags_t161 & 0x0fffffffu);
    }
    (void)Dma_WriteToIpuChcr(0x30000105u);
}

GA2_END_DISC_NS
