// t47: constructors, destructors and pool initialisers of repalloc-backed objects of the common library.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t47.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1175e8, mugen-1 0x1176c0, mugen-2 0x117668, eigou-1 0x1176c0, eigou-2 0x1176c0; cluster C00416
// Constructor of CModelManager (vtbl_CModelManager at +0x44): the CReferManager<CAxo> base at +0 and the
// CReferManager<CAmt> member at +0x14, then a 0xc byte node named RA_DrawObj (common/repalloc.h, line 0x7b) made a
// self-linked ring at +0x2c, and the two list heads at +0x30 and +0x38 made empty rings; the count at +0x40 is 0.
void Common_ModelManager_Construct_C00416(gptr<void> self)
{
    // These saves and the nested allocations remain visible when the
    // sound bank copies its partially initialized stack record.
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x10u,16u);
    w114::save(frame,0x18u,17u);
    w114::save(frame,0x20u,31u);
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Common_ModelManager_Construct_C00416;
    ::ga2::abi::setScalarReg(ctx->r[16],self.addr);
    ::ga2::abi::setScalarReg(ctx->r[17],self.addr+0x28u);
    field<uint32_t>(self, 0x44) = kData_Vtbl_CModelManager;
    {
        ::ga2::abi::DirectCallScope call(kAddr_Common_ReferManagerCAxo_Construct_C06143,self);
        ::ga2::abi::setScalarReg(ctx->r[31],entry+0x28u);
        Common_ReferManagerCAxo_Construct_C06143(self);
    }
    {
        const auto amt = gptr<void>(self.addr+0x14u);
        ::ga2::abi::DirectCallScope call(kAddr_Common_ReferManagerCAmt_Construct_C06145,amt);
        ::ga2::abi::setScalarReg(ctx->r[31],entry+0x30u);
        Common_ReferManagerCAmt_Construct_C06145(amt);
    }
    const auto heap = gptr<void>(kData_Heap_Default);
    const auto name = gptr<const char>(field<uint32_t>(gptr<void>(kData_Ptr_RA_DrawObj_Name),0));
    const auto file = gptr<const char>(kData_File_Repalloc_2d9ed0);
    const auto node = [&] {
        ::ga2::abi::DirectCallScope call(kAddr_C00022,heap,uint64_t{12},uint64_t{16},name,file,0x7bu);
        ::ga2::abi::setScalarReg(ctx->r[31],entry+0x58u);
        return C00022(heap,12u,16u,name,file,0x7bu);
    }();
    ::ga2::abi::setScalarReg(ctx->r[16],::ga2::load<uint64_t>(frame.addr()+0x10u));
    ::ga2::abi::setScalarReg(ctx->r[17],::ga2::load<uint64_t>(frame.addr()+0x18u));
    field<uint32_t>(self, 0x2c) = node.addr;
    field<uint32_t>(node, 4) = node.addr;
    field<uint32_t>(node, 0) = node.addr;
    const uint32_t listA = self.addr + 0x30u;
    field<uint32_t>(gptr<void>(listA), 0) = listA;
    field<uint32_t>(self, 0x34) = listA;
    const uint32_t listB = self.addr + 0x38u;
    field<uint32_t>(gptr<void>(listB), 0) = listB;
    field<uint32_t>(self, 0x3c) = listB;
    field<uint32_t>(self, 0x40) = 0u;
}

// orig zettai 0x104da0, mugen-1 0x104e00, mugen-2 0x104e28, eigou-1 0x104e00, eigou-2 0x104e00; cluster C00078
// Destructor with delete flag of an object that owns three default-heap blocks (common/repalloc.h line 0x86). Releases the
// record table at +0x143c (C00130 with flags 2), then the blocks at +0x24, +0x14 and +4 when non-zero, and with bit 0 of
// flags the object itself through C00060 (v0 is its result, else 0).
// The listing compares the whole register with -0x30 first; both paths reload +0x24, so the compare is not observable here.
uint64_t Common_DestroyTableObject_C00078(gptr<void> self, uint64_t flags)
{
    Common_ReleaseRecordTable_C00130(gptr<void>(self.addr + 0x143cu), 2u);
    // the element walk (0xc bytes from +0xc30 down to +0x30; nothing is destroyed per element)
    const uint32_t walkEnd = self.addr + 0x30u;
    uint32_t walk = self.addr + 0xc30u;
    if (walkEnd != walk)
    {
        do
        {
            walk -= 0xcu;
        } while (walkEnd != walk);
    }
    const gptr<void> heap(kData_Heap_Default);
    const gptr<const char> file(kData_Str_C00078_file);
    uint32_t block = field<uint32_t>(self, 0x24);
    if (block != 0u)
        C00024(heap, gptr<void>(block), file.addr, 0x86u);
    block = field<uint32_t>(self, 0x14);
    if (block != 0u)
        C00024(heap, gptr<void>(block), file.addr, 0x86u);
    block = field<uint32_t>(self, 4);
    if (block != 0u)
        C00024(heap, gptr<void>(block), file.addr, 0x86u);
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}

