// Wave t120, common: C00362 (the sibling of C00361 in w_t111_common.cpp: a keyed value sent to the sixteen objects of a table by a
// virtual call), C00317 (a 0x38 byte object is allocated, initialised and finished by a virtual call) and C00813 (the sound
// service manager singleton and its 24 angle entries). No symbols except the vtable label vtbl_CScreamSoundServiceMngImp the
// disassembler carries, so the names are descriptive. Every indirect call is ga2::call<Signature>(address, args...): the signature
// is the claim of this file. Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // `addu a0, object, a0` after `lh a0, 0(table)`: the object pointer adjusted by the signed halfword at the table's start.
    uint32_t adjusted(uint32_t object, uint32_t table)
    {
        return object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
    }
}

// orig zettai 0x001148f8, mugen-1 0x001149c0, mugen-2 0x00114978, eigou-1 0x001149c0, eigou-2 0x001149c0; cluster C00362
// descriptive name: looks up the entry `index` of the word table at +0x48 of self. An empty entry returns 0. A nonzero word
// +0x40 of self also returns 0 (the branch lands on the final `daddu v0, s3, zero` with s3 cleared by the delay slot). Otherwise
// the entry value is sign-extended to 64 bits and, when the word +0x4c is zero, masked with 0xFFFFFFFFFF00FFFF; then each of the
// sixteen object words at self + 0, +4 .. +0x3c (read again before each call) that is nonzero gets a virtual call: vtable = word
// +0 of the object, slot at vtable + 0x18 (LH at +0 the this-adjustment, word +4 the function), this = object + adjustment,
// a1 = the (masked) entry value. Returns 1 when any call returned a nonzero 64-bit v0, else 0. Same as Common_DispatchKeyToObjects_C00361
// but for the slot at +0x18. The original saves s0 .. s5 at +0 .. +0x28 and ra at +0x30 of a 0x40-byte frame.
int32_t Common_DispatchKeyToObjectsSlot18_C00362(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t entries = field<uint32_t>(self, 0x48u);
    const uint32_t entryAddr = (static_cast<uint32_t>(index) << 2) + entries;
    uint64_t entry = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(entryAddr), 0u)));
    if (entry == 0u)
        return 0;
    if (field<int32_t>(self, 0x40u) != 0)
        return 0; // 114938 bnez: lands on the final `daddu v0, s3, zero`, s3 = 0 from the delay slot
    if (field<int32_t>(self, 0x4cu) == 0)
        entry &= 0xFFFFFFFFFF00FFFFull;
    int32_t found = 0;
    for (uint32_t i = 0; i != 0x10u; ++i)
    {
        const uint32_t object = field<uint32_t>(self, i * 4u);
        if (object == 0u)
            continue;
        const uint32_t table = field<uint32_t>(gptr<void>(object), 0u) + 0x18u;
        const uint64_t result = ::ga2::call<uint64_t(gptr<void>, uint64_t)>(
            at<uint32_t>(table + 4u), gptr<void>(adjusted(object, table)), entry);
        if (result != 0u)
            found = 1;
    }
    return found;
}

// orig zettai 0x00113b18, mugen-1 0x00113bc8, mugen-2 0x00113b98, eigou-1 0x00113bc8, eigou-2 0x00113bc8; cluster C00317
// descriptive name: allocates a 0x38 byte object from the default heap (C00059), initialises it with C00048(object, a1), stores
// it at *out, then calls the slot at +0x10 of the vtable word at +0x34 of the object (halfword adjustment at +0, function at +4)
// with (object + adjustment, a2 as the second argument, 0). The result of that call is left in v0 and returned. a1 reaches
// C00048 as its word, a2 is passed on whole. Frame 0x30: s0 at +0, s1 at +8, s2 at +0x10, s3 at +0x18, ra at +0x20.
uint64_t Common_NewObjectAndInit_C00317(gptr<void> out, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t object = C00059(0x38u).addr;
    (void)C00048(gptr<void>(object), static_cast<uint32_t>(a1));
    at<uint32_t>(out.addr) = object;
    const uint32_t table = at<uint32_t>(object + 0x34u) + 0x10u;
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t)>(at<uint32_t>(table + 4u), gptr<void>(adjusted(object, table)), a2, 0u);
}

// orig zettai 0x0012ea00, mugen-1 0x0012f278, mugen-2 0x0012f0c0, eigou-1 0x0012f3d8, eigou-2 0x0012f278; cluster C00813
// descriptive name (the vtable label of the Ghidra database is vtbl_CScreamSoundServiceMngImp): builds the 360 entry angle table
// (Common_BuildAngleTable360 from the key table), allocates the 0x68 byte object (C00059), writes its vtable word at +0 and 0 at
// +4, fills the 24 words at +8 .. +0x64 with Common_AcquireEntryAngle(&word, -1, 0x400, 0, 0, 0), stores the object in the pointer
// variable, calls the slot at +0x10 of its vtable (halfword adjustment at +0, function at +4; the variable is read again) with
// (object + adjustment) and returns the variable's word read after that call (a word, sign-extended). The original's frame is 0x40
// bytes: s0 .. s5 at +0 .. +0x28, ra at +0x30.
int32_t Common_CreateScreamSoundServiceMng_C00813()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, w114::kRa);
    (void)Common_BuildAngleTable360(gptr<int32_t>(kData_AngleOut_2bc4c0_t120), gptr<const int32_t>(kData_AngleIn_2dc340_t120));
    const uint32_t object = C00059(0x68u).addr;
    at<uint32_t>(object + 4u) = 0u;
    at<uint32_t>(object) = kData_Vtbl_2d4038_t120;
    uint32_t cursor = object + 8u;
    int32_t remaining = 0x17;
    do
    {
        const uint32_t entry = cursor;
        cursor += 4u;
        remaining -= 1;
        (void)Common_AcquireEntryAngle(gptr<void>(entry), -1, 0x400u, 0, 0u, 0u);
    } while (remaining != -1);
    at<uint32_t>(kData_Singleton_2b6950_t120) = object;
    const uint32_t current = at<uint32_t>(kData_Singleton_2b6950_t120);
    const uint32_t table = at<uint32_t>(current) + 0x10u;
    ::ga2::call<void(gptr<void>)>(at<uint32_t>(table + 4u), gptr<void>(adjusted(current, table)));
    return at<int32_t>(kData_Singleton_2b6950_t120);
}

GA2_END_DISC_NS
