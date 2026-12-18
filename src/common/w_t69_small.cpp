// t69, common: the CScreamSoundServiceMngImp constructor, a masked scaled length, the two virtual destructors CDisplaylistObj and
// CAsmSeqManager (slot 1), a path copy that skips a leading "./", and a string duplicate of asn/asn_mem.c.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t69.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / lui+addiu: the word of a 64 bit register (sign extended)
    uint64_t word(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x12f078, mugen-1 0x12f8f0, mugen-2 0x12f738, eigou-1 0x12fa50, eigou-2 0x12f8f0; cluster C00819
// descriptive name: constructor of CScreamSoundServiceMngImp (vtable from db/classes.tsv). Zeroes +4, stores the vtable at +0, then
// acquires 24 angle entries (C00826 with -1, 0x400, angle 0, 0, 0) into the words +8, +0xc, ... +0x64.
void CScreamSoundServiceMngImp_Ctor_C00819(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0) = kData_Vtbl_CScreamSoundServiceMngImp_C00819;
    uint32_t entry = self.addr + 8u;
    int32_t remaining = 0x17;
    do
    {
        const uint32_t out = entry;
        entry += 4u;
        remaining -= 1;
        (void)Common_AcquireEntryAngle(gptr<void>(out), -1, 0x400u, 0, 0u, 0u);
    } while (remaining != -1);
}

// orig zettai 0x1317c8, mugen-1 0x132148, mugen-2 0x131e88, eigou-1 0x1322a8, eigou-2 0x132148; cluster C00866
// descriptive name: a0 reaches C00859 unchanged. When the float at other + 0x1c is 0 the amount is 0, otherwise it is
// cvt.w.s(-C00859(self) * the float at other + 0x1c) (the float is read again after the call). Returns the amount ANDed with
// the word at +0x1c of the object the pointer word kData_Ptr_C00866 holds (read last).
uint32_t Common_MaskedNegScaledLength_C00866(gptr<void> self, gptr<void> other)
{
    int32_t amount = 0;
    if (!(field<float>(other, 0x1c) == 0.0f))
    {
        const float length = Common_VectorLengthOrProjection_C00859(self);
        amount = ::ga2::cvtWS(-length * field<float>(other, 0x1c));
    }
    const uint32_t object = at<uint32_t>(kData_Ptr_C00866);
    return static_cast<uint32_t>(amount) & field<uint32_t>(gptr<void>(object), 0x1c);
}

// orig zettai 0x117530, mugen-1 0x117608, mugen-2 0x1175b0, eigou-1 0x117608, eigou-2 0x117608; cluster C00413
// RTTI virtual slot 1 of CDisplaylistObj (db/vtables.tsv): deleting destructor. Stores the CDisplaylistObj vtable at +0x1c,
// releases the pointer at +0x20 through C00060 when it is not null, stores the CDrawObj vtable at +0x1c, then returns C00060(self)
// when bit 0 of flags is set and otherwise the CDrawObj vtable address (the v0 the original leaves).
uint64_t CDisplaylistObj_vfn_1(gptr<void> self, uint64_t flags)
{
    field<uint32_t>(self, 0x1c) = kData_Vtbl_CDisplaylistObj_C00413;
    const uint32_t buffer = field<uint32_t>(self, 0x20);
    if (buffer != 0u)
        (void)C00060(gptr<void>(buffer));
    field<uint32_t>(self, 0x1c) = kData_Vtbl_CDrawObj_C00413;
    if ((flags & 1u) != 0u)
        return C00060(self);
    return word(kData_Vtbl_CDrawObj_C00413);
}

// orig zettai 0x11aa48, mugen-1 0x11ac50, mugen-2 0x11aac8, eigou-1 0x11ac50, eigou-2 0x11ac50; cluster C00495
// RTTI virtual slot 1 of CAsmSeqManager (db/vtables.tsv; file common/asmseq.cpp): deleting destructor. Stores the vtable at +4;
// the object at +0 (its word +4, when not null) is released to the default heap through C00024 (line 0x60), the object at +0 (read
// again) through C00060; then returns C00060(self) when bit 0 of flags is set and 0 otherwise.
uint64_t CAsmSeqManager_vfn_1(gptr<void> self, uint64_t flags)
{
    field<uint32_t>(self, 4) = kData_Vtbl_CAsmSeqManager_C00495;
    const uint32_t inner = field<uint32_t>(self, 0);
    const uint32_t buffer = field<uint32_t>(gptr<void>(inner), 4);
    if (buffer != 0u)
        (void)C00024(gptr<void>(kData_Heap_C00495), gptr<void>(buffer), kData_File_C00495, 0x60u);
    (void)C00060(gptr<void>(field<uint32_t>(self, 0)));
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x10a7c0, mugen-1 0x10a820, mugen-2 0x10a840, eigou-1 0x10a820, eigou-2 0x10a820; cluster C00178
// descriptive name: copies the path src (without a leading "./") to dst when its length is below size (a whole register,
// signed compare with the length), returning the length, otherwise returns -1 and copies nothing.
int32_t Common_CopyPathSkipDotSlash_C00178(gptr<char> dst, gptr<const char> src, int64_t size)
{
    uint32_t path = src.addr;
    if (field<int8_t>(gptr<void>(path), 0) == 0x2E)
    {
        if (field<int8_t>(gptr<void>(path), 1) == 0x2F)
            path += 2u;
    }
    const uint32_t length = Libc_strlen(gptr<const char>(path));
    if (static_cast<int64_t>(static_cast<int32_t>(length)) < size)
    {
        (void)Libc_strcpy(dst, gptr<const char>(path));
        return static_cast<int32_t>(length);
    }
    return -1;
}

// orig zettai 0x21c4f0, mugen-1 0x235ee0, mugen-2 0x21dfa0, eigou-1 0x242be0, eigou-2 0x236f50; cluster C04488
// descriptive name (source file asn/asn_mem.c, kData_File_C04488): duplicates the string s: allocates strlen + 1 bytes from the
// default heap through C00022 (alignment 0x10, name kData_Name_C04488, line 0x22), counts the allocation in the word
// kData_Count_C04488 (before the copy), copies strlen + 1 bytes with Libc_memcpy and returns the new block. The block is not
// checked for null.
gptr<void> Asn_StrDup_C04488(gptr<const char> s)
{
    const uint32_t size = Libc_strlen(s) + 1u;
    const gptr<void> block = C00022(gptr<void>(kData_Heap_C04488), word(size), 0x10u, gptr<const char>(kData_Name_C04488),
                                    gptr<const char>(kData_File_C04488), 0x22u);
    at<uint32_t>(kData_Count_C04488) = at<uint32_t>(kData_Count_C04488) + 1u;
    (void)Libc_memcpy(block, gptr<const void>(s.addr), size);
    return block;
}
GA2_END_DISC_NS
