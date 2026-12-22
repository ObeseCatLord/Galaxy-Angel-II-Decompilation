// The ring buffer of the sound driver (t193): the transfer of the next part of the buffer to the IOP side (C05069) and
// the two address registers of a voice (C05075). Descriptive: owner and symbols are unknown.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    int32_t lw193r(uint32_t at) { return ::ga2::load<int32_t>(at); }
    uint64_t sx193r(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    int32_t add193(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)); }
    int32_t sub193(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b)); }
    // HI of `div`: a zero divisor leaves the dividend, INT32_MIN / -1 leaves 0.
    int32_t rem193(int32_t dividend, int32_t divisor)
    {
        if (divisor == 0)
            return dividend;
        if (divisor == -1)
            return 0;
        return dividend % divisor;
    }
}

// orig zettai 0x245818, mugen-1 0x25f418, mugen-2 0x2472c8, eigou-1 0x26c158, eigou-2 0x260488; cluster C05069
// Sends pending data of the object's EE ring (base +0x34, size +0x40, +0x3c bytes ending at offset +0x38), in whole
// 0x400-byte blocks, to the free part of its IOP ring (base +0x48, capacity +0x4c). The state word (+0) says which part
// is free: 1 from the position +0x58 to the end of the capacity, 2 what lies behind the address the sound driver
// reports (sceSdRemote 0x8100, voice +4), split by C05070; states 0 and 3 send nothing and return 0; other states use
// the four words as the frame has them. C05071 sends, only when both sides have 0x400 bytes; then +0x3c, +0x58 and
// +0x50 are updated by the number sent, which is returned. a3..t3 are passed on to sceSdRemote, which sends them in its
// buffer. Frame 0x30: the two destination pieces (address, length) +0..+0xc, s0 +0x10, s1 +0x18, ra +0x20.
int32_t C05069(gptr<void> obj, uint64_t unusedA1, uint64_t unusedA2, uint64_t arg3, uint64_t arg4, uint64_t arg5,
               uint64_t arg6, uint64_t arg7)
{
    const uint32_t self = obj.addr;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    const int32_t state = lw193r(self);
    if (state == 0 || state == 3)
        return 0;
    if (state == 1)
    {
        const int32_t capacity = lw193r(self + 0x4cu);
        const int32_t pos = lw193r(self + 0x58u);
        if (capacity == 0)
            trap::breakAt(kAddr_C05069 + 0x64u, kAddr_C05069 + 0x60u);
        const int32_t base = lw193r(self + 0x48u);
        ::ga2::store<int32_t>(sp + 4u, sub193(capacity, pos));
        ::ga2::store<int32_t>(sp + 8u, 0);
        ::ga2::store<int32_t>(sp + 0xcu, 0);
        ::ga2::store<int32_t>(sp, add193(base, rem193(pos, capacity)));
    }
    else if (state == 2)
    {
        const uint32_t voice = ::ga2::load<uint16_t>(self + 4u);
        const int32_t address = sceSdRemote(1u, 0x8100u, voice, arg3, arg4, arg5, arg6, arg7);
        const int32_t base = lw193r(self + 0x48u);
        const int32_t at = sub193(address & 0x00ffffff, base);
        Common_SplitRingWindow(gptr<int32_t>(sp), gptr<int32_t>(sp + 4u), gptr<int32_t>(sp + 8u),
                               gptr<int32_t>(sp + 0xcu), obj, at);
    }

    const int32_t space = lw193r(self + 0x3cu);
    const int32_t end = lw193r(self + 0x38u);
    const int32_t size = lw193r(self + 0x40u);
    const int32_t roundedUp = add193(space, 0x3ff);
    const int32_t dividend = add193(sub193(end, space), size);
    int32_t blocks = space < 0 ? roundedUp : space;
    if (size == 0)
        trap::breakAt(kAddr_C05069 + 0xf8u, kAddr_C05069 + 0xf4u);
    const int32_t ringBase = lw193r(self + 0x34u);
    blocks >>= 10;
    const int32_t len1 = lw193r(sp + 4u);
    const int32_t len2 = lw193r(sp + 0xcu);
    blocks = static_cast<int32_t>(static_cast<uint32_t>(blocks) << 10u);
    const bool enough = !(add193(len1, len2) < 0x400);
    const int32_t offset = rem193(dividend, size);
    int32_t first = sub193(size, offset);
    const int32_t from1 = add193(ringBase, offset);
    if (blocks < first)
        first = blocks;
    const int32_t second = sub193(blocks, first);

    int32_t sent = 0;
    int32_t left = space;
    if (enough && !(add193(first, second) < 0x400))
    {
        const uint32_t to2 = ::ga2::load<uint32_t>(sp + 8u);
        const uint32_t to1 = ::ga2::load<uint32_t>(sp);
        sent = Common_SifSendSplit_C05071(to1, static_cast<int64_t>(len1), to2, len2,
                                          static_cast<uint32_t>(from1), static_cast<int64_t>(first), static_cast<uint32_t>(ringBase),
                                          static_cast<int64_t>(second));
        left = lw193r(self + 0x3cu);
    }
    const int32_t fill = lw193r(self + 0x50u);
    const int32_t rest = sub193(left, sent);
    const int32_t capacity = lw193r(self + 0x4cu);
    const int32_t sum = add193(fill, sent);
    const int32_t total = lw193r(self + 0x58u);
    ::ga2::store<int32_t>(self + 0x3cu, rest);
    ::ga2::store<int32_t>(self + 0x58u, add193(total, sent));
    if (capacity == 0)
        trap::breakAt(kAddr_C05069 + 0x18cu, kAddr_C05069 + 0x188u);
    ::ga2::store<int32_t>(self + 0x50u, rem193(sum, capacity));
    return sent;
}

// orig zettai 0x246030, mugen-1 0x25fc30, mugen-2 0x247ae0, eigou-1 0x26c970, eigou-2 0x260ca0; cluster C05075
// Sets two address registers of the voice (+4) to `address` by sceSdRemote 0x8010 (entries voice | 0xf80 and
// voice | 0x1080); returns the second call's result. t0..t3 are passed on to sceSdRemote, which sends them in its
// buffer. The bytes after the tail jump are other code. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C05075(gptr<void> obj, uint64_t address, uint64_t unusedA2, uint64_t unusedA3, uint64_t arg4, uint64_t arg5,
               uint64_t arg6, uint64_t arg7)
{
    const uint32_t self = obj.addr;
    uint32_t voice = 0u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        voice = ::ga2::load<uint16_t>(self + 4u);
        (void)sceSdRemote(1u, 0x8010u, voice | 0xf80u, address, arg4, arg5, arg6, arg7);
        voice = ::ga2::load<uint16_t>(self + 4u);
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    const int32_t result = sceSdRemote(1u, 0x8010u, voice | 0x1080u, address, arg4, arg5, arg6, arg7);
    ::ga2::g_env.ctx->pc = pc;
    return result;
}
GA2_END_DISC_NS
