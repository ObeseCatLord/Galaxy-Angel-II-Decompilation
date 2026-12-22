// t193: the two routines of libmpeg that put a decoded reference picture out: _dispRefImage (C05270) and
// _dispRefImageField (C05271). Names from the SDK symbol database.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t193.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t lw193m(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    int32_t lws193m(uint32_t at) { return ::ga2::load<int32_t>(at); }
    void sw193m(uint32_t at, uint32_t value) { ::ga2::store<uint32_t>(at, value); }
    uint64_t ld193m(uint32_t at) { return ::ga2::load<uint64_t>(at); }
    void sd193m(uint32_t at, uint64_t value) { ::ga2::store<uint64_t>(at, value); }
    uint64_t sx193m(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t ge193m(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); }

    void save193m(::ga2::GuestFrame &frame, uint32_t offset, unsigned reg) { sd193m(frame.addr() + offset, ge193m(reg)); }

    // The presentation time of the request (+0x18; negative: none) goes to `slot`; with none and a count at dec+0x98 that
    // is not negative, the count advanced by half the field duration is written to own+0x10 instead (own from before),
    // and the object at dec+0x868 is read again.
    void stampTime193(uint32_t dec, uint32_t request, uint32_t slot, uint32_t &own)
    {
        const uint64_t time = ld193m(request + 0x18u);
        if (static_cast<int64_t>(time) >= 0 || lws193m(dec + 0x98u) < 0)
        {
            sd193m(slot, time);
            return;
        }
        const uint64_t duration = sx193m(static_cast<uint32_t>(ld193m(dec + 0xa0u)));
        uint32_t odd = lw193m(dec + 0x9cu);
        const uint64_t fields = ld193m(dec + 0x90u);
        const uint32_t half = static_cast<uint32_t>(duration) & 1u;
        odd = half & odd & static_cast<uint32_t>(fields);
        const uint64_t product = Libc_muldi3(fields, duration);
        const uint32_t advance = static_cast<uint32_t>(product >> 1u) + odd;
        const uint32_t count = lw193m(dec + 0x98u) + advance;
        sd193m(own + 0x10u, sx193m(count));
        const bool carry = (half & static_cast<uint32_t>(ld193m(dec + 0x90u))) != 0u;
        own = lw193m(dec + 0x868u);
        if (carry)
            sw193m(dec + 0x9cu, lw193m(dec + 0x9cu) + 1u);
    }

    // dec+0x108 == 2 with a time at dec+0x100 that is not negative: that time replaces the one in `slot`, once.
    void takeGivenTime193(uint32_t dec, uint32_t slot)
    {
        if (lw193m(dec + 0x108u) != 2u)
            return;
        const uint64_t time = ld193m(dec + 0x100u);
        if (static_cast<int64_t>(time) < 0)
            return;
        sd193m(slot, time);
        sw193m(dec + 0x108u, 0u);
        sd193m(dec + 0x100u, ~uint64_t{0});
    }

    struct Picture193
    {
        uint64_t pointer; // request +0x20
        uint64_t flags;   // the packed fields of +0x2c .. +0x40
    };
    Picture193 picture193(uint32_t request)
    {
        const uint64_t f40 = sx193m(lw193m(request + 0x40u));
        const uint64_t f3c = sx193m(lw193m(request + 0x3cu));
        const uint64_t f38 = sx193m(lw193m(request + 0x38u));
        const uint64_t f30 = sx193m(lw193m(request + 0x30u));
        const uint64_t f34 = sx193m(lw193m(request + 0x34u));
        Picture193 picture;
        picture.pointer = ld193m(request + 0x20u);
        const uint64_t f2c = sx193m(lw193m(request + 0x2cu));
        picture.flags = ((f34 << 8u) | f2c | ((f40 << 5u) | (f3c << 6u))) | ((f38 << 7u) | (f30 << 3u));
        return picture;
    }

    // Whether the caller's buffer (dec+0xf0 x dec+0xf4, or dec+0xf8 pixels) holds the picture of `request`.
    bool fits193(uint32_t dec, uint32_t request)
    {
        const int32_t height = lws193m(dec + 0xf4u);
        if (height != 0)
        {
            if (lws193m(dec + 0xf0u) < lws193m(request + 4u))
                return false;
            return !(height < lws193m(request + 8u));
        }
        const uint32_t area = lw193m(request + 0xcu) * lw193m(request + 0x10u);
        return !(lws193m(dec + 0xf8u) < static_cast<int32_t>(area));
    }

    // "the buffer is too small": formatted into the 0x100 bytes at `buffer` and given to _sceMpegError. a2..t3 are what
    // the formatter leaves.
    uint64_t sizeError193(uint64_t mpeg, uint32_t request, uint32_t buffer, uint64_t t1, uint64_t t2, uint64_t t3)
    {
        const uint64_t width = sx193m(lw193m(request + 4u));
        const uint64_t height = sx193m(lw193m(request + 8u));
        (void)sceSnprintf(gptr<char>(buffer), 0x100u, kData_Str_DispImageSize_t193, width, height, t1, t2, t3);
        return _sceMpegError(mpeg, buffer, ge193m(6u), ge193m(7u), ge193m(8u), ge193m(9u), ge193m(10u), ge193m(11u));
    }

    void convert193(uint64_t mpeg, uint32_t dec, uint32_t request)
    {
        if (lw193m(dec + 0xc4u) != 0u)
            (void)Sce_MpegColorConvert_C05275(mpeg, gptr<void>(request));
        else
            (void)_cpr8(gptr<void>(dec), gptr<void>(request));
    }

    // The first picture given out moves the state dec+8 to 2; dec+0x834 is set each time.
    void started193(uint32_t dec)
    {
        if (lw193m(dec + 8u) != 2u)
        {
            const uint32_t value = lw193m(dec + 0x128u);
            sw193m(dec + 8u, 2u);
            sw193m(dec + 0xc0u, value);
        }
        sw193m(dec + 0x834u, 1u);
    }
}

