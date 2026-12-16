// t40: CIdxRead (common/cidxread.cpp) helpers and one RTTI initializer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

// orig zettai 0x10f428, mugen-1 0x10f490, mugen-2 0x10f4a8, eigou-1 0x10f490, eigou-2 0x10f490; cluster C00243
// CIdxRead float-list read (name by the C00240/C00241/C00244 pattern; source cidxread.cpp): finds the first key with id in
// the selected section (as C00244; the id is compared as a whole register), then parses the key's value text as
// comma separated numbers with strtod + truncdfsf2 into out, at most count of them (a whole-register count). Returns how
// many were stored: parsing stops at a missing number, at a text that does not continue with ',' (that number counts) or
// at the end of the text after a comma (the previous number counts); no value text, count <= 0 or an unparsable first
// number give 0.
int32_t CIdxRead_GetFloatsFromIdx_C00243(gptr<void> self, int64_t id, gptr<float> out, int64_t count)
{
    Entry g(kAddr_CIdxRead_GetFloatsFromIdx_C00243, 0x50);
    ::ga2::GuestFrame frame(0x50); // the original's frame; the strtod end pointer is the local at sp + 0
    const uint32_t endLocal = frame.addr();
    uint32_t text = 0u;
    if ((field<uint32_t>(self, 4) & 2u) != 0u)
    {
        const uint32_t section = field<uint32_t>(self, 8);
        const uint32_t data = field<uint32_t>(self, 0xc);
        const uint32_t row = section * 12u + field<uint32_t>(gptr<void>(data), 8);
        int32_t index = field<int32_t>(gptr<void>(row), 8);
        const int32_t sectionCount = field<int32_t>(gptr<void>(data), 0x10);
        const int32_t stop = (section + 1u < static_cast<uint32_t>(sectionCount)) ? field<int32_t>(gptr<void>(row), 0x14)
                                                                                  : field<int32_t>(gptr<void>(data), 0x14);
        if (index < stop)
        {
            uint32_t key = index * 0x14u + field<uint32_t>(gptr<void>(data), 0xc);
            for (;;)
            {
                const int32_t keyId = field<int32_t>(gptr<void>(key), 4);
                if (static_cast<int64_t>(keyId) == id)
                {
                    g.backedge(0xb4u, 0x70u);
                    text = field<uint32_t>(gptr<void>(key), 0xc);
                    break;
                }
                ++index;
                key += 0x14u;
                if (!(index < stop))
                    break;
                g.backedge(0xccu, 0xb0u);
            }
        }
    }
    if (text == 0u)
    {
        g.put(V0, 0u);
        g.leave(0x150u);
        return 0;
    }
    int32_t stored = 0;
    if (!(count > 0))
    {
        g.put(V0, 0u);
        g.leave(0x150u);
        return 0;
    }
    uint32_t cursor = text;
    uint32_t outAt = out.addr;
    for (;;)
    {
        g.put32(A0, cursor);
        g.put32(A1, endLocal);
        uint64_t ep = g.call(0xf8u, kAddr_Libc_strtod, 0x100u);
        const uint64_t number = Libc_strtod(gptr<const char>(cursor), gptr<uint32_t>(endLocal));
        if (!g.resume(ep))
            return 0;
        const uint32_t end = field<uint32_t>(gptr<void>(endLocal), 0);
        if (end == cursor)
        {
            g.put32(V0, static_cast<uint32_t>(stored));
            g.leave(0x150u);
            return stored;
        }
        g.put(A0, number);
        ep = g.call(0x110u, kAddr_Libgcc_truncdfsf2, 0x118u);
        const float value = Libgcc_truncdfsf2(number);
        if (!g.resume(ep))
            return 0;
        field<float>(gptr<void>(outAt), 0) = value;
        outAt += 4u;
        if (static_cast<int8_t>(field<uint8_t>(gptr<void>(end), 0)) != 0x2c)
        {
            g.backedge(0x120u, 0x78u);
            g.put32(V0, static_cast<uint32_t>(stored + 1));
            g.leave(0x150u);
            return stored + 1;
        }
        cursor = end + 1u;
        if (static_cast<int8_t>(field<uint8_t>(gptr<void>(cursor), 0)) == 0)
        {
            g.put32(V0, static_cast<uint32_t>(stored + 1));
            g.leave(0x150u);
            return stored + 1;
        }
        ++stored;
        if (!(static_cast<int64_t>(stored) < count))
        {
            g.put32(V0, static_cast<uint32_t>(stored));
            g.leave(0x150u);
            return stored;
        }
        g.backedge(0x140u, 0xf8u);
    }
}

