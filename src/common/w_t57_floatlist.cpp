// t57: the comma separated float list reader of the common library (a string sibling of the CIdxRead float list readers).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1104e0, mugen-1 0x110548, mugen-2 0x110560, eigou-1 0x110548, eigou-2 0x110548; cluster C00265
// descriptive name (gap between CIdxRead and CStrRead; the CIdxRead float list readers C00243/C00266 parse the same way):
// parses up to count (a whole signed register) comma separated numbers from text (a whole register: the first "no number"
// test compares it with the sign-extended end pointer, so a text with non-zero upper bits always counts its first number) with Libc_strtod and Libgcc_truncdfsf2 and
// stores them as floats at out. The strtod end pointer is the local at sp + 0 of the original's 0x50 byte frame. Returns how
// many were stored: parsing stops at a missing number, at a text that does not continue with ',' (that number counts), at
// the end of the text after a comma, or after count numbers; count <= 0 or an unparsable first number give 0.
int32_t Common_ParseFloatList_C00265(uint64_t text, gptr<float> out, int64_t count)
{
    ::ga2::GuestFrame frame(0x50u); // the original's frame; the end pointer is the local at its sp + 0
    const uint32_t endLocal = frame.addr();
    int32_t stored = 0;
    if (!(count > 0))
        return stored;
    uint64_t cursor = text; // the whole register: the first compare sees its upper half, later ones the sign-extended words
    uint32_t outAt = out.addr;
    for (;;)
    {
        const uint64_t number = Libc_strtod(gptr<const char>(static_cast<uint32_t>(cursor)), gptr<uint32_t>(endLocal));
        const uint32_t end = field<uint32_t>(gptr<void>(endLocal), 0);
        if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(end))) == cursor)
            return stored;
        const float value = Libgcc_truncdfsf2(number);
        field<float>(gptr<void>(outAt), 0) = value;
        outAt += 4u;
        if (static_cast<int8_t>(field<uint8_t>(gptr<void>(end), 0)) != 0x2c)
            return stored + 1;
        const uint32_t next = end + 1u;
        cursor = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(next)));
        ++stored;
        if (static_cast<int8_t>(field<uint8_t>(gptr<void>(next), 0)) == 0)
            return stored;
        if (!(static_cast<int64_t>(stored) < count))
            return stored;
    }
}
GA2_END_DISC_NS
