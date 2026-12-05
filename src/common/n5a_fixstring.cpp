// Constructors of two fixed-capacity string classes (N5, group a): RTTI classes t10CFixString2ZScSc_64_ (a 64 character
// buffer with its length byte at +0x41 and the vtable pointer at +0x44) and t10CFixString2ZUsUs_30_ (a 30 element
// buffer with its 16-bit length at +0x20 and the vtable pointer at +0x24), as db/classes.tsv names them. The 30 element string is
// also the second member of a 0x2c byte record {int word at +0, string at +4}, which the range constructors below copy.
// The vtable addresses are the classes' (db/classes.tsv; kData_VtblFixString64 / kData_VtblFixString30).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00283998, mugen-1 0x0029f4f8, mugen-2 0x00285458, eigou-1 0x002ac278, eigou-2 0x002a0578; cluster 6178
// Default constructor of CFixString<64>: empty text (byte 0 and the length byte +0x41 cleared), vtable set.
void Common_FixString64_Init(gptr<void> self)
{
    field<uint8_t>(self, 0x41) = 0;
    field<uint8_t>(self, 0) = 0;
    field<uint32_t>(self, 0x44) = kData_VtblFixString64;
}

// orig zettai 0x002839e8, mugen-1 0x0029f548, mugen-2 0x002854a8, eigou-1 0x002ac2c8, eigou-2 0x002a05c8; cluster 6180
// Copy constructor of CFixString<64>: sets the vtable, copies (length + 1) bytes (the length byte at +0x41 is read as a
// signed byte) and the length byte.
void Common_FixString64_Copy(gptr<void> self, gptr<void> other)
{
    field<uint32_t>(self, 0x44) = kData_VtblFixString64;
    const int32_t len = static_cast<int32_t>(field<int8_t>(other, 0x41));
    Libc_memcpy(self, other.cast<const void>(), static_cast<uint32_t>(len + 1));
    field<uint8_t>(self, 0x41) = field<uint8_t>(other, 0x41);
}

// orig zettai 0x00291938, mugen-1 0x002adde8, mugen-2 0x00293448, eigou-1 0x002bbe30, eigou-2 0x002aee68; cluster 6528
// Default constructor of CFixString<30>: empty text (byte 0 and the 16-bit length at +0x20 cleared), vtable set.
void Common_FixString30_Init(gptr<void> self)
{
    field<uint16_t>(self, 0x20) = 0;
    field<uint8_t>(self, 0) = 0;
    field<uint32_t>(self, 0x24) = kData_VtblFixString30;
}

// orig zettai 0x00291cf0, mugen-1 0x002ae1a0, mugen-2 0x00293800, eigou-1 0x002bc1e8, eigou-2 0x002af220; cluster 6539
// Copies the 0x2c byte records [first, last) to the array at dest (uninitialised copy): for each record, unless the
// destination pointer is 0, the word at +0 is copied, the string at +4 is copy-constructed (vtable, (length + 1) bytes, the
// 16-bit length); returns the end of the destination.
gptr<void> Common_FixString30_CopyRange(gptr<void> first, gptr<void> last, gptr<void> dest)
{
    uint32_t src = first.addr;
    uint32_t dst = dest.addr;
    if (src != last.addr)
    {
        do
        {
            if (dst != 0)
            {
                const gptr<void> s(src);
                const gptr<void> d(dst);
                const uint32_t w = field<uint32_t>(s, 0);
                const uint32_t n = field<uint16_t>(s, 0x24);
                field<uint32_t>(d, 0) = w;
                field<uint32_t>(d, 0x28) = kData_VtblFixString30;
                Libc_memcpy(gptr<void>(dst + 4u), gptr<const void>(src + 4u), n + 1u);
                field<uint16_t>(d, 0x24) = field<uint16_t>(s, 0x24);
            }
            src = src + 0x2cu;
            dst = dst + 0x2cu;
        } while (src != last.addr);
    }
    return gptr<void>(dst);
}

// orig zettai 0x00291d90, mugen-1 0x002ae240, mugen-2 0x002938a0, eigou-1 0x002bc288, eigou-2 0x002af2c0; cluster 6540
// Copy-constructs `count` records at dest from the one record `src` (the same source each time, uninitialised fill): as
// Common_FixString30_CopyRange but with a fixed source; returns the end of the destination.
gptr<void> Common_FixString30_FillN(gptr<void> dest, int32_t count, gptr<void> src)
{
    uint32_t dst = dest.addr;
    int32_t n = count;
    if (n != 0)
    {
        do
        {
            if (dst != 0)
            {
                const gptr<void> d(dst);
                const uint32_t w = field<uint32_t>(src, 0);
                const uint32_t len = field<uint16_t>(src, 0x24);
                field<uint32_t>(d, 0) = w;
                field<uint32_t>(d, 0x28) = kData_VtblFixString30;
                Libc_memcpy(gptr<void>(dst + 4u), gptr<const void>(src.addr + 4u), len + 1u);
                field<uint16_t>(d, 0x24) = field<uint16_t>(src, 0x24);
            }
            n = n - 1;
            dst = dst + 0x2cu;
        } while (n != 0);
    }
    return gptr<void>(dst);
}
GA2_END_DISC_NS
