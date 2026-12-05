// Small functions of the game proper (N6, group B): accessors, a countdown step, the table of 0x28 byte entries, scans of
// entry tables and a small state setter. The classes are not decompiled yet, so members are named by offset; names are
// descriptive (the one RTTI name is cited in the names file). Every callee is native, no function here declines.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x001e1640, mugen-1 0x001f9c20, mugen-2 0x001e30e8, eigou-1 0x002043b0, eigou-2 0x001fa800; cluster 3631
// Bit 9 of the word at +0x48.
uint32_t Game_GetBit9OfWord48(gptr<void> self)
{
    return static_cast<uint32_t>((field<int32_t>(self, 0x48) >> 9) & 1);
}

// orig zettai 0x001d8b68, mugen-1 0x001f1208, mugen-2 0x001da610, eigou-1 0x001fb540, eigou-2 0x001f1de8; cluster 3480
// Bit 0 of the word at +0x48.
uint32_t Game_GetBit0OfWord48(gptr<void> self)
{
    return field<uint32_t>(self, 0x48) & 1u;
}

// orig zettai 0x001dcd20, mugen-1 0x001f53c0, mugen-2 0x001de7c8, eigou-1 0x001ff738, eigou-2 0x001f5fa0; cluster 3551
// The word at +0x228.
uint32_t Game_GetWord228(gptr<void> self)
{
    return field<uint32_t>(self, 0x228);
}

// orig zettai 0x001d5b88, mugen-1 0x001eddc8, mugen-2 0x001d7630, eigou-1 0x001f7e78, eigou-2 0x001ee9a8; cluster 3388
// Copies the floats at +0x70 and +0x74 to *outA and *outB.
void Game_GetFloats70And74(gptr<void> self, gptr<float> outA, gptr<float> outB)
{
    *outA = field<float>(self, 0x70);
    *outB = field<float>(self, 0x74);
}

// orig zettai 0x001cbf60, mugen-1 0x001e3a68, mugen-2 0x001cda00, eigou-1 0x001ed9a8, eigou-2 0x001e4648; cluster 3231
// The entry idx of an array of 0x28 byte entries (self + idx * 40) when idx is below 8 (unsigned), else the address of the
// data object kData_DefaultEntry_2e43e8.
gptr<void> Game_GetEntry40OrDefault(gptr<void> self, uint32_t idx)
{
    if (!(idx < 8u))
        return gptr<void>(kData_DefaultEntry_2e43e8);
    return gptr<void>(self.addr + idx * 40u);
}

// orig zettai 0x001bcfb0, mugen-1 0x001c0280, mugen-2 0x001bea50, eigou-1 0x001c74d8, eigou-2 0x001c0e18; cluster 2842
// One step of a countdown kept in `state` (float at +8, flag at +0xc) for the object `self`. With the flag clear: the float becomes
// Common_GetTableFloat(self, 0), the flag 1, Common_SetStreamWord10(self, 0) is called and 1 is returned. With the flag set: the
// float is reduced by dt (and stored); while it is still above 0.0 Common_SetStreamWord10(self, 0) is called and 1 is
// returned, else 0.0 is stored in the float (after the reduced value), the flag is cleared and 0 is returned.
uint32_t Game_StepCountdown(gptr<uint32_t> self, gptr<void> state, float dt)
{
    if (field<uint32_t>(state, 0xc) == 0u)
    {
        const float f0 = Common_GetTableFloat(self, 0);
        field<uint32_t>(state, 0xc) = 1u;
        field<float>(state, 8) = f0;
        Common_SetStreamWord10(self, 0u);
        return 1u;
    }
    const float f0 = field<float>(state, 8) - dt;
    field<float>(state, 8) = f0;
    if (0.0f < f0)
    {
        Common_SetStreamWord10(self, 0u);
        return 1u;
    }
    field<float>(state, 8) = 0.0f;
    field<uint32_t>(state, 0xc) = 0u;
    return 0u;
}

// orig zettai 0x001dd720, mugen-1 0x001f5da8, mugen-2 0x001df1c8, eigou-1 0x002001f8, eigou-2 0x001f6988; cluster 3569
// Four slots of 0xa0 bytes: slot i has an object pointer at +0x50 + i * 0xa0 and a string at +0x70 + i * 0xa0. For each slot whose
// object does not have Game_IsWord1C08Zero set, adds ((strlen(string) + 0x14) & ~3) to a total that starts at 4 and counts the
// slot. Returns the total, or 0 when no slot counted.
uint32_t Game_SumStringSlotSizes(gptr<void> self)
{
    uint32_t total = 4u;
    int32_t counted = 0;
    int32_t left = 3;
    uint32_t objAt = self.addr + 0x50u;
    uint32_t strAt = self.addr + 0x70u;
    do
    {
        const uint32_t obj = at<uint32_t>(objAt);
        objAt += 0xa0u;
        if (Game_IsWord1C08Zero(gptr<void>(obj)) == 0u)
        {
            counted += 1;
            const uint32_t len = Libc_strlen(gptr<const char>(strAt));
            total += ((len + 0x14u) >> 2) << 2;
        }
        left -= 1;
        strAt += 0xa0u;
    } while (left >= 0);
    return counted != 0 ? total : 0u;
}