// orig zettai 0x10fa70, mugen-1 0x10fad8, mugen-2 0x10faf0, eigou-1 0x10fad8, eigou-2 0x10fad8; cluster C00248
// Allocates the section table (sectionCount * 12 bytes, stored at +8) and the key table (keyCount * 0x14 bytes, at +0xc) of
// an IDX data block from the default heap with 0x10 alignment and the given label, through C00023 when useShared is
// nonzero (whole register) and C00022 otherwise; the counts go to +0x10 and +0x14.
void CIdxRead_AllocTables_C00248(gptr<void> data, uint32_t sectionCount, uint32_t keyCount, uint64_t useShared,
                                 gptr<const char> label)
{
    Entry g(kAddr_CIdxRead_AllocTables_C00248, 0x40);
    const uint64_t sectionBytes = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>((sectionCount * 3u) << 2)));
    const uint64_t keyBytes = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>((keyCount * 5u) << 2)));
    const gptr<void> heap(kData_Obj_DefaultHeap);
    const gptr<const char> file(kData_Str_C00233_file);
    const auto allocate = [&](bool shared, uint64_t bytes, uint32_t line, uint32_t site, uint32_t target) {
        g.put32(A0, kData_Obj_DefaultHeap);
        g.put(A1, bytes);
        g.put32(A2, 0x10u);
        g.put32(A3, label.addr);
        g.put32(T0, kData_Str_C00233_file);
        g.put32(T1, line);
        const uint64_t ep = g.call(site, target, site + 8u);
        const gptr<void> block = shared ? C00023(heap, bytes, 0x10u, label, file, line)
                                        : C00022(heap, bytes, 0x10u, label, file, line);
        if (!g.resume(ep))
            return gptr<void>(0u);
        g.put32(V0, block.addr);
        return block;
    };
    if (useShared != 0u)
    {
        field<uint32_t>(data, 8) = allocate(true, sectionBytes, 0x10cu, 0x60u, kAddr_C00023).addr;
        field<uint32_t>(data, 0xc) = allocate(true, keyBytes, 0x10du, 0x88u, kAddr_C00023).addr;
    }
    else
    {
        field<uint32_t>(data, 8) = allocate(false, sectionBytes, 0x111u, 0xb4u, kAddr_C00022).addr;
        field<uint32_t>(data, 0xc) = allocate(false, keyBytes, 0x112u, 0xdcu, kAddr_C00022).addr;
    }
    field<uint32_t>(data, 0x14) = keyCount;
    field<uint32_t>(data, 0x10) = sectionCount;
    g.leave(0x10cu);
}

// orig zettai 0x2810b8, mugen-1 0x29cc18, mugen-2 0x282b78, eigou-1 0x2a9998, eigou-2 0x29dc98; cluster C06141
// RTTI singleton initializer of __tf6CModel (a single-inheritance type_info derived from the type_info at
// kData_Obj_C06141_parent): when the object's guard word is zero it first constructs the parent type_info if that is not
// yet (C05574, name at kData_Str_C06141_parentName), then initializes this one (C05573: name at kData_Str_C06141_name,
// parent). Returns the object.
gptr<void> __tf6CModel_C06141()
{
    Entry g(kAddr___tf6CModel_C06141, 0x20);
    const gptr<void> object(kData_Obj_C06141_typeinfo);
    const gptr<void> parent(kData_Obj_C06141_parent);
    if (field<uint32_t>(object, 0) == 0u)
    {
        g.put32(A0, parent.addr);
        if (field<uint32_t>(parent, 0) == 0u)
        {
            g.put32(A1, kData_Str_C06141_parentName);
            uint64_t ep = g.call(0x3cu, kAddr___user_type_info___user_type_info, 0x44u);
            __user_type_info___user_type_info(parent.addr, kData_Str_C06141_parentName);
            if (!g.resume(ep))
                return gptr<void>(0u);
        }
        g.put32(A0, object.addr);
        g.put32(A1, kData_Str_C06141_name);
        g.put32(A2, parent.addr);
        const uint64_t ep = g.call(0x50u, kAddr_Abi_SiTypeInfoInitialize, 0x58u);
        (void)Abi_SiTypeInfoInitialize(object.addr, kData_Str_C06141_name, parent.addr);
        if (!g.resume(ep))
            return gptr<void>(0u);
    }
    g.put32(V0, object.addr);
    g.leave(0x6cu);
    return object;
}
GA2_END_DISC_NS
