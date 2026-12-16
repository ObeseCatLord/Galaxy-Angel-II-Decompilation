// t39: constructors of two CReferManager<T> singletons and the void type_info getter.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t39.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    // The shared body of C06317 and C06319 (they differ in the vtable and in the empty base-class call). The listing
    // stores the vtable and a zero, allocates the 0x5c-byte list header from the default heap (name = the word at the
    // RA_ReferManager pointer global, file common/repalloc.h, line 0x7b), clears it, links it to itself at +8 and +0xc
    // and calls the base routine with the object.
    void referCtor(gptr<void> self, uint32_t entry, uint32_t vtable, uint32_t baseAddr, void (*base)())
    {
        const gptr<const char> name(field<uint32_t>(gptr<void>(kData_Ptr_C06317_name), 0));
        const gptr<const char> file(kData_Str_C06317_file);
        const gptr<void> heap(kData_Obj_DefaultHeap);
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            field<uint32_t>(self, 0) = vtable;
            field<uint32_t>(self, 8) = 0u;
            const gptr<void> node = C00022(heap, 0x5cu, 0x10u, name, file, 0x7bu);
            field<uint32_t>(self, 8) = node.addr;
            field<uint8_t>(self, 0x10) = 0u; // the byte is the zero stored on the stack local before the call
            field<uint32_t>(node, 4) = 0u;
            field<uint32_t>(node, 0) = 0u;
            field<uint32_t>(self, 0xc) = 0u;
            field<uint32_t>(node, 8) = field<uint32_t>(self, 8);
            field<uint32_t>(node, 0xc) = field<uint32_t>(self, 8);
            base();
            return;
        }
        T37Entry g(entry, 0x40);
        const uint32_t selfAddr = self.addr;
        const uint32_t local = g.low(SP) - 0x40u + 0x10u;
        field<uint32_t>(self, 0) = vtable;
        field<uint32_t>(self, 8) = 0u;
        g.w(A0, heap.addr);
        g.w(A1, 0x5cu);
        g.w(A2, 0x10u);
        g.w(A3, name.addr);
        g.w(T0, file.addr);
        g.w(T1, 0x7bu);
        field<uint8_t>(gptr<void>(local), 0) = 0u; // JAL delay slot
        uint64_t ep = g.begin(0x54u, kAddr_C00022, 0x5cu);
        const gptr<void> node = C00022(heap, 0x5cu, 0x10u, name, file, 0x7bu);
        if (!g.resume(ep))
            return;
        field<uint32_t>(self, 8) = node.addr;
        field<uint8_t>(self, 0x10) = field<uint8_t>(gptr<void>(local), 0);
        field<uint32_t>(node, 4) = 0u;
        field<uint32_t>(node, 0) = 0u;
        field<uint32_t>(self, 0xc) = 0u;
        field<uint32_t>(node, 8) = node.addr;
        g.w(V1, node.addr);
        g.w(A0, selfAddr);
        g.w(V0, node.addr);
        field<uint32_t>(node, 0xc) = node.addr; // JAL delay slot
        ep = g.begin(0x84u, baseAddr, 0x8cu);
        base();
        if (!g.resume(ep))
            return;
        g.w(V0, node.addr);
        g.leave(0x9cu);
    }
}

// orig zettai 0x00287078, mugen-1 0x002a3288, mugen-2 0x00288b88, eigou-1 0x002b01f8, eigou-2 0x002a4308; cluster C06317
// Constructor of CReferManager<CIdxReadObj> (vtable address from db/classes.tsv RTTI; allocation name RA_ReferManager, file
// common/repalloc.h): stores the vtable, allocates and self-links the list header, calls the empty base routine C06364.
void CReferManager_CIdxReadObj_Ctor_C06317(gptr<void> self)
{
    referCtor(self, kAddr_CReferManager_CIdxReadObj_Ctor_C06317, kData_Obj_C06317_vtable, kAddr_ReturnImmediately_C06364,
              &ReturnImmediately_C06364);
}

// orig zettai 0x002871d0, mugen-1 0x002a33e0, mugen-2 0x00288ce0, eigou-1 0x002b0350, eigou-2 0x002a4460; cluster C06319
// Constructor of CReferManager<CSLGModelCollision::CSLGModelColData> (RTTI): the same body as C06317 with its own vtable
// and the empty base routine C06365.
void CReferManager_CSLGModelColData_Ctor_C06319(gptr<void> self)
{
    referCtor(self, kAddr_CReferManager_CSLGModelColData_Ctor_C06319, kData_Obj_C06319_vtable,
              kAddr_ReturnImmediately_C06365, &ReturnImmediately_C06365);
}

// orig zettai 0x00264de0, mugen-1 0x002809e8, mugen-2 0x00266890, eigou-1 0x0028d768, eigou-2 0x00281a58; cluster C05613
// Returns the static type_info node of void (name "v", vtbl___builtin_type_info), filling its two words on first use.
gptr<void> Common_TypeInfo_C05613()
{
    const gptr<void> node(kData_Obj_C05613_node);
    T37Entry g(kAddr_Common_TypeInfo_C05613);
    const uint32_t first = field<uint32_t>(node, 0);
    if (g)
    {
        g.w(A1, node.addr);
        g.w(V1, first);
        g.w(V0, node.addr);
    }
    if (first == 0u)
    {
        if (g)
        {
            g.w(V1, kData_Str_C05613_name);
            g.w(A0, kData_Obj_C05613_vtable);
        }
        field<uint32_t>(node, 0) = kData_Str_C05613_name;
        field<uint32_t>(node, 4) = kData_Obj_C05613_vtable;
    }
    if (g)
        g.leave(0x2cu);
    return node;
}
GA2_END_DISC_NS
