// t37: selecting an entry of a motion set by name and starting it on a player object (C04493).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t addr) { return ::ga2::load<uint32_t>(addr); }
    void sw(uint32_t addr, uint32_t v) { ::ga2::store<uint32_t>(addr, v); }
}

// orig zettai 0x0021ccc8, mugen-1 0x002366c0, mugen-2 0x0021e778, eigou-1 0x002433c0, eigou-2 0x00237730; cluster C04493
// Picks an entry (20 bytes each: +0 name index, +4 flags, +8 and +0xa two halfwords, +0xc a word) of the motion set at
// set (+4 name text, +0x24 entries, +0x28 count): the one whose name (set's string table by index, compared with
// strcmp) equals name, or, with a null name, the first without flag bit 0 and failing that the one called as the static
// default name; 0 when there is none. It then initialises the player entry at the object's +4 (zeroes, the set's name
// and pointer, the entry's halfword/size fields), moves the object's cursor words (+0x10..+0x20), copies up to
// min(count, the entry's halfword at +0xa) words of words into the player's +0x30 (all to the same address, as the
// listing's loop does) and sets +0x30 of the object to 1. Returns 1 on success. name is tested as a whole 64-bit
// register (BEQZ s5), count as a 64-bit signed value (SLT/MOVN/BLEZ on a3).
uint32_t Common_StartMotionEntry_C04493(gptr<void> obj, gptr<void> set, uint64_t name, int64_t count, gptr<void> words)
{
    T37Entry g(kAddr_Common_StartMotionEntry_C04493, 0x50);
    const uint32_t s4 = obj.addr;
    const uint32_t s1 = set.addr;
    uint32_t s6 = 0;
    uint32_t s2;
    uint64_t ep;
    // Searches the entries from the first one for the name at nameText.
    const auto find = [&](uint32_t nameText, uint32_t getSite, uint32_t cmpSite) -> bool {
        int32_t s0 = 0;
        uint32_t s3 = 0;
        for (;;)
        {
            const int32_t n = static_cast<int32_t>(lw(s1 + 0x28));
            const bool more = s0 < n;
            s0 += 1;
            if (!more)
                return true;
            s2 = s3;
            const uint32_t index = lw(lw(s1 + 0x24) + s3);
            g.w(A0, s1);
            g.w(A1, index);
            ep = g.begin(getSite, kAddr_Common_GetIndexedPtrBounded, getSite + 8u);
            const uint32_t text = Common_GetIndexedPtrBounded(gptr<void>(s1), static_cast<int32_t>(index));
            if (!g.resume(ep))
                return false;
            g.w(A0, text);
            g.w(A1, nameText);
            ep = g.begin(cmpSite, kAddr_Libc_strcmp, cmpSite + 8u);
            const int32_t same = Libc_strcmp(gptr<const char>(text), gptr<const char>(nameText));
            if (!g.resume(ep))
                return false;
            if (same == 0)
            {
                s6 = lw(s1 + 0x24) + s3;
                return true;
            }
            s3 = s2 + 0x14u;
        }
    };
    if (name != 0u)
    {
        if (!find(static_cast<uint32_t>(name), 0x70u, 0x7cu))
            return 0u;
    }
    else
    {
        const int32_t n = static_cast<int32_t>(lw(s1 + 0x28));
        if (n <= 0)
        {
            g.w(V0, 0u);
            g.leave(0x288u);
            return 0u;
        }
        const uint32_t entries = lw(s1 + 0x24);
        for (int32_t i = 0; i < n; ++i)
        {
            const uint32_t entry = entries + static_cast<uint32_t>(i) * 0x14u;
            if ((lw(entry + 4u) & 1u) == 0u)
            {
                s6 = entry;
                break;
            }
        }
        if (s6 == 0u)
        {
            if (!find(kData_Str_C04493_default, 0x138u, 0x144u))
                return 0u;
        }
    }
    if (s6 == 0u)
    {
        g.w(V0, 0u);
        g.leave(0x288u);
        return 0u;
    }
    s2 = lw(s4 + 4u);
    sw(s2, 0u);
    sw(s2 + 0x24u, s1);
    g.w(A0, s2 + 4u);
    g.w(A1, s1 + 4u);
    ep = g.begin(0x174u, kAddr_Libc_strcpy, 0x17cu);
    Libc_strcpy(gptr<char>(s2 + 4u), gptr<const char>(s1 + 4u));
    if (!g.resume(ep))
        return 0u;
    field<uint16_t>(gptr<void>(s2), 0x28) = 0u;
    const uint32_t a0 = lw(s4 + 4u);
    const uint16_t halfU = field<uint16_t>(gptr<void>(s6), 8);
    sw(s2 + 0x2c, 0xffffffffu);
    field<uint16_t>(gptr<void>(s2), 0x2a) = halfU;
    const uint32_t v1 = a0 + lw(s4 + 8u);
    const int32_t halfS = field<int16_t>(gptr<void>(s6), 8);
    sw(s4 + 0x14u, a0);
    sw(s4 + 0x10u, v1);
    const uint32_t end = s2 + (static_cast<uint32_t>(halfS) << 2) + 0x30u;
    sw(s4 + 0xcu, end);
    if (lw(s4 + 0x18u) < end)
        sw(s4 + 0x18u, end);
    sw(s4 + 0x1cu, s2);
    sw(s4 + 0x20u, lw(s6 + 0xcu));
    // (the original then spins a pointer up to the cursor end: no effect)
    const int32_t half = field<int16_t>(gptr<void>(s6), 0xa);
    int64_t n = count;
    if (static_cast<int64_t>(half) < n)
        n = half;
    const uint32_t dst = lw(s4 + 0x1cu) + 0x30u;
    if (n > 0)
    {
        uint32_t src = static_cast<uint32_t>(words.addr);
        int32_t left = static_cast<int32_t>(n);
        do
        {
            const uint32_t w = lw(src);
            src += 4u;
            left -= 1;
            sw(dst, w);
        } while (left != 0);
    }
    if (s2 < lw(s4 + 0x10u))
        sw(s4 + 0x10u, s2);
    sw(s4 + 0x30u, 1u);
    g.w(V0, 1u);
    g.leave(0x288u);
    return 1u;
}
GA2_END_DISC_NS