// orig zettai 0x132b50, mugen-1 0x1334e8, mugen-2 0x133210, eigou-1 0x133648, eigou-2 0x1334e8; cluster C00926
// Destructor with delete flag of an object that owns two vectors of default-heap blocks (common/repalloc.h line 0x86): the
// vector at +0x94 / +0x98 (8 byte elements) and the one at +0x84 / +0x88 (0x10 byte elements on zettai and mugen-2, 0x14
// elsewhere). Each element walk has no effect (empty destructors); each vector's block is released through C00024 when its
// begin is non-zero. With bit 0 of flags the object itself goes through C00060 (v0 is its result, else 0).
uint64_t Common_DestroyTwoVectorObject_C00926(gptr<void> self, uint64_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSecondStride = 0x10u;
#else
    constexpr uint32_t kSecondStride = 0x14u;
#endif
    const gptr<void> heap(kData_Heap_Default);
    const gptr<const char> file(kData_Str_C00926_file);
    uint32_t begin = field<uint32_t>(self, 0x94);
    uint32_t end = field<uint32_t>(self, 0x98);
    if (begin != end)
    {
        uint32_t cursor = begin;
        do
        {
            cursor += 8u;
        } while (cursor != end);
    }
    if (begin != 0u)
        C00024(heap, gptr<void>(begin), file.addr, 0x86u);
    begin = field<uint32_t>(self, 0x84);
    end = field<uint32_t>(self, 0x88);
    if (begin != end)
    {
        uint32_t cursor = begin;
        do
        {
            cursor += kSecondStride;
        } while (cursor != end);
    }
    if (begin != 0u)
        C00024(heap, gptr<void>(begin), file.addr, 0x86u);
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}

// orig zettai 0x1211c8, mugen-1 0x1213e0, mugen-2 0x121248, eigou-1 0x1213e0, eigou-2 0x1213e0; cluster C00573
// Takes a 0x80+ byte entry from the fixed pool at kData_Pool_C00573 (AxlFixedMemPool_Alloc; 0 when the pool is empty, which
// is the result and writes nothing) and initialises it: type 3 at +8, flags +0x10 = 0x40000000 (0x60000000 when a2, a whole
// register, is non-zero), +0xc = a3, +0x78 = a0, +0x7c = a1, -1 at +0x34 and +0x38, 1.0f at +0x60 and +0x64, a zero byte at
// +0x18 and zero words at +0x14, +0x28 .. +0x30, +0x3c .. +0x58 and +0x68 / +0x6c. Returns the entry.
gptr<void> Common_InitPoolEntry_C00573(uint32_t a0, uint32_t a1, uint64_t a2, uint32_t a3)
{
    const gptr<void> entry = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_C00573));
    if (entry.addr == 0u)
        return entry;
    const uint32_t one = 0x3f800000u; // 1.0f
    field<uint32_t>(entry, 0x10) = 0x40000000u;
    field<uint32_t>(entry, 8) = 3u;
    field<uint32_t>(entry, 0xc) = a3;
    field<uint32_t>(entry, 0x38) = 0xffffffffu;
    field<uint32_t>(entry, 0x64) = one;
    field<uint32_t>(entry, 0x78) = a0;
    field<uint32_t>(entry, 0x7c) = a1;
    field<uint32_t>(entry, 0x14) = 0u;
    field<uint8_t>(entry, 0x18) = 0u;
    field<uint32_t>(entry, 0x28) = 0u;
    field<uint32_t>(entry, 0x2c) = 0u;
    field<uint32_t>(entry, 0x30) = 0u;
    field<uint32_t>(entry, 0x34) = 0xffffffffu;
    field<uint32_t>(entry, 0x3c) = 0u;
    field<uint32_t>(entry, 0x40) = 0u;
    field<uint32_t>(entry, 0x4c) = 0u;
    field<uint32_t>(entry, 0x50) = 0u;
    field<uint32_t>(entry, 0x44) = 0u;
    field<uint32_t>(entry, 0x48) = 0u;
    field<uint32_t>(entry, 0x54) = 0u;
    field<uint32_t>(entry, 0x58) = 0u;
    field<uint32_t>(entry, 0x5c) = 0u;
    field<uint32_t>(entry, 0x60) = one;
    field<uint32_t>(entry, 0x68) = 0u;
    field<uint32_t>(entry, 0x6c) = 0u;
    if (a2 != 0u)
        field<uint32_t>(entry, 0x10) = 0x60000000u;
    return entry;
}

GA2_END_DISC_NS