// orig zettai 0x24f670, mugen-1 0x269270, mugen-2 0x251120, eigou-1 0x275fe8, eigou-2 0x26a2e0; cluster C05270
// SDK symbol _dispRefImage (SDK symbol database match). Gives the picture of `request` out: the time and the fields of
// the request go to the object at dec+0x868 and to the decoder, then, if the caller's buffer holds the picture (else
// the size error) and the request's word +0x28 is 1, the picture is colour-converted (dec+0xc4 set) or copied (_cpr8).
// Returns _sceMpegError's result, else 1. Frame 0x190: the message at +0, s0..s7 +0x100..+0x170, ra +0x180.
uint64_t _dispRefImage(uint64_t mpeg, gptr<void> request)
{
    const uint32_t dec = static_cast<uint32_t>(mpeg), req = request.addr;
    ::ga2::GuestFrame frame(0x190u);
    for (unsigned i = 0; i < 8u; ++i)
        save193m(frame, 0x100u + 0x10u * i, 16u + i);
    save193m(frame, 0x180u, 31u);
    uint32_t own = lw193m(dec + 0x868u);
    const uint32_t timeSlot = own + 0x10u, pointerSlot = own + 0x18u, flagsSlot = own + 0x20u;
    if (lw193m(dec + 0x8cu) != 0u)
        stampTime193(dec, req, timeSlot, own);
    else
        sd193m(timeSlot, ld193m(req + 0x18u));
    takeGivenTime193(dec, timeSlot);

    const Picture193 picture = picture193(req);
    sd193m(pointerSlot, picture.pointer);
    sd193m(flagsSlot, picture.flags);
    const uint64_t timing = ld193m(own + 0x20u);
    const uint32_t count = lw193m(own + 0x10u);
    sw193m(dec + 0x98u, count);
    const uint32_t index = static_cast<uint32_t>(timing >> 5u) & 0xfu;
    const uint32_t first = lw193m(req + 0x5cu);
    const uint32_t rate = lw193m(kData_Arr_DispRate_t193 + 4u * index);
    sw193m(dec + 0xe0u, first);
    sd193m(dec + 0xa0u, static_cast<uint64_t>(rate));
    constexpr uint32_t kFrom[7] = {0x60u, 0x44u, 0x48u, 0x4cu, 0x50u, 0x54u, 0x58u};
    constexpr uint32_t kTo[7] = {0xe4u, 0xc8u, 0xccu, 0xd0u, 0xd4u, 0xd8u, 0xdcu};
    for (unsigned i = 0; i < 7u; ++i)
        sw193m(dec + kTo[i], lw193m(req + kFrom[i]));

    if (!fits193(dec, req))
        return sizeError193(mpeg, req, frame.addr(), ge193m(9u), ge193m(10u), ge193m(11u));
    if (lw193m(req + 0x28u) == 1u)
    {
        convert193(mpeg, dec, req);
        started193(dec);
    }
    return 1u;
}