// orig zettai 0x00203048, mugen-1 0x0021c778, mugen-2 0x00204af0, eigou-1 0x00229430, eigou-2 0x0021d7e8; cluster 4147
// Counts the entries 0..7 (stride 0x10; the word at +0x50 + i * 0x10 must not be negative, the flag word at +0x4c + i * 0x10
// must not have bit 2 and must have bit 0 or bit 1). Returns 0 for none, else ((8 * count + 0x13) >> 4) << 4.
uint32_t Game_CountReadyEntriesSize(gptr<void> self)
{
    int32_t count = 0;
    uint32_t off = 0x40u;
    for (int32_t left = 7; left >= 0; --left, off += 0x10u)
    {
        if (field<int32_t>(self, 0x10u + off) < 0)
            continue;
        const uint32_t flags = field<uint32_t>(self, 0xcu + off);
        if ((flags & 4u) != 0u)
            continue;
        if ((flags & 1u) != 0u)
            count += 1;
        else if ((flags & 2u) != 0u)
            count += 1;
    }
    if (count == 0)
        return 0u;
    return ((((static_cast<uint32_t>(count) << 3) + 0x13u) >> 4) << 4);
}

// orig zettai 0x001f3068, mugen-1 0x0020c490, mugen-2 0x001f4b20, eigou-1 0x00218ab8, eigou-2 0x0020d1f0; cluster 3902
// Four groups of entries: the count of group g is the word at +g * 4; its entries are 0x58 bytes apart from
// self + 0x10 + g * 0x580. The first entry whose word +4 equals key gets value stored at +0x14 and the call returns key; 0
// when none matches.
uint32_t Game_SetEntryValueByKey(gptr<void> base, uint32_t key, uint32_t value)
{
    uint32_t group = 0;
    uint32_t block = 0;
    do
    {
        int32_t count = at<int32_t>(base.addr + group * 4u);
        if (count > 0)
        {
            uint32_t entry = base.addr + (block << 7) + 0x10u;
            int32_t i = 0;
            for (;;)
            {
                if (at<uint32_t>(entry + 4u) == key)
                {
                    at<uint32_t>(entry + 0x14u) = value;
                    return key;
                }
                count = at<int32_t>(base.addr + group * 4u);
                i += 1;
                entry += 0x58u;
                if (!(i < count))
                    break;
            }
        }
        group += 1;
        block += 0xbu;
    } while (static_cast<int32_t>(group) < 4);
    return 0u;
}

// orig zettai 0x001d4068, mugen-1 0x001ec298, mugen-2 0x001d5b08, eigou-1 0x001f6288, eigou-2 0x001ece78; cluster 3362
// Cg_GetWord0C of the objects the words at +0x64 and +0x68 point to (a tail call).
uint32_t Game_GetCgWord0COfMembers64And68(gptr<void> self)
{
    const uint32_t a1 = field<uint32_t>(self, 0x68);
    const uint32_t a0 = field<uint32_t>(self, 0x64);
    return Cg_GetWord0C(gptr<void>(a0), gptr<void>(a1));
}

// orig zettai 0x001a2f60, mugen-1 0x001b0a08, mugen-2 0x001a4a00, eigou-1 0x001b64d0, eigou-2 0x001b15a0; cluster 2584
// Starts state 2 on the object when it is not busy: when the word at +0x150 is not 1 and not 2, or p3 is not 0, it stores p1
// at +0x170, p2 at +0x154, the float at +0x17c and +0x178 and 2 at +0x150, and copies the quadword at +0 to +0x180. (The
// original leaves 2 in v0 on every path; not a result as far as is known.)
void Game_SetObjState150(gptr<void> obj, uint32_t p1, uint32_t p2, uint32_t p3, float f)
{
    const uint32_t state = field<uint32_t>(obj, 0x150);
    uint32_t go = 0u;
    if (state != 1u)
    {
        if (state != 2u)
            go = 1u;
        else if (p3 != 0u)
            go = 1u;
    }
    else if (p3 != 0u)
    {
        go = 1u;
    }
    if (go == 0u)
        return;
    field<uint32_t>(obj, 0x170) = p1;
    field<uint32_t>(obj, 0x154) = p2;
    field<float>(obj, 0x17c) = f;
    field<float>(obj, 0x178) = f;
    field<uint32_t>(obj, 0x150) = 2u;
    const __m128i q = ::ga2::load128(obj.addr);
    ::ga2::store128(obj.addr + 0x180u, q);
}

// orig zettai 0x001a2158, mugen-1 0x001afbe0, mugen-2 0x001a3bf8, eigou-1 0x001b56a8, eigou-2 0x001b0778; cluster 2569
// Game_SetObjState150 on the object the pointer chain kData_ObjPtr_2b6640 -> +0xc -> +0 gives, with this call's p1, p2, p3 and float;
// then p1 is stored at +0x20 and 1 at +0x24. Returns 1.
uint32_t Game_BeginObjState24(gptr<void> self, uint32_t p1, uint32_t p2, uint32_t p3, float f)
{
    const uint32_t v1 = at<uint32_t>(kData_ObjPtr_2b6640);
    const uint32_t v0 = at<uint32_t>(v1 + 0xcu);
    const uint32_t a0 = at<uint32_t>(v0);
    Game_SetObjState150(gptr<void>(a0), p1, p2, p3, f);
    field<uint32_t>(self, 0x20) = p1;
    field<uint32_t>(self, 0x24) = 1u;
    return 1u;
}

// orig zettai 0x0028f728, mugen-1 0x002abc58, mugen-2 0x00291238, eigou-1 0x002b9ca0, eigou-2 0x002accd8; cluster 6480
// CEnemyUnitModel vtable slot 18: the word at +8 of the object the pointer at +0x14 points to, plus 0xfc.
gptr<void> CEnemyUnitModel_GetAddrFC(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8) + 0xfcu);
}
GA2_END_DISC_NS
