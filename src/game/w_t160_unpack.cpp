// Wave t160, game: unpacking the frame block at S into the statics the other routines read (C04239). Descriptive name, no
// symbol; the statics are named by their zettai addresses (kData_V<address>).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

#define V160(address) kData_V##address##_C04239_t160

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t read160(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void write160(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    void byte160(uint32_t address, uint32_t value) { ::ga2::store<uint8_t>(address, static_cast<uint8_t>(value)); }
    void half160(uint32_t address, uint32_t value) { ::ga2::store<uint16_t>(address, static_cast<uint16_t>(value)); }
    uint32_t sra160(uint32_t value, uint32_t bits) { return static_cast<uint32_t>(static_cast<int32_t>(value) >> bits); }
}

// orig zettai 0x0020a398, mugen-1 0x00223bc8, mugen-2 0x0020be48, eigou-1 0x002308c8, eigou-2 0x00224c38; cluster C04239
// The block S = {count byte, then words}. Nothing more happens when the id word of record `count` equals the last one seen.
// Else: 48 slot states age (5 counts its timer down, 1 -> 0 with timer 3, 2 -> 5, C = 0xff); `count` records of 9 words
// {id at +4: slot bits 4..9, fields 0..1, 2..3, 10..15, 16..; data +8..+0x24} fill the per slot arrays; states 4 -> 3 -> 0;
// the fixed tables after the records are copied out (three words of 2 bit values update the 3 x 16 states at U), then the
// three variable length lists. All five discs run the same code. Frame 0x70: word offset +0, mask +4, words +8 / +0xc /
// +0x10, s0..s7 +0x20..+0x58, fp +0x60.
void Game_UnpackFrameBlock_C04239()
{
    ::ga2::GuestFrame frame(0x70u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x20u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x60u, 30u);
    const uint32_t sp = frame.addr();

    const uint32_t mode = V160(2ce420);
    const uint32_t phase = read160(mode);
    write160(V160(2cdc18), 0u);
    if (phase == 2u)
    {
        write160(mode, 0u);
        write160(V160(2ce424), 0u);
    }
    const uint32_t s = V160(7eca00);
    const uint32_t records = ::ga2::load<uint8_t>(s);
    const uint32_t seen = read160(V160(2ce124));
    write160(V160(2cdc54), 0u);
    const uint32_t id = read160(s + records * 36u + 4u);
    write160(V160(2cdc60), id);
    if (id == seen)
        return;
    write160(V160(2ce124), id);

    const uint32_t states = V160(7ed708);
    const uint32_t timers = V160(7ed738);
    for (uint32_t i = 0; i < 0x30u; ++i)
    {
        int32_t state = ::ga2::load<int8_t>(states + i);
        if (state == 5)
        {
            const uint32_t timer = ::ga2::load<uint8_t>(timers + i) - 1u;
            byte160(timers + i, timer);
            if ((timer & 0xFFu) == 0u)
                byte160(states + i, 0u);
            state = ::ga2::load<int8_t>(states + i);
        }
        if (state == 1)
        {
            byte160(timers + i, 3u);
            byte160(states + i, 0u);
        }
        else if (state == 2)
            byte160(states + i, 5u);
        byte160(V160(2ce160) + i, 0xFFu);
    }

    write160(sp, 0u);
    if (records != 0u)
    {
        write160(sp + 4u, 0x00FF0000u);
        write160(sp + 4u, 0x00FFFFFFu);
        const uint32_t owners = V160(7ed798);
        uint32_t record = s + 0x20u;
        uint32_t left = records;
        do
        {
            const uint32_t words = read160(sp);
            const uint32_t word = read160(record - 0x1Cu);
            const uint32_t at = words << 2;
            const uint32_t slot = sra160(word, 4u) & 0x3Fu;
            byte160(states + slot, ::ga2::load<int8_t>(states + slot) == 3 ? 4u : 1u);
            const uint32_t low = word & 3u;
            const uint32_t high = sra160(word, 10u) & 0x3Fu;
            byte160(V160(7ed7f8) + slot, sra160(word, 2u) & 3u);
            if (low != 0u)
            {
                write160(V160(2cdc54), low);
                write160(V160(2cdc58), slot);
            }
            const uint32_t mask = read160(sp + 4u);
            const uint32_t flags = read160(at + 0x10u + s);
            const uint32_t kind = ::ga2::load<uint8_t>(at + 0x10u + s);
            const uint32_t eight = read160(at + s + 8u);
            const uint32_t twelve = read160(at + s + 0xCu);
            write160(V160(7ed888) + slot * 4u, eight & mask);
            half160(V160(7ed828) + slot * 2u, sra160(word, 16u));
            write160(V160(7ed588) + slot * 4u, twelve);
            byte160(V160(7ed7c8) + slot, flags >> 31);
            byte160(V160(7ed768) + slot, kind);
            if (kind == 0u)
                byte160(V160(2ce160) + ::ga2::load<uint8_t>(owners + slot), slot);
            const int32_t state = ::ga2::load<int8_t>(states + slot);
            const uint32_t fourteen = read160(at + s + 0x14u);
            const uint32_t eighteen = read160(at + s + 0x18u);
            byte160(owners + slot, high);
            write160(V160(7edac0) + slot * 4u, fourteen);
            write160(V160(7edb80) + slot * 4u, eighteen);
            if (state == 1)
                write160(V160(7edc40) + slot * 4u, read160(at + s + 0x1Cu));
            else
                write160(V160(7edc40) + slot * 4u, 0u);
            const uint16_t press = ::ga2::load<uint16_t>(record);
            const uint32_t held = V160(2cdcf0) + slot * 2u;
            const uint16_t previous = ::ga2::load<uint16_t>(held);
            half160(V160(2cdc90) + slot * 2u, press);
            const uint16_t next = ::ga2::load<uint16_t>(record + 2u);
            half160(held, (previous & 0x8000u) != 0u ? previous & 0x7FFFu : next);
            const uint32_t last = read160(record + 4u);
            --left;
            record += 0x24u;
            write160(V160(7ed648) + slot * 4u, last);
            write160(sp, read160(sp) + 9u);
        } while (left != 0u);
    }
    for (uint32_t i = 0; i < 0x30u; ++i)
    {
        const int32_t state = ::ga2::load<int8_t>(states + i);
        if (state == 4)
            byte160(states + i, 3u);
        else if (state == 3)
            byte160(states + i, 0u);
    }

    const uint32_t words = read160(sp);
    const uint32_t tail = s + (words << 2);
    const uint32_t eight = read160(tail + 8u);
    const uint32_t twelve = read160(tail + 0xCu);
    const uint8_t keep = ::ga2::load<uint8_t>(V160(2ce128));
    write160(V160(2cdc5c), eight);
    write160(V160(2cdc44), twelve);
    if (keep == 0u)
        write160(V160(2cdc48), read160(tail + 0x10u));
    else
        byte160(V160(2ce128), 0u);
    write160(V160(2cdc40), read160(tail + 0x14u));

    for (uint32_t row = 0; row < 3u; ++row)
    {
        const uint32_t source = tail + 0x18u + 4u * row;
        uint32_t shift = 0x1Eu;
        for (uint32_t i = 0; i < 16u; ++i, shift -= 2u)
        {
            const uint32_t at = V160(2ce130) + 16u * row + i;
            const uint32_t value = sra160(read160(source), shift & 31u) & 3u;
            if (value != 0u)
                byte160(at, value);
            else
                byte160(at, ::ga2::load<uint8_t>(at) == 3u ? 4u : 0u);
        }
    }

    uint32_t index = read160(sp) + 0xCu;
    const uint32_t first = read160(tail + 0x24u);
    const uint32_t second = read160(tail + 0x28u);
    const uint32_t third = read160(tail + 0x2Cu);
    write160(V160(2ce080), first);
    write160(V160(7ed948), second);
    write160(V160(2ce084), third);
    uint32_t table = s + (index << 2);
    for (uint32_t i = 0; i < 9u; ++i)
    {
        const uint32_t a = read160(table);
        const uint32_t b = read160(table + 0x24u);
        const uint32_t c = read160(table + 0x48u);
        const uint32_t d = read160(table + 0x6Cu);
        table += 4u;
        write160(V160(7ed950) + 4u * i, a);
        write160(V160(7ed978) + 4u * i, b);
        write160(V160(7ed9c8) + 4u * i, c);
        write160(V160(7ed9a0) + 4u * i, d);
    }

    index += 0x24u;
    const uint32_t bytes = index << 2;
    const uint32_t block = s + bytes;
    {
        const uint32_t w0C = read160(block + 0xCu);
        const uint32_t w08 = read160(block + 8u);
        const uint32_t w00 = read160(block);
        const uint32_t w14 = read160(block + 0x14u);
        const uint32_t w04 = read160(block + 4u);
        const uint32_t w10 = read160(block + 0x10u);
        write160(sp + 8u, w14);
        const uint32_t w18 = read160(block + 0x18u);
        write160(sp + 0xCu, w18);
        const uint32_t w1C = read160(block + 0x1Cu);
        const uint8_t hold = ::ga2::load<uint8_t>(V160(2ce129));
        write160(V160(2ce0ec), w08);
        write160(V160(7edab0), w00);
        write160(V160(7edab4), w04);
        write160(V160(2ce0e0), sra160(w0C, 8u));
        write160(V160(2ce0dc), w0C & 0xFFu);
        write160(V160(2ce0d8), w10);
        write160(V160(2ce0d4), w14);
        write160(V160(7edab8), w18);
        write160(V160(7edabc), w1C);
        if (hold == 0u)
            write160(V160(2cdc50), read160(block + 0x20u));
        else
            byte160(V160(2ce129), 0u);
    }
    if (::ga2::load<uint8_t>(V160(2ce12a)) != 0u)
        byte160(V160(2ce12a), 0u);
    else
        write160(V160(2cdc4c), read160(bytes + s + 0x24u));

    const uint32_t w28 = read160(block + 0x28u);
    const uint8_t bits = ::ga2::load<uint8_t>(block + 0x28u);
    const uint32_t w2C = read160(block + 0x2Cu);
    const uint32_t w30 = read160(block + 0x30u);
    const uint32_t w34 = read160(block + 0x34u);
    const uint32_t w38 = read160(block + 0x38u);
    const uint32_t w3C = read160(block + 0x3Cu);
    const uint32_t w48 = read160(block + 0x48u);
    const uint32_t w40 = read160(block + 0x40u);
    const uint32_t w44 = read160(block + 0x44u);
    write160(sp + 0x10u, w48);
    const int32_t extra = static_cast<int32_t>(read160(block + 0x4Cu));
    byte160(V160(2ce0d2), (w28 >> 2) & 1u);
    byte160(V160(2ce0d1), (w28 >> 1) & 1u);
    byte160(V160(2ce0d0), bits & 1u);
    write160(V160(2ce0f0), w2C);
    write160(V160(2ce104), w30);
    write160(V160(2ce0fc), w34);
    write160(V160(2ce100), w38);
    write160(V160(2ce108), w3C);
    write160(V160(2ce10c), w40);
    write160(V160(2ce110), w44);
    write160(V160(2ce114), w48);
    uint32_t copied = 0u;
    if (extra > 0)
    {
        uint32_t from = block + 0x50u;
        uint32_t to = V160(7ed9f0);
        uint32_t count = static_cast<uint32_t>(extra);
        do
        {
            const uint32_t value = read160(from);
            from += 4u;
            --count;
            write160(to, value);
            to += 4u;
        } while (count != 0u);
        copied = static_cast<uint32_t>(extra);
    }
    index += copied;
    const uint32_t list = s + (index << 2);
    write160(V160(2ce118), read160(list + 0x54u));
    for (uint32_t i = 0; i < 0x30u; ++i)
        write160(V160(2ce310) + 4u * i, read160(list + 0x58u + 4u * i));

    index += 0x30u;
    const uint32_t offsets = index << 2;
    const uint32_t marks = s + offsets;
    const uint32_t m0 = read160(marks + 0x5Cu);
    const uint32_t m1 = read160(marks + 0x60u);
    write160(V160(2cdc30), m0);
    write160(V160(2cdc30) + 4u, m1);
    for (uint32_t i = 0; i < 8u; ++i)
        write160(V160(2cdc70) + 4u * i, read160(marks + 0x64u + 4u * i));

    index += 0x22u;
    const uint32_t counted = s + (index << 2);
    const uint32_t w84 = read160(offsets + s + 0x84u);
    const int32_t triples = static_cast<int32_t>(read160(counted));
    write160(V160(2cdc64), w84);
    write160(V160(2cdc04), static_cast<uint32_t>(triples));
    uint32_t used = 0u;
    if (triples > 0)
    {
        uint32_t from = counted + 0xCu;
        uint32_t to = V160(7ed200) + 8u;
        uint32_t count = static_cast<uint32_t>(triples);
        do
        {
            const uint32_t a = read160(from - 8u);
            --count;
            const uint32_t b = read160(from - 4u);
            const uint32_t c = read160(from);
            from += 0xCu;
            write160(to, a);
            write160(to - 8u, b);
            write160(to - 4u, c);
            to += 0xCu;
        } while (count != 0u);
        used = static_cast<uint32_t>(triples);
    }
    const uint32_t end = index + used * 3u;
    const uint32_t trailer = s + ((end + 1u) << 2);
    const uint8_t tag = ::ga2::load<uint8_t>(trailer);
    const uint32_t t4 = read160(trailer + 4u);
    const uint32_t t8 = read160(trailer + 8u);
    const uint32_t tC = read160(trailer + 0xCu);
    byte160(V160(2cdc68), tag);
    write160(V160(2cdc10), t4);
    write160(V160(2cdc14), end + 2u);
    write160(V160(2ce0e4), t8);
    write160(V160(2ce0e8), tC);
}

GA2_END_DISC_NS