// orig zettai 0x24f930, mugen-1 0x269530, mugen-2 0x2513e0, eigou-1 0x2762a8, eigou-2 0x26a5a0; cluster C05271
// SDK symbol _dispRefImageField (SDK symbol database match). The same for a pair of field pictures: the pictures are
// taken in the order first, second when dec+0x184 is 2 (then 0x40 is set in both flag words), else the other way round.
// The size check, the error and the output use `first`; both requests' +0x28 must be 1, and the output runs with the
// word +0x10 of `first` doubled. Returns _sceMpegError's result, else 1 (the second request's +0x28 when that is not 1).
// Frame 0x1b0: the message at +0, the flag bit at +0x100, two addresses at +0x104/+0x108, s0..s7 +0x110..+0x180, fp
// +0x190, ra +0x1a0.
uint64_t _dispRefImageField(uint64_t mpeg, gptr<void> first, gptr<void> second)
{
    const uint32_t dec = static_cast<uint32_t>(mpeg), req = first.addr, other = second.addr;
    ::ga2::GuestFrame frame(0x1b0u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 8u; ++i)
        save193m(frame, 0x110u + 0x10u * i, 16u + i);
    save193m(frame, 0x190u, 30u);
    save193m(frame, 0x1a0u, 31u);
    const uint32_t order = lw193m(dec + 0x184u);
    sw193m(sp + 0x100u, 0u);
    uint32_t earlier = other, later = req;
    if (order == 2u)
    {
        earlier = req;
        later = other;
        sw193m(sp + 0x100u, 0x40u);
    }
    uint32_t own = lw193m(dec + 0x868u);
    const uint32_t timed = lw193m(dec + 0x8cu);
    const uint32_t timeSlot = own + 0x10u;
    sw193m(sp + 0x104u, own + 0x18u);
    sw193m(sp + 0x108u, own + 0x20u);
    if (timed != 0u)
        stampTime193(dec, earlier, timeSlot, own);
    else
        sd193m(timeSlot, ld193m(earlier + 0x18u));
    const uint32_t timedAgain = lw193m(dec + 0x8cu);
    takeGivenTime193(dec, timeSlot);

    const Picture193 one = picture193(earlier);
    const uint32_t laterTime = own + 0x28u, laterPointer = own + 0x30u, laterFlags = own + 0x38u;
    sd193m(lw193m(sp + 0x104u), one.pointer);
    sd193m(lw193m(sp + 0x108u), one.flags);
    const uint32_t count = lw193m(own + 0x10u);
    sd193m(dec + 0xa0u, 1u);
    sw193m(dec + 0x98u, count);

    if (timedAgain != 0u)
    {
        const uint64_t time = ld193m(later + 0x18u);
        if (static_cast<int64_t>(time) >= 0 || static_cast<int32_t>(count) < 0)
            sd193m(laterTime, time);
        else
        {
            const uint64_t fields = ld193m(dec + 0x90u);
            const uint32_t odd = lw193m(dec + 0x9cu) & static_cast<uint32_t>(fields) & 1u;
            const uint32_t advance = odd + static_cast<uint32_t>(fields >> 1u);
            sd193m(own + 0x28u, sx193m(count + advance));
            const bool carry = (ld193m(dec + 0x90u) & 1u) != 0u;
            own = lw193m(dec + 0x868u);
            if (carry)
                sw193m(dec + 0x9cu, lw193m(dec + 0x9cu) + 1u);
        }
    }
    else
        sd193m(laterTime, ld193m(later + 0x18u));
    takeGivenTime193(dec, laterTime);

    const Picture193 two = picture193(later);
    const uint32_t mark = lw193m(sp + 0x100u);
    sd193m(laterPointer, two.pointer);
    sd193m(laterFlags, two.flags);
    const uint32_t laterCount = lw193m(own + 0x28u);
    sd193m(dec + 0xa0u, 1u);
    sw193m(dec + 0x98u, laterCount);
    const uint64_t oneFlags = ld193m(own + 0x20u);
    const uint32_t e0 = lw193m(earlier + 0x5cu);
    const uint64_t bit = sx193m(mark);
    const uint64_t marked = oneFlags | bit;
    const uint64_t twoFlags = ld193m(own + 0x38u);
    sw193m(dec + 0xe0u, e0);
    sd193m(own + 0x20u, marked);
    const uint32_t e4 = lw193m(earlier + 0x60u);
    sd193m(own + 0x38u, twoFlags | bit);
    sw193m(dec + 0xe4u, e4);
    sw193m(dec + 0xc8u, lw193m(earlier + 0x44u));
    sw193m(dec + 0xccu, lw193m(later + 0x48u));
    sw193m(dec + 0xd4u, lw193m(earlier + 0x50u));
    sw193m(dec + 0xd8u, lw193m(later + 0x54u));

    if (!fits193(dec, req))
        return sizeError193(mpeg, req, sp, 1u, sx193m(laterTime), sx193m(laterPointer));
    if (lw193m(req + 0x28u) != 1u)
        return 1u;
    const uint32_t otherState = lw193m(other + 0x28u);
    if (otherState != 1u)
        return sx193m(otherState);
    sw193m(req + 0x10u, lw193m(req + 0x10u) << 1u);
    convert193(mpeg, dec, req);
    sw193m(req + 0x10u, static_cast<uint32_t>(lws193m(req + 0x10u) >> 1));
    started193(dec);
    return 1u;
}
GA2_END_DISC_NS
