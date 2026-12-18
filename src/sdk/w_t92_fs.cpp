// SDK-area function of wave t92: _sceFs_Rcv_Intr (C05889), the SDK symbol database match for the receive callback of the Fs RPC
// service. It runs in interrupt context (it signals a semaphore with iSignalSema). The records are 0x440 byte blocks of a table
// read through the uncached view (| 0x20000000); the unaligned loads and stores of the listing (lwl / lwr, ldl / ldr, sdl / sdr)
// move the bytes of the addressed words, so they are byte copies here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t92.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // lwl / lwr (or lw): the word at an address of any alignment.
    uint32_t readWord(uint32_t address)
    {
        uint32_t value;
        std::memcpy(&value, &at<uint8_t>(address), 4);
        return value;
    }

    // Four doublewords are loaded (ldl / ldr or ld) and then stored (sdl / sdr or sd): 32 bytes, all read before the first write.
    void moveBlock32(uint32_t to, uint32_t from)
    {
        uint8_t block[32];
        std::memcpy(block, &at<uint8_t>(from), 32);
        std::memcpy(&at<uint8_t>(to), block, 32);
    }

    // The byte copy loops of the case for the type 2: each byte goes to the uncached view and to the plain address of the
    // destination; the count word is read again after every byte (the destination may overlap the record).
    void copyBytesTwice(uint32_t record, uint32_t countOffset, uint32_t destination, uint32_t source)
    {
        int32_t index = 0;
        do
        {
            const uint8_t byte = at<uint8_t>(source + static_cast<uint32_t>(index));
            at<uint8_t>((destination | 0x20000000u) + static_cast<uint32_t>(index)) = byte;
            at<uint8_t>(destination + static_cast<uint32_t>(index)) = byte;
            index += 1;
        } while (index < static_cast<int32_t>(at<uint32_t>(record + countOffset)));
    }
}

// orig zettai 0x00273e38, mugen-1 0x0028fa38, mugen-2 0x002758f8, eigou-1 0x0029c7b8, eigou-2 0x00290ab8; cluster C05889
// _sceFs_Rcv_Intr (SDK symbol match). The record number is the word +0xc of the argument when the word kData_Word_2d25c0_t92 is not 0,
// else 0 (stored to kData_Word_2d25b8_t92); the record is at (kData_Records_833100_t92 + number * 0x440) | 0x20000000. Its first
// four words (any alignment) are a code w0, the type, a destination pointer and a count. With w0 not negative, `count` bytes of the
// record +0x10 go to the destination (Libc_memcpy). Then the type decides (the listing's jump table, read on every disc: the table index
// is type - 2, below 0x19; the entries for 2, 0xb, 0xc, 0x17, 0x19 and 0x1a differ from the default, which is the same address on
// every disc relative to the function):
//  2: two byte lists (counts +0x14 / +0x18, destinations +0x1c / +0x20, bytes from +0x24 / +0x64), each stored through the uncached
//     view and the plain address, run only for a positive count;
//  0xb: with the word the destination points to positive, 0x144 bytes of the record from +0x18 go to the pointer at +0x14 (ten blocks
//     of 32 bytes, then one word);
//  0xc: 0x40 bytes from +0x18 go to the pointer at +0x14 (two blocks of 32 bytes);
//  0x17, 0x19, 0x1a: the count at +0x18 clamped to 0x400 (unsigned) bytes of +0x1c go to the pointer at +0x14 (Libc_memcpy).
// Then with w0 not negative iSignalSema(w0); with w0 negative the id -w0 is looked for in the word table kData_Words_2d2538_t92
// (entry 0 first, then entries 1..0x1f) and the first equal entry becomes -1 (no signal). The original leaves the semaphore result
// in v0; it is not a documented value, so the function has no result here.
void _sceFs_Rcv_Intr(gptr<void> self)
{
    uint32_t number = 0u;
    if (at<uint32_t>(kData_Word_2d25c0_t92) != 0u)
        number = field<uint32_t>(self, 0xC);
    at<uint32_t>(kData_Word_2d25b8_t92) = number;
    const uint32_t record = (number * 0x440u + kData_Records_833100_t92) | 0x20000000u;
    const uint32_t code = readWord(record);
    const uint32_t type = readWord(record + 4u);
    const uint32_t destination = readWord(record + 8u);
    const uint32_t count = readWord(record + 0xCu);
    if (static_cast<int32_t>(code) >= 0)
        (void)Libc_memcpy(gptr<void>(destination), gptr<const void>(record + 0x10u), count);
    const uint32_t index = type - 2u;
    if (index < 0x19u)
    {
        switch (index)
        {
        case 0: // type 2
            if (static_cast<int32_t>(at<uint32_t>(record + 0x14u)) > 0)
                copyBytesTwice(record, 0x14u, at<uint32_t>(record + 0x1Cu), record + 0x24u);
            if (static_cast<int32_t>(at<uint32_t>(record + 0x18u)) > 0)
                copyBytesTwice(record, 0x18u, at<uint32_t>(record + 0x20u), record + 0x64u);
            break;
        case 9: // type 0xb
            if (static_cast<int32_t>(at<uint32_t>(destination)) > 0)
            {
                uint32_t to = readWord(record + 0x14u);
                uint32_t from = record + 0x18u;
                do
                {
                    moveBlock32(to, from);
                    from += 0x20u;
                    to += 0x20u;
                } while (from != record + 0x158u);
                const uint32_t last = readWord(from);
                std::memcpy(&at<uint8_t>(to), &last, 4);
            }
            break;
        case 10: // type 0xc
        {
            const uint32_t to = readWord(record + 0x14u);
            moveBlock32(to, record + 0x18u);
            moveBlock32(to + 0x20u, record + 0x38u);
            break;
        }
        case 21: // types 0x17, 0x19, 0x1a
        case 23:
        case 24:
        {
            uint32_t bytes = readWord(record + 0x18u);
            if (!(bytes < 0x401u))
                bytes = 0x400u;
            (void)Libc_memcpy(gptr<void>(readWord(record + 0x14u)), gptr<const void>(record + 0x1Cu), bytes);
            break;
        }
        default:
            break;
        }
    }
    if (static_cast<int32_t>(code) >= 0)
    {
        (void)iSignalSema(widen(code));
        return;
    }
    const uint32_t id = 0u - code;
    if (at<uint32_t>(kData_Words_2d2538_t92) == id)
    {
        at<uint32_t>(kData_Words_2d2538_t92) = 0xFFFFFFFFu;
        return;
    }
    for (uint32_t entry = 1; entry < 0x20u; ++entry)
    {
        if (at<uint32_t>(kData_Words_2d2538_t92 + 4u * entry) == id)
        {
            at<uint32_t>(kData_Words_2d2538_t92 + 4u * entry) = 0xFFFFFFFFu;
            return;
        }
    }
}
GA2_END_DISC_NS
