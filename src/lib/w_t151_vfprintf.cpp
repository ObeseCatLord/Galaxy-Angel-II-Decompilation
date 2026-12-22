// Wave t151, lib: newlib _vfprintf_r (C05686), the formatter behind printf / vfprintf.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

namespace
{
    // the frame words other code sees (the uio, its iovecs, the text buffers); the original's other locals are host locals
    constexpr uint32_t kUio = 0x10u, kUioCount = 0x14u, kUioResid = 0x18u, kIov = 0x20u, kBuf = 0x60u, kBufEnd = 0x1bcu;
    constexpr uint32_t kOx = 0x1c0u, kSoftSign = 0x1d0u, kSign = 0x1d1u, kWc = 0x1d4u, kState = 0x1d8u;
    constexpr uint32_t kExpt = 0x1dcu, kNdig = 0x1e0u;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t lw(uint32_t a) { return ::ga2::load<uint32_t>(a); }
    int32_t lb(uint32_t a) { return static_cast<int8_t>(::ga2::load<uint8_t>(a)); }
    void sw(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
    void sb(uint32_t a, uint32_t v) { ::ga2::store<uint8_t>(a, static_cast<uint8_t>(v)); }
    void setReg(unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], v); }
    bool digit(int32_t c) { return static_cast<uint32_t>(c - '0') < 10u; }
}

// orig zettai 0x26a940, mugen-1 0x286548, mugen-2 0x26c3f0, eigou-1 0x2932c8, eigou-2 0x2875b8; cluster C05686
// SDK symbol database match: _vfprintf_r (newlib; reent, stream, format, va_list of 8 byte slots). Conversions: flags - + space
// # 0, width / precision (digits or *), h l q L, c D d i e E f g G n O o p s U u x X; any other character prints itself. Only
// 'l' (and D O U) reads 64 bits: 'q' / "ll" set bit 0x20, which nothing tests. Output is gathered in an 8 entry uio and flushed
// with Libc___sprint_C05683; an unbuffered write stream is handed to Libc___sbprintf. Result: the count of characters, or -1
// when the stream cannot be set up or has its error bit (0x40). Frame 0x290.
int32_t Libc__vfprintf_r(::ga2::gptr<void> reent, ::ga2::gptr<void> fp, ::ga2::gptr<const char> format, ::ga2::gptr<void> args)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x290u);
    const uint32_t sp = frame.addr();
    constexpr uint32_t entry = kAddr_Libc__vfprintf_r;
    const uint32_t f = fp.addr;
    auto *const ctx0 = ::ga2::g_env.ctx;
    const uint32_t savedPc = ctx0->pc, savedBranch = ctx0->branch_pc;
    const bool savedSlot = ctx0->in_delay_slot;
    const __m128i savedRa = ctx0->r[31];
    // C05703, C05694, C05687 and C05688 take their arguments and return address from the guest registers
    const auto link = [&](uint32_t offset) { setReg(31u, entry + offset); };
    const auto restore = [&] {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->r[31] = savedRa;
        ctx->pc = savedPc;
        ctx->branch_pc = savedBranch;
        ctx->in_delay_slot = savedSlot;
    };
    const auto flagsOf = [&] { return static_cast<uint32_t>(::ga2::load<uint16_t>(f + 0xcu)); };

    link(0x40u);
    const uint32_t locale = Common_LoadArgumentAndReturnAddress_C05703().addr;
    const uint32_t point = lw(locale);
    uint32_t streamFlags = flagsOf();
    sw(sp + kState, 0u);
    if ((streamFlags & 8u) == 0u || lw(f + 0x10u) == 0u)
    {
        setReg(4u, widen(f));
        link(0x70u);
        const int32_t setup = Libc_SetupStreamWrite_C05694(gptr<void>(f));
        if (setup != 0)
        {
            restore();
            return -1;
        }
        streamFlags = flagsOf();
    }
    if ((streamFlags & 0x1au) == 0x0au && ::ga2::load<int16_t>(f + 0xeu) >= 0)
    {
        restore();
        return Libc___sbprintf(fp, format, args);
    }

    sw(sp + kUioResid, 0u);
    sw(sp + kUio, sp + kIov);
    sw(sp + kUioCount, 0u);
    uint32_t iov = sp + kIov;       // s3
    uint32_t fmt = format.addr;     // s2
    uint32_t ap = args.addr;        // s6
    uint32_t ret = 0u;

    const auto finish = [&]() -> int32_t {
        restore();
        return (flagsOf() & 0x40u) != 0u ? -1 : static_cast<int32_t>(ret);
    };
    const auto flush = [&]() { return Libc___sprint_C05683(widen(f), gptr<void>(sp + kUio)) == 0; };
    // one iovec; false when the flush of a full array failed
    const auto add = [&](uint32_t base, uint32_t length) {
        sw(iov + 4u, length);
        sw(iov, base);
        iov += 8u;
        const uint32_t count = lw(sp + kUioCount) + 1u;
        sw(sp + kUioResid, lw(sp + kUioResid) + length);
        sw(sp + kUioCount, count);
        if (static_cast<int32_t>(count) >= 8)
        {
            if (!flush())
                return false;
            iov = sp + kIov;
        }
        return true;
    };
    const auto pad = [&](int32_t count, uint32_t table) {
        if (count <= 0)
            return true;
        while (count > 0x10)
        {
            if (!add(table, 0x10u))
                return false;
            count -= 0x10;
        }
        return add(table, static_cast<uint32_t>(count));
    };
    const auto signChar = [&] { return ::ga2::load<uint8_t>(sp + kSign); };

    for (;;)
    {
        // literal text up to the next '%'
        const uint32_t start = fmt;
        int32_t n;
        for (;;)
        {
            const uint32_t reentNow = lw(kData_Ptr_Reent_t151);
            const uint32_t limit = lw(kData_Word_MbCurMax_t151);
            n = Libc_ascii_mbtowc(reentNow, gptr<uint32_t>(sp + kWc), gptr<uint8_t>(fmt), limit);
            if (n <= 0)
                break;
            fmt += static_cast<uint32_t>(n);
            if (lw(sp + kWc) == '%')
            {
                --fmt;
                break;
            }
        }
        const uint32_t chunk = fmt - start;
        if (chunk != 0u)
        {
            if (!add(start, chunk))
                return finish();
            ret += chunk;
        }
        if (n <= 0)
            break;

        sb(sp + kSign, 0u);
        ++fmt;
        uint32_t flags = 0u;    // s7
        int32_t width = 0;
        int32_t dprec = 0;
        int32_t precision = -1; // s4
        int32_t ch = 0;         // s1
        uint32_t cp = 0u;       // s5
        int32_t size = 0;       // fp
        int32_t expSize = 0;
        uint64_t real = 0u;     // the double argument (sp + 0x1f8)

        const auto nextSlot = [&] {
            const uint32_t slot = ap;
            ap += 8u;
            return slot;
        };
        // the integer argument of d/i and of the unsigned conversions
        const auto unsignedArg = [&]() -> uint64_t {
            const uint32_t slot = nextSlot();
            if ((flags & 0x10u) != 0u)
                return ::ga2::load<uint64_t>(slot);
            if ((flags & 0x40u) != 0u)
                return ::ga2::load<uint16_t>(slot);
            return lw(slot);
        };

        enum class Kind
        {
            Number,
            Text,
            Next,
            End
        };
        Kind kind = Kind::Text;
        uint64_t value = 0u;    // s0
        uint32_t base = 1u;     // v1: 0 octal, 1 decimal, 2 hex
        uint32_t digits = 0u;   // the hex digit table
        bool reread = true;
        for (bool parsing = true; parsing;)
        {
            if (reread)
                ch = lb(fmt++);
            reread = true;
            parsing = false;
            switch (ch)
            {
            case ' ':
                if (signChar() == 0u)
                    sb(sp + kSign, ' ');
                parsing = true;
                break;
            case '#':
                flags |= 1u;
                parsing = true;
                break;
            case '*':
                width = static_cast<int32_t>(lw(nextSlot()));
                if (width < 0)
                {
                    width = static_cast<int32_t>(0u - static_cast<uint32_t>(width));
                    flags |= 4u;
                }
                parsing = true;
                break;
            case '-':
                flags |= 4u;
                parsing = true;
                break;
            case '+':
                sb(sp + kSign, '+');
                parsing = true;
                break;
            case '.':
            {
                ch = lb(fmt++);
                if (ch == '*')
                {
                    precision = static_cast<int32_t>(lw(nextSlot()));
                }
                else
                {
                    uint32_t number = 0u;
                    while (digit(ch))
                    {
                        number = number * 10u + static_cast<uint32_t>(ch - '0');
                        ch = lb(fmt++);
                    }
                    precision = static_cast<int32_t>(number);
                    reread = false; // the character after the digits is dispatched as it is
                }
                if (precision < -1)
                    precision = -1;
                parsing = true;
                break;
            }
            case '0':
                flags |= 0x80u;
                parsing = true;
                break;
            case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
            {
                uint32_t number = 0u;
                do
                {
                    number = number * 10u + static_cast<uint32_t>(ch - '0');
                    ch = lb(fmt++);
                } while (digit(ch));
                width = static_cast<int32_t>(number);
                reread = false;
                parsing = true;
                break;
            }
            case 'L':
                flags |= 8u;
                parsing = true;
                break;
            case 'h':
                flags |= 0x40u;
                parsing = true;
                break;
            case 'l':
                if (lb(fmt) == 'l')
                {
                    ++fmt;
                    flags |= 0x20u;
                }
                else
                    flags |= 0x10u;
                parsing = true;
                break;
            case 'q':
                flags |= 0x20u;
                parsing = true;
                break;
            case 'c':
                cp = sp + kBuf;
                size = 1;
                sb(cp, ::ga2::load<uint8_t>(nextSlot()));
                sb(sp + kSign, 0u);
                break;
            case 'D':
                flags |= 0x10u;
                [[fallthrough]];
            case 'd':
            case 'i':
            {
                const uint32_t slot = nextSlot();
                if ((flags & 0x10u) != 0u)
                    value = ::ga2::load<uint64_t>(slot);
                else if ((flags & 0x40u) != 0u)
                    value = static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int16_t>(slot)));
                else
                    value = widen(lw(slot));
                if (static_cast<int64_t>(value) < 0)
                {
                    value = 0u - value;
                    sb(sp + kSign, '-');
                }
                kind = Kind::Number;
                break;
            }
            case 'E': case 'G': case 'e': case 'f': case 'g':
            {
                if (precision == -1)
                    precision = 6;
                else if ((ch == 'g' || ch == 'G') && precision == 0)
                    precision = 1;
                const uint64_t number = ::ga2::load<uint64_t>(nextSlot());
                real = number;
                if (Common_C05726(number) != 0u)
                {
                    if (Libgcc_cmpdf2(number, 0u) < 0)
                        sb(sp + kSign, '-');
                    cp = kData_Str_Inf_t151;
                    size = 3;
                    break;
                }
                if (Common_C05727(number) != 0u)
                {
                    cp = kData_Str_NaN_t151;
                    size = 3;
                    break;
                }
                flags |= 0x100u;
                setReg(4u, widen(reent.addr));
                setReg(5u, number);
                setReg(6u, widen(static_cast<uint32_t>(precision)));
                setReg(7u, widen(flags));
                setReg(8u, widen(sp + kSoftSign));
                setReg(9u, widen(sp + kExpt));
                setReg(10u, widen(static_cast<uint32_t>(ch)));
                setReg(11u, widen(sp + kNdig));
                link(0x460u);
                cp = Libc_PrintfConvertFloat_C05687(reent, number, precision, flags, gptr<char>(sp + kSoftSign),
                                                    gptr<int32_t>(sp + kExpt), ch, gptr<int32_t>(sp + kNdig))
                         .addr;
                int32_t expt = static_cast<int32_t>(lw(sp + kExpt));
                if (ch == 'g' || ch == 'G')
                {
                    if (expt < -3 || precision < expt)
                        ch = ch == 'g' ? 'e' : 'E';
                    else
                        ch = 'g';
                }
                const int32_t ndig = static_cast<int32_t>(lw(sp + kNdig));
                if (ch < 'f')
                {
                    --expt;
                    sw(sp + kExpt, static_cast<uint32_t>(expt));
                    setReg(4u, widen(sp));
                    setReg(5u, widen(static_cast<uint32_t>(expt)));
                    setReg(6u, widen(static_cast<uint32_t>(ch)));
                    link(0x4ccu);
                    expSize = Libc_PrintfExponent_C05688(gptr<char>(sp), expt, ch);
                    const int32_t digitsNow = static_cast<int32_t>(lw(sp + kNdig));
                    size = expSize + digitsNow;
                    if (digitsNow >= 2 || (flags & 1u) != 0u)
                        ++size;
                }
                else if (ch == 'f')
                {
                    if (expt <= 0)
                        size = precision + 2;
                    else if (precision != 0 || (flags & 1u) != 0u)
                        size = expt + precision + 1;
                    else
                        size = expt;
                }
                else if (expt >= ndig)
                    size = (flags & 1u) != 0u ? expt + 1 : expt;
                else
                    size = expt > 0 ? ndig + 1 : ndig - expt + 2;
                if (lb(sp + kSoftSign) != 0)
                    sb(sp + kSign, '-');
                break;
            }
            case 'n':
            {
                const uint32_t target = lw(nextSlot());
                if ((flags & 0x10u) != 0u)
                    ::ga2::store<uint64_t>(target, widen(ret));
                else if ((flags & 0x40u) != 0u)
                    ::ga2::store<uint16_t>(target, static_cast<uint16_t>(ret));
                else
                    sw(target, ret);
                kind = Kind::Next;
                break;
            }
            case 'O':
                flags |= 0x10u;
                [[fallthrough]];
            case 'o':
                value = unsignedArg();
                base = 0u;
                sb(sp + kSign, 0u);
                kind = Kind::Number;
                break;
            case 'p':
                value = widen(lw(nextSlot()));
                flags |= 2u;
                digits = kData_Str_HexLower_t151;
                base = 2u;
                ch = 'x';
                sb(sp + kSign, 0u);
                kind = Kind::Number;
                break;
            case 's':
                cp = lw(nextSlot());
                if (cp == 0u)
                    cp = kData_Str_Null_t151;
                if (precision >= 0)
                {
                    const uint32_t nul = Libc_memchr(gptr<const void>(cp), 0, static_cast<uint32_t>(precision)).addr;
                    size = precision;
                    if (nul != 0u)
                    {
                        size = static_cast<int32_t>(nul - cp);
                        if (precision < size)
                            size = precision;
                    }
                }
                else
                    size = static_cast<int32_t>(Libc_strlen(gptr<const char>(cp)));
                sb(sp + kSign, 0u);
                break;
            case 'U':
                flags |= 0x10u;
                [[fallthrough]];
            case 'u':
                value = unsignedArg();
                base = 1u;
                sb(sp + kSign, 0u);
                kind = Kind::Number;
                break;
            case 'X':
            case 'x':
                digits = ch == 'X' ? kData_Str_HexUpper_t151 : kData_Str_HexLower_t151;
                value = unsignedArg();
                base = 2u;
                if ((flags & 1u) != 0u && value != 0u)
                    flags |= 2u;
                sb(sp + kSign, 0u);
                kind = Kind::Number;
                break;
            default:
                if (ch == 0)
                {
                    kind = Kind::End;
                    break;
                }
                cp = sp + kBuf;
                size = 1;
                sb(cp, static_cast<uint32_t>(ch));
                sb(sp + kSign, 0u);
                break;
            }
        }
        if (kind == Kind::End)
            break;
        if (kind == Kind::Next)
            continue;

        if (kind == Kind::Number)
        {
            dprec = precision;
            if (precision >= 0)
                flags &= ~0x80u;
            cp = sp + kBufEnd;
            if (value != 0u || dprec != 0)
            {
                if (base == 1u)
                {
                    while (value >= 10u)
                    {
                        const uint64_t rest = Libgcc_umoddi3(value, 10u);
                        sb(--cp, static_cast<uint32_t>(rest + '0'));
                        value = Libgcc_udivdi3(value, 10u);
                    }
                    sb(--cp, static_cast<uint32_t>(value + '0'));
                }
                else if (base == 0u)
                {
                    uint32_t last;
                    do
                    {
                        last = static_cast<uint32_t>((value & 7u) + '0') & 0xffu;
                        value >>= 3u;
                        sb(--cp, last);
                    } while (value != 0u);
                    if ((flags & 1u) != 0u && last != '0')
                        sb(--cp, '0');
                }
                else
                {
                    do
                    {
                        const uint32_t nibble = static_cast<uint32_t>(value & 0xfu);
                        value >>= 4u;
                        sb(--cp, ::ga2::load<uint8_t>(digits + nibble));
                    } while (value != 0u);
                }
                // (base is 0, 1 or 2: the original's "bug in vfprintf: bad base" arm cannot be reached)
            }
            size = static_cast<int32_t>(sp + kBufEnd - cp);
        }

        // print: [blanks] sign or 0x, [zeros], precision zeros, the text, [blanks]
        int32_t realSize = size < dprec ? dprec : size;
        if (signChar() != 0u)
            ++realSize;
        else
            realSize += static_cast<int32_t>(flags & 2u);
        const uint32_t layout = flags & 0x84u;
        if (layout == 0u && !pad(width - realSize, kData_Str_Blanks_t151))
            return finish();
        if (signChar() != 0u)
        {
            if (!add(sp + kSign, 1u))
                return finish();
        }
        else if ((flags & 2u) != 0u)
        {
            sb(sp + kOx, '0');
            sb(sp + kOx + 1u, static_cast<uint32_t>(ch));
            if (!add(sp + kOx, 2u))
                return finish();
        }
        if (layout == 0x80u && !pad(width - realSize, kData_Str_Zeroes_t151))
            return finish();
        if (!pad(dprec - size, kData_Str_Zeroes_t151))
            return finish();

        if ((flags & 0x100u) == 0u)
        {
            if (!add(cp, static_cast<uint32_t>(size)))
                return finish();
        }
        else if (ch >= 'f')
        {
            const bool zero = Libgcc_cmpdf2(real, 0u) == 0;
            const int32_t expt = static_cast<int32_t>(lw(sp + kExpt));
            const auto ndig = [&] { return static_cast<int32_t>(lw(sp + kNdig)); };
            if (zero)
            {
                if (!add(kData_Str_Zero_t151, 1u))
                    return finish();
                if (static_cast<int32_t>(lw(sp + kExpt)) < ndig() || (flags & 1u) != 0u)
                {
                    if (!add(point, 1u))
                        return finish();
                    if (!pad(ndig() - 1, kData_Str_Zeroes_t151))
                        return finish();
                }
            }
            else if (expt <= 0)
            {
                if (!add(kData_Str_Zero_t151, 1u))
                    return finish();
                if (lw(sp + kExpt) != 0u || ndig() != 0)
                {
                    if (!add(point, 1u))
                        return finish();
                    if (!pad(static_cast<int32_t>(0u - lw(sp + kExpt)), kData_Str_Zeroes_t151))
                        return finish();
                    if (!add(cp, static_cast<uint32_t>(ndig())))
                        return finish();
                }
            }
            else if (expt >= ndig())
            {
                if (!add(cp, static_cast<uint32_t>(ndig())))
                    return finish();
                if (!pad(static_cast<int32_t>(lw(sp + kExpt)) - ndig(), kData_Str_Zeroes_t151))
                    return finish();
                if ((flags & 1u) != 0u && !add(kData_Str_Point_t151, 1u))
                    return finish();
            }
            else
            {
                if (!add(cp, static_cast<uint32_t>(expt)))
                    return finish();
                cp += lw(sp + kExpt);
                if (!add(kData_Str_Point_t151, 1u))
                    return finish();
                if (!add(cp, static_cast<uint32_t>(ndig()) - lw(sp + kExpt)))
                    return finish();
            }
        }
        else
        {
            const auto ndig = [&] { return static_cast<int32_t>(lw(sp + kNdig)); };
            if (ndig() >= 2 || (flags & 1u) != 0u)
            {
                sb(sp + kOx, ::ga2::load<uint8_t>(cp));
                ++cp;
                sb(sp + kOx + 1u, '.');
                if (!add(sp + kOx, 2u))
                    return finish();
                if (Libgcc_cmpdf2(real, 0u) != 0)
                {
                    if (!add(cp, static_cast<uint32_t>(ndig() - 1)))
                        return finish();
                }
                else if (!pad(ndig() - 1, kData_Str_Zeroes_t151))
                    return finish();
            }
            else if (!add(cp, 1u))
                return finish();
            if (!add(sp, static_cast<uint32_t>(expSize)))
                return finish();
        }

        if ((flags & 4u) != 0u && !pad(width - realSize, kData_Str_Blanks_t151))
            return finish();
        ret += static_cast<uint32_t>(realSize < width ? width : realSize);
        if (lw(sp + kUioResid) != 0u && !flush())
            return finish();
        sw(sp + kUioCount, 0u);
        iov = sp + kIov;
    }

    if (lw(sp + kUioResid) != 0u && !flush())
        return finish();
    sw(sp + kUioCount, 0u);
    return finish();
}

GA2_END_DISC_NS
